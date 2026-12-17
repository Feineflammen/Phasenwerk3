#pragma once
#include "engine/collection.h"
#include "engine/sysex.h"
#include "engine/synth.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
namespace pw {
enum { Master,ColorTone,Chorus,Echo,Room,Voices,Bend,Mod,Expression,Hold,Bypass,
       OpBase,GlobalBase=OpBase+126,Count=GlobalBase+19,FactoryCount=44 };
inline int op(int i,int p){return OpBase+21*i+p;}
inline int gl(int p){return GlobalBase+p;}
inline int maximum(int id){
 static constexpr int limits[]={100,127,100,100,100,15,16383,127,127,1,1};
 return id<OpBase?limits[id]:id<GlobalBase?fm::opMax[(id-OpBase)%21]:fm::globalMax[id-GlobalBase];
}
inline int offset(int id){
 if(id==Voices||id==gl(fm::Algorithm))return 1;
 if(id==gl(fm::Transpose))return -24;
 if(id==Bend)return -8192;
 return id>=OpBase&&id<GlobalBase&&(id-OpBase)%21==fm::Detune?-7:0;
}
inline int raw(int id,double norm){
 return int(std::clamp(std::isfinite(norm)?norm:0.,0.,1.)*maximum(id)+.5);
}
inline std::string label(int id){
 static const char* const core[]={"Master","Brightness","Chorus","Echo","Room","Polyphony","Pitch Bend","Mod Wheel","Expression","Sustain","Bypass"};
 static const char* const ops[]={"Rate 1","Rate 2","Rate 3","Rate 4","Level 1","Level 2","Level 3","Level 4","Break Pt","Left Depth","Right Depth","Left Curve","Right Curve","Rate Scale","AM Sens","Velocity","Output","Mode","Coarse","Fine","Detune"};
 static const char* const glob[]={"Pitch R1","Pitch R2","Pitch R3","Pitch R4","Pitch L1","Pitch L2","Pitch L3","Pitch L4","Algorithm","Feedback","Osc Sync","LFO Rate","LFO Delay","Pitch Depth","Amp Depth","LFO Sync","LFO Wave","Pitch Sens","Transpose"};
 if(id<OpBase)return core[id];
 if(id<GlobalBase)return "OP"+std::to_string((id-OpBase)/21+1)+" "+ops[(id-OpBase)%21];
 return glob[id-GlobalBase];
}
inline std::string display(int id,int val){
 if(id==gl(fm::Wave)){
  static const char* const waves[]={"Tri","Saw -","Saw +","Pulse","Sine","S&H"};return waves[val];
 }
 if(id>=OpBase&&id<GlobalBase){
  int ix=(id-OpBase)%21;
  if(ix==fm::Mode)return val?"Fixed":"Ratio";
  if(ix==fm::LeftCurve||ix==fm::RightCurve){
   static const char* const shapes[]={"-Lin","-Exp","+Exp","+Lin"};return shapes[val];
  }
 }
 if(maximum(id)==1)return val?"On":"Off";
 return std::to_string(val+offset(id));
}
inline std::string nameOf(const fm::Voice &v){
 std::string s;
 for(auto c:v.name())s+=c>=32&&c<=126?char(c):' ';
 while(!s.empty()&&s.back()==' ')s.pop_back();
 return s.empty()?"UNTITLED":s;
}
#include "bonus.h"
inline fm::Voice factorySound(int i){
 if(i<4)return live::preset(i);
 if(i==4)return live::softPad();
 if(i<9)return live::preset(i-1);
 if(i<41)return live::extraVoice(i-9);
 fm::Dump d;fm::decode(bonus[std::clamp(i-41,0,2)],fm::singleBytes,d);
 return d.voices[0];
}
inline int voiceGet(const fm::Voice &v,int i){
 return i<GlobalBase?v.op((i-OpBase)/21,(i-OpBase)%21):v.get(i-GlobalBase);
}
inline void voiceSet(fm::Voice &v,int i,int value){
 if(i<GlobalBase)v.setOp((i-OpBase)/21,(i-OpBase)%21,value);
 else v.set(i-GlobalBase,value);
}
struct Model {
 std::atomic<int> val[Count]{};
 std::atomic<unsigned> revision{0}, panic{0},peak{0},active{0};
 std::atomic<int> audition{-1};
 std::atomic<uint64_t> keys[2]{};
 // Preset navigation and file I/O belong to the controller thread.
 int index=0;
 fm::Dump bank;
 fm::Voice selected;
 Model(){
  bank.count=0;
  int initial[]={66,64,0,0,0,15,8192,0,127,0,0};
  for(int i=0;i<OpBase;i++)val[i]=initial[i];
  load(factorySound(0),0);
 }
 int size()const{return FactoryCount+bank.count;}
 fm::Voice item(int n)const{return n<FactoryCount?factorySound(n):bank.voices[n-FactoryCount];}
 int get(int i)const{return val[i].load(std::memory_order_relaxed);}
 void set(int i,int x){val[i].store(std::clamp(x,0,maximum(i)),std::memory_order_relaxed);}
 void load(const fm::Voice &v,int n){
  revision.fetch_add(1);index=n;selected=v;
  for(int i=OpBase;i<Count;i++)set(i,voiceGet(v,i));
  revision.fetch_add(1);
 }
 fm::Voice current()const{
  auto v=selected;
  for(int i=OpBase;i<Count;i++)voiceSet(v,i,get(i));
  return v;
 }
 bool modified()const{
  for(int i=OpBase;i<Count;i++)if(voiceGet(selected,i)!=get(i))return true;
  return false;
 }
 bool importData(const uint8_t* src,size_t len){
  fm::Dump d;
  if(fm::decode(src,len,d)!=fm::Status::Ok)return false;
  bank=d;load(bank.voices[0],FactoryCount);return true;
 }
 bool exportData(uint8_t* dst,size_t &len)const{
  fm::Dump d;d.voices[0]=current();
  return fm::encode(d,dst,fm::singleBytes,len)==fm::Status::Ok;
 }
};
}
