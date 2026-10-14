#pragma once
#include "HandArmRigData.h"
#include "HandArmRetarget.h"
#include "NativeVisualMount.h"
#include "HandArmFamily.h"

// A qualified caller supplies unmodified, same-frame native compact palettes.
// This recovers a reference chain from a live pose rather than compiled capture
// data. It does not infer a headset shoulder fit or select an elbow-pole policy.
namespace HandArmNativeReference {
using HandFingerPose::Affine;
using HandArmRetarget::Vector;
struct Sample {
    unsigned frame=0,floats=0;
    unsigned long long generation=0;
    const float* palette=nullptr;
    Affine parent={};
};
struct Reference {
    Affine joints[8],palms[2],palmFromLower[2];
    HandArmRetarget::Source source[2];
    Vector upper[2],lower[2];
};
inline Affine Frame(const float* data){Affine result;std::memcpy(result.m,data,48);return result;}
inline Vector Position(const Affine& a){return {a.m[3],a.m[7],a.m[11]};}
inline bool Agree(const Affine& a,const Affine& b){
    for(unsigned i=0;i<12;++i)if(std::fabs(a.m[i]-b.m[i])>0.00002f)return false;
    return true;
}
inline bool Prepare(const HandArmRigData::Rig& rig,const Sample& sleeve,
    const Sample& hands,Reference& out,HandArmFamily::Kind family=HandArmFamily::Kind::Normal){
    if(!HandArmRigData::Valid(rig)||!sleeve.palette||!hands.palette
        ||sleeve.floats!=964||hands.floats!=964||sleeve.frame!=hands.frame
        ||!sleeve.generation||sleeve.generation!=hands.generation
        ||!HandFingerPose::Rigid(sleeve.parent)||!HandFingerPose::Rigid(hands.parent)
        ||std::memcmp(sleeve.parent.m,hands.parent.m,48))return false;
    Reference next={};
    const auto& layout=HandArmFamily::Get(family);
    for(unsigned i=0;i<8;++i){
        const unsigned row=family==HandArmFamily::Kind::Normal?3*i:layout.twists[i/4][i%4];
        const auto skin=Frame(sleeve.palette+(1+row)*4);
        if(!HandFingerPose::Rigid(skin))return false;
        next.joints[i]=HandFingerPose::Multiply(sleeve.parent,HandFingerPose::Multiply(skin,rig.jointBind[i]));
        if(!HandFingerPose::Rigid(next.joints[i]))return false;
    }
    for(unsigned side=0;side<2;++side){
        for(unsigned i=0;i<2;++i){
            const auto skin=Frame(hands.palette+(1+layout.twists[side][i])*4);
            if(!HandFingerPose::Rigid(skin))return false;
            const auto joint=HandFingerPose::Multiply(hands.parent,HandFingerPose::Multiply(skin,rig.jointBind[side*4+i]));
            if(!Agree(joint,next.joints[side*4+i]))return false;
        }
        const auto skin=Frame(hands.palette+(1+layout.palms[side])*4);
        if(!HandFingerPose::Rigid(skin))return false;
        next.palms[side]=HandFingerPose::Multiply(hands.parent,HandFingerPose::Multiply(skin,rig.palmBind[side]));
        const auto lower=HandFingerPose::Multiply(next.joints[side*4],rig.hingeFromTwist[side*2]);
        const auto upper=HandFingerPose::Multiply(next.joints[side*4+2],rig.hingeFromTwist[side*2+1]);
        if(!HandFingerPose::Rigid(lower)||!HandFingerPose::Rigid(upper)||!HandFingerPose::Rigid(next.palms[side]))return false;
        next.source[side].shoulder=Position(upper);next.source[side].elbow=Position(lower);next.source[side].wrist=Position(next.palms[side]);
        next.upper[side]=HandArmRetarget::Subtract(next.source[side].elbow,next.source[side].shoulder);
        next.lower[side]=HandArmRetarget::Subtract(next.source[side].wrist,next.source[side].elbow);
        next.source[side].normal=HandArmRetarget::Cross(next.upper[side],next.lower[side]);
        Vector normal;
        if(std::fabs(HandArmRetarget::Length(next.upper[side])-rig.upperLength[side])>0.00002
            ||std::fabs(HandArmRetarget::Length(next.lower[side])-rig.lowerLength[side])>0.00002
            ||!HandArmRetarget::Normalize(next.source[side].normal,normal))return false;
        Affine inverse;
        if(!NativeVisualReplay::MountInverse(lower.m,inverse.m))return false;
        next.palmFromLower[side]=HandFingerPose::Multiply(inverse,next.palms[side]);
        if(!HandFingerPose::Rigid(next.palmFromLower[side]))return false;
    }
    out=next;return true;
}
}
