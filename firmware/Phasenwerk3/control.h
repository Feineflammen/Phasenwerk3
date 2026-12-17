#pragma once
#include "midi.h"
#include "collection.h"
#include "synth.h"
#include "remote.h"
#include <stdio.h>
namespace live {
struct Controller {
  Patch patch;
  Voice users[8];
  uint8_t channels[8]={};
  bool saved[8]={};
  Dump bank, scratch;
  bool haveBank=false,dirty=false;
  int slot=0, channel=0, sysexCh=0, nrMsb=-1,nrLsb=-1;

  int lastStatus=0,lastD1=0,lastD2=0,rxCount=0,clocks=0;
  uint8_t remoteCount=0,remoteNote=0;
  int learn=-1;
  int cc[5]={1,7,11,64,74};
  uint8_t held[16]={};
  int notification=0, noticeId=0;
  void (*enqueue)(const Event&)=nullptr;
  bool (*persist)(int,const Voice&,int)=nullptr;
  void notify(int id){notification=id;noticeId=(noticeId+1)&255;}
  void emit(Action a,int k=0,int value=0,int src=0){
    if(a==Select||a==Panic||a==ReleaseAll)memset(held,0,sizeof held);
    if(!src && k>=0 && k<128){
      if(a==On)held[k/8]|=1<<(k%8);
      if(a==Off)held[k/8]&=~(1<<(k%8));
    }
    Event e{a,k,value,src,patch};
    enqueue(e);
  }
  void change(){dirty=true;emit(Update);}
  void choose(const Voice &v,int n,int ch=0){
    slot=n;sysexCh=ch;patch.v=v;dirty=false;emit(Select);
  }
  void select(int n){
    if(n>=0 && n<8)choose(preset(n),n);
    else if(n>=8 && n<16 && saved[n-8])choose(users[n-8],n,channels[n-8]);
    else if(n>=16&&n<48&&haveBank)choose(bank.voices[n-16],n,bank.channel);
    else if(n==49)choose(softPad(),49);
    else if(n>=firstExtra&&n<firstExtra+extraCount)choose(extraVoice(n-firstExtra),n);
    else notify(2);
  }
  void store(int id){
    if(id<0||id>=8)return;
    if(!persist(id,patch.v,sysexCh)){notify(3);return;}
    users[id]=patch.v;channels[id]=sysexCh;saved[id]=true;slot=8+id;dirty=false;notify(1);
  }
  bool setParam(int i,int value){
    if(i<0||i>=145||value<0)return false;
    bool ok=i<126?patch.v.setOp(i/21,i%21,value):patch.v.set(i-126,value);
    if(ok)change();
    return ok;
  }
  void import(const uint8_t *buf,unsigned n){importAt(buf,n,0);}
  Status importAt(const uint8_t *buf,unsigned n,unsigned voice){
    auto r=decode(buf,n,scratch);
    if(r!=Status::Ok){notify(10+int(r));return r;}
    if(voice>=scratch.count)return Status::Range;
    if(scratch.count==32){bank=scratch;haveBank=true;select(16+voice);notify(5);}
    else {choose(scratch.voices[0],48,scratch.channel);notify(4);}
    return Status::Ok;
  }
  size_t dump(bool all,uint8_t *buf){
    size_t n=0;
    if(all){
      if(haveBank)encode(bank,buf,bankBytes,n);
    }else{
      scratch.count=1;scratch.channel=sysexCh;scratch.voices[0]=patch.v;
      encode(scratch,buf,bankBytes,n);
    }
    return n;
  }
  void clockByte(uint8_t b){
    if(b==0xf8)clocks=(clocks+1)&255;
    if(b==0xff)emit(Panic);
  }
  void nrpn(int ccNum,int val){
    if(ccNum==99){nrMsb=val;nrLsb=-1;}
    if(ccNum==98)nrLsb=val;
    if(ccNum==100||ccNum==101)nrMsb=nrLsb=-1;
    if(ccNum==6 && nrLsb>=0){
      int index=nrMsb==1&&nrLsb<126?nrLsb:nrMsb==2&&nrLsb<19?126+nrLsb:-1;
      if(index<0)return;
      int mx=index<126?opMax[index%21]:globalMax[index-126];
      setParam(index,val>mx?mx:val);
    }
  }
  void control(int a,int b){
    if(a==120){emit(Panic);return;}
    if(a==123){emit(ReleaseAll);return;}
    if(a==121){
      patch.bend=8192;patch.expression=127;patch.brightness=64;patch.mod=0;
      emit(Pedal);emit(Update);return;
    }
    if(learn>=0 && a<120){
      for(int &x:cc)if(x==a)x=cc[learn];
      cc[learn]=a;learn=-1;notify(7);return;
    }
    if(a==cc[0])patch.mod=b;
    else if(a==cc[1])patch.volume=(b*100+63)/127;
    else if(a==cc[2])patch.expression=b;
    else if(a==cc[3]){emit(Pedal,0,b);return;}
    else if(a==cc[4])patch.brightness=b;
    else if(a==71){setParam(135,b>>4);return;}
    else return;
    emit(Update);
  }
  bool remoteEvent(int note,bool pressed){
    int dest=remote::lookup(note);
    if(note!=remote::quieter&&note!=remote::louder&&dest<0)return false;
    if(!pressed)return true;
    ++remoteCount;remoteNote=note;
    if(dest>=0){
      if(dest!=slot)select(dest);
    }else{
      int volume=patch.volume+(note==remote::quieter?-remote::step:remote::step);
      volume=volume<0?0:volume>100?100:volume;
      if(volume!=patch.volume){patch.volume=volume;emit(Update);}
    }
    return true;
  }
  void midi(int st,int a,int b){
    lastStatus=st;lastD1=a;lastD2=b;rxCount=(rxCount+1)&255;
    // DIN channel 2 control notes never reach the voice engine, even on release.
    if((st==0x91||st==0x81)&&remoteEvent(a,st==0x91&&b>0))return;
    if((st&15)==1&&(st>>4)==11 && channel!=1)nrpn(a,b);
    if((st&15)!=channel)return;
    switch(st>>4){
      case 8:emit(Off,a);break;
      case 9:emit(b?On:Off,a,b);break;
      case 11:control(a,b);break;
      case 12:if(a<48||(a>=49&&a<firstExtra+extraCount))select(a);break;
      case 14:patch.bend=a|(b<<7);emit(Update);break;
    }
  }
  void command(int cmd,int a,int b){
    switch(cmd){
      case 1:if(a<128 && b<128)emit(b?On:Off,a,b,1);break;
      case 2:emit(Panic);break;
      case 3:select(a);break;
      case 4:setParam(a,b);break;
      case 5:if(a<=100){patch.volume=a;emit(Update);}break;
      case 6:if(a>=1&&a<=MAXV){patch.voices=a;emit(Update);}break;
      case 7:if(a<3&&b<=100){(a==0?patch.chorus:a==1?patch.echo:patch.room)=b;emit(Update);}break;
      case 8:if(a<16){channel=a;patch.bend=8192;patch.mod=0;patch.expression=127;patch.brightness=64;nrLsb=nrMsb=-1;emit(Select);}break;
      case 9:store(a);break;
      case 10:emit(WebOff);break;
      case 11:if(slot>=16&&slot<48&&haveBank){bank.voices[slot-16]=patch.v;dirty=false;notify(6);}break;
      case 12:learn=a<5?a:-1;break;
      case 13:if(a<5&&b<120){learn=a;control(b,0);}break;
      case 14:if(a<=127){patch.brightness=a;emit(Update);}break;
    }
  }
  // Response to a web poll. The second section contains the 145 raw fields in OP1..6 order.
  void report(uint8_t *q)const{
    memset(q,0,632);memcpy(q+588,held,16);
    q[628]=remoteCount;q[629]=remoteNote;
    q[0]=0xaa;q[1]=slot;q[2]=dirty;q[3]=patch.volume;q[4]=patch.voices;
    q[5]=patch.chorus;q[6]=patch.echo;q[7]=patch.room;q[8]=channel;
    q[9]=rxCount;q[10]=lastStatus;q[11]=lastD1;q[12]=lastD2;q[13]=clocks;
    q[14]=noticeId;q[15]=notification;q[16]=haveBank;
    q[17]=learn+1;q[18]=patch.brightness;
    q[19]=patch.bend>>7;q[20]=patch.mod;q[21]=patch.expression;
    for(int j=0;j<5;++j)q[22+j]=cc[j];
    for(int j=0;j<126;++j)q[32+j]=patch.v.op(j/21,j%21);
    for(int j=0;j<19;++j)q[158+j]=patch.v.get(j);
    memcpy(q+177,patch.v.name().data(),10);
    for(int i=0;i<8;i++)if(saved[i]){
      q[187]|=1<<i;memcpy(q+188+i*10,users[i].name().data(),10);
    }
    if(haveBank)for(int i=0;i<32;++i)memcpy(q+268+i*10,bank.voices[i].name().data(),10);
  }
};
}
