#pragma once
#include <cstdint>
namespace camera_math {
// Exact signed IMUL/SHRD low 32-bit fixed point arithmetic.
inline int32_t MulFixed(int32_t a,int32_t b) {
    return static_cast<int32_t>(static_cast<uint64_t>(int64_t(a)*b)>>16);
}
inline int32_t Shift16(int32_t v) {
    return static_cast<int32_t>(uint32_t(v)<<16);
}
inline int32_t NormalScale(int32_t sensitivity) {
    if(sensitivity<1) sensitivity=128;
    if(sensitivity>511) sensitivity=511;
    return sensitivity<<14;
}
inline bool ScopeScale(int32_t x,int32_t y,int32_t width,int32_t height,int32_t sensitivity,int32_t& scale) {
    int64_t ax=x<0?-int64_t(x):x, ay=y<0?-int64_t(y):y;
    int32_t d=(ax>ay)?x:y;
    int32_t dim=(ax>ay)?width:height;
    if(dim<=0||dim>32767) return false;
    const int64_t q64=(int64_t(Shift16(d))*65536)/(int64_t(dim)<<15);
    if(q64<INT32_MIN||q64>INT32_MAX) return false;
    int32_t q=static_cast<int32_t>(q64);
    if(sensitivity<128) sensitivity=128;
    if(sensitivity>511) sensitivity=511;
    scale=static_cast<int32_t>(uint32_t(MulFixed(MulFixed(sensitivity<<7,MulFixed(q,q)),0x200000))+0x40000u);
    return scale>0;
}
inline int32_t Delta(int32_t counts,int32_t scale) {
    return MulFixed(Shift16(counts),scale);
}
inline int32_t ClampPitch(int32_t angle,int32_t delta) {
    // Exact asymmetric native on-foot limits from FUN_00447120.
    int64_t p=int64_t(angle)+delta;
    if(p < -0x30000000ll) p=-0x30000000ll;
    if(p > 0x40000000ll) p=0x40000000ll;
    return static_cast<int32_t>(p);
}
}
