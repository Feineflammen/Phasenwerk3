#pragma once
#include <stdint.h>
#include <string.h>
namespace home {
struct Login {char name[33]; char key[64];};
inline bool valid(const Login &p){
  unsigned n=strnlen(p.name,sizeof p.name), k=strnlen(p.key,sizeof p.key);
  return n>=1 && n<=32 && k>=8 && k<=63;
}
inline bool parse(const uint8_t* b,unsigned n,Login& p){
  if(n<10 || n>96 || b[0]<1||b[0]>32||n<1u+b[0]+8||n>1u+b[0]+63||memchr(b+1,0,n-1))return false;
  p=Login{};memcpy(p.name,b+1,b[0]);memcpy(p.key,b+1+b[0],n-1-b[0]);
  return valid(p);
}
enum State:uint8_t {Standalone,Connecting,Online,Failed,Waiting,NoStorage};
struct Manager {
  Login saved{},candidate{};
  State state=Standalone;
  bool testing=false,ap=false,stored=false;
  uint32_t started=0,lastOpen=0,lastTry=0;
  template<class Dev> void open(Dev& d,uint32_t now){
    lastOpen=now;if(!ap)ap=d.open();
  }
  template<class Dev> void connect(Dev& d,uint32_t now,bool test){
    testing=test;state=Connecting;started=lastTry=now;
    d.join(test?candidate:saved);
  }
  template<class Dev> void init(Dev& d,uint32_t now){
    stored=d.read(saved)&&valid(saved);
    if(stored)connect(d,now,false);
    else open(d,now);
  }
  template<class Dev> void forget(Dev& d,uint32_t now){
    open(d,now);
    if(!d.clear()){state=NoStorage;return;}
    d.leave();stored=testing=false;state=Standalone;
    saved=Login{};candidate=Login{};
  }
  template<class Dev> void tick(Dev& d,uint32_t now){
    if(state==Connecting){
      if(now-started>=1200 && d.connected(testing?candidate:saved)){
        if(testing){
          if(!d.save(candidate)){
            d.leave();state=NoStorage;testing=false;candidate=Login{};open(d,now);return;
          }
          saved=candidate;stored=true;testing=false;candidate=Login{};
        }
        state=Online;lastOpen=now;d.announce();
      }else if(now-started>=22000){
        d.leave();open(d,now);state=testing?Failed:Waiting;
        testing=false;candidate=Login{};lastTry=now;
      }
    }else if(state==Online){
      if(!d.connected(saved)){
        state=Waiting;lastTry=now;open(d,now);
      }else if(ap && now-lastOpen>=180000 && d.close())ap=false;
    }else{
      if(!ap && now-lastOpen>=5000)open(d,now);
      if(stored && ((state==Waiting&&now-lastTry>=30000)||
                    (state==Failed&&now-lastTry>=90000)))connect(d,now,false);
    }
  }
};
}
