#pragma once
#include "voice.h"
#include <cstddef>

namespace fm {
constexpr std::size_t singleBytes=163, bankBytes=4104;
enum class Status { Ok, Length, Header, DataBit, Checksum, Reserved, Range, Capacity };
const char* message(Status s);
struct Dump {
    Byte channel=0; // 0..15
    Byte count=1;   // 1 or 32
    std::array<Voice,32> voices{};
};
// Buffers and Dump must not overlap. On failure decode leaves out untouched.
Status decode(const Byte* src,std::size_t size,Dump& out);
Status encode(const Dump& in,Byte* dst,std::size_t capacity,std::size_t& size);
}
