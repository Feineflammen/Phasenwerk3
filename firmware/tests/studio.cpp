#include "presets.h"
#include "loadtest.h"
#include "outputs.h"
#include "imagecheck.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace live;
static Synth s;
int main(int argc,char** argv){
  static_assert(output::block==N,"DMA block changed");
  static_assert(sizeof(output::ScopeFrame)==1024,"scope frame size");
  output::Speaker speaker;
  output::Scope scope;
  int16_t block[N*2]={};
  for(int j=0;j<20;j++){
    for(auto& x:block)x=1920;
    assert(!scope.capture(block,false));
    speaker.process(block,j>=10);
    if(j==0)assert(block[0]==1910&&block[191]==960);
    if(j>=2&&j<10)for(auto x:block)assert(x==0);
    if(j==10)assert(block[0]==10&&block[191]==960);
    if(j>=12)for(auto x:block)assert(x==1920);
  }
  assert(!scope.fill);
  for(int j=0;j<56;j++){
    for(int i=0;i<N;i++)block[2*i]=block[2*i+1]=j*N+i;
    assert(scope.capture(block,true)==(j==5||j==55));
    speaker.process(block,false);
    if(j>=2)for(auto x:block)assert(!x);
    if(j==5||j==55)for(int i=0;i<512;i++)assert(scope.frame.sample[i]==(j-5)*N+i);
  }
  for(int j=0;j<100;j++)assert(!scope.capture(block,false));
  assert(!scope.fill);
  s.init();Patch p;p.v=preset(7);p.voices=3;
  Bench b;b.start(s,p);
  for(int j=1;j<=4;j++){
    assert(b.phase==j&&s.current().voices==4*j);
    int peak=0;
    for(int k=0;k<30+(RATE+N-1)/N;k++){
      s.render(block);
      assert(s.active==4*j);
      if(peak<s.peak)peak=s.peak;
      b.log(s,p,j*350);
    }
    assert(peak>50&&b.result[3*(j-1)]==350*j*100/BLOCK_US);
  }
  assert(b.phase==5&&s.current().voices==3);
  b.start(s,p);for(int i=0;i<36;i++)b.log(s,p,BLOCK_US+55);
  assert(b.phase==6&&b.result[2]==6&&s.current().voices==3);
  b.start(s,p);b.stop(s,p,7);assert(b.phase==7);s.render(block);assert(!s.active&&!s.peak);
  p.voices=1;
  s.handle({Select,0,0,0,p});s.handle({On,57,120,0,p});
  for(int i=0;i<202;i++)s.render(block);
  Synth copy=s;
  int16_t ref[2*N];copy.render(ref);
  s.handle({On,67,120,0,p});s.render(block);
  assert(abs(ref[0])>25&&abs(block[0]-ref[0])<4);
  s.handle({Panic,0,0,0,p});s.render(block);for(auto x:block)assert(!x);
  if(argc>1){
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(f),{}};
    assert(install::headerOK(data.data(),data.size()));
    auto read=[&](size_t pos,void* dest,size_t n){
      if(pos+n>data.size())return false;
      memcpy(dest,data.data()+pos,n);return true;
    };
    assert(install::exactSize(data.size(),data[1],read));
    for(int off:{-256,-32,-1,1,16,32,2048})assert(!install::exactSize(data.size()+off,data[1],read));
    data[12]=0;assert(!install::headerOK(data.data(),data.size()));
    memset(data.data()+28,255,4);assert(!install::exactSize(data.size(),data[1],read));
  }
  puts("Audio routing, load test, stealing and optional image checks passed.");
}
