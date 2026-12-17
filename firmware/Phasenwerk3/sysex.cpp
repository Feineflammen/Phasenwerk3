#include "sysex.h"
#include <algorithm>

namespace fm {
const char* message(Status s) {
    switch(s) {
        case Status::Ok: return "OK";
        case Status::Length: return "Länge oder Anzahl ungültig";
        case Status::Header: return "Rahmen, Format, Kanal oder Bytezahl ungültig";
        case Status::DataBit: return "Kein 7-Bit-Datenbyte";
        case Status::Checksum: return "Prüfsumme falsch";
        case Status::Reserved: return "Reserviertes Bit gesetzt";
        case Status::Range: return "Parameter außerhalb des Wertebereichs";
        case Status::Capacity: return "Ausgabepuffer zu klein";
    }
    return "Fehler";
}
namespace {
Byte check(const Byte* data,std::size_t n) {
    unsigned sum=0;
    for(std::size_t i=0;i<n;++i) sum+=data[i];
    return static_cast<Byte>((0u-sum)&127);
}
Status readVoice(const Byte* p,bool packed,Voice& v) {
    for(int i=5;i>=0;--i) {
        Byte a[OpCount];
        if(packed) {
            if((p[11]&0x70)||(p[13]&0x60)||(p[15]&0x40)) return Status::Reserved;
            std::copy_n(p,11,a);
            a[LeftCurve]=p[11]&3; a[RightCurve]=p[11]>>2;
            a[RateScale]=p[12]&7; a[Detune]=p[12]>>3;
            a[AmpSens]=p[13]&3; a[Velocity]=p[13]>>2;
            a[Output]=p[14]; a[Mode]=p[15]&1; a[Coarse]=p[15]>>1; a[Fine]=p[16];
            p+=17;
        } else {
            std::copy_n(p,OpCount,a);
            p+=OpCount;
        }
        for(unsigned j=0;j<OpCount;++j) if(!v.setOp(i,j,a[j])) return Status::Range;
    }
    Byte g[GlobalCount];
    if(packed) {
        if((p[8]&0x60)||(p[9]&0x70)) return Status::Reserved;
        std::copy_n(p,9,g);
        g[Feedback]=p[9]&7; g[OscSync]=p[9]>>3;
        std::copy_n(p+10,4,g+Speed);
        g[LfoSync]=p[14]&1; g[Wave]=(p[14]>>1)&7; g[PitchSens]=p[14]>>4;
        g[Transpose]=p[15]; p+=16;
    } else {
        std::copy_n(p,GlobalCount,g);
        p+=GlobalCount;
    }
    for(unsigned j=0;j<GlobalCount;++j) if(!v.set(j,g[j])) return Status::Range;
    for(unsigned j=0;j<10;++j) if(!v.setChar(j,p[j])) return Status::Range;
    return Status::Ok;
}
void writeVoice(const Voice& v,bool packed,Byte* p) {
    for(int i=5;i>=0;--i) {
        auto a=[&](unsigned j){return v.op(i,j);};
        for(unsigned j=0;j<(packed?11u:unsigned(OpCount));++j) *p++=a(j);
        if(packed) {
            *p++=a(LeftCurve)|(a(RightCurve)<<2);
            *p++=a(RateScale)|(a(Detune)<<3);
            *p++=a(AmpSens)|(a(Velocity)<<2);
            *p++=a(Output); *p++=a(Mode)|(a(Coarse)<<1); *p++=a(Fine);
        }
    }
    for(unsigned j=0;j<(packed?9u:unsigned(GlobalCount));++j) *p++=v.get(j);
    if(packed) {
        *p++=v.get(Feedback)|(v.get(OscSync)<<3);
        for(unsigned j=Speed;j<=AMD;++j) *p++=v.get(j);
        *p++=v.get(LfoSync)|(v.get(Wave)<<1)|(v.get(PitchSens)<<4);
        *p++=v.get(Transpose);
    }
    std::copy(v.name().begin(),v.name().end(),p);
}
}
Status decode(const Byte* src,std::size_t n,Dump& out) {
    if(!src || (n!=singleBytes && n!=bankBytes)) return Status::Length;
    const bool bank=n==bankBytes;
    if(src[0]!=0xf0 || src[1]!=0x43 || src[2]>15 || src[3]!=(bank?9:0) ||
       src[4]!=((n-8)>>7) || src[5]!=((n-8)&127) || src[n-1]!=0xf7) return Status::Header;
    for(std::size_t i=6;i<n-1;++i) if(src[i]>127) return Status::DataBit;
    if(check(src+6,n-8)!=src[n-2]) return Status::Checksum;
    const int count=bank?32:1;
    // Validate before commit, using just one temporary voice on the stack.
    Voice tmp;
    for(int i=0;i<count;++i) {
        const auto status=readVoice(src+6+i*128,bank,tmp);
        if(status!=Status::Ok) return status;
    }
    for(int i=0;i<count;++i) readVoice(src+6+i*128,bank,out.voices[i]);
    out.count=static_cast<Byte>(count); out.channel=src[2];
    return Status::Ok;
}
Status encode(const Dump& in,Byte* dst,std::size_t capacity,std::size_t& size) {
    size=0;
    if(in.count!=1 && in.count!=32) return Status::Length;
    if(in.channel>15) return Status::Header;
    const bool bank=in.count==32;
    const std::size_t n=bank?bankBytes:singleBytes;
    if(!dst || capacity<n) return Status::Capacity;
    dst[0]=0xf0; dst[1]=0x43; dst[2]=in.channel; dst[3]=bank?9:0;
    dst[4]=(n-8)>>7; dst[5]=(n-8)&127;
    for(int i=0;i<in.count;++i) writeVoice(in.voices[i],bank,dst+6+i*128);
    dst[n-2]=check(dst+6,n-8); dst[n-1]=0xf7;
    size=n;
    return Status::Ok;
}
}
