#pragma once
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/gui/iplugview.h"
#include "model.h"
namespace pw {
using namespace Steinberg;
using namespace Steinberg::Vst;
static constexpr TUID cid=INLINE_UID(0x24FC6BA1,0x14A741BA,0x98161FE3,0x32DC5023);
inline bool same(const char *a,const char *b){return a&&b&&!memcmp(a,b,16);}
struct Interface {
 Model m;
 IComponentHandler *host=nullptr;
 virtual void retain()=0;
 virtual void drop()=0;
 void begin(int id){if(host)host->beginEdit(id);}
 void change(int id,int value){
  m.set(id,value);if(host)host->performEdit(id,double(m.get(id))/maximum(id));
 }
 void end(int id){if(host)host->endEdit(id);}
 void notify(){
  if(!host)return;
  host->restartComponent(kParamValuesChanged);
  IComponentHandler2 *h=nullptr;
  if(host->queryInterface(IComponentHandler2_iid,(void**)&h)==kResultOk&&h){h->setDirty(true);h->release();}
 }
};
IPlugView* editor(Interface&);
}
