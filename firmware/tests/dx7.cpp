#include "control.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdio>
using namespace live;
static Synth s;
static Dump dump;
int main(int argc,char **argv){
  assert(argc>=2);
  // Compare the DSP operator buses with the patch diagram in the browser.
  for(int alg=0;alg<32;alg++){
    const Routing &r=routes[alg];
    int bus[3]={},into=-1,from=-1;
    for(int j=0;j<6;j++){
      int i=5-j,flags=dx::buses[alg][j],src=(flags>>4)&3,dst=flags&3;
      int expected=0;
      for(auto k:r.input[i])if(k<6)expected|=1<<k;
      assert(expected==(src?bus[src]:0));
      if(flags&64)into=i;
      if(flags&128)from=i;
      if(!(flags&4))bus[dst]=0;
      bus[dst]|=1<<i;
    }
    assert(r.carriers==bus[0]&&r.into==into&&r.from==from);
  }
  for(int arg=1;arg<argc;arg++){
    std::ifstream file(argv[arg],std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),{}};
    assert(decode(data.data(),data.size(),dump)==Status::Ok);
    for(unsigned sr:{44100u,48000u}){
      AudioProfile profile;assert(profile.set(sr==44100?2:3,2));
      s.init(profile);assert(s.sampleRate()==int(sr));
      for(int k=0;k<dump.count;++k){
        Patch p;p.v=dump.voices[k];
        s.handle({Select,0,0,0,p});s.handle({On,60,101,0,p});
        int peak=0;int16_t block[N*2];
        for(int j=0;j<800;++j){
          s.render(block);if(peak<s.peak)peak=s.peak;
          for(int i=0;i<2*N;i+=2)assert(block[i]==block[i+1]);
        }
        assert(peak>0 && peak<=9000);
        s.handle({Off,60,0,0,p});
        for(int j=0;j<8000 && s.active;++j)s.render(block);
        assert(!s.active);
      }
    }
    printf("%s  %d voices passed at both rates\n",argv[arg],int(dump.count));
  }
}
