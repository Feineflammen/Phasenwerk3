#pragma once
#include <stdint.h>
namespace remote {
constexpr int quieter=41,louder=72,step=5;
struct Key { uint8_t note,slot; };
// White keys in editor order. Keep C5 for level, independent of user and RAM banks.
constexpr Key keys[]={
  {43,0},
  {45,1},
  {47,2},
  {48,3},
  {50,49},
  {52,4},
  {53,5},
  {55,6},
  {57,7},
  {59,50},
  {60,51},
  {62,52},
  {64,53},
  {65,54},
  {67,55},
  {69,56},
  {71,57},
  {74,58},
  {76,59},
  {77,60},
  {79,61},
  {81,62},
  {83,63},
  {84,64},
  {86,65},
  {88,66},
  {89,67},
  {91,68},
  {93,69},
  {95,70},
  {96,71},
  {98,72},
  {100,73},
  {101,74},
  {103,75},
  {105,76},
  {107,77},
  {108,78},
  {110,79},
  {112,80},
  {113,81},
};
static_assert(sizeof(keys)/sizeof(*keys)==41,"factory notes");
inline int lookup(int note){
  for(const auto& key:keys)if(key.note==note)return key.slot;
  return -1;
}
}
