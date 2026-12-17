// Phasenwerk³ DX7 engine. Adapted from MSFA and Dexed.
// Copyright 2012-2013 Google Inc.
// Copyright 2016-2017 Pascal Gauthier.
// SPDX-License-Identifier: Apache-2.0
// See NOTICE.txt for changes and attribution.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "voice.h"
#include "routes.h"
// Desktop adaptation: variable host blocks and sample-offset events.
// One synthesis quantum remains 96 frames, including across host callbacks.
#include <cstdint>
#include "dx7_tables.h"
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

namespace live {
using namespace fm;
constexpr int N=96, RATE=44100, MAXV=16;
constexpr int BLOCK_US=N*1000000/RATE;
inline float clip(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
struct Patch {
  Voice v;
  int volume=26, voices=4, chorus=0, echo=0, room=0;
  int bend=8192, mod=0, expression=127, brightness=64;
};
enum Action {Update,Select,On,Off,Pedal,Panic,WebOff,DemoOff,MidiOff,ReleaseAll};
struct Event { Action type; int key, value, source; Patch patch; };

namespace dx {
inline int bound(int x,int hi){return x<0?0:(x>hi?hi:x);}
inline int scale(int x){return x<20?lowLevel[x]:x+28;}
inline int sensitivity(int vel,int sens){
  return ((sens*(int(velocity[bound(vel,127)/2])-239)+7)>>3)*16;
}
inline int keyboard(int distance,int depth,int shape){
  const int group=((distance<0?-distance:distance)+1)/3;
  const int steps=(shape==1||shape==2)?curve[bound(group,32)]:8*group;
  int amount=(steps*depth*329)>>15;
  return shape<2?-amount:amount;
}
inline float increment(int q,float blockScale){
  return float((4+(q&3))<<(q/4))*blockScale;
}
// One level unit = 1/256 octave of amplitude. Envelope timing in audio frames.
struct Envelope {
  float level=0, target[4]={}, speed[4]={};
  int hold=-1,stage=0;
  uint8_t rates[4]={};
  void release(){stage=3;hold=-1;}
  void tick(bool released,float sampleScale){
    if(stage>=4)return;
    const float dest=target[stage];
    if(hold<0){
      hold=0;
      if(dest==level && stage<2){
        int r=rates[stage];
        int samples=r<77?stationary[r]:20*(99-r);
        if(stage==0 && dest<=16 && r<77)samples/=20;
        hold=int(samples*sampleScale+.5f);
      }
    }
    if(hold>0){hold-=N;if(hold>0)return;hold=0;}
    if(level<dest){
      if(level<1716)level=1716;
      int factor=int(17-level/256.f);
      level+=speed[stage]*(factor>0?factor:1);
      if(level<dest)return;
    }else if(level>dest){
      level-=speed[stage];
      if(level>dest)return;
    }
    level=dest;
    if(stage<2 || released){++stage;hold=-1;}
  }
};
struct Op {
  uint32_t phase=0,step=0;
  int gain=0,end=0,delta=0;
  float hz=0;
  int ams=0;
  bool fixed=false,muted=false;
  Envelope env;
};
struct Note {
  Op op[6];
  int key=-1,src=0,vel=0,age=0,fb1=0,fb2=0,ps=0;
  float pitch=0;
  bool down=false,released=false;
  void release(){
    if(released || key<0)return;
    down=false;released=true;ps=3;
    for(auto &o:op)o.env.release();
  }
};
}

class Synth {
  using Note=dx::Note;
  using Op=dx::Op;
  Patch p;
  Note notes[MAXV];
  int remaining=0,frames=N,chorusTap=0;
  int rate=RATE,algo=0,feedback=0,mask=0;
  int echoLength=0,chorusBase=0,lens[3]={},ci[3]={},wr=0;
  float dcPole=0,smooth=0,depthScale=0,trimGain=1,phaseUnit=0,envScale=1;
  float lastX=0,lastY=0,gain=0,mixGain=0;
  uint32_t rng=37,tail=0,sweep=0,sweepStep=0;
  int16_t sine[2049],delayBuf[32768]={},comb[3][6000]={};
  int fades[N]={},work[2][N],scratch[N];
  bool sustain=false;
  float power[257],steps[64],pitchLevel[4],pitchStep[4];
  float lfoPhase=0,phaseInc=0,delayState=0,delayStep[2]={},held=0;
  float pitchScale=1,bendScale=1,amFactor[4]={1,1,1,1};
  int amMask=0;
  uint32_t nextRand(){rng=rng*1664525u+1013904223u;return rng;}
  void timing(int hz){
    rate=hz;
    phaseUnit=4294967296.f/rate;
    envScale=rate/44100.f;
    float scale=rate/48000.f;
    auto length=[scale](int n){return int(n*scale+.5f);};
    echoLength=length(8192);chorusBase=length(800);
    lens[0]=length(1103);lens[1]=length(1297);lens[2]=length(1481);
    depthScale=.010f*scale;
    sweepStep=uint32_t(2505398.f/scale+.5f);
    dcPole=powf(.996f,1/scale);smooth=1-powf(.995f,1/scale);
    for(int q=0;q<64;++q)steps[q]=dx::increment(q,N/(16384.f*envScale));
  }
  void configure(Note &n){
    const Voice &v=p.v;
    int key=n.key+dx::bound(v.get(Transpose),48)-24;
    float logBase=8.781359714f+(key-69)/12.f;
    float detuneUnit=.0209f*expf(-.396f*logBase)*logBase/7.f;
    for(int i=0;i<6;++i){
      Op &o=n.op[i];
      auto a=[&](int j){return dx::bound(v.op(i,j),99);};
      const int coarse=a(Coarse)&31, detune=dx::bound(a(Detune),14)-7;
      o.fixed=a(Mode)!=0;
      if(o.fixed){
        o.hz=exp2f(3.321928095f*((coarse&3)+a(Fine)*.01f)
            +(detune>0?detune*.0008021f:0.f));
      }else{
        o.hz=exp2f(logBase+detuneUnit*detune)*(coarse?float(coarse):.5f)*(1+a(Fine)*.01f);
      }
      const int dist=key-a(Breakpoint)-17;
      int correction=dx::keyboard(dist,a(dist<0?LeftDepth:RightDepth),
                                  a(dist<0?LeftCurve:RightCurve)&3);
      if(!(mask&(1<<i)))correction+=int(roundf((p.brightness-64)*.23f));
      int out=dx::bound(dx::scale(a(Output))+correction,127)*32
              +dx::sensitivity(n.vel,a(Velocity)&7);
      o.muted=a(Output)==0;
      o.ams=a(AmpSens)&3;
      int extra=(dx::bound(key/3-7,31)*(a(RateScale)&7))>>3;
      auto &env=o.env;
      env.hold=-1;
      for(int j=0;j<4;++j){
        int r=a(R1+j);
        env.rates[j]=dx::bound(r+extra,99);
        env.speed[j]=steps[dx::bound(((r*41)>>6)+extra,63)];
        int dest=(dx::scale(a(L1+j))/2)*64+out-4256;
        env.target[j]=float(dest<16?16:dest);
      }
    }
  }
  void setPatch(const Patch &q){
    const int oldAlgo=algo;
    p=q;
    p.voices=dx::bound(p.voices-1,MAXV-1)+1;
    auto get=[&](int k){return dx::bound(p.v.get(k),99);};
    algo=dx::bound(get(Algorithm),31);
    feedback=dx::bound(get(Feedback),7);
    int carriers=0;mask=amMask=0;
    for(int i=0;i<6;++i){
      if(!(dx::buses[algo][5-i]&3)){mask|=1<<i;++carriers;}
      amMask|=1<<(int(p.v.op(i,AmpSens))&3);
    }
    mixGain=.71f/sqrtf(float(carriers));
    for(int j=0;j<4;++j){
      pitchLevel[j]=dx::pitch[get(PL1+j)]/32.f;
      pitchStep[j]=dx::pitchRate[get(PR1+j)]*(N/21.3f/rate);
    }
    phaseInc=dx::lfoHz[get(Speed)]*(4437500000.f/4294967296.f)*N/rate;
    int d=99-get(Delay);
    int a=(16+(d&15))<<(1+d/16);
    float unit=(25190424.f/4294967296.f)*N/rate;
    delayStep[0]=d==99?1.f:unit*a;
    delayStep[1]=d==99?1.f:unit*(a<128?128:(a&~127));
    for(int i=0;i<MAXV;++i){
      auto &n=notes[i];
      if(n.key<0)continue;
      if(i>=p.voices){fadeSlot(n);n.key=-1;continue;}
      if(oldAlgo!=algo)n.fb1=n.fb2=0;
      configure(n);
    }
  }
  void attack(int key,int vel,int src){
    Note *slot=nullptr;
    for(int i=0;i<p.voices;++i){
      Note &n=notes[i];
      if(n.key==key && n.src==src){slot=&n;break;}
      if(!slot || n.key<0 || (slot->key>=0 &&
        (n.released!=slot->released?n.released:n.age>slot->age)))slot=&n;
    }
    Note &n=*slot;
    if(n.key>=0)fadeSlot(n);
    n=Note();n.key=key;n.vel=vel;n.src=src;n.down=true;
    n.pitch=pitchLevel[3];configure(n);
    for(auto &o:n.op){
      o.env.level=o.env.target[3];
      if(!p.v.get(OscSync))o.phase=nextRand();
    }
    if(p.v.get(LfoSync))lfoPhase=.5f;
    delayState=0;
    if(remaining)prepare(n);
  }
  void lfo(){
    lfoPhase+=phaseInc;
    if(lfoPhase>=1){lfoPhase-=1;held=(int(nextRand()>>16)-32768)/32768.f;}
    float wave=0,ph=lfoPhase;
    switch(p.v.get(Wave)){
      case 0:wave=1-4*fabsf(ph-.5f);break;
      case 1:wave=ph<.5f?-2*ph:2-2*ph;break;
      case 2:wave=ph<.5f?2*ph:2*ph-2;break;
      case 3:wave=ph<.5f?1:-1;break;
      case 4:wave=sine[int(ph*2048)&2047]/32767.f;break;
      case 5:wave=held;break;
    }
    delayState=clip(delayState+delayStep[delayState<.5f?0:1],0,1);
    float fade=clip(delayState*2-1,0,1);
    int pm=(dx::bound(p.v.get(PMD),99)*165)>>6;
    float depth=pm*dx::pms[p.v.get(PitchSens)&7]/65536.f;
    bendScale=p.bend==8192?1.f:exp2f((p.bend-8192)/49152.f);
    float octaves=wave*(fade*depth+p.mod*.0005f);
    pitchScale=octaves==0?bendScale:bendScale*exp2f(octaves);
    float amd=((dx::bound(p.v.get(AMD),99)*165)>>6)*fade*(1-wave)/512.f;
    const float weight[4]={0,66.f/255,109.f/255,1};
    for(int k=1;k<4;++k)if(amMask&(1<<k)){
      float amount=amd*weight[k];
      amFactor[k]=1-clip(.011849f*(expf(4.48f*amount)-1),0,1);
    }
  }
  int levelGain(float level)const{
    if(level<=16)return 0;
    int i=int(level),j=i&255;
    float amp=power[j]+(power[j+1]-power[j])*(level-i);
    return int(amp*float(1u<<(i>>8))+.5f);
  }
  void prepare(Note &n){
    if(n.age<2000000000)++n.age;
    float diff=pitchLevel[n.ps]-n.pitch,s=pitchStep[n.ps];
    if(fabsf(diff)<=s){n.pitch=pitchLevel[n.ps];if(n.ps<2)++n.ps;}
    else n.pitch+=diff>0?s:-s;
    const float ratio=n.pitch==0?pitchScale:pitchScale*exp2f(n.pitch);
    bool finished=n.released;
    for(int i=0;i<6;++i){
      Op &o=n.op[i];auto &env=o.env;
      env.tick(n.released,envScale);
      float hz=o.hz*(o.fixed?bendScale:ratio);
      float nyquist=rate*.5f;
      o.step=uint32_t(clip(hz,0,nyquist)*phaseUnit);
      int target=0;
      if(!o.muted && hz<nyquist && env.stage<4){
        target=levelGain(env.level*amFactor[o.ams]);
        if(hz>.94f*nyquist)target=int(target*(nyquist-hz)/(.06f*nyquist));
      }
      o.end=target*16384;
      o.delta=(o.end-o.gain)/N;
      if((mask&(1<<i)) && (o.gain || o.end || (!o.muted && env.stage<4)))finished=false;
    }
    if(finished)n.key=-1;
  }
  // Q15 amplitude. Full operator output displaces the next phase by two cycles.
  inline int oscillator(Op &o,uint32_t offset){
    uint32_t angle=o.phase+offset;
    o.phase+=o.step;o.gain+=o.delta;
    int i=angle>>21;
    int y=sine[i]+(((sine[i+1]-sine[i])*int((angle>>11)&1023))>>10);
    return (y*(o.gain>>14)+16384)>>15;
  }
  inline uint32_t feedbackPhase(const Note &n)const{
    return uint32_t(n.fb1+n.fb2)<<(9+feedback);
  }
  template<bool input,bool add,bool fb>
  void kernel(Note &n,Op &op,const int *in,int *out){
    for(int k=0;k<frames;++k){
      uint32_t phase=input?uint32_t(in[k])<<18:0;
      if(fb)phase+=feedbackPhase(n);
      int sample=oscillator(op,phase);
      if(fb){n.fb2=n.fb1;n.fb1=sample;}
      out[k]=add?out[k]+sample:sample;
    }
  }
  // Algorithms 4 and 6 have a feedback loop containing three or two operators.
  template<bool three> void loop(Note &n,int *mix){
    for(int k=0;k<frames;++k){
      int x=oscillator(n.op[5],feedbackPhase(n));
      x=oscillator(n.op[4],uint32_t(x)<<18);
      if(three)x=oscillator(n.op[3],uint32_t(x)<<18);
      n.fb2=n.fb1;n.fb1=x;mix[k]+=x;
    }
  }
  void renderVoice(Note &n,int *mix){
    int start=0;
    if(feedback && algo==3){loop<true>(n,mix);start=3;}
    if(feedback && algo==5){loop<false>(n,mix);start=2;}
    for(int j=start;j<6;++j){
      int flags=dx::buses[algo][j],src=(flags>>4)&3,dst=flags&3;
      Op &o=n.op[5-j];
      int *out=dst?work[dst-1]:mix;
      const int *in=src?work[src-1]:nullptr;
      bool add=flags&4,fb=feedback && (flags&64);
      if(o.gain==0 && o.end==0){
        if(!add)memset(out,0,sizeof(work[0]));
        if(fb)n.fb1=n.fb2=0;
        o.phase+=o.step*frames;
      }else if(fb){
        if(add)kernel<false,true,true>(n,o,in,out);
        else kernel<false,false,true>(n,o,in,out);
      }else if(src){
        if(add)kernel<true,true,false>(n,o,in,out);
        else kernel<true,false,false>(n,o,in,out);
      }else{
        if(add)kernel<false,true,false>(n,o,in,out);
        else kernel<false,false,false>(n,o,in,out);
      }
    }

  }
  void fadeSlot(Note &old){
    memset(scratch,0,sizeof scratch);
    for(auto &o:old.op)o.delta=0;
    int before=frames;frames=N;renderVoice(old,scratch);frames=before;
    for(int k=0;k<N;++k){
      int sum=fades[k]+scratch[k]*(N-k)/N;
      fades[k]=sum>8000000?8000000:(sum< -8000000?-8000000:sum);
    }
  }
  void clear(){
    memset(fades,0,sizeof fades);
    for(auto &n:notes)n.key=-1;
    remaining=0;sustain=false;lastX=lastY=0;tail=0;active=peak=0;
    memset(delayBuf,0,sizeof delayBuf);memset(comb,0,sizeof comb);
    wr=0;memset(ci,0,sizeof ci);
  }
 public:
  int active=0,peak=0;
  const Patch& current()const{return p;}
  int sampleRate()const{return rate;}
  int blockMicros()const{return N*1000000/rate;}
  void init(int hz){
    clear();rng=37;gain=lfoPhase=delayState=held=0;sweep=0;
    timing(hz);
    for(int i=0;i<2048;++i)sine[i]=int16_t(roundf(32767*sinf(6.28318530718f*i/2048)));
    sine[2048]=0;
    for(int i=0;i<=256;++i)power[i]=exp2f(i/256.f);
    setPatch(Patch());
  }
  void handle(const Event &e){
    switch(e.type){
      case Select:clear();setPatch(e.patch);break;
      case Update:
        if(p.voices!=e.patch.voices||p.brightness!=e.patch.brightness||
           memcmp(&p.v,&e.patch.v,sizeof(Voice))!=0)setPatch(e.patch);
        else p=e.patch;
        break;
      case Panic:clear();break;
      case On:
        if(e.key<0 || e.key>127)break;
        if(e.value>0){attack(e.key,e.value,e.source);break;}
        // fall through
      case Off:for(auto &n:notes)if(n.key==e.key&&n.src==e.source){
        n.down=false;if(!sustain||n.src!=0)n.release();
      }break;
      case Pedal:sustain=e.value>=64;
        if(!sustain)for(auto &n:notes)if(n.key>=0&&!n.down)n.release();
        break;
      case MidiOff:sustain=false;for(auto &n:notes)if(n.src==0)n.release();break;
      case DemoOff:for(auto &n:notes)if(n.src==2)n.release();break;
      case WebOff:for(auto &n:notes)if(n.src==1)n.release();break;
      case ReleaseAll:for(auto &n:notes)n.release();sustain=false;break;
    }
  }
  static int limitSample(float sample){
    const float a=fabsf(sample);
    if(a<=3500.f)return int(sample+(sample<0?-.5f:.5f));
    const float over=a-3500.f;
    const int limited=int(3500.5f+5500.f*(over/(5500.f+over)));
    return sample<0?-limited:limited;
  }
  // Render up to the nearest 96-frame control boundary without reading ahead.
  int render(float *out,int requested){
    bool tick=!remaining;
    if(tick){
      remaining=N;lfo();
      chorusTap=chorusBase+int(sine[(sweep>>21)&2047]*(depthScale*.5f));
      sweep+=sweepStep;
    }
    frames=requested<remaining?requested:remaining;
    remaining-=frames;
    int mix[N];memcpy(mix,fades,frames*sizeof(int));
    memmove(fades,fades+frames,(N-frames)*sizeof(int));
    memset(fades+N-frames,0,frames*sizeof(int));
    active=0;peak=0;
    for(int i=0;i<p.voices;++i)if(notes[i].key>=0){
      if(tick)prepare(notes[i]);
      if(notes[i].key<0)continue;
      ++active;renderVoice(notes[i],mix);
      if(!remaining)for(auto &o:notes[i].op)o.gain=o.end;
    }
    const float target=mixGain*p.volume*.0038f*(p.expression/127.f)*trimGain;
    if(active)tail=rate*3;
    if(!tail){memset(out,0,frames*sizeof(float));return frames;}
    for(int s=0;s<frames;++s){
      if(!tail){out[s]=0;continue;}
      --tail;
      // Operators now use Q15 instead of Q14. Keep the existing output gain.
      float x=mix[s]*.075f;
      float d=delayBuf[(wr+32768-echoLength)&32767];
      if(p.chorus)x+=delayBuf[(wr-chorusTap)&32767]*p.chorus*.006f;
      delayBuf[wr]=int16_t(clip(x+d*p.echo*.004f,-32767,32767));
      wr=(wr+1)&32767;
      x+=d*p.echo*.005f;
      if(p.room){
        int r=0;
        for(int j=0;j<3;++j){
          int16_t &a=comb[j][ci[j]];r+=a;
          a=int16_t(clip(x*.4f+a*.72f,-32767,32767));
          if(++ci[j]>=lens[j])ci[j]=0;
        }
        x+=r*p.room*.003f;
      }
      float dc=x-lastX+dcPole*lastY;lastX=x;lastY=dc;
      gain+=smooth*(target-gain);
      int sample=limitSample(dc*gain*(2.f*3.33333f*.8f));
      out[s]=sample*(1.f/32768.f);
      int mag=sample<0?-sample:sample;if(mag>peak)peak=mag;
    }
    return frames;
  }
};
}
