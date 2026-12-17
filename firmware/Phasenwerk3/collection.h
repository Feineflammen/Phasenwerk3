#pragma once
#include "presets.h"
#include "routes.h"
namespace live {
constexpr int firstExtra=50;
struct Sound {
  const char *name,*group;
  int algorithm,feedback;
  int ratio[6],gain[6];
  int attack,decay,sustain,release,modDecay,modSustain,spread;
};
// Carrier and modulator curves are independent. Ratio 0 means 1/2.
constexpr Sound sounds[]={
  {"FELT KEYS","Piano",5,1,{1,1,1,2,2,7},{98,72,89,67,75,71},88,29,55,53,45,38,2},
  {"TINE 78","Piano",5,3,{1,1,1,1,1,14},{98,82,92,74,85,87},99,27,64,59,39,62,3},
  {"REED EP","Piano",6,4,{1,2,1,3,2,1},{98,86,88,77,80,74},97,32,61,61,46,74,1},
  {"ICE PIANO","Piano",26,2,{1,1,3,2,7,9},{97,90,74,84,66,79},99,28,58,50,37,48,3},
  {"DEEP SUB","Bass",32,0,{0,1,1,2,3,5},{99,86,76,71,55,45},86,36,95,72,55,35,0},
  {"RUBBER","Bass",5,5,{0,1,1,1,1,3},{99,91,93,82,75,78},99,43,82,70,55,62,0},
  {"FRET POP","Bass",1,5,{0,1,1,2,5,7},{99,83,92,86,69,72},99,34,72,72,49,47,0},
  {"ACID BASS","Bass",16,6,{0,0,1,2,1,3},{99,83,81,73,78,83},99,40,87,68,46,79,0},
  {"MIST","Flächen",32,0,{1,1,0,2,3,2},{97,96,81,73,47,68},39,24,94,43,29,85,2},
  {"BLUE HOUR","Flächen",5,1,{1,1,1,2,2,3},{97,69,95,63,79,65},43,19,92,44,27,87,3},
  {"SILK","Flächen",29,1,{1,1,2,1,1,2},{97,94,75,67,89,68},47,27,91,45,31,75,4},
  {"AURORA","Flächen",22,2,{1,1,1,2,3,2},{98,71,92,81,70,66},36,25,95,41,23,87,2},
  {"NIGHT BUS","Lead",5,5,{1,1,1,1,2,1},{98,85,94,85,78,74},82,38,94,62,47,89,4},
  {"SQUARE 8","Lead",32,0,{1,3,5,7,9,11},{99,86,80,76,73,71},98,60,99,79,59,99,0},
  {"WHISTLE","Lead",32,0,{1,2,3,4,1,5},{99,68,54,46,82,39},62,42,96,55,48,85,1},
  {"ORBIT","Lead",19,4,{1,1,3,1,2,2},{97,80,74,95,85,80},78,33,91,56,39,83,3},
  {"NYLON","Zupf",5,1,{1,1,1,3,2,5},{99,76,88,72,75,70},98,33,43,57,51,29,1},
  {"KOTO","Zupf",5,3,{1,2,2,5,1,3},{97,87,87,80,90,72},99,34,34,50,44,55,2},
  {"CLAV SNAP","Zupf",17,4,{1,2,3,1,5,2},{99,85,76,78,74,81},99,44,56,85,60,51,0},
  {"HARP","Zupf",29,0,{1,2,1,1,3,5},{98,83,93,70,76,71},96,30,31,39,43,32,1},
  {"CELESTA","Glocken",5,2,{1,3,2,7,4,5},{99,74,87,72,78,75},99,33,35,43,41,46,1},
  {"TEMPLE","Glocken",5,4,{1,2,2,3,3,7},{98,85,91,82,83,76},96,26,29,33,33,69,2},
  {"GLASS RAIN","Glocken",6,1,{1,5,1,8,2,11},{98,77,92,73,85,70},98,31,30,40,40,38,3},
  {"MARIMBA","Glocken",5,1,{1,4,4,1,1,7},{99,75,80,63,86,76},99,43,14,54,61,20,0},
  {"DRAWBAR","Orgel",32,0,{0,1,3,2,4,6},{94,98,87,92,78,75},98,80,99,84,80,99,0},
  {"CHAPEL","Orgel",32,0,{0,1,1,2,3,4},{94,98,94,87,81,78},58,45,97,46,41,91,2},
  {"ROTARY","Orgel",31,2,{0,1,2,3,1,3},{94,98,88,85,92,75},90,49,97,70,57,64,1},
  {"REED BOX","Orgel",21,3,{1,1,2,2,3,1},{96,95,78,83,79,72},69,55,96,64,51,88,3},
  {"FLUGEL","Bläser",5,2,{1,1,1,2,2,1},{98,81,91,72,78,67},61,39,91,59,51,79,2},
  {"BRASS HIT","Bläser",22,4,{1,1,1,2,3,1},{98,89,93,88,81,78},78,45,82,62,54,69,4},
  {"BAMBOO","Bläser",5,1,{1,1,2,3,1,7},{99,62,72,68,78,75},68,42,93,54,59,39,1},
  {"COR ANGL","Bläser",5,3,{1,2,3,2,1,1},{98,80,83,75,91,73},64,37,91,56,48,80,1}
};
constexpr int extraCount=sizeof(sounds)/sizeof(*sounds);
static_assert(extraCount==32,"32 voices per bank");
inline int bounded(int v){return v<0?0:v>99?99:v;}
inline Voice extraVoice(int k){
  if(k<0||k>=extraCount)return preset(0);
  const Sound &d=sounds[k];Voice v;renamePatch(v,d.name);
  v.set(Algorithm,d.algorithm-1);v.set(Feedback,d.feedback);
  const int family=k/4;
  const bool pad=family==2,wind=family==7;
  v.set(OscSync,pad||wind||family==6?0:1);
  v.set(Speed,pad?2+(k%4)/2:wind?29:22);v.set(Wave,4);
  v.set(PitchSens,3);v.set(Delay,pad?20:wind?26:12);
  v.set(PMD,pad?2:wind?4:0);v.set(AMD,pad?16:wind?5:0);
  const int drift[]={-1,0,1,-1,1,0};
  for(int j=0;j<6;j++){
    const bool mod=!(routes[d.algorithm-1].carriers&(1<<j));
    v.setOp(j,Coarse,d.ratio[j]);v.setOp(j,Output,d.gain[j]);
    v.setOp(j,Detune,7+drift[j]*d.spread);
    v.setOp(j,Velocity,family==6?1:mod?6:family==0?4:2);
    v.setOp(j,AmpSens,pad?1+j%3:wind?1:0);
    v.setOp(j,RateScale,(family==0||family==4||family==5)?2:0);
    if(mod){v.setOp(j,Breakpoint,43);v.setOp(j,RightDepth,wind?7:13);}
    const int sustain=mod?d.modSustain:d.sustain;
    v.setOp(j,R1,bounded(d.attack+(pad?3-j*2:wind&&mod?-5:0)));v.setOp(j,L1,99);
    v.setOp(j,R2,bounded((mod?d.modDecay:d.decay)+(j/2)*(pad?1:3)));
    v.setOp(j,L2,sustain);v.setOp(j,R3,pad?20:family==4?31:21);
    v.setOp(j,L3,pad?bounded(sustain+3):family==0||family==4||family==5?0:sustain);
    v.setOp(j,R4,d.release+(mod?3:0));v.setOp(j,L4,0);
  }
  auto transient=[&](int i,int rate){v.setOp(i,R2,rate);v.setOp(i,L2,0);v.setOp(i,L3,0);};
  auto pitch=[&](int start,int rate){v.set(PL4,start);v.set(PR1,rate);v.set(PR4,15);};
  switch(k){
    case 0:transient(4,51);break;
    case 1:v.setOp(5,Fine,1);transient(4,39);break;
    case 2:v.setOp(3,Velocity,7);break;
    case 3:v.setOp(4,Fine,4);break;
    case 4:transient(5,57);break;
    case 5:pitch(58,61);break;
    case 6:pitch(54,75);transient(5,65);break;
    case 7:v.setOp(2,Velocity,7);v.setOp(4,Velocity,7);break;
    case 8:v.set(AMD,8);v.set(PMD,1);break;
    case 9:v.setOp(3,R1,32);v.setOp(3,L2,98);break;
    case 10:v.set(AMD,22);v.setOp(5,R1,38);break;
    case 11:v.setOp(5,R1,27);v.setOp(5,Fine,1);break;
    case 12:v.set(PMD,5);v.set(Delay,19);break;
    case 14:v.set(PMD,7);v.set(Speed,33);pitch(47,54);break;
    case 15:v.set(PMD,4);v.set(AMD,29);v.setOp(5,AmpSens,3);break;
    case 16:transient(4,44);break;
    case 17:pitch(53,61);v.setOp(3,Fine,1);break;
    case 18:transient(4,63);break;
    case 19:v.setOp(4,Fine,1);break;
    case 20:v.setOp(3,Fine,2);break;
    case 21:v.setOp(1,Fine,20);v.setOp(3,Fine,18);v.setOp(5,Fine,9);break;
    case 22:v.setOp(1,Fine,8);v.setOp(3,Fine,3);v.setOp(5,Fine,4);break;
    case 23:transient(2,58);transient(4,64);break;
    case 24:transient(5,46);break;
    case 25:v.setOp(4,R1,51);break;
    case 26:v.set(PMD,6);v.set(AMD,36);v.set(Delay,1);v.set(Speed,33);
      for(int j=1;j<6;j++)v.setOp(j,AmpSens,j%3+1);
      break;
    case 27:v.set(PMD,2);v.set(AMD,14);v.setOp(3,AmpSens,2);break;
    case 28:pitch(48,57);break;
    case 29:pitch(46,66);v.setOp(5,R1,67);break;
    case 30:transient(4,57);v.setOp(5,Fine,37);break;
    case 31:v.setOp(1,Velocity,4);break;
  }
  return v;
}
}
