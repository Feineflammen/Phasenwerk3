#pragma once
#include <cstdint>
#include <array>

namespace fm {
using Byte = std::uint8_t;
enum OpParam {
    R1,R2,R3,R4,L1,L2,L3,L4,Breakpoint,LeftDepth,RightDepth,LeftCurve,RightCurve,
    RateScale,AmpSens,Velocity,Output,Mode,Coarse,Fine,Detune,OpCount
};
enum Global {
    PR1,PR2,PR3,PR4,PL1,PL2,PL3,PL4,Algorithm,Feedback,OscSync,
    Speed,Delay,PMD,AMD,LfoSync,Wave,PitchSens,Transpose,GlobalCount
};
constexpr Byte opMax[OpCount] = {
    99,99,99,99,99,99,99,99,99,99,99,3,3,7,3,7,99,1,31,99,14
};
constexpr Byte globalMax[GlobalCount] = {
    99,99,99,99,99,99,99,99,31,7,1,99,99,99,99,1,5,7,48
};

// Internal order is OP1..OP6. Parameter values are raw (algorithm 0..31).
class Voice {
    using Operator = std::array<Byte,OpCount>;
    std::array<Operator,6> ops{};
    std::array<Byte,GlobalCount> globals{};
    std::array<Byte,10> label{};
public:
    Voice() {
        for(auto& o : ops) {
            o[Coarse]=1; o[Detune]=7; o[Breakpoint]=39;
            o[R1]=o[R2]=o[R3]=99; o[R4]=65; o[L1]=o[L2]=o[L3]=99;
        }
        ops[0][Output]=90;
        globals[Transpose]=24;
        globals[OscSync]=1;
        for(int i=0;i<4;i++) { globals[PR1+i]=99; globals[PL1+i]=50; }
        label.fill(' ');
    }
    bool setOp(unsigned i, unsigned p, unsigned value) {
        if(i>=6 || p>=OpCount || value>opMax[p]) return false;
        ops[i][p]=static_cast<Byte>(value);
        return true;
    }
    bool set(unsigned p, unsigned value) {
        if(p>=GlobalCount || value>globalMax[p]) return false;
        globals[p]=static_cast<Byte>(value);
        return true;
    }
    bool setChar(unsigned i, unsigned value) {
        if(i>=10 || value>127) return false;
        label[i]=static_cast<Byte>(value);
        return true;
    }
    Byte op(unsigned i,unsigned p) const { return i<6 && p<OpCount ? ops[i][p] : 0; }
    Byte get(unsigned p) const { return p<GlobalCount ? globals[p] : 0; }
    const std::array<Byte,10>& name() const { return label; }
    int algorithm() const { return 1+get(Algorithm); }
};
}
