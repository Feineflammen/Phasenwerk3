#include "network_logic.h"
#include <cassert>
#include <cstdio>
using namespace home;
struct Fake {
 Login config{};
 int joins=0;bool ap=false,gotIP=false,persist=true;
 bool open(){ap=true;return true;}
 bool close(){ap=false;return true;}
 bool save(const Login &p){if(!persist)return false;config=p;return true;}
 bool clear(){config=Login{};return true;}
 bool read(Login& p){p=config;return valid(p);}
 void join(const Login&){joins++;}
 void leave(){gotIP=false;}
 void announce(){}
 bool connected(const Login &){return gotIP;}
};
int main(){
 Fake f;Manager m;m.init(f,0);assert(m.ap&&f.ap&&!m.stored);
 uint8_t test[]={2,'A','B','0','1','2','3','4','5','6','7'};
 assert(!parse(test,10,m.candidate)&&parse(test,11,m.candidate));
 assert(!strcmp(m.candidate.name,"AB")&&!strcmp(m.candidate.key,"01234567"));
 m.connect(f,500,true);m.tick(f,2000);assert(!m.stored);
 f.gotIP=true;m.tick(f,2500);assert(m.stored&&m.state==Online);
 m.tick(f,182499);assert(m.ap);m.tick(f,182500);assert(!m.ap&&!f.ap);
 Manager a;a.init(f,0);a.tick(f,2000);assert(a.state==Online&&!a.ap);
 f.gotIP=false;a.tick(f,3000);assert(a.ap&&a.state==Waiting);
 a.tick(f,33000);assert(a.state==Connecting);a.tick(f,55001);assert(a.state==Waiting);
 a.candidate={"Other","Test1234"};a.connect(f,56000,true);a.tick(f,79000);
 assert(a.state==Failed&&a.ap&&!strcmp(f.config.name,"AB"));
 a.tick(f,169005);assert(a.state==Connecting);
 f.gotIP=true;a.tick(f,172000);assert(a.state==Online);
 a.open(f,250000);a.tick(f,270000);assert(a.ap);
 a.forget(f,272000);assert(!a.stored&&a.state==Standalone&&a.ap&&!valid(f.config));
 f.persist=false;a.candidate={"Test","12345678"};a.connect(f,280000,true);f.gotIP=true;
 a.tick(f,281500);assert(a.state==NoStorage&&a.ap);
 for(int i=0;i<256;i++){test[0]=i;Login t;assert(parse(test,sizeof test,t)==(i==1||i==2));}
 puts("WLAN simulations passed");
}
