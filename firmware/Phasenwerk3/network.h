#pragma once
#include "compat.h"
#include <ESPmDNS.h>
#include <lwip/sockets.h>
#include <esp_wifi.h>
#include "network_logic.h"
namespace home {
constexpr char setupName[]="Phasenwerk3-Setup";
constexpr char setupKey[]="Phasenwerk3-Start";
struct Device {
  Preferences store;
  bool storage=false,mdns=false;
  void begin(){
    storage=store.begin(compat::wifiStore,false);
    WiFi.persistent(false);WiFi.setHostname("phasenwerk3");
    WiFi.setAutoReconnect(false);WiFi.mode(WIFI_STA);
    WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK);
  }
  bool read(Login& p){
    return storage&&store.isKey("home")&&store.getBytes("home",&p,sizeof p)==sizeof p;
  }
  bool save(const Login& p){return storage&&store.putBytes("home",&p,sizeof p)==sizeof p;}
  bool clear(){return storage&&(!store.isKey("home")||store.remove("home"));}
  bool open(){
    bool ok=WiFi.softAP(setupName,setupKey,6,0,2);
    if(ok)Serial.println("Phasenwerk3-Setup | http://192.168.4.1/");
    return ok;
  }
  bool close(){return WiFi.enableAP(false);}
  void leave(){
    if(mdns){MDNS.end();mdns=false;}
    WiFi.disconnect(false,true);
  }
  void join(const Login& p){
    leave();delay(100);
    WiFi.begin(p.name,p.key);
  }
  bool connected(const Login &p){
    if(WiFi.status()!=WL_CONNECTED||uint32_t(WiFi.localIP())==0)return false;
    wifi_ap_record_t info={};
    return esp_wifi_sta_get_ap_info(&info)==ESP_OK &&
           !strncmp((const char*)info.ssid,p.name,32);
  }
  void announce(){
    if(!mdns){mdns=MDNS.begin("phasenwerk3");if(mdns)MDNS.addService("http","tcp",80);}
    Serial.printf("Phasenwerk³ | http://%s/ | mDNS %d\n",WiFi.localIP().toString().c_str(),mdns);
  }
};
static Device device;
static Manager net;
static std::atomic<uint32_t> flags(0),addr(0);
static std::atomic<bool> forceAP(false);
static QueueHandle_t jobs=nullptr;
static void task(void*){
  net.init(device,millis());
  for(;;){
    Login job{};
    if(xQueueReceive(jobs,&job,pdMS_TO_TICKS(160))==pdTRUE){
      delay(300);
      if(valid(job)){net.candidate=job;net.connect(device,millis(),true);}
      else net.forget(device,millis());
    }
    if(forceAP.exchange(false))net.open(device,millis());
    net.tick(device,millis());
    addr.store(net.state==Online?uint32_t(WiFi.localIP()):0);
    uint32_t left=net.ap&&net.state==Online?(180000-uint32_t(millis()-net.lastOpen))/1000:0;
    flags.store(unsigned(net.state)|(net.ap?8:0)|(net.stored?16:0)|(device.mdns?32:0)|((left<=180?left:0)<<8));
  }
}
static bool launch(){
  device.begin();
  jobs=xQueueCreate(1,sizeof(Login));
  return jobs && xTaskCreatePinnedToCore(task,"Home",6144,nullptr,2,nullptr,0)==pdPASS;
}
static void report(uint8_t* p){
  uint32_t f=flags.load(),ip=addr.load();p[0]=f;p[1]=f>>8;
  memcpy(p+2,&ip,4);
}
static bool direct(httpd_req_t* r){
  if(!(flags.load()&8))return false;
  sockaddr_storage sa={};socklen_t n=sizeof sa;
  if(getsockname(httpd_req_to_sockfd(r),(sockaddr*)&sa,&n))return false;
  uint32_t local=0;
  if(sa.ss_family==AF_INET)local=((sockaddr_in*)&sa)->sin_addr.s_addr;
  else if(sa.ss_family==AF_INET6)memcpy(&local,((sockaddr_in6*)&sa)->sin6_addr.s6_addr+12,4);
  return local==uint32_t(IPAddress(192,168,4,1));
}
static esp_err_t configure(httpd_req_t *r){
  char check[16]={},host[40]={},origin[64]={};
  if(!jobs || !direct(r) ||
     httpd_req_get_hdr_value_str(r,"Host",host,sizeof host)!=ESP_OK || strcmp(host,"192.168.4.1") ||
     httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof origin)!=ESP_OK || strcmp(origin,"http://192.168.4.1") ||
     httpd_req_get_hdr_value_str(r,"X-Phasenwerk3-Setup",check,sizeof check)!=ESP_OK || strcmp(check,"local"))
    return httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Setup AP only");
  uint8_t b[96]={};Login job{};
  if(!r->content_len || r->content_len>sizeof b)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Size");
  size_t got=0;
  while(got<r->content_len){
    int n=httpd_req_recv(r,(char*)b+got,r->content_len-got);
    if(n<=0)return ESP_FAIL;
    got+=n;
  }
  if(!(got==1&&b[0]==0)&&!parse(b,got,job))
    return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Input");
  if(xQueueSend(jobs,&job,0)!=pdTRUE)return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Busy");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  return httpd_resp_sendstr(r,"OK");
}
}
