#pragma once
#include "HandFingerPose.h"

// Transfer a rigid attachment from the unmodified cuff to the solved cuff.
// No controller sampling, native calibration changes, or persistent pose owner.
namespace HandArmAttachment {
using HandFingerPose::Affine;
inline bool Correction(const Affine& original,const Affine& solved,Affine& out) {
    if(!HandFingerPose::Rigid(original)||!HandFingerPose::Rigid(solved))return false;
    Affine inverse=HandFingerPose::Identity();
    for(unsigned r=0;r<3;++r){
        for(unsigned c=0;c<3;++c)inverse.m[r*4+c]=original.m[c*4+r];
        inverse.m[r*4+3]=-(inverse.m[r*4]*original.m[3]
            +inverse.m[r*4+1]*original.m[7]+inverse.m[r*4+2]*original.m[11]);
    }
    const auto next=HandFingerPose::Multiply(solved,inverse);
    if(!HandFingerPose::Rigid(next))return false;
    out=next;return true;
}
inline bool Mount(const Affine& correction,const Affine& original,float clearance,Affine& out) {
    // Existing watch bases are rounded authored values; preserve their scale
    // and orientation rather than rejecting or normalizing the watch matrix.
    if(!HandFingerPose::Rigid(correction)||!HandFingerPose::Finite(original)
        ||!std::isfinite(clearance)||clearance<0||clearance>.10f)return false;
    auto next=HandFingerPose::Multiply(correction,original);
    for(unsigned r=0;r<3;++r)next.m[r*4+3]+=next.m[r*4+1]*clearance;
    if(!HandFingerPose::Finite(next))return false;
    out=next;return true;
}
}
