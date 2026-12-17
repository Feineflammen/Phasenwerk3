#include "control.h"
#include <cassert>
#include <cstdio>
using namespace live;
static Synth s;
static Controller c;
int main(){
 s.init();c.enqueue=[](const Event&e){s.handle(e);};
 // Render one second of sustained SINUS at A4 after allowing one second to settle.
 for(int volume:{26,60,100}){
  c.select(7);c.command(5,volume,0);c.midi(0x90,69,127);
  for(int j=0;j*N<2*RATE;j++){
   int16_t block[N*2];s.render(block);
   for(int i=0;i<N;i++)if(j*N+i>=RATE&&j*N+i<2*RATE)fwrite(block+2*i,2,1,stdout);
  }
 }
}
