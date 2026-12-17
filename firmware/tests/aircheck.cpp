#include "control.h"
#include <cstdio>
using namespace live;
static Synth engine;
static Controller c;
int main(){
 engine.init();c.enqueue=[](const Event& e){engine.handle(e);};
 for(int softer=0;softer<2;softer++){
   auto v=softer?softPad():preset(3);
   c.choose(v,3);
   if(softer){
     uint8_t bytes[fm::singleBytes];auto n=c.dump(false,bytes);FILE* file=fopen("Reference-Soft.syx","wb");fwrite(bytes,1,n,file);fclose(file);
     c.import(bytes,n);if(c.slot!=48)return 1;
   }
   c.command(1,57,107);int16_t block[N*2]; 
   for(int j=0;j<3200;j++){if(j==2300)c.command(1,57,0);engine.render(block);fwrite(block,sizeof block,1,stdout);}
 }
}
