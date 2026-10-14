#pragma once
#include "HandArmRetarget.h"
#include "HandArmSkinning.h"
#include "HandArmReach.h"
#include "HandArmRigRuntime.h"
namespace ArmAsset19 {
inline const HandArmRigData::Rig* Bindings(){
 static HandArmRigData::Runtime runtime;
 static const unsigned char mesh[32]={0x8f,0x79,0x57,0x0a,0xeb,0xf9,0xbc,0x0d,0xc6,0x00,0x9e,0x56,0xf8,0x3f,0xc9,0x06,0x14,0x09,0xf6,0x36,0x3a,0x1a,0x50,0x14,0xff,0xd6,0x7b,0x29,0xb7,0x91,0xc6,0x74},skeleton[32]={0xe9,0xec,0x16,0xa8,0x51,0xe6,0x59,0xe7,0xf3,0xb7,0x42,0x8e,0x81,0x6b,0x2f,0xc3,0x79,0xbe,0x8a,0xaf,0x58,0x9b,0x00,0xf2,0xc8,0x4a,0xec,0xb0,0xc3,0x5c,0x2d,0x0d};
 runtime.Initialize(L"VisualGestures/arm_rig_normal.bin",mesh,skeleton);
 return runtime.Get();
}
}
#include "HandArmNativeReference.h"
namespace ArmGeometryCore06 {
inline const HandArmRigData::Rig* Bindings(){return ArmAsset19::Bindings();}
#include "NativeArmBendPolicy.inl"
using namespace HandArmRetarget;
inline Affine A(const float* p){Affine a;memcpy(a.m,p,sizeof(a.m));return a;}
inline Vector P(const Affine& a){return {a.m[3],a.m[7],a.m[11]};}
struct Reference {Affine joints[8],palmFromLower[2];Source source[2];Vector upper[2],lower[2];bool valid=false;};
static Reference reference;
inline const Reference& Rig(){return reference;}
inline void ResetReference(){reference={};}
inline bool AcquireReference(const HandArmNativeReference::Sample& sleeve,const HandArmNativeReference::Sample& hands){
 if(reference.valid)return true;const auto* bindings=Bindings();if(!bindings)return false;
 HandArmNativeReference::Reference acquired;if(!HandArmNativeReference::Prepare(*bindings,sleeve,hands,acquired))return false;
 Reference next;memcpy(next.joints,acquired.joints,sizeof(next.joints));memcpy(next.palmFromLower,acquired.palmFromLower,sizeof(next.palmFromLower));
 memcpy(next.source,acquired.source,sizeof(next.source));memcpy(next.upper,acquired.upper,sizeof(next.upper));memcpy(next.lower,acquired.lower,sizeof(next.lower));next.valid=true;reference=next;return true;
}
inline bool SolveSide(unsigned side,const float wrist[12],const float rest[3],
    const float bodyRotation[12],const float* clavicle,float out[4][12],bool* adjusted=nullptr){
    if(side>1||!wrist||!rest||!bodyRotation||!out)return false;
    const auto& rig=Rig();const auto body=A(bodyRotation),target=A(wrist);
    if(!rig.valid||!HandFingerPose::Rigid(body)||!HandFingerPose::Rigid(target))return false;
    const auto& source=rig.source[side];
    const Vector pole=Subtract(Point(body,bodyElbowPole21[side]),P(body));
    const Vector reach=Subtract(Point(body,Subtract(source.wrist,source.shoulder)),P(body));
    Vector shoulder={rest[0],rest[1],rest[2]};bool changed=false;
    if(clavicle){
        HandArmReach::Result fit;
        if(!HandArmReach::Solve({clavicle[0],clavicle[1],clavicle[2]},shoulder,P(target),Length(rig.upper[side]),Length(rig.lower[side]),pole,fit))return false;
        shoulder=fit.shoulder;changed=fit.adjusted;
    }
    const HandArmIK::Chain chain={shoulder,Length(rig.upper[side]),Length(rig.lower[side]),reach,pole};
    HandArmIK::Result solved;Deltas delta;
    if(!HandArmIK::Solve(chain,P(target),pole,solved)||!Build(source,shoulder,solved,delta))return false;
    float staged[4][12];
    for(unsigned i=0;i<4;++i){const auto posed=HandFingerPose::Multiply(i<2?delta.lower:delta.upper,rig.joints[side*4+i]);if(!HandFingerPose::Rigid(posed))return false;memcpy(staged[i],posed.m,48);}
    memcpy(out,staged,sizeof(staged));if(adjusted)*adjusted=changed;return true;
}
inline bool Skin(const float targets[8][12],const float parent[12],bool sleeve,bool left,unsigned sides,float palette[964]){
    const auto* bindings=Bindings();if(!bindings)return false;const auto p=A(parent);if(!HandFingerPose::Rigid(p)||!sides||(sides&~3u))return false;
    float inverse[12];if(!NativeVisualReplay::MountInverse(parent,inverse))return false;
    HandArmSkinning::Channel channels[8]{};unsigned count=0;
    for(unsigned side=0;side<2;++side){
        if(!(sides&(1u<<side))||(!sleeve&&side!=(left?0u:1u)))continue;
        for(unsigned i=0;i<(sleeve?4u:2u);++i){const unsigned joint=side*4+i;auto& c=channels[count++];c.baseRow=sleeve?joint*3:((left?45:99)+i*3);memcpy(c.inverseBind,bindings->inverseBind[joint].m,48);NativeVisualReplay::MountMultiply(inverse,targets[joint],c.targetGlobal);}
    }
    return count&&HandArmSkinning::Apply(channels,count,palette,964);
}
}
