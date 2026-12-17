#include "control.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace live;
static Synth synth;
static Controller c;
static MidiInput midi;
static int onOff,selects;
void feed(std::initializer_list<int> data){for(int x:data)midi.feed(x,c);}
static void press(int key){
  feed({0x91,key,0xf8,101,key,0,0x81,key,88});
}
int main(){
  synth.init();c.enqueue=[](const Event&e){
    if(e.type==On||e.type==Off)++onOff;
    if(e.type==Select)++selects;
    synth.handle(e);
  };
  c.select(0);
  uint8_t q[632]={};
  feed({0x91,41,97,41,0,0x81,41,95});
  assert(c.patch.volume==21&&c.remoteCount==1&&c.remoteNote==41);
  feed({0x91,72,1,72,0,72,127,0x81,72,64});
  assert(c.patch.volume==31&&c.remoteCount==3);
  feed({0x91,43,0,45,0,47,0,0x81,47,92});
  assert(c.remoteCount==3&&c.slot==0);
  for(int j=0;j<30;j++)press(41);
  assert(!c.patch.volume);
  for(int j=0;j<30;j++)press(72);
  assert(c.patch.volume==100);
  int k=0;
  for(int note=0;note<128;note++){
    int before=c.remoteCount;
    int pitch=note%12;
    bool natural=pitch==0||pitch==2||pitch==4||pitch==5||pitch==7||pitch==9||pitch==11;
    bool program=note>=43&&note<=113&&natural&&note!=72;
    press(note);
    if(program){
      int expected=k<4?k:k==4?49:k<9?k-1:k+41;
      assert(c.slot==expected);++k;
    }
    assert(c.remoteCount==before+(program||note==41||note==72));
    c.report(q);assert(q[628]==c.remoteCount&&q[629]==c.remoteNote);
    for(auto byte:c.held)assert(!byte);
  }
  assert(k==41&&!onOff);
  press(43);assert(c.slot==0);
  press(45);assert(c.slot==1);
  press(47);assert(c.slot==2);
  press(71);assert(c.slot==57);
  press(72);assert(c.slot==57);
  press(74);assert(c.slot==58);
  int before=c.remoteCount;
  feed({0x92,41,80,43,90,72,110});
  assert(c.remoteCount==before&&!onOff);
  feed({0x90,41,110,43,97,72,119});assert(onOff==3&&c.remoteCount==before);
  int16_t block[N*2];synth.render(block);assert(synth.active==3);
  press(41);synth.render(block);assert(synth.active==3&&c.patch.volume==95&&synth.current().volume==95);
  feed({0x80,41,0,43,0,72,0});assert(onOff==6);
  c.command(8,1,0);press(43);press(72);assert(c.patch.volume==100&&c.slot==0&&onOff==6);
  feed({0x91,44,55,44,0});assert(onOff==8);
  c.command(8,0,0);feed({0xb1,99,1,98,58,6,73});assert(c.patch.v.op(2,Output)==73);
  int prev=0;
  for(int i=0;i<1000000;i+=7){
    const int value=Synth::limitSample(i);
    assert(value>=prev&&value<=9000&&Synth::limitSample(-i)==-value);
    if(i<=3500)assert(value==i);
    prev=value;
  }
  c.command(6,16,0);for(int i=0;i<3;i++)c.command(7,i,100);
  for(int program:{3,6,54,67,81}){
    c.select(program);
    for(int n=36;n<52;n++)c.midi(0x90,n,127);
    for(int j=0;j<900;j++){
      synth.render(block);for(auto x:block)assert(abs(int(x))<=9000);
    }
  }
  puts("All MIDI keys, levels, running status, silent controls, NRPN, limiter and 16-voice FX stress passed.");
}
