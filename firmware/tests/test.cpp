#include "control.h"
#include <cassert>
#include <cstring>
#include <vector>
#include <iostream>
using namespace live;
static Synth engine;
static MidiInput midi;
static Controller c;
static int16_t wave[N*2];
static int render(int blocks){
  int peak=0;
  while(blocks--){
    engine.render(wave);for(int i=0;i<N;i++){
      assert(wave[i*2]==wave[i*2+1]);int a=abs(int(wave[i*2]));
      if(a>peak)peak=a;
      assert(a<=12500);
    }
  }
  return peak;
}
static void feed(std::initializer_list<int> data){for(int x:data)midi.feed(x,c);}
static void start(){
  engine.init();c.enqueue=[](const Event &e){engine.handle(e);};
  c.persist=[](int,const Voice&,int){return true;};c.select(0);
}
int main(){
  start();
  feed({0x91,60,127});assert(!render(14));
  feed({0x90,60,0xf8,120,64,100,67,0xf8,110});assert(render(100)>100);
  assert(engine.active==3&&c.clocks==2);
  feed({0xb0,64,127,0x80,60,1,64,1,0x90,67,0});render(500);
  assert(engine.active==3);
  feed({0xb0,64,0});render(500);assert(engine.active==0);
  feed({0xb1,99,1,98,58,6,72});assert(c.patch.v.op(2,Output)==72);
  feed({0xb1,99,2,98,8,6,31});assert(c.patch.v.algorithm()==32);
  feed({0xb1,100,127,101,127,6,7});assert(c.patch.v.algorithm()==32);
  feed({0xe0,127,127});assert(c.patch.bend==16383);
  feed({0xb0,1,65,11,45});assert(c.patch.mod==65&&c.patch.expression==45);
  feed({0xb0,121,0});assert(c.patch.mod==0&&c.patch.bend==8192&&c.patch.expression==127);
  c.command(12,2,0);feed({0xb0,20,45,20,97});assert(c.patch.expression==97);
  c.command(6,4,0);
  for(int j=60;j<72;j++){feed({0x90,j,100});render(4);}
  assert(engine.active==4);feed({0xb0,120,0});assert(!render(2));
  for(int k=0;k<8;k++){
    feed({0xc0,k});assert(c.slot==k);feed({0x90,60,112});
    int peak=render(300);std::cout<<"Preset "<<k+1<<", peak "<<peak<<std::endl;assert(peak>50);
    feed({0x90,60,0});render(1200);assert(!engine.active);
  }
  c.select(0);c.command(1,63,100);feed({0x90,64,109});render(12);
  c.command(10,0,0);render(500);assert(engine.active==1);c.command(2,0,0);assert(!render(4));
  c.command(9,0,0);c.select(2);c.select(8);assert(c.patch.v.algorithm()==5);
  for(int i=0;i<32;++i){
    c.select(0);c.command(4,134,i);c.command(6,8,0);
    c.command(7,0,26);c.command(7,1,29);c.command(7,2,32);
    for(int k=0;k<8;++k)feed({0x90,54+k*3,105});
    assert(render(30)>10&&engine.active==8);feed({0xb0,123,0});render(200);
    assert(engine.active==0);
  }
  Dump bank;bank.count=32;bank.channel=13;
  for(int i=0;i<32;i++)bank.voices[i]=preset(i%8);
  uint8_t bytes[bankBytes],out[bankBytes];size_t n=0;
  assert(encode(bank,bytes,sizeof bytes,n)==Status::Ok);
  for(size_t j=0;j<n;j++){midi.feed(bytes[j],c);if(j%25==0)midi.feed(248,c);}
  assert(c.haveBank&&c.slot==16&&c.dump(true,out)==n&&!memcmp(bytes,out,n));
  c.select(47);assert(c.patch.v.algorithm()==32);
  c.command(4,134,3);c.command(11,0,0);c.select(47);assert(c.patch.v.algorithm()==4);
  bytes[600]^=3;c.import(bytes,n);assert(c.slot==47&&c.notification==14);
  std::cout<<"MIDI, NRPN, Web, presets, SysEx, 32 routings and voice release passed.\n";
}
