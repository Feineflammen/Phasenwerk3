#pragma once
#include "voice.h"
namespace live {
using namespace fm;
constexpr int FACTORY=8;
inline void renamePatch(Voice &v,const char *s){
  for(int j=0;j<10;j++)v.setChar(j,*s?*s++:' ');
}
inline Voice preset(int slot){
  struct Data {
    const char* name;
    int alg,fb;
    int coarse[6],output[6];
    int attack,decay,sustain,release;
  };
  static const Data data[]={
    {"S3 GLAS",5,2,{1,1,1,3,2,7},{98,80,87,74,78,81},99,27,46,57},
    {"NEON EP",5,3,{1,1,1,1,1,14},{98,78,91,79,80,85},98,24,64,55},
    {"SUB BASS",1,5,{0,1,1,1,2,3},{99,79,88,77,68,72},99,43,76,73},
    {"AIR PAD",32,1,{1,1,2,3,4,0},{95,91,84,78,72,80},37,23,87,41},
    {"COPPER",22,4,{1,1,1,1,2,1},{94,78,85,91,84,83},69,37,85,54},
    {"KALIMBA",5,5,{1,3,2,5,3,7},{98,83,84,75,81,74},99,38,10,42},
    {"ORGAN",32,0,{0,1,2,3,4,6},{85,96,88,82,80,76},94,48,96,68},
    {"SINUS",32,0,{1,1,1,1,1,1},{96,0,0,0,0,0},95,65,99,63}
  };
  const Data &d=data[slot>=0&&slot<FACTORY?slot:0];
  Voice v;renamePatch(v,d.name);
  v.set(Algorithm,d.alg-1);v.set(Feedback,d.fb);v.set(Speed,10);v.set(Wave,4);
  v.set(PitchSens,3);
  if(slot==3){v.set(PMD,5);v.set(Delay,19);v.set(AMD,17);v.set(OscSync,0);}
  for(int i=0;i<6;++i){
    bool mod=(d.alg==5 && (i&1)) || (slot==2 && i!=0 && i!=2) || (slot==4 && (i==1||i==5));
    v.setOp(i,Coarse,d.coarse[i]);v.setOp(i,Output,d.output[i]);
    v.setOp(i,AmpSens,slot==3?2:0);
    v.setOp(i,Velocity,slot==6?1:mod?6:3);
    v.setOp(i,R1,slot==3?43:d.attack);v.setOp(i,L1,99);
    v.setOp(i,R2,d.decay+(mod?14:7));v.setOp(i,L2,mod?d.sustain*2/3:d.sustain);
    v.setOp(i,R3,22);v.setOp(i,L3,mod?d.sustain/2:d.sustain);
    v.setOp(i,R4,d.release+6);v.setOp(i,L4,0);
    if(slot==3 || (i==2 && (slot==0||slot==1||slot==4)))
      v.setOp(i,Detune,i%2?3:11);
  }
  return v;
}

inline Voice softPad(){
  Voice v=preset(3);
  renamePatch(v,"AIR SOFT");
  v.set(Feedback,0);v.set(PMD,2);v.set(AMD,8);
  const int amp[]={96,89,70,53,40,72},dt[]={6,8,7,7,7,7};
  for(int i=0;i<6;i++) {v.setOp(i,Output,amp[i]);v.setOp(i,Detune,dt[i]);}
  return v;
}
}
