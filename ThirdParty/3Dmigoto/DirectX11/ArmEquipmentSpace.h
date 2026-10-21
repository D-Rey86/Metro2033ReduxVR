#pragma once
#include "NativeVisualMount.h"

// Exact inverse of the submitted native model chart. Preserve its reflection:
// a tracking-from-native-model matrix is not a proper controller orientation.
// No pose prediction, controller calibration, second eye inverse, or GPU reads.
namespace ArmEquipmentSpace {
inline bool ToTracking(const float submitted[12],const float head[12],
    const float correction[12],const float eyeOffset[3],float units,float out[12]){
    using namespace NativeVisualReplay;
    if(!out||!MountFinite(submitted,12)||!MountFinite(head,12)
        ||!MountFinite(correction,12)||!MountFinite(eyeOffset,3)||!std::isfinite(units)||units<=0)return false;
    float eye[12],tracking[12];MountMultiply(correction,submitted,eye);
    for(unsigned r=0;r<3;++r){
        eye[r*4+3]+=eyeOffset[r];
        for(unsigned c=0;c<4;++c)eye[r*4+c]*=(r==2?-1.f:1.f)/units;
    }
    MountMultiply(head,eye,tracking);if(!MountFinite(tracking,12))return false;
    std::memcpy(out,tracking,sizeof(tracking));return true;
}
inline bool ToSubmitted(const float tracking[12],const float head[12],
    const float correction[12],const float eyeOffset[3],float units,float out[12]){
    using namespace NativeVisualReplay;
    if(!out||!MountFinite(tracking,12)||!MountFinite(eyeOffset,3)||!std::isfinite(units)||units<=0)return false;
    float headInverse[12],correctionInverse[12],eye[12],submitted[12];
    if(!MountInverse(head,headInverse)||!MountInverse(correction,correctionInverse))return false;
    MountMultiply(headInverse,tracking,eye);
    for(unsigned r=0;r<3;++r){
        for(unsigned c=0;c<4;++c)eye[r*4+c]*=(r==2?-1.f:1.f)*units;
        eye[r*4+3]-=eyeOffset[r];
    }
    MountMultiply(correctionInverse,eye,submitted);if(!MountFinite(submitted,12))return false;
    std::memcpy(out,submitted,sizeof(submitted));return true;
}
}
