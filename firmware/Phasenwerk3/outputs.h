#pragma once
#include <stdint.h>
#include <string.h>
namespace output {
constexpr unsigned block=96, count=512;
struct ScopeFrame {int16_t sample[count];};
// Capture one display window on demand. Leave at least 44 full blocks
// between windows, even when several browsers request plots.
struct Scope {
  unsigned fill=0,skip=0;
  ScopeFrame frame;
  bool capture(const int16_t *stereo,bool requested){
    if(skip){--skip;return false;}
    if(!fill&&!requested)return false;
    for(unsigned i=0;i<block && fill<count;++i)frame.sample[fill++]=stereo[i*2];
    if(fill!=count)return false;
    fill=0;skip=44;return true;
  }
};
struct Speaker {
  int ramp=192;
  void process(int16_t *stereo,bool enabled){
    if(enabled&&ramp==192)return;
    if(!enabled&&!ramp){memset(stereo,0,2*block*sizeof(*stereo));return;}
    for(unsigned i=0;i<block;i++){
      if(enabled && ramp<192)++ramp;
      if(!enabled && ramp>0)--ramp;
      stereo[i*2]=stereo[i*2+1]=int16_t(stereo[i*2]*ramp/192);
    }
  }
};
}
