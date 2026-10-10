#pragma once
#include "PhysicalThrowableSpace.h"
namespace HeadAimedThrowables {
// The completed first-eye view already contains head rotation and body turns.
// Native provider outputs are world-space forward (+Z) and right (+X).
// Position remains the original native provider's output, including native
// launch offsets; this matrix's translation is never used to move the projectile.
inline bool HeadFrame(const float rotation[9],float native[16]){
    if(!native||!NativeVisualReplay::MountFinite(rotation,9))return false;
    float result[16]={};result[15]=1;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result[c*4+r]=rotation[r*3+c];
    if(!PhysicalThrowables::RigidNativePose(result))return false;
    std::memcpy(native,result,sizeof(result));return true;
}
}
