#pragma once
#include <esp_ota_ops.h>
#include <esp_app_format.h>
#include <atomic>
#include "network.h"
#include "update_access.h"
extern "C" bool verifyRollbackLater(){return true;}
namespace install {
static std::atomic<bool> writing(false);
static uint32_t socketAddress(int fd,bool remote){
  sockaddr_storage sa={};socklen_t n=sizeof sa;
  int rc=remote ? getpeername(fd,(sockaddr*)&sa,&n) : getsockname(fd,(sockaddr*)&sa,&n);
  if(rc)return 0;
  if(sa.ss_family==AF_INET)return ((sockaddr_in*)&sa)->sin_addr.s_addr;
  if(sa.ss_family==AF_INET6){
    auto b=((sockaddr_in6*)&sa)->sin6_addr.s6_addr;
    const uint8_t prefix[12]={0,0,0,0,0,0,0,0,0,0,255,255};
    if(!memcmp(b,prefix,12)){uint32_t x;memcpy(&x,b+12,4);return x;}
  }
  return 0;
}
static bool trustedNetwork(httpd_req_t* r){
  char check[32]={},origin[48]={},host[40]={};
  if(httpd_req_get_hdr_value_str(r,"Host",host,sizeof host)!=ESP_OK||
     httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof origin)!=ESP_OK||
     httpd_req_get_hdr_value_str(r,"X-Phasenwerk3-Image",check,sizeof check)!=ESP_OK)return false;
  const int fd=httpd_req_to_sockfd(r);
  uint32_t local=socketAddress(fd,false),peer=socketAddress(fd,true);
  bool setup=home::direct(r);
  if(!setup&&WiFi.status()!=WL_CONNECTED)return false;
  IPAddress iface=setup?WiFi.softAPIP():WiFi.localIP();
  IPAddress mask=setup?IPAddress(255,255,255,0):WiFi.subnetMask();
  return allowed(local,peer,uint32_t(iface),uint32_t(mask),iface.toString().c_str(),setup,host,origin,check);
}
static void verify(bool healthy){
  esp_ota_img_states_t state;
  if(esp_ota_get_state_partition(esp_ota_get_running_partition(),&state)==ESP_OK&&state==ESP_OTA_IMG_PENDING_VERIFY){
    if(healthy)esp_ota_mark_app_valid_cancel_rollback();
    else esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}
static esp_err_t upload(httpd_req_t* r){
  if(!trustedNetwork(r))
    return httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Editor direkt im selben Netz per phasenwerk3.local oder Geraete-IP oeffnen.");
  const auto* part=esp_ota_get_next_update_partition(nullptr);
  if(!part||part==esp_ota_get_running_partition()||r->content_len<65536||r->content_len>part->size)
    return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"App-Groesse ungueltig");
  writing.store(true);
  delay(50);
  esp_ota_handle_t h=0;
  bool found=false,started=false;
  static uint8_t buf[2048+sizeof(product)];
  size_t offset=0,carry=0;unsigned segments=0;
  const char* err=nullptr;
  while(offset<r->content_len){
    size_t take=r->content_len-offset;if(take>2048)take=2048;
    size_t received=0;
    while(received<take){
      int got=httpd_req_recv(r,(char*)buf+carry+received,take-received);
      if(got<=0){err="Upload abgebrochen";break;}
      received+=got;
    }
    if(err)break;
    if(!offset){
      segments=buf[1];
      if(!headerOK(buf,take)){err="Keine S3-App";break;}
      if(esp_ota_begin(part,OTA_WITH_SEQUENTIAL_WRITES,&h)!=ESP_OK){err="Kein OTA-Slot";break;}
      started=true;
    }
    if(!found)for(size_t i=0;i+sizeof(product)-1<=take+carry;i++){
      if(!memcmp(buf+i,product,sizeof(product)-1)){found=true;break;}
    }
    if(esp_ota_write(h,buf+carry,take)!=ESP_OK){err="Schreibfehler";break;}
    offset+=take;
    size_t extra=take+carry<sizeof(product)?take+carry:sizeof(product)-1;
    memmove(buf,buf+take+carry-extra,extra);carry=extra;
  }
  if(!found&&!err)err="Falsches Geraet";
  if(err&&started)esp_ota_abort(h);
  if(!err&&esp_ota_end(h)!=ESP_OK)err="Bildpruefung fehlgeschlagen";
  auto read=[part](size_t pos,void* dest,size_t size){return esp_partition_read(part,pos,dest,size)==ESP_OK;};
  uint8_t expected[32],actual[32];
  if(!err&&(!exactSize(r->content_len,segments,read)||!read(r->content_len-32,expected,32)||
       esp_partition_get_sha256(part,actual)!=ESP_OK||memcmp(actual,expected,32)))err="Laenge oder SHA-256 falsch";
  if(!err&&esp_ota_set_boot_partition(part)!=ESP_OK)err="Bootauswahl fehlgeschlagen";
  if(err){writing.store(false);return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,err);}
  httpd_resp_sendstr(r,"OK");delay(700);ESP.restart();return ESP_OK;
}
}
