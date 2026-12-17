#include "presets.h"
#include "loadtest.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace live;
static Synth synth;
static double verify(AudioProfile p){
  synth.configureAudio(p);
  assert(synth.sampleRate()==int(p.rate()));
  assert(synth.blockMicros()==(p.rate()==44100?2176:2000));
  assert(synth.current().v.op(0,Output)==96&&synth.current().volume==26);
  assert(synth.active==0);
  int16_t block[N*2];synth.render(block);
  for(auto a:block)assert(a==0);
  synth.handle({On,69,127,0,Patch()});
  int count=0,last=0;
  double square=0;
  for(int j=0;j*N<int(2*p.rate());j++){
    synth.render(block);
    for(int k=0;k<N;k++){
      int i=j*N+k, x=block[2*k];
      assert(block[2*k+1]==x);
      if(i>=int(p.rate())&&i<int(p.rate()*2)){
        if(x>0&&last<=0)count++;
        square+=x*x;
      }
      last=x;
    }
  }
  assert(abs(count-440)<=1);
  synth.handle({Off,69,0,0,Patch()});
  for(int k=0;k<2000;k++)synth.render(block);
  assert(synth.active==0);
  for(auto a:block)assert(!a);
  return sqrt(square/p.rate());
}
int main(){
 AudioProfile p;assert(p.valid()&&p.packed==72&&p.gain()==1);
 assert(!p.set(4,0)&&!p.set(0,5)&&p.packed==72);
 for(unsigned val=0;val<256;val++){
  AudioProfile q(val);if(!q.valid())continue;
  for(unsigned d=0;d<4;d++)for(unsigned g=0;g<5;g++){
   AudioProfile tmp=q;assert(tmp.set(d,g)&&tmp.valid());
   assert(tmp.device()==d/2&&tmp.trim(d/2)==g&&tmp.trim(1-d/2)==q.trim(1-d/2));
   uint8_t bytes[632]={}; tmp.report(bytes,2);
   assert(bytes[611]==tmp.device()&&bytes[615]==2);
   assert(unsigned(bytes[630]+256*bytes[631])==tmp.rate());
   assert(AudioProfile(uint8_t(tmp.packed)).gain()==tmp.gain());
  }
 }
 synth.init();
 Patch patch;patch.v=preset(7);synth.handle({Select,0,0,0,patch});
 const double ref=verify(p);
 for(int i=0;i<20;i++){
  int d=i%4,g=(i/4+2)%5;
  assert(p.set(d,g));
  double r=verify(p);
  assert(fabs(r/(ref*p.gain())-1)<.01);
  printf("%u Hz, device %d, trim %d dB, A4 RMS %.2f\n",p.rate(),d/2,(g-2)*6,r);
 }
 puts("Profiles, reported rates, trim, tuning, release and silence passed.");
}
