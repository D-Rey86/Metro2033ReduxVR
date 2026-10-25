#pragma once
#include "ControllerGripPose.h"
#include <cstdint>

// Measured Survival assembly. Counts alone also match weapon sights/effects.
namespace NextGenAnalogWatch {
struct Part { unsigned count; uint64_t geometry,vs,ps; };
inline const Part* Parts(unsigned& count) {
    static const Part parts[]={
        {2538,0x0E509C9DE4FAF621ull,0x0352CDC647743749ull,0x838202727809DD54ull},
        {288,0xB23778F3EEABFAEEull,0x0352CDC647743749ull,0x838202727809DD54ull},
        {1782,0xBC8E4F1913BC90E2ull,0x0352CDC647743749ull,0x7B2D581A3268BFA0ull},
        {24,0xDBE5DD26EBBC57D6ull,0x906632BA5ACB7F43ull,0x912A2402550B9AB2ull},
        {24,0x20D70CEE23BF23D1ull,0x906632BA5ACB7F43ull,0x912A2402550B9AB2ull},
        {6,0x1714A08881FCD4BFull,0x906632BA5ACB7F43ull,0x912A2402550B9AB2ull},
        {6,0x6C3AFD99AEC27EECull,0x906632BA5ACB7F43ull,0x912A2402550B9AB2ull},
        {6,0x4BBD76AE09B131C6ull,0x906632BA5ACB7F43ull,0x2BB57675E52D23DAull},
        {6,0x651CB818D286EAC0ull,0x906632BA5ACB7F43ull,0x1B199D017B80B94Bull},
        {252,0x1C61DCD9623F7C13ull,0x0352CDC647743749ull,0x1965B57E43D087E1ull},
        {174,0x8BA7F5ACBA7FE69Dull,0x8A9EE0288ECFA9D0ull,0x43592E5DAA071740ull},
        {54,0x196A4FECAFC79469ull,0x8C087A6E00822CC3ull,0x1DEDEB8A0A5C3955ull}
    };
    count=unsigned(sizeof(parts)/sizeof(parts[0]));return parts;
}
inline bool SharedPivot(const float casing[12],const float child[12]) {
    if(!casing||!child)return false;
    for(unsigned row=0;row<3;++row)
        if(!std::isfinite(casing[row*4+3])||!std::isfinite(child[row*4+3])
            ||std::fabs(casing[row*4+3]-child[row*4+3])>0.000001f)return false;
    return true;
}
// Apply one common rigid correction to the native assembly. This preserves
// each child's live clock/timer angle and its actual model-space pivot.
inline bool Mount(const float casing[12],const float child[12],const float target[12],float out[12]) {
    if(!out||!casing||!child||!target||!ControllerGripPose::Rigid(casing)||!ControllerGripPose::Rigid(child)
        ||!ControllerGripPose::Rigid(target))return false;
    float inverse[12],local[12],result[12];
    if(!NativeVisualReplay::MountInverse(casing,inverse))return false;
    NativeVisualReplay::MountMultiply(inverse,child,local);
    NativeVisualReplay::MountMultiply(target,local,result);
    if(!ControllerGripPose::Rigid(result))return false;
    std::memcpy(out,result,sizeof(result));return true;
}
}
