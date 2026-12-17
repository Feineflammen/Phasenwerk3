#include "api.h"
#include <new>
#include <cstdlib>

namespace pw {
constexpr const char* maker="Phasenwerk";
constexpr const char* title="Phasenwerk\xc2\xb3";
constexpr const char* version="1.0.0";
static void str(String128 dst,const std::string &s){
 int n=0;for(unsigned char c:s){if(n==127)break;dst[n++]=c;}dst[n]=0;
}
static bool transfer(IBStream *stream,void *data,int size,bool write){
 int32 done=0;
 while(size>0){
  int result=write?stream->write(data,size,&done):stream->read(data,size,&done);
  if(done<=0||done>size||result!=kResultOk)return false;
  size-=done;data=(char*)data+done;
 }
 return true;
}
struct Point {
 IParamValueQueue *q;int32 id,index,count,time;double value;
 void next(){
  time=0x7fffffff;
  if(index<count && q->getPoint(index++,time,value)!=kResultOk)time=0x7fffffff;
 }
};
// Single-component VST3. Only the processor owns synth state. Editor changes
// are published with atomics. Files, strings and preset banks stay on the UI side.
class Instrument final:public IComponent,public IAudioProcessor,public IEditController,
 public IMidiMapping,public IProcessContextRequirements,public Interface {
 std::atomic<uint32> refs{1};
 bool initialized=false,running=false,processing=false;
 bool buses[2]={true,true};
 int rate=44100,audition=-1,previous[Count]{};
 unsigned seen=~0u,pendingPanic=0;
 live::Synth synth;
 live::Patch patch;
 uint64_t held[2]={};
 Model defaults;
 void event(live::Action a,int key=0,int value=0,int src=0){
  synth.handle({a,key,value,src,patch});
 }
 void silence(){
  event(live::Panic);held[0]=held[1]=0;audition=-1;
  m.keys[0]=0;m.keys[1]=0;m.peak=0;m.active=0;
 }
 void sync(){
  unsigned rev=m.revision.load();
  if(rev&1)return;
  int values[Count];bool dirty=false;
  for(int id=0;id<Count;id++){values[id]=m.get(id);dirty|=values[id]!=previous[id];}
  if(rev!=m.revision.load())return;
  bool reset=rev!=seen;
  if(dirty||reset){
   patch.volume=values[Master];patch.brightness=values[ColorTone];
   patch.chorus=values[Chorus];patch.echo=values[Echo];patch.room=values[Room];
   patch.voices=values[Voices]+1;patch.bend=values[Bend];patch.mod=values[Mod];
   patch.expression=values[Expression];
   for(int i=OpBase;i<Count;++i)voiceSet(patch.v,i,values[i]);
   if(reset||values[Bypass]!=previous[Bypass])silence();
   event(reset?live::Select:live::Update);
   if(reset||values[Hold]!=previous[Hold]||values[Bypass]!=previous[Bypass])
    event(live::Pedal,0,values[Hold]*127);
   memcpy(previous,values,sizeof values);seen=rev;
  }
 }
 void midi(const Event &e){
  if(e.busIndex||!buses[kEvent]||previous[Bypass])return;
  if(e.type!=Event::kNoteOnEvent&&e.type!=Event::kNoteOffEvent)return;
  bool on=e.type==Event::kNoteOnEvent;
  int key=on?e.noteOn.pitch:e.noteOff.pitch;
  if(key<0||key>=128)return;
  float v=on?e.noteOn.velocity:0;
  bool down=on&&v>0;
  uint64_t bit=uint64_t(1)<<(key%64);
  if(down)held[key/64]|=bit;else held[key/64]&=~bit;
  event(down?live::On:live::Off,key,down?std::max(1,int(std::min(v,1.f)*127+.5f)):0);
 }
public:
 ~Instrument(){if(host)host->release();}
 void retain()override{addRef();}
 void drop()override{release();}
 uint32 PLUGIN_API addRef()override{return ++refs;}
 uint32 PLUGIN_API release()override{uint32 n=--refs;if(!n)delete this;return n;}
 tresult PLUGIN_API queryInterface(const TUID id,void**out)override{
  if(!out)return kInvalidArgument;
  *out=nullptr;
  if(same(id,IComponent_iid)||same(id,FUnknown_iid)||same(id,IPluginBase_iid))*out=static_cast<IComponent*>(this);
  else if(same(id,IAudioProcessor_iid))*out=static_cast<IAudioProcessor*>(this);
  else if(same(id,IEditController_iid))*out=static_cast<IEditController*>(this);
  else if(same(id,IMidiMapping_iid))*out=static_cast<IMidiMapping*>(this);
  else if(same(id,IProcessContextRequirements_iid))*out=static_cast<IProcessContextRequirements*>(this);
  else return kNoInterface;
  addRef();return kResultOk;
 }
 tresult PLUGIN_API initialize(FUnknown*)override{
  if(initialized)return kResultFalse;
  initialized=true;synth.init(rate);seen=~0u;sync();return kResultOk;
 }
 tresult PLUGIN_API terminate()override{
  if(!initialized)return kResultFalse;
  setComponentHandler(nullptr);initialized=processing=running=false;return kResultOk;
 }
 tresult PLUGIN_API getControllerClassId(TUID)override{return kNotImplemented;}
 tresult PLUGIN_API setIoMode(IoMode)override{return kResultOk;}
 int32 PLUGIN_API getBusCount(MediaType t,BusDirection d)override{
  return (t==kAudio&&d==kOutput)||(t==kEvent&&d==kInput);
 }
 tresult PLUGIN_API getBusInfo(MediaType t,BusDirection d,int32 i,BusInfo &b)override{
  if(i!=0||!getBusCount(t,d))return kInvalidArgument;
  b={};b.mediaType=t;b.direction=d;b.channelCount=t==kAudio?2:16;
  b.busType=kMain;b.flags=BusInfo::kDefaultActive;
  str(b.name,t==kAudio?"Stereo Out":"MIDI In");return kResultOk;
 }
 tresult PLUGIN_API getRoutingInfo(RoutingInfo&,RoutingInfo&)override{return kNotImplemented;}
 tresult PLUGIN_API activateBus(MediaType t,BusDirection d,int32 i,TBool v)override{
  if(i!=0||!getBusCount(t,d))return kInvalidArgument;buses[t]=v;return kResultOk;
 }
 tresult PLUGIN_API setActive(TBool v)override{
  if(!initialized)return kNotInitialized;
  if(v){synth.init(rate);seen=~0u;sync();}
  else {silence();processing=false;}
  running=v;return kResultOk;
 }
 tresult PLUGIN_API setBusArrangements(SpeakerArrangement*,int32 ni,SpeakerArrangement* a,int32 no)override{
  return ni==0&&no==1&&a&&a[0]==SpeakerArr::kStereo?kResultTrue:kResultFalse;
 }
 tresult PLUGIN_API getBusArrangement(BusDirection d,int32 i,SpeakerArrangement&a)override{
  if(i||d!=kOutput)return kInvalidArgument;a=SpeakerArr::kStereo;return kResultOk;
 }
 tresult PLUGIN_API canProcessSampleSize(int32 s)override{return s==kSample32||s==kSample64?kResultTrue:kResultFalse;}
 uint32 PLUGIN_API getLatencySamples()override{return 0;}
 uint32 PLUGIN_API getTailSamples()override{return kInfiniteTail;}
 uint32 PLUGIN_API getProcessContextRequirements()override{return 0;}
 tresult PLUGIN_API setupProcessing(ProcessSetup &s)override{
  if(!(s.sampleRate>=32000&&s.sampleRate<=192000)||canProcessSampleSize(s.symbolicSampleSize)!=kResultOk)return kResultFalse;
  rate=int(s.sampleRate+.5);return kResultOk;
 }
 tresult PLUGIN_API setProcessing(TBool v)override{
  if(!v){silence();seen=~0u;}processing=v;return kResultOk;
 }
 tresult PLUGIN_API process(ProcessData &data)override{
  int n=data.numSamples;
  if(n<0||canProcessSampleSize(data.symbolicSampleSize)!=kResultOk)return kInvalidArgument;
  auto *out=data.numOutputs>0?data.outputs:nullptr;
  bool f32=data.symbolicSampleSize==kSample32;
  bool connected=out&&out->numChannels>=2&&(f32?out->channelBuffers32&&out->channelBuffers32[0]&&out->channelBuffers32[1]:out->channelBuffers64&&out->channelBuffers64[0]&&out->channelBuffers64[1]);
  Point q[Count];int nq=0;
  if(auto *p=data.inputParameterChanges){
   for(int i=0;i<p->getParameterCount()&&nq<Count;i++){
    auto *v=p->getParameterData(i);
    if(!v||v->getParameterId()>=Count||v->getPointCount()<=0)continue;
    auto &a=q[nq++];a={v,int(v->getParameterId()),0,v->getPointCount(),0,0};a.next();
   }
  }
  int ec=data.inputEvents?data.inputEvents->getEventCount():0,ei=0;
  Event e{};int et=0;
  auto next=[&](){et=0x7fffffff;
   if(ei<ec&&data.inputEvents->getEvent(ei++,e)==kResultOk)et=e.sampleOffset;
  };next();
  unsigned panic=m.panic.load();
  if(panic!=pendingPanic){silence();pendingPanic=panic;m.set(Hold,0);}
  int peak=0;bool sound=false;
  for(int pos=0;;){
   int boundary=n;
   for(int k=0;k<nq;k++){
    auto &a=q[k];
    while(a.time<=pos&&a.time!=0x7fffffff){
     m.set(a.id,raw(a.id,a.value));a.next();
    }
    boundary=std::min(boundary,a.time);
   }
   sync();
   int key=previous[Bypass]?-1:m.audition.load();
   if(key!=audition){
    if(audition>=0)event(live::Off,audition,0,1);
    if(key>=0)event(live::On,key,108,1);
    audition=key;
   }
   while(et<=pos&&et!=0x7fffffff){midi(e);next();}
   if(pos>=n)break;
   boundary=std::min(boundary,et);
   while(pos<boundary){
    float buffer[live::N];
    int done=synth.render(buffer,boundary-pos);
    peak=std::max(peak,synth.peak);
    if(connected)for(int j=0;j<done;j++){
     float x=previous[Bypass]||!buses[kAudio]?0:buffer[j]*2.5f;
     sound|=x!=0;
     if(f32)out->channelBuffers32[0][pos+j]=out->channelBuffers32[1][pos+j]=x;
     else out->channelBuffers64[0][pos+j]=out->channelBuffers64[1][pos+j]=x;
    }
    pos+=done;
   }
  }
  if(out)out->silenceFlags=sound?0:3;
  m.peak.store(peak);m.active.store(synth.active);m.keys[0]=held[0];m.keys[1]=held[1];
  return kResultOk;
 }
 tresult PLUGIN_API getState(IBStream*s)override{
  if(!s)return kInvalidArgument;
  // v1: tag, selected index, parameter words, bank size, optional SysEx.
  uint32 state[Count+3]={0x01335750u,uint32(m.index)};
  for(int i=0;i<Count;i++)state[2+i]=m.get(i);
  uint8_t bytes[fm::bankBytes];size_t len=0;
  if(m.bank.count&&fm::encode(m.bank,bytes,sizeof bytes,len)!=fm::Status::Ok)return kResultFalse;
  state[Count+2]=uint32(len);
  return transfer(s,state,sizeof state,true)&&transfer(s,bytes,int(len),true)?kResultOk:kResultFalse;
 }
 tresult PLUGIN_API setComponentState(IBStream*s)override{return setState(s);}
 tresult PLUGIN_API setState(IBStream*s)override{
  if(!s)return kInvalidArgument;
  uint32 state[Count+3];
  if(!transfer(s,state,sizeof state,false)||state[0]!=0x01335750u)return kResultFalse;
  unsigned len=state[Count+2];
  if(len!=0&&len!=fm::singleBytes&&len!=fm::bankBytes)return kResultFalse;
  fm::Dump bank;bank.count=0;uint8_t bytes[fm::bankBytes];
  if(len&&(!transfer(s,bytes,int(len),false)||fm::decode(bytes,len,bank)!=fm::Status::Ok))return kResultFalse;
  if(state[1]>=unsigned(FactoryCount+bank.count))return kResultFalse;
  for(int i=0;i<Count;i++)if(state[2+i]>unsigned(maximum(i)))return kResultFalse;
  m.bank=bank;m.revision.fetch_add(1);m.index=int(state[1]);m.selected=m.item(m.index);
  for(int i=0;i<Count;i++)m.set(i,state[2+i]);
  m.revision.fetch_add(1);return kResultOk;
 }
 int32 PLUGIN_API getParameterCount()override{return Count;}
 tresult PLUGIN_API getParameterInfo(int32 i,ParameterInfo&p)override{
  if(i<0||i>=Count)return kInvalidArgument;
  p={};p.id=i;str(p.title,label(i));str(p.shortTitle,label(i));
  p.stepCount=maximum(i);p.defaultNormalizedValue=double(defaults.get(i))/maximum(i);
  p.flags=ParameterInfo::kCanAutomate|(i==Bypass?ParameterInfo::kIsBypass:0);
  return kResultOk;
 }
 tresult PLUGIN_API getParamStringByValue(ParamID i,ParamValue v,String128 s)override{
  if(i>=Count||!s)return kInvalidArgument;str(s,display(i,raw(i,v)));return kResultOk;
 }
 tresult PLUGIN_API getParamValueByString(ParamID i,TChar*s,ParamValue&v)override{
  if(i>=Count||!s)return kInvalidArgument;
  std::string txt;for(int j=0;j<127&&s[j];j++)txt+=char(s[j]);
  if(maximum(i)<=5)for(int j=0;j<=maximum(i);j++)if(txt==display(i,j)){v=double(j)/maximum(i);return kResultOk;}
  char *end=nullptr;double x=strtod(txt.c_str(),&end);
  if(end==txt.c_str()||*end||!std::isfinite(x))return kResultFalse;
  v=plainParamToNormalized(i,x);return kResultOk;
 }
 ParamValue PLUGIN_API normalizedParamToPlain(ParamID i,ParamValue v)override{return i<Count?raw(i,v)+offset(i):0.;}
 ParamValue PLUGIN_API plainParamToNormalized(ParamID i,ParamValue v)override{return i<Count?std::clamp((v-offset(i))/maximum(i),0.,1.):0.;}
 ParamValue PLUGIN_API getParamNormalized(ParamID i)override{return i<Count?double(m.get(i))/maximum(i):0.;}
 tresult PLUGIN_API setParamNormalized(ParamID i,ParamValue v)override{
  if(i>=Count)return kInvalidArgument;m.set(i,raw(i,v));return kResultOk;
 }
 tresult PLUGIN_API setComponentHandler(IComponentHandler*h)override{
  if(h)h->addRef();if(host)host->release();host=h;return kResultOk;
 }
 tresult PLUGIN_API getMidiControllerAssignment(int32 bus,int16 channel,CtrlNumber cc,ParamID&id)override{
  if(bus||channel<0||channel>15)return kResultFalse;
  switch(cc){
   case 1:id=Mod;break;case 7:id=Master;break;case 11:id=Expression;break;
   case 64:id=Hold;break;case 74:id=ColorTone;break;case kPitchBend:id=Bend;break;
   default:return kResultFalse;
  }
  return kResultOk;
 }
 IPlugView* PLUGIN_API createView(FIDString name)override{
  return name&&!strcmp(name,ViewType::kEditor)?editor(*this):nullptr;
 }
};
class Factory final: public IPluginFactory2{
 std::atomic<uint32> refs{1};
public:
 uint32 PLUGIN_API addRef()override{return ++refs;}
 uint32 PLUGIN_API release()override{return --refs;}
 tresult PLUGIN_API queryInterface(const TUID id,void**out)override{
  if(!out)return kInvalidArgument;*out=nullptr;
  if(!same(id,FUnknown_iid)&&!same(id,IPluginFactory_iid)&&!same(id,IPluginFactory2_iid))return kNoInterface;
  *out=static_cast<IPluginFactory2*>(this);addRef();return kResultOk;
 }
 int32 PLUGIN_API countClasses()override{return 1;}
 tresult PLUGIN_API getFactoryInfo(PFactoryInfo*i)override{
  if(!i)return kInvalidArgument;*i=PFactoryInfo(maker,"","",PFactoryInfo::kUnicode);return kResultOk;
 }
 tresult PLUGIN_API getClassInfo(int32 n,PClassInfo*i)override{
  if(n||!i)return kInvalidArgument;*i=PClassInfo(cid,PClassInfo::kManyInstances,kVstAudioEffectClass,title);return kResultOk;
 }
 tresult PLUGIN_API getClassInfo2(int32 n,PClassInfo2*i)override{
  if(n||!i)return kInvalidArgument;
  *i=PClassInfo2(cid,PClassInfo::kManyInstances,kVstAudioEffectClass,title,0,PlugType::kInstrumentSynth,maker,version,kVstVersionString);return kResultOk;
 }
 tresult PLUGIN_API createInstance(FIDString c,FIDString id,void**out)override{
  if(!out)return kInvalidArgument;*out=nullptr;if(!same(c,cid))return kNoInterface;
  auto *p=new(std::nothrow) Instrument;
  if(!p)return kOutOfMemory;
  auto r=p->queryInterface(id,out);p->release();return r;
 }
};
}
extern "C" SMTG_EXPORT_SYMBOL Steinberg::IPluginFactory* PLUGIN_API GetPluginFactory(){
 static pw::Factory f;f.addRef();return &f;
}
#ifdef _WIN32
extern "C" __declspec(dllexport) bool InitDll(){return true;}
extern "C" __declspec(dllexport) bool ExitDll(){return true;}
#else
namespace pw {IPlugView* editor(Interface&){return nullptr;}}
extern "C" SMTG_EXPORT_SYMBOL bool ModuleEntry(void*){return true;}
extern "C" SMTG_EXPORT_SYMBOL bool ModuleExit(){return true;}
#endif
