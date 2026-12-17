#pragma once
#include "compat.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <driver/uart.h>
#include <driver/i2s.h>
#include <esp_http_server.h>
#include <esp_timer.h>
#include <atomic>
#include "control.h"
#include "web.h"
#include "network.h"
#include "outputs.h"
#include "loadtest.h"
#include "update.h"

namespace hw {
using namespace live;
constexpr int BCLK_PIN=4, WS_PIN=5, DATA_PIN=6, MIDI_PIN=7;

static Synth synth;
static Controller ctrl;
static MidiInput parser;
static QueueHandle_t queue;
static SemaphoreHandle_t lock;
static Preferences prefs;
static bool storage=false,uartOK=false;
static std::atomic<bool> overrun(false);
static std::atomic<unsigned> metric(0),errors(0),audioOK(0);
// The network task requests a configuration. Only the audio task touches I2S.
enum AudioState : unsigned { Ready, Switching, Saving, Refused, ClockFailed, Volatile };
static std::atomic<unsigned> profile(AudioProfile().packed),requested(0),audioState(Ready);
static int owner=-1,demo=-1;
static uint32_t heartbeat=0;
static httpd_handle_t http=nullptr;
static output::Speaker outputStage;
static output::Scope scope;
static std::atomic<bool> speaker(true),scopeRequest(false);
static std::atomic<int> benchCmd(0);
static std::atomic<unsigned> benchWord(0),benchData[4];
static QueueHandle_t scopeQueue=nullptr;
static void publish(int16_t* pcm,bool quiet){
  static_assert(output::block==live::N,"I2S block mismatch");
  if(quiet){
    memset(pcm,0,live::N*4);
    scope.fill=0;
    return;
  }
  if(scopeQueue&&scope.capture(pcm,scopeRequest.load())){
    xQueueOverwrite(scopeQueue,&scope.frame);
    scopeRequest.store(false);
  }
  outputStage.process(pcm,speaker.load());
}
static void benchStatus(const Bench &b){
  for(int j=0;j<4;++j){
    const uint8_t* v=b.result+3*j;
    benchData[j].store(v[0]|(v[1]<<8)|(v[2]<<16));
  }
  benchWord.store(b.phase);
}
static void enqueue(const Event& e){
  if(e.type==Select||e.type==Panic||e.type==ReleaseAll||(e.type==On&&e.source!=2)) {
    if(demo>=1 && e.type==On){
      Event stop=e;
      stop.type=DemoOff;
      if(xQueueSend(queue,&stop,0)!=pdTRUE)overrun.store(true);
    }
    demo=-1;
  }
  if(xQueueSend(queue,&e,0)!=pdTRUE)overrun.store(true);
}
static bool persist(int i,const fm::Voice &v,int ch){
  if(!storage)return false;
  char key[]="user0";key[4]+=i;
  ctrl.scratch.count=1;ctrl.scratch.channel=ch;ctrl.scratch.voices[0]=v;
  uint8_t bytes[fm::singleBytes];size_t n=0;
  if(fm::encode(ctrl.scratch,bytes,sizeof bytes,n)!=fm::Status::Ok)return false;
  return prefs.putBytes(key,bytes,n)==n;
}
static void restore(){
  storage=prefs.begin(compat::patchStore,false);
  if(!storage)return;
  if(prefs.isKey("audio24")){
    AudioProfile saved(prefs.getUChar("audio24",72));
    if(saved.valid())profile.store(saved.packed);
  }
  for(int i=0;i<8;i++){
    char key[]="user0";key[4]+=i;
    uint8_t b[fm::singleBytes];
    if(prefs.isKey(key)&&prefs.getBytes(key,b,sizeof b)==sizeof b &&
        fm::decode(b,sizeof b,ctrl.scratch)==fm::Status::Ok){
      ctrl.users[i]=ctrl.scratch.voices[0];ctrl.saved[i]=true;ctrl.channels[i]=ctrl.scratch.channel;
    }
  }
}
static bool audioInit(unsigned hz){
  i2s_config_t cfg={};
  cfg.mode=static_cast<i2s_mode_t>(I2S_MODE_MASTER|I2S_MODE_TX);
  cfg.sample_rate=hz;cfg.bits_per_sample=I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format=I2S_COMM_FORMAT_STAND_I2S;
  cfg.intr_alloc_flags=ESP_INTR_FLAG_LEVEL1;
  cfg.dma_buf_count=6;cfg.dma_buf_len=live::N;cfg.tx_desc_auto_clear=true;
  i2s_pin_config_t pin={};
  pin.mck_io_num=I2S_PIN_NO_CHANGE;pin.bck_io_num=BCLK_PIN;pin.ws_io_num=WS_PIN;
  pin.data_out_num=DATA_PIN;pin.data_in_num=I2S_PIN_NO_CHANGE;
  return i2s_driver_install(I2S_NUM_0,&cfg,0,nullptr)==ESP_OK &&
      i2s_zero_dma_buffer(I2S_NUM_0)==ESP_OK && i2s_set_pin(I2S_NUM_0,&pin)==ESP_OK;
}
static bool changeAudio(AudioProfile desired,int16_t *pcm){
  AudioProfile old(profile.load());
  // Two ramp blocks followed by more silence than the DMA queue can hold.
  for(int k=0;k<9;k++){
    if(k<2){synth.render(pcm);outputStage.process(pcm,false);}
    else memset(pcm,0,N*4);
    size_t sent=0;
    if(i2s_write(I2S_NUM_0,pcm,N*4,&sent,pdMS_TO_TICKS(40))!=ESP_OK||sent!=N*4){
      ++errors;return false;
    }
  }
  scope.fill=scope.skip=0;scopeRequest.store(false);
  if(scopeQueue)xQueueReset(scopeQueue);
  if(old.rate()!=desired.rate()){
    auto clock=[](unsigned hz){
      return i2s_set_sample_rates(I2S_NUM_0,hz)==ESP_OK && i2s_zero_dma_buffer(I2S_NUM_0)==ESP_OK;
    };
    if(!clock(desired.rate())){
      if(!clock(old.rate()))audioOK.store(0);
      synth.configureAudio(old);++errors;return false;
    }
  }
  synth.configureAudio(desired);
  profile.store(desired.packed);
  return true;
}
static void audioTask(void*){
  int16_t pcm[2*live::N];
  Event ev{};
  Bench bench;Patch normal;bool updating=false;
  unsigned usec=0,peak=0,cycles=0;
  AudioProfile initial(profile.load());synth.init(initial);
  unsigned budget=synth.blockMicros();
  if(!audioInit(initial.rate())){Serial.println("I2S Fehler");vTaskDelete(nullptr);return;}
  audioOK.store(1);
  while(true){
    if(audioState.load()==Switching){
      if(bench.busy()||install::writing.load()||!audioOK.load())audioState.store(Refused);
      else {
        const bool ok=changeAudio(AudioProfile(requested.load()),pcm);
        budget=synth.blockMicros();bench=Bench();benchStatus(bench);
        usec=peak=cycles=0;metric.store(0);
        audioState.store(ok?Saving:ClockFailed);
      }
    }
    const int64_t start=esp_timer_get_time();
    if(overrun.exchange(false)){
      xQueueReset(queue);ev.type=Panic;synth.handle(ev);++errors;
    }
    bool flash=install::writing.load();
    if(flash!=updating){
      if(bench.busy())bench.stop(synth,normal,7);
      ev.type=Panic;synth.handle(ev);updating=flash;
    }
    int cmd=benchCmd.exchange(0);
    if(cmd==-1&&bench.busy())bench.stop(synth,normal,7);
    for(int k=0;k<32 && xQueueReceive(queue,&ev,0)==pdTRUE;++k){
      if(bench.busy()&&ev.type==WebOff)continue;
      if(bench.busy())bench.stop(synth,normal,7);
      if(!flash)synth.handle(ev);
    }
    if(!flash && cmd==1&&!bench.busy()){normal=synth.current();bench.start(synth,normal);}
    const bool muted=bench.busy()||flash;
    synth.render(pcm);publish(pcm,muted);
    unsigned elapsed=unsigned(esp_timer_get_time()-start);
    if(bench.busy())bench.log(synth,normal,int(elapsed));
    if(bench.phase!=int(benchWord.load()))benchStatus(bench);
    if(elapsed>budget&&!muted)++errors;
    if(elapsed>usec)usec=elapsed;
    if(unsigned(synth.peak)>peak)peak=synth.peak;
    if(++cycles==75){
      unsigned load=usec*100u/budget;if(load>255)load=255;
      metric.store(synth.active|(load<<8)|(peak<<16));usec=peak=cycles=0;
    }
    size_t sent=0;
    if(i2s_write(I2S_NUM_0,pcm,sizeof pcm,&sent,pdMS_TO_TICKS(40))!=ESP_OK||sent!=sizeof pcm){
      ++errors;vTaskDelay(1);
    }
    if(elapsed>budget && cycles%8==0)vTaskDelay(1);
  }
}
static bool uartInit(){
  uart_config_t cfg={};
  cfg.baud_rate=31250;cfg.data_bits=UART_DATA_8_BITS;cfg.parity=UART_PARITY_DISABLE;
  cfg.stop_bits=UART_STOP_BITS_1;cfg.flow_ctrl=UART_HW_FLOWCTRL_DISABLE;cfg.source_clk=UART_SCLK_APB;
  pinMode(MIDI_PIN,INPUT_PULLUP);
  return uart_param_config(UART_NUM_1,&cfg)==ESP_OK &&
    uart_set_pin(UART_NUM_1,UART_PIN_NO_CHANGE,MIDI_PIN,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE)==ESP_OK &&
    uart_driver_install(UART_NUM_1,2048,0,0,nullptr,0)==ESP_OK &&
    uart_set_rx_full_threshold(UART_NUM_1,3)==ESP_OK && uart_set_rx_timeout(UART_NUM_1,2)==ESP_OK;
}
static esp_err_t page(httpd_req_t* r){
  httpd_resp_set_type(r,"text/html; charset=utf-8");
  httpd_resp_set_hdr(r,"Content-Encoding","gzip");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  return httpd_resp_send(r,reinterpret_cast<const char*>(webGz),sizeof webGz);
}
static esp_err_t socketMessage(httpd_req_t *r){
  if(r->method==HTTP_GET){
    char host[72]={},origin[88]={};
    if(httpd_req_get_hdr_value_str(r,"Host",host,sizeof host)!=ESP_OK ||
       httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof origin)!=ESP_OK ||
       strncmp(origin,"http://",7)||strcasecmp(origin+7,host))return ESP_FAIL;
    return ESP_OK;
  }
  static uint8_t rx[fm::bankBytes+1],tx[fm::bankBytes];
  httpd_ws_frame_t frame={};frame.type=HTTPD_WS_TYPE_BINARY;
  if(httpd_ws_recv_frame(r,&frame,0)!=ESP_OK||frame.type!=HTTPD_WS_TYPE_BINARY||
     !frame.len||frame.len>fm::bankBytes)return ESP_FAIL;
  frame.payload=rx;
  if(httpd_ws_recv_frame(r,&frame,sizeof rx)!=ESP_OK)return ESP_FAIL;
  size_t len=0;int fd=httpd_req_to_sockfd(r);
  xSemaphoreTake(lock,portMAX_DELAY);
  if(frame.len==3 && rx[0]==0){
    if(owner==fd)heartbeat=millis();
    ctrl.report(tx);unsigned m=metric.load();
    tx[27]=m;tx[28]=m>>8;tx[29]=m>>22;tx[30]=errors.load();tx[31]=audioOK.load()|(uartOK?2:0);
    home::report(tx+604);
    // Audio profile uses the former reserved bytes.
    tx[610]=speaker.load();
    tx[612]=benchWord.load();
    for(int j=0;j<4;++j){unsigned u=benchData[j].load();
      tx[616+j*3]=u;tx[617+j*3]=u>>8;tx[618+j*3]=u>>16;}
    AudioProfile(profile.load()).report(tx,audioState.load());
    len=632;
    if(rx[1] && scopeQueue && tx[615]!=Switching && !(tx[612]>=1&&tx[612]<=4)){
      if(xQueuePeek(scopeQueue,tx+632,0)==pdTRUE)len+=sizeof(output::ScopeFrame);
      scopeRequest.store(true);
    }
  }else if(frame.len==3 && rx[0]==17){
    if(rx[1]==0)speaker.store(rx[2]!=0);
  }else if(frame.len==3 && rx[0]==18){
    if(audioState.load()!=Switching)benchCmd.store(rx[1]?1:-1);
  }else if(frame.len==3 && rx[0]==19){
    unsigned st=audioState.load(),phase=benchWord.load();
    if(st!=Switching&&st!=Saving){
      AudioProfile desired(profile.load());
      if(!desired.set(rx[1],rx[2])||install::writing.load()||!audioOK.load()||
          (phase>=1&&phase<=4)||benchCmd.load()==1)audioState.store(Refused);
      else if(desired.packed==profile.load()&&st!=Volatile)audioState.store(Ready);
      else {
        demo=-1;memset(ctrl.held,0,sizeof ctrl.held);
        requested.store(desired.packed);audioState.store(Switching);
      }
    }
  }else if(rx[0]==0xf0){
    ctrl.import(rx,frame.len);
  }else if(frame.len==11&&rx[0]==16){
    for(int j=0;j<10;++j)ctrl.patch.v.setChar(j,rx[j+1]);
    ctrl.dirty=true;
  }else if(frame.len==3&&rx[0]==15){
    len=ctrl.dump(rx[1]!=0,tx);
  }else if(frame.len==3){
    if(rx[0]==1 && rx[2]!=0){
      if(owner!=-1&&owner!=fd)ctrl.emit(WebOff);
      owner=fd;heartbeat=millis();
    }
    if((rx[0]!=10 && rx[0]!=1) || owner==fd)ctrl.command(rx[0],rx[1],rx[2]);
    if(rx[0]==10&&owner==fd)owner=-1;
  }
  xSemaphoreGive(lock);
  if(!len)return ESP_OK;
  httpd_ws_frame_t reply={};reply.type=HTTPD_WS_TYPE_BINARY;reply.payload=tx;reply.len=len;
  return httpd_ws_send_frame(r,&reply);
}
}
#include "archive.h"
namespace hw {
static bool startWeb(){
  if(!home::launch())return false;
  httpd_config_t config=HTTPD_DEFAULT_CONFIG();
  config.core_id=0;config.stack_size=9216;config.lru_purge_enable=true;
  config.max_open_sockets=6;config.recv_wait_timeout=3;config.send_wait_timeout=3;
  if(httpd_start(&http,&config)!=ESP_OK)return false;
  httpd_uri_t files={};files.uri="/archive";files.method=HTTP_POST;files.handler=archiveRequest;
  if(httpd_register_uri_handler(http,&files)!=ESP_OK)return false;
  httpd_uri_t ota={};ota.uri="/ota";ota.method=HTTP_POST;ota.handler=install::upload;
  if(httpd_register_uri_handler(http,&ota)!=ESP_OK)return false;
  httpd_uri_t mainPage={};mainPage.uri="/";mainPage.method=HTTP_GET;mainPage.handler=page;
  httpd_uri_t network={};network.uri="/network";network.method=HTTP_POST;network.handler=home::configure;
  httpd_uri_t ws={};ws.uri="/ws";ws.method=HTTP_GET;ws.is_websocket=true;ws.handler=socketMessage;
  return httpd_register_uri_handler(http,&mainPage)==ESP_OK && httpd_register_uri_handler(http,&network)==ESP_OK && httpd_register_uri_handler(http,&ws)==ESP_OK;
}
static void begin(){
  pinMode(0,INPUT_PULLUP);Serial.begin(115200);
  queue=xQueueCreate(48,sizeof(Event));lock=xSemaphoreCreateMutex();
  if(!queue||!lock){Serial.println("Kein RAM");while(true)delay(1000);}
  scopeQueue=xQueueCreate(1,sizeof(output::ScopeFrame));
  ctrl.enqueue=enqueue;ctrl.persist=persist;
  restore();ctrl.select(0);
  uartOK=uartInit();
  if(xTaskCreatePinnedToCore(audioTask,"FM",8192,nullptr,18,nullptr,1)!=pdPASS)Serial.println("Audio Task Fehler");
  bool ok=startWeb();
  for(int i=0;i<100&&!audioOK.load();++i)delay(10);
  install::verify(ok&&audioOK.load()!=0);
  Serial.printf("Phasenwerk³ | Web %d | MIDI RX7 %d | I2S %u | Heap %u\n",ok,uartOK,audioOK.load(),ESP.getFreeHeap());
}
static void service(){
  static uint32_t since=0,next=0;

  static bool wasDown=false, sensing=false;
  static uint32_t lastByte=0;
  static const int tune[]={62,66,69,73,76,73,69,74};
  uint8_t input[128];int n=uartOK?uart_read_bytes(UART_NUM_1,input,sizeof input,0):0;
  uint32_t now=millis();
  bool pressed=digitalRead(0)==LOW;
  xSemaphoreTake(lock,portMAX_DELAY);
  if(audioState.load()==Saving&&!install::writing.load()){
    bool ok=storage&&prefs.putUChar("audio24",uint8_t(profile.load()))==1;
    audioState.store(ok?Ready:Volatile);
  }
  for(int i=0;i<n;++i){
    if(input[i]==0xfe)sensing=true;
    lastByte=now;parser.feed(input[i],ctrl);
  }
  if(sensing && now-lastByte>400){
    ctrl.emit(MidiOff);sensing=false;
    memset(ctrl.held,0,sizeof ctrl.held);
    parser.status=parser.used=0;parser.sysex=false;parser.length=0;
  }
  if(owner!=-1 && now-heartbeat>1200){ctrl.emit(WebOff);owner=-1;}
  if(pressed&&!wasDown)since=now;
  if(!pressed&&wasDown&&now-since>=35){
    if(now-since>=5000){home::forceAP.store(true);}
    ctrl.emit(Panic);demo=now-since>800?-1:0;next=now;
  }
  wasDown=pressed;
  if(demo>=0&&int32_t(now-next)>=0){
    if(demo>0)ctrl.emit(Off,tune[demo-1],0,2);
    if(demo<8){ctrl.emit(On,tune[demo],110,2);next=now+(demo==7?750:245);++demo;}
    else demo=-1;
  }
  xSemaphoreGive(lock);
  delay(1);
}
}
void setup(){hw::begin();}
void loop(){hw::service();}
