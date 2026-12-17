#pragma once
#include <stdint.h>
namespace live {
// Bits 0 and 1 select sample rate and device. Trim is per device.
struct AudioProfile {
  unsigned packed;
  explicit AudioProfile(unsigned bits=72):packed(bits){} // MAX, 44.1 kHz, both trims 0 dB
  unsigned device()const{return (packed>>1)&1;}
  unsigned rate()const{return packed&1 ? 48000 : 44100;}
  unsigned trim(unsigned dev)const{return (packed>>(2+dev*3))&7;}
  bool valid()const{return packed<256 && trim(0)<5 && trim(1)<5;}
  bool set(unsigned choice,unsigned level){
    if(choice>=4||level>=5)return false;
    unsigned shift=2+3*(choice>>1);
    packed=(packed&~(3u|(7u<<shift)))|choice|(level<<shift);
    return true;
  }
  float gain()const{
    const float gains[]={.25118864f,.50118723f,1.f,1.9952623f,3.9810717f};
    return valid()?gains[trim(device())]:1.f;
  }
  void report(uint8_t* b,unsigned status)const{
    b[611]=device(); b[613]=trim(0); b[614]=trim(1); b[615]=status;
    b[630]=rate()&255; b[631]=rate()>>8;
  }
};
}
