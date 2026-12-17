#pragma once
#include "model.h"
namespace pw {
constexpr int W=1040,H=680;
constexpr int Ink=0x100d17, Paper=0xf5f2fa, Lime=0xceff43, Orchid=0xc18aff, Orange=0xff9948, Mist=0xc1b8cf, Muted=0x968ca9, Edge=0x393348;
enum {Prev=300,Next,Browse,Import,Export,Stop,OctDn,OctUp,Page=320,SelOp=330,Key=400};
struct Hit {float x,y,w,h;int id;};
inline std::string number(int n){return std::to_string(n);}
inline std::string digits(int n){return (n<10?"0":"")+number(n);}
inline std::string group(int n){
 if(n>=FactoryCount)return "SYSEX";
 if(n>=41)return "BONUS";
 if(n>=9)return live::sounds[n-9].group;
 return "ORIGINAL";
}
struct Panel {
 Model &m;
 int page=0,which=0,over=-1,drag=-1,octave=3;
 float meter=0;
 std::vector<Hit> hits;
 explicit Panel(Model& model):m(model){hits.reserve(90);}
 int hit(float x,float y)const{
  for(auto i=hits.rbegin();i!=hits.rend();i++)if(x>=i->x&&x<i->x+i->w&&y>=i->y&&y<i->y+i->h)return i->id;
  return -1;
 }
 void add(int i,float x,float y,float w,float h){hits.push_back({x,y,w,h,i});}
 template<class G> void backdrop(G&g){
  auto txt=[&](float x,float y,float w,const std::string&s,float size,int c,int align){g.text(x,y,w,s,size,c,align,true);};
  g.gradient(0,0,W,H,0x171121,0x0f0b15);
  g.gradient(0,0,W,178,0x1d1228,0x1d1228);
  // A pair of continuously curved, phase-shifted traces behind the instrument.
  for(int side=0;side<2;side++)for(int k=0;k<11;k++){
   float prev=0;
   for(int j=0;j<=96;j++){
    float u=j/96.f,x=side?680+u*125:310+u*310;
    float y=(side?92:58)+sinf(u*6.28f+k*.16f)*(side?28:37)+k*2.7f+sinf(u*10+k*.12f)*13;
    if(j)g.line(x-(side?125/96.f:310/96.f),prev,x,y,k==3?(side?0x859e38:0xa064b5):(k%2?0x613686:0x43275c),k==3?2:1);
    prev=y;
   }
  }
  g.fade(300,0,180,178,0x1d1228,false);
  g.fade(712,0,56,178,0x1d1228,true);
  g.rect(768,0,48,178,0,0x1d1228,-1);
  g.art(505,-30,244);
  g.fade(504,0,63,178,0x1d1228,false);
  g.fade(683,0,67,178,0x1d1228,true);
  // Custom monoline lettering with a slanted stem and the cubed exponent.
  // Each pair is an (x,y) point. A slash separates independent strokes.
  static const char *word[]={"06004051524303","0006/0343/4046","06103046/0333","400001021343453606","40000646/0333","06004640","0006233640","40000646/0333","06004051524303/2346","0006/0340/2346"};
  for(int k=0;k<10;k++){
   float x=32+k*30,px=0,py=0;bool move=true;
   const char *q=word[k];
   while(*q){
    if(*q=='/'){move=true;q++;continue;}
    int xx=*q++-'0',yy=*q++-'0';
    float ax=x+xx*4.65f+(6-yy)*1.25f,ay=29+yy*5.15f;
    if(!move)g.line(px,py,ax,ay,Paper,5.1f);
    px=ax;py=ay;move=false;
   }
  }
  txt(334,29,30,"3",26,Lime,0);
  txt(29,82,315,"F M    S Y N T H E S I Z E R",11,Orchid,0);
 }
 template<class G> void paint(G&g){
  hits.clear();
  auto box=[&](float x,float y,float w,float h,float r,int c,int border=-1){g.rect(x,y,w,h,r,c,border);};
  auto txt=[&](float x,float y,float w,const std::string&s,float size,int c=Paper,int align=1,bool bold=true){g.text(x,y,w,s,size,c,align,bold);};
  auto button=[&](int i,float x,float y,float w,float h,std::string s,bool on=false){
   box(x,y,w,h,7,on?Lime:(i==over?0x443650:0x26202f),on?Lime:i==over?Orchid:0x453951);
   txt(x,y+h/2,w,s,13,on?Ink:i==Stop?Orange:Paper);
   add(i,x,y,w,h);
  };
  auto arrow=[&](int i,int x,int y,int sign){
   box(x,y,34,40,9,over==i?0x433654:0x271f32,0x453858);
   for(int z:{-1,1})g.line(x+17-3*sign,y+20+6*z,x+17+3*sign,y+20,over==i?Lime:Paper,2.4f);
   add(i,x,y,34,40);
  };
  auto dial=[&](int id,float x,float y,int r,const std::string &name,int color,int w){
   int v=m.get(id),mx=maximum(id);float angle=270.f*v/mx,rad=(135+angle)*.017453293f;
   bool hot=over==id||drag==id;
   int t=r<24?12:13;
   txt(x-w/2,y-r-15,w,name,t,hot?Paper:Mist);
   if(hot)g.circle(x,y,r+6,0x372742);
   g.circle(x,y+3,r-1,0x0d0911);
   g.arc(x,y,r,135,270,0x443a52,r>=27?5:3.5f);
   if(v)g.arc(x,y,r,135,angle,color,r>=27?5:3.5f);
   g.disk(x,y,r-5,hot?0x60546d:0x43394f,0x1b1624);
   g.circle(x,y,r-7,-1,0x574764);
   g.line(x+cosf(rad)*(r*.37f),y+sinf(rad)*(r*.37f),x+cosf(rad)*(r-6),y+sinf(rad)*(r-6),color,r>=26?3.5f:2.5f);
   txt(x-w/2,y+r+10,w,display(id,v),r>=25?15:13,color);
   add(id,x-w/2,y-r-23,w,r*2+42);
  };
  box(26,101,365,58,12,0x100d19,0x504058);
  arrow(Prev,34,110,-1);arrow(Next,349,110,1);
  txt(83,119,255,digits(m.index+1)+"   /   "+group(m.index),11,Muted,0);
  txt(82,141,248,nameOf(m.selected)+(m.modified()?"  *":""),21,Lime,0);
  g.line(318,128,323,133,Mist,1.8f);g.line(323,133,328,128,Mist,1.8f);
  add(Browse,71,102,277,56);
  button(Import,400,101,91,26,"Laden");
  button(Export,400,133,91,26,"Sichern");
  box(765,24,112,26,10,0x281e35,0x523658);
  txt(765,37,112,"VST3    1.0",11,Orchid);
  txt(768,81,104,"STIMMEN",11,Mist,0);
  txt(768,103,109,digits(m.active.load())+" / "+digits(m.get(Voices)+1),21,Paper,0);
  for(int k=0;k<14;k++)box(769+7*k,129,4,14,2,k<meter*14?(k<11?Lime:Orange):0x493c56);
  dial(Master,956,91,40,"MASTER",Orange,122);
  box(0,178,W,51,0,0x1c1725);
  const char*pages[]={"Klang","Operatoren","Modulation"};
  for(int i=0;i<3;i++){
   int x=22+145*i;
   txt(x,203,138,pages[i],16,page==i?Lime:over==Page+i?Paper:Mist);
   if(i==page)box(x+9,225,120,3,1,Lime);
   add(Page+i,x,178,140,51);
  }
  int alg=m.get(gl(fm::Algorithm));
  int mask=routes[alg].carriers;
  g.circle(694,204,4,Lime);txt(707,204,61,"Träger",12,Mist,0);
  g.circle(778,204,4,Orchid);txt(791,204,87,"Modulator",12,Mist,0);
  button(Stop,925,188,89,31,"Panic");
  if(page==0){
   box(24,245,681,260,19,0x201927,Edge);
   box(720,245,296,260,19,0x201927,Edge);
   txt(44,268,202,"OPERATOREN",12,Paper,0);
   txt(447,268,235,"Algorithmus   "+digits(alg+1),12,Mist,2);
   for(int i=0;i<6;i++)dial(op(i,fm::Output),91+i*109,345,34,"OP "+number(i+1),mask&(1<<i)?Lime:Orchid,104);
   g.line(46,407,683,407,Edge,1);
   const char *labels[]={"Algorithmus","Feedback","Klangfarbe","Stimmen"};
   const int ids[]={gl(fm::Algorithm),gl(fm::Feedback),ColorTone,Voices};
   for(int i=0;i<4;i++){
    int x=46+i*162,id=ids[i];
    txt(x,430,116,labels[i],13,Mist,0);txt(x+103,430,43,display(id,m.get(id)),14,Paper,2);
    float v=m.get(id)/float(maximum(id));
    box(x,465,143,5,2,0x4a3e57);
    if(v>.02f)box(x,465,143*v,5,2,i<2?Orchid:Lime);
    g.circle(x+143*v,467.5,over==id?8:6,i<2?Orchid:Lime);
    add(id,x-4,416,152,74);
   }
   txt(740,268,156,"RAUM & ZEIT",12,Paper,0);
   for(int i=0;i<3;i++)dial(Chorus+i,778+i*90,345,29,label(Chorus+i),Orange,87);
   g.line(740,407,996,407,Edge,1);
   // Phase traces follow the wet levels.
   for(int k=0;k<5;k++){
    float py=0;
    for(int j=0;j<=126;j++){
     float t=j/126.f;
     float y=457+sin(t*12+k*.42f)*(10+m.get(Room)*.09f)+sin(t*(18+m.get(Echo)*.12f)+k*.65f)*(9+m.get(Chorus)*.05f);
     if(j)g.line(740+2*j,py,742+2*j,y,k==0?Orchid:0x674289,k==0?2:1);
     py=y;
    }
   }
  }else{
   bool opView=page==1;
   int base=opView?op(which,0):GlobalBase;
   if(opView)for(int j=0;j<6;j++){
    button(SelOp+j,26+j*75,240,67,28,"OP "+number(j+1),j==which);
   }
   txt(opView?501:32,254,462,opView?(mask&(1<<which)?"TRÄGER":"MODULATOR"):"LFO   /   TONHÖHE",12,opView&&!(mask&(1<<which))?Orchid:Lime,0);
   int params[]={16,17,18,19,20,15,14,13,8,9,10,11,12};
   int glob[]={11,12,16,15,13,17,14,10,18,8,9};
   const char *titles[]={"Output","Modus","Grob","Fein","Detune","Velocity","AM","Rate","Break","Links","Rechts","Kurve L","Kurve R"};
   const char *mods[]={"Tempo","Delay","Welle","LFO Sync","Pitch","PM Sens","Amp","OSC Sync","Transpose","Algo","Feedback"};
   int count=opView?13:11;
   for(int k=0;k<count;k++){
    int id=base+(opView?params[k]:glob[k]);
    dial(id,23+(k+.5f)*994/count,325,21,opView?titles[k]:mods[k],opView&&k>6?Orchid:Lime,994/count-3);
   }
   box(24,379,992,126,17,0x201927,Edge);
   txt(42,400,266,opView?"HÜLLKURVE":"PITCH-HÜLLKURVE",12,Paper,0);
   for(int k=0;k<4;k++)g.line(44,420+21*k,288,420+21*k,Edge,1);
   float sum=0;for(int k=0;k<4;k++)sum+=109-m.get(base+k);
   float x=44,y=483-.63f*m.get(base+7);
   for(int k=0;k<4;k++){
    float nx=x+244*(109-m.get(base+k))/sum,ny=483-.63f*m.get(base+4+k);
    g.line(x,y,nx,ny,Lime,2);g.circle(nx,ny,3,Paper);x=nx;y=ny;
   }
   for(int k=0;k<8;k++)dial(base+k,345+k*84,442,22,(k<4?"R":"L")+number(k%4+1),k<4?Orchid:Lime,78);
  }
  box(0,522,W,H-522,0,0x191420);
  txt(22,545,135,"OKTAVE",11,Mist);
  button(OctDn,25,560,35,27,"-");button(OctUp,119,560,35,27,"+");
  txt(61,573,57,"C"+number(octave),15,Paper);
  dial(Mod,57,633,18,"Mod",Orchid,64);dial(Expression,124,633,18,"Expr",Orange,65);
  constexpr int steps[]={0,2,4,5,7,9,11};
  const float kw=840.f/28;
  for(int black=0;black<2;black++)for(int i=0;i<28;++i){
   int note=(octave+1+i/7)*12+steps[i%7]+black;
   if(black&&(i%7==2||i%7==6))continue;
   float x=176+i*kw+(black?kw*.68f:0),y=542,w=black?kw*.6f:kw-1.6f,h=black?71:118;
   bool pressed=m.audition.load()==note||((m.keys[note/64].load()>>(note%64))&1);
   int c=pressed?Lime:Key+note==over?(black?0x5c4677:0xd9c8ee):black?0x191521:0xe9e5ed;
   box(x,y,w,h,4,c,black?0x060409:0x998ba6);
   if(black)box(x+3,y+3,w-6,h-10,3,pressed?0xa2be42:0x312a3d);
   else if(i%7==0)txt(x,645,w,"C"+number(octave+i/7),11,0x52445c);
   add(Key+note,x,y,w,h);
  }
 }
};
}
