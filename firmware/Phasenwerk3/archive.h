#pragma once
#include "compat.h"
#include "vault.h"
#include <LittleFS.h>
#include <esp_partition.h>

namespace hw {
static vault::Store archiveStore(compat::archiveDir);
static bool archiveReady=false;
static bool mountArchive(){
  if(archiveReady)return true;
  auto part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
  if(!part)return false;
  if(!LittleFS.begin(false,"/littlefs",5,"spiffs")){
    // Old installations may contain another filesystem. Never erase nonblank flash.
    uint8_t chunk[512];
    for(size_t pos=0;pos<part->size;pos+=sizeof chunk){
      if(esp_partition_read(part,pos,chunk,sizeof chunk)!=ESP_OK)return false;
      for(auto x:chunk)if(x!=0xff)return false;
    }
    if(!LittleFS.begin(true,"/littlefs",5,"spiffs"))return false;
  }
  archiveReady=archiveStore.init();
  return archiveReady;
}
static esp_err_t archiveRequest(httpd_req_t* r){
  // The HTTP server runs all handlers on a single task. Do not hold the
  // controller lock during filesystem access or network transfers.
  static uint8_t request[2+vault::nameBytes+fm::bankBytes];
  static uint8_t data[fm::bankBytes];
  auto fail=[r](const char* reason,const char* status="400 Bad Request"){
    httpd_resp_set_status(r,status);
    httpd_resp_set_type(r,"text/plain; charset=utf-8");
    return httpd_resp_sendstr(r,reason);
  };
  char host[72]={},origin[88]={},tag[16]={};
  if(httpd_req_get_hdr_value_str(r,"Host",host,sizeof host)!=ESP_OK||
     httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof origin)!=ESP_OK||
     httpd_req_get_hdr_value_str(r,"X-Phasenwerk3-Archive",tag,sizeof tag)!=ESP_OK||
     strcmp(tag,"studio")||strncmp(origin,"http://",7)||strcasecmp(origin+7,host))
    return fail("Archiv über den Studio-Editor öffnen.","403 Forbidden");
  if(r->content_len<2||r->content_len>sizeof request)return fail("Ungültige Größe.");
  size_t done=0;
  while(done<r->content_len){
    int n=httpd_req_recv(r,(char*)request+done,r->content_len-done);
    if(n<=0)return ESP_FAIL;
    done+=n;
  }
  const int op=request[0];size_t len=request[1];
  if(len>vault::nameBytes||done<2+len||
     (op=='L'?len!=0:!vault::valid(request+2,len)))return fail("Ungültiger Name.");
  char name[vault::nameBytes+1]={};memcpy(name,request+2,len);
  const uint8_t* payload=request+2+len;
  size_t n=done-2-len;
  if(op=='U'){
    if(n!=fm::singleBytes&&n!=fm::bankBytes)return fail("SysEx-Länge ungültig.");
  }else if(op=='O'){
    if(n!=1||payload[0]>31)return fail("Klangnummer ungültig.");
  }else if(n||!strchr("LXDVBvb",op)||op==0)return fail("Unbekannte Aktion.");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  httpd_resp_set_type(r,"text/plain; charset=utf-8");
  if(!mountArchive())return fail("Datenpartition fehlt oder ist bereits anders belegt. Keine Daten gelöscht.","503 Service Unavailable");
  if(op=='L'){
    char lines[1024];
    size_t used=snprintf(lines,sizeof lines,"%u\t%u\n",unsigned(LittleFS.totalBytes()),unsigned(LittleFS.usedBytes()));
    bool ok=archiveStore.list([&](const char* key,size_t bytes){
      if(used+vault::nameBytes+20>=sizeof lines){
        if(httpd_resp_send_chunk(r,lines,used)!=ESP_OK)return false;
        used=0;
      }
      used+=snprintf(lines+used,sizeof lines-used,"%u\t%s\n",unsigned(bytes),key);return true;
    });
    if(!ok||httpd_resp_send_chunk(r,lines,used)!=ESP_OK)return ESP_FAIL;
    return httpd_resp_send_chunk(r,nullptr,0);
  }
  if(op=='D'){
    if(!archiveStore.erase(name))return fail("Datei nicht gelöscht.");
    return httpd_resp_sendstr(r,"OK");
  }
  if(op=='O'||op=='X'){
    n=archiveStore.get(name,data);
    if(!n)return fail("Eintrag nicht lesbar.","404 Not Found");
    if(op=='X'){
      httpd_resp_set_type(r,"application/octet-stream");
      return httpd_resp_send(r,(const char*)data,n);
    }
    if(n==fm::singleBytes&&payload[0])return fail("Dieser Eintrag ist ein Einzelklang.");
    xSemaphoreTake(lock,portMAX_DELAY);
    const auto rc=ctrl.importAt(data,n,payload[0]);
    xSemaphoreGive(lock);
    if(rc!=fm::Status::Ok)return fail(fm::message(rc));
    return httpd_resp_sendstr(r,"OK");
  }
  if(op=='U'){
    xSemaphoreTake(lock,portMAX_DELAY);
    auto rc=fm::decode(payload,n,ctrl.scratch);
    xSemaphoreGive(lock);
    if(rc!=fm::Status::Ok)return fail(fm::message(rc));
    memcpy(data,payload,n);
  }else{
    bool bank=(op=='B'||op=='b');
    xSemaphoreTake(lock,portMAX_DELAY);
    n=ctrl.dump(bank,data);
    xSemaphoreGive(lock);
    if(!n)return fail("Keine Bank im RAM.");
  }
  int result=archiveStore.put(name,data,n,op=='b'||op=='v');
  if(result==1)return fail("Name bereits vorhanden.","409 Conflict");
  if(result==4)return fail("Bank und Einzelklang können sich nicht überschreiben.");
  if(result)return fail("Speichern fehlgeschlagen. Freien Speicher prüfen.","507 Insufficient Storage");
  return httpd_resp_sendstr(r,"OK");
}
}
