#pragma once
#include <stdint.h>
#include "sysex.h"
// Nonblocking byte parser. Realtime messages do not cancel running status.
struct MidiInput {
  uint8_t status=0,data[2]={},used=0;
  bool sysex=false;
  unsigned length=0;
  uint8_t raw[fm::bankBytes];
  template<class Sink> void feed(uint8_t b,Sink &sink){
    if(b>=0xf8){sink.clockByte(b);return;}
    if(b&0x80){
      if(b==0xf7 && sysex && length<sizeof raw){
        raw[length++]=b;sink.import(raw,length);
      }
      sysex=(b==0xf0);length=0;
      if(sysex)raw[length++]=b;
      status=b<0xf0?b:0;used=0;
      return;
    }
    if(sysex){if(length<sizeof raw)raw[length++]=b;return;}
    if(!status)return;
    data[used++]=b;
    if(used==(((status&0xe0)==0xc0)?1:2)){
      sink.midi(status,data[0],used==2?data[1]:0);
      used=0;
    }
  }
};
