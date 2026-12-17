#include "update_access.h"
#include <cassert>
#include <cstdio>
using namespace install;
int main(){
 const uint32_t l=0xc0a80109,p=0xc0a80110,m=0xffffff00;
 const char* ip="192.168.1.9",*h="phasenwerk3.local",*o="http://phasenwerk3.local";
 assert(allowed(l,p,l,m,ip,false,h,o,product));
 assert(allowed(l,p,l,m,ip,false,ip,"http://192.168.1.9",product));
 assert(allowed(l,p,l,m,ip,false,"PHASENWERK3.LOCAL",o,product));
 assert(allowed(0xc0a80401,0xc0a80402,0xc0a80401,m,"192.168.4.1",true,"192.168.4.1","http://192.168.4.1",product));
 assert(!allowed(l,p,l,m,ip,true,h,o,product));
 assert(!allowed(l,p,l,m,ip,false,h,"http://x.example",product));
 assert(!allowed(l,p,l,m,ip,false,h,"",product));
 assert(!allowed(l,p,l,m,ip,false,"x.example","http://x.example",product));
 assert(!allowed(l,p,l,m,ip,false,h,o,"wrong"));
 assert(!allowed(l,p,l,m,ip,false,h,"http://phasenwerk3.local.evil",product));
 assert(!allowed(l,p,l,0,ip,false,h,o,product));
 assert(!allowed(l,p+256,l,m,ip,false,h,o,product));
 assert(!allowed(l,p,l+1,m,ip,false,h,o,product));
 puts("Update address, subnet, Host, Origin and product checks passed");
}
