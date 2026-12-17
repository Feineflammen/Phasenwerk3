#include "control.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
using namespace live;
static Synth engine;
static Controller c;
static Dump voices,decoded;
int main(){
  engine.init();c.enqueue=[](const Event&e){engine.handle(e);};
  std::set<std::string> names,parameters,waves;
  voices.count=32;
  int16_t block[N*2];
  for(int k=0;k<32;k++){
    const Sound& d=sounds[k];assert(strlen(d.name)<=10&&names.insert(d.name).second);
    c.midi(0xc0,50+k,0);assert(c.slot==50+k);
    voices.voices[k]=c.patch.v;
    assert(!memcmp(d.name,c.patch.v.name().data(),strlen(d.name)));
    c.select(0);c.command(3,50+k,0);assert(c.slot==50+k);
    uint8_t single[singleBytes];assert(c.dump(false,single)==singleBytes);
    assert(parameters.emplace((char*)single+6,145).second);
    c.command(1,60,106);int peak=0;std::string wave;
    for(int j=0;j<3200;j++){
      if(j==850)c.command(1,60,0);
      engine.render(block);
      if(peak<engine.peak)peak=engine.peak;
      if(j<850)wave.append((char*)block,sizeof block);
    }
    fprintf(stderr,"%2d %-10s %d\n",k+1,d.name,peak);
    assert(waves.insert(wave).second&&peak>40&&peak<4000&&!engine.active);
  }
  Byte bytes[bankBytes],check[bankBytes];size_t n=0;
  assert(encode(voices,bytes,sizeof bytes,n)==Status::Ok&&n==4104);
  assert(decode(bytes,n,decoded)==Status::Ok);
  for(int k=0;k<32;k++)assert(!memcmp(&voices.voices[k],&decoded.voices[k],sizeof(Voice)));
  c.import(bytes,n);assert(c.haveBank&&c.slot==16&&c.dump(true,check)==n&&!memcmp(bytes,check,n));
  for(int k=0;k<32;k++){
    c.select(16+k);assert(!memcmp(&c.patch.v,&voices.voices[k],sizeof(Voice)));
    c.select(50+k);assert(!memcmp(&c.patch.v,&voices.voices[k],sizeof(Voice)));
  }
  c.select(49);assert(c.slot==49);c.select(82);assert(c.slot==49);
  FILE *bank=fopen("Phasenwerk3-32.syx","wb");assert(bank);assert(fwrite(bytes,1,n,bank)==n);fclose(bank);
  // 2000 blocks per sound, one per family. Raw mono, signed 16-bit, 44.1 kHz.
  const int selected[]={1,5,9,12,16,21,26,29};
  const int chord[]={57,60,64,71},second[]={53,57,60,67};
  const int melody[]={57,60,64,67,71,69,64,60};
  for(int f=0;f<8;f++){
    c.select(50+selected[f]);
    for(int j=0;j<2000;j++){
      if(f==1||f==3||f==4||f==5){
        int i=j/200,offset=f==1?-12:f==3?12:0;
        if(i<8&&(j%200==0||j%200==148))c.command(1,melody[i]+offset,j%200?0:96+(i*17)%24);
      }else{
        if(j==0||j==780||j==860||j==1590)for(int z=0;z<4;z++)
          c.command(1,(j<860?chord:second)[z],j==0||j==860?106-z*3:0);
      }
      engine.render(block);for(int i=0;i<N;i++)fwrite(block+i*2,2,1,stdout);
    }
  }
}
