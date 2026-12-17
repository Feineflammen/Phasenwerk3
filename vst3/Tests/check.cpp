// Linux smoke tests for the portable VST3 implementation.
#include "plugin.cpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace pw;
#define DUMMY_UNKNOWN \
 tresult PLUGIN_API queryInterface(const TUID,void**)override{return kNoInterface;} \
 uint32 PLUGIN_API addRef()override{return 1;} \
 uint32 PLUGIN_API release()override{return 1;}
struct Stream:IBStream{
 DUMMY_UNKNOWN
 std::vector<uint8_t> v;
 size_t head=0;
 tresult PLUGIN_API read(void* data,int32 n,int32*r)override{
  n=std::min(n,int(v.size()-head));if(!n)return kResultFalse;
  memcpy(data,v.data()+head,n);head+=n;*r=n;return kResultOk;
 }
 tresult PLUGIN_API write(void* data,int32 n,int32*r)override{
  auto* p=(uint8_t*)data;v.insert(v.end(),p,p+n);*r=n;return kResultOk;
 }
 tresult PLUGIN_API seek(int64,int32,int64*)override{return kNotImplemented;}
 tresult PLUGIN_API tell(int64*)override{return kNotImplemented;}
};
struct Notes:IEventList{
 DUMMY_UNKNOWN
 std::vector<Event> notes;
 int32 PLUGIN_API getEventCount()override{return int32(notes.size());}
 tresult PLUGIN_API getEvent(int32 i,Event&e)override{e=notes.at(i);return kResultOk;}
 tresult PLUGIN_API addEvent(Event&e)override{notes.push_back(e);return kResultOk;}
 void note(int t,int pitch,bool down){
  Event e{};e.type=down?Event::kNoteOnEvent:Event::kNoteOffEvent;e.sampleOffset=t;
  if(down){e.noteOn.pitch=pitch;e.noteOn.velocity=.88f;}
  else e.noteOff.pitch=pitch;
  addEvent(e);
 }
};
template<class T>std::vector<T> render(int sr,int index,int block){
 auto i=std::make_unique<Instrument>();
 assert(i->initialize(nullptr)==kResultOk);
 int format=sizeof(T)==4?kSample32:kSample64;
 ProcessSetup setup{kRealtime,format,2048,double(sr)};
 assert(i->setupProcessing(setup)==kResultOk);
 auto&m=i->m;
 m.load(m.item(index),index);
 if(index==0){m.set(Chorus,65);m.set(Room,40);m.set(Echo,60);}
 i->setActive(true);i->setProcessing(true);
 std::vector<T> a(sr/2),b(a.size());
 bool audible=false;
 for(int pos=0;pos<int(a.size());){
  int n=std::min(int(a.size())-pos,block);
  T* ch[]={a.data()+pos,b.data()+pos};
  AudioBusBuffers out{};out.numChannels=2;
  if constexpr(sizeof(T)==4)out.channelBuffers32=ch;else out.channelBuffers64=ch;
  ProcessData d{};d.numOutputs=1;d.outputs=&out;d.symbolicSampleSize=format;d.numSamples=n;
  Notes list;
  for(int t:{83,437,1379,sr/3})if(t>=pos&&t<pos+n){
   if(t==sr/3)for(int note:{60,64,67})list.note(t-pos,note,false);
   else list.note(t-pos,t==83?60:t==437?64:67,true);
  }
  d.inputEvents=&list;
  assert(i->process(d)==kResultOk);pos+=n;
 }
 for(size_t j=0;j<a.size();j++){
  assert(a[j]==b[j]&&std::isfinite(a[j])&&fabs(a[j])<=1.);
  if(j<83)assert(a[j]==0);audible|=a[j]!=0;
 }
 assert(audible);
 i->setProcessing(false);i->setActive(false);i->terminate();return a;
}
int main(){
 for(int sr:{32000,44100,48000,88200,96000,192000}){
  auto reference=render<float>(sr,0,96);
  for(int b:{31,128,513,2048})assert(reference==render<float>(sr,0,b));
  auto dbl=render<double>(sr,0,127);
  assert(std::equal(reference.begin(),reference.end(),dbl.begin()));
  std::cout<<sr<<" Hz: ok\n";
 }
 for(int id=0;id<FactoryCount;id++)render<float>(48000,id,257);
 std::cout<<FactoryCount<<" presets: ok\n";
 Instrument i;auto&m=i.m;
 for(int count:{1,32}){
  fm::Dump d;d.count=count;
  for(int j=0;j<count;j++)d.voices[j]=m.item(j);
  uint8_t bytes[fm::bankBytes];size_t len;
  assert(fm::encode(d,bytes,sizeof bytes,len)==fm::Status::Ok);
  assert(m.importData(bytes,len));
  m.load(m.item(m.size()-1),m.size()-1);m.set(Room,75);m.set(op(3,fm::Output),49);
  Stream stream;
  assert(i.getState(&stream)==kResultOk);
  m.bank.count=0;m.load(m.item(0),0);m.set(Room,10);
  assert(i.setState(&stream)==kResultOk);
  assert(m.bank.count==count&&m.index==m.size()-1&&m.get(Room)==75&&m.get(op(3,fm::Output))==49);
  assert(m.exportData(bytes,len)&&len==163);
  assert(fm::decode(bytes,len,d)==fm::Status::Ok&&d.voices[0].op(3,fm::Output)==49);
  bytes[10]^=1;assert(!m.importData(bytes,len));
  stream.head=0;stream.v.pop_back();assert(i.setState(&stream)!=kResultOk);
 }
 std::cout<<"SysEx, state and malformed input: ok\n";
}
