#pragma once
#include "compat.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace install {

inline bool headerOK(const uint8_t* b,size_t n){
  return n>=36 && b[0]==0xe9 && b[1]>0 && b[1]<=16 && b[12]==9 && !b[13] && b[23]==1 &&
         !memcmp(b+32,"\x32\x54\xcd\xab",4);
}
// An unsigned ESP application with a checksum byte after the padded segments
// followed by exactly one appended SHA-256 digest.
template<class Read> bool exactSize(size_t len,unsigned segments,Read read){
  if(len<65536||!segments||segments>16)return false;
  size_t pos=24;
  while(segments--){
    uint32_t n=0;
    if(pos>len-8||!read(pos+4,&n,4)||n>len-pos-8)return false;
    pos+=8+n;
  }
  return (pos/16+1)*16+32==len;
}
}
