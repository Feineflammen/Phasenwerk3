#pragma once
#include "synth.h"
#include <stdint.h>
namespace live {
struct Bench {
  int phase=0,ticks=0,over=0,sum=0,peak=0;
  uint8_t result[12]={};
  bool busy()const{return phase>=1&&phase<=4;}
  void stop(Synth &s,const Patch& p,int status){
    phase=status;Event ev{Select,0,0,0,p};s.handle(ev);
  }
  void next(Synth &s,const Patch& p){
    ++phase;ticks=over=sum=peak=0;
    Event e{Select,0,0,0,p};e.patch.voices=phase*4;
    s.handle(e);
    const int keys[MAXV]={48,55,60,64,67,71,74,76,45,52,59,62,69,72,79,83};
    for(int j=0;j<phase*4;j++){
      e.type=On;e.key=keys[j];e.value=112;s.handle(e);
    }
  }
  void start(Synth &s,const Patch& p){
    memset(result,0,sizeof result);phase=0;next(s,p);
  }
  void log(Synth &s,const Patch& p,int us){
    if(!busy())return;
    if(++ticks<31)return;
    const int t=ticks-30;
    const int budget=s.blockMicros();
    if(us>budget)++over;
    if(us>peak)peak=us;
    sum+=us;
    if(t<(s.sampleRate()+N-1)/N && over<6)return;
    int pos=(phase-1)*3;
    result[pos]=int(clip(float(sum)*100.f/(t*budget),0,255));
    result[pos+1]=int(clip(peak*100.f/budget,0,255));
    result[pos+2]=over;
    if(over>=6||sum*10>t*budget*9)stop(s,p,6);
    else if(phase==4)stop(s,p,5);
    else next(s,p);
  }
};
}
