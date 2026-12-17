#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include "imagecheck.h"
namespace install {
// All addresses and masks passed in the same byte order. This restricts
// reachability and browser origins, but does not authenticate LAN users.
inline bool allowed(uint32_t local,uint32_t peer,uint32_t iface,uint32_t mask,
                    const char* ip,bool setup,const char* host,const char* origin,const char* marker){
  if(!peer||!iface||!mask||local!=iface||((local^peer)&mask)!=0)return false;
  if(strcasecmp(host,ip)&&(setup||(strcasecmp(host,"phasenwerk3.local")&&strcasecmp(host,"phasenwerk3.local."))))return false;
  return !strncasecmp(origin,"http://",7)&&!strcasecmp(origin+7,host)&&!strcmp(marker,product);
}
}
