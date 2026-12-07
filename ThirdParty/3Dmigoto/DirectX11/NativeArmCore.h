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
struct Reference {Affine joints[8],palmFromLower[2];Source source[2];Vector upper[2],lower[2],palmElbowDirection[2];bool valid=false;};
static Reference reference;
static HandArmFamily::Kind family=HandArmFamily::Kind::Normal;
static Affine clavicleBody[2]={},clavicleTargets[2]={};
static bool clavicleReference=false;
static double stretchFactors[2][2]={{1,1},{1,1}};
static Vector stretchAxes[2][2]={};
inline Affine FitAttachment(unsigned side,unsigned segment,const Affine& pivot,const Affine& attachment){
    Affine result=attachment;
    if(side<2&&segment<2&&stretchFactors[side][segment]!=1){
        const auto delta=Subtract(P(attachment),P(pivot));
        const auto shift=Scale(stretchAxes[side][segment],Dot(delta,stretchAxes[side][segment])*(stretchFactors[side][segment]-1));
        result.m[3]+=float(shift.x);result.m[7]+=float(shift.y);result.m[11]+=float(shift.z);
    }
    return result;
}
inline Affine TargetHinge(unsigned side,unsigned segment,const Affine& root){
    return FitAttachment(side,segment,root,HandFingerPose::Multiply(root,A(Bindings()->hingeFromTwist[side*2+(segment?0:1)].m)));
}
inline const Reference& Rig(){return reference;}
inline void ResetReference(){reference={};clavicleReference=false;}
inline bool AcquireReference(const HandArmNativeReference::Sample& sleeve,const HandArmNativeReference::Sample& hands){
 if(reference.valid)return true;const auto* bindings=Bindings();if(!bindings)return false;
 HandArmNativeReference::Reference acquired;if(!HandArmNativeReference::Prepare(*bindings,sleeve,hands,acquired,family))return false;
 Reference next;memcpy(next.joints,acquired.joints,sizeof(next.joints));memcpy(next.palmFromLower,acquired.palmFromLower,sizeof(next.palmFromLower));
 memcpy(next.source,acquired.source,sizeof(next.source));memcpy(next.upper,acquired.upper,sizeof(next.upper));memcpy(next.lower,acquired.lower,sizeof(next.lower));
 for(unsigned side=0;side<2;++side){
    Affine palmFromElbow;
    if(!NativeVisualReplay::MountInverse(acquired.palmFromLower[side].m,palmFromElbow.m)
        ||!Normalize(P(palmFromElbow),next.palmElbowDirection[side]))return false;
 }
 next.valid=true;reference=next;return true;
}
inline bool AcquireClavicles(const HandArmNativeReference::Sample& sample,const float inverseBody[12]){
    const auto& layout=HandArmFamily::Get(family);if(layout.clavicles[0]==HandArmFamily::Missing)return true;
    const auto* bind=Bindings();if(!bind||!sample.palette||sample.floats!=964||!HandFingerPose::Rigid(A(inverseBody)))return false;
    Affine staged[2];
    for(unsigned side=0;side<2;++side){
        const auto skin=A(sample.palette+(layout.clavicles[side]+1)*4);
        if(!HandFingerPose::Rigid(skin))return false;
        staged[side]=HandFingerPose::Multiply(A(inverseBody),HandFingerPose::Multiply(sample.parent,HandFingerPose::Multiply(skin,bind->clavicleBind[side])));
        if(!HandFingerPose::Rigid(staged[side]))return false;
    }
    memcpy(clavicleBody,staged,sizeof(staged));clavicleReference=true;return true;
}
struct ElbowBendContinuity {
    const Vector* previous;
    double seconds;
    Vector next;
};
inline bool SolveSide(unsigned side,const float wrist[12],const float rest[3],
    const float bodyRotation[12],const float* clavicle,float out[4][12],bool* adjusted=nullptr,
    ElbowBendContinuity* continuity=nullptr,bool* refusedStretch=nullptr){
    if(side>1||!wrist||!rest||!bodyRotation||!out)return false;
    const auto& rig=Rig();const auto body=A(bodyRotation),target=A(wrist);
    if(!rig.valid||!HandFingerPose::Rigid(body)||!HandFingerPose::Rigid(target))return false;
    const auto& source=rig.source[side];
    const Vector pole=Subtract(Point(body,bodyElbowPole21[side]),P(body));
    const Vector reach=Subtract(Point(body,Subtract(source.wrist,source.shoulder)),P(body));
    const Vector restShoulder={rest[0],rest[1],rest[2]};
    const Vector outward=Scale({body.m[0],body.m[4],body.m[8]},side?1.0:-1.0);
    const Vector wristPosition=P(target);
    const double crossBody=refusedStretch?0:CrossBodyReachWeight(wristPosition,restShoulder,body,outward);
    const double upperLength=Length(rig.upper[side]),lowerLength=Length(rig.lower[side]);
    Vector shoulder=restShoulder;bool changed=false;double lengthScale=1;
    if(clavicle){
        const Vector start={clavicle[0],clavicle[1],clavicle[2]};
        HandArmReach::Result fit;
        if(!HandArmReach::Follow(start,restShoulder,wristPosition,upperLength,lowerLength,pole,fit))return false;
        HandArmReach::LimitMedialShoulder(start,restShoulder,wristPosition,
            upperLength,lowerLength,outward,pole,crossBody,fit);
        shoulder=fit.shoulder;changed=fit.adjusted;lengthScale=fit.lengthScale;
        if(refusedStretch&&lengthScale!=1){*refusedStretch=true;return false;}
    }
    Vector direction,bend;
    if(!Normalize(Subtract(wristPosition,shoulder),direction)&&!Normalize(reach,direction))return false;
    if(!StablePole(pole,direction,body,bend))return false;
    bend=WristBendHint(bend,direction,Subtract(Point(target,rig.palmElbowDirection[side]),P(target)));
    bend=Add(bend,Scale(outward,crossBody));
    if(continuity&&!ContinuousElbowBend(pole,bend,direction,body,side,continuity->previous,
        continuity->seconds,bend,continuity->next))return false;
    const HandArmIK::Chain chain={shoulder,upperLength*lengthScale,lowerLength*lengthScale,reach,bend};
    HandArmIK::Result solved;StretchDeltas delta;
    if(!HandArmIK::Solve(chain,wristPosition,bend,solved))return false;
    if(lengthScale==1){
        if(!Build(source,shoulder,solved,delta.rigid))return false;
        delta.scaled=delta.rigid;
        if(!Normalize(Subtract(solved.elbow,shoulder),delta.axes[0])
            ||!Normalize(Subtract(solved.wrist,solved.elbow),delta.axes[1]))return false;
    }else if(!BuildStretch(source,shoulder,solved,delta))return false;
    float staged[4][12];
    for(unsigned i=0;i<4;++i){auto posed=HandFingerPose::Multiply(i<2?delta.rigid.lower:delta.rigid.upper,rig.joints[side*4+i]);
        const auto stretched=HandFingerPose::Multiply(i<2?delta.scaled.lower:delta.scaled.upper,rig.joints[side*4+i]);
        for(unsigned r=0;r<3;++r)posed.m[r*4+3]=stretched.m[r*4+3];
        if(!HandFingerPose::Rigid(posed))return false;memcpy(staged[i],posed.m,48);}
    for(unsigned i=0;i<2;++i){stretchFactors[side][i]=delta.factors[i];stretchAxes[side][i]=delta.axes[i];}
    if(HandArmFamily::Get(family).clavicles[side]!=HandArmFamily::Missing){
        if(!clavicleReference||!clavicle)return false;
        auto root=HandFingerPose::Multiply(body,clavicleBody[side]);
        for(unsigned r=0;r<3;++r)root.m[r*4+3]=clavicle[r];
        const Vector start={clavicle[0],clavicle[1],clavicle[2]};
        Vector oldPole,newPole;Affine turn;
        if(!StablePole(pole,Subtract(restShoulder,start),body,oldPole)
            ||!StablePole(oldPole,Subtract(shoulder,start),body,newPole)
            ||!SegmentDelta(start,restShoulder,oldPole,start,shoulder,newPole,turn))return false;
        clavicleTargets[side]=HandFingerPose::Multiply(turn,root);
        if(!HandFingerPose::Rigid(clavicleTargets[side]))return false;
    }
    memcpy(out,staged,sizeof(staged));if(adjusted)*adjusted=changed;return true;
}
inline bool OpenDominantCuff(unsigned side){
#if defined(METRO_ARTICULATED_HANDS)
    return side==1&&family==HandArmFamily::Kind::Normal&&VRPose::IsNativePrimaryEmptyForFreeHand();
#else
    return false;
#endif
}
inline bool Skin(const float targets[8][12],const float parent[12],bool sleeve,bool left,unsigned sides,float palette[964]){
    const auto* bindings=Bindings();if(!bindings)return false;const auto p=A(parent);if(!HandFingerPose::Rigid(p)||!sides||(sides&~3u))return false;
    float inverse[12];if(!NativeVisualReplay::MountInverse(parent,inverse))return false;
    HandArmSkinning::Channel channels[8]{};unsigned count=0;
    for(unsigned side=0;side<2;++side){
        if(!(sides&(1u<<side))||(!sleeve&&side!=(left?0u:1u)))continue;
        const bool followOpenPalm=OpenDominantCuff(side);
        for(unsigned i=0;i<(sleeve?4u:2u);++i){const unsigned joint=side*4+i,segment=i<2?1:0;auto& c=channels[count++];c.baseRow=sleeve?joint*3:((left?45:99)+i*3);memcpy(c.inverseBind,bindings->inverseBind[joint].m,48);
            // The distal cuff and the open palm use the same rigid skinning.
            // Length fitting still applies to the other forearm deformers.
            Affine stretched=A(targets[joint]);
            if(!(i==1&&followOpenPalm)
                &&!StretchAtPivot(stretched,stretchAxes[side][segment],stretchFactors[side][segment],stretched))return false;
            NativeVisualReplay::MountMultiply(inverse,stretched.m,c.targetGlobal);}
    }
    return count&&HandArmSkinning::ApplyAffine(channels,count,palette,964);
}
inline bool SkinCombined(const float targets[8][12],const float parent[12],unsigned side,float palette[964]){
    if(side>1||family==HandArmFamily::Kind::Normal)return false;
    const auto* bindings=Bindings();float inverse[12];
    if(!bindings||!HandFingerPose::Rigid(A(parent))||!NativeVisualReplay::MountInverse(parent,inverse))return false;
    const auto& layout=HandArmFamily::Get(family);
    HandArmSkinning::Channel channels[7]{};unsigned count=0;
    auto append=[&](unsigned row,const Affine& target,const Affine& bindInverse){
        auto& c=channels[count++];c.baseRow=row;memcpy(c.inverseBind,bindInverse.m,48);
        NativeVisualReplay::MountMultiply(inverse,target.m,c.targetGlobal);
    };
    for(unsigned i=0;i<4;++i){const unsigned joint=side*4+i,segment=i<2?1:0;Affine stretched;
        if(!StretchAtPivot(A(targets[joint]),stretchAxes[side][segment],stretchFactors[side][segment],stretched))return false;
        append(layout.twists[side][i],stretched,bindings->inverseBind[joint]);
    }
    for(unsigned segment=0;segment<2;++segment){
        const unsigned row=segment?layout.forearms[side]:layout.upperarms[side];
        if(row==HandArmFamily::Missing)continue;
        const unsigned joint=side*4+(segment?0:2);
        const auto hinge=TargetHinge(side,segment,A(targets[joint]));
        const auto bind=HandFingerPose::Multiply(bindings->jointBind[joint],bindings->hingeFromTwist[side*2+(segment?0:1)]);
        Affine bindInverse,stretched;
        if(!NativeVisualReplay::MountInverse(bind.m,bindInverse.m)
            ||!StretchAtPivot(hinge,stretchAxes[side][segment],stretchFactors[side][segment],stretched))return false;
        append(row,stretched,bindInverse);
    }
    if(layout.clavicles[side]!=HandArmFamily::Missing){Affine bindInverse;
        if(!clavicleReference||!NativeVisualReplay::MountInverse(bindings->clavicleBind[side].m,bindInverse.m))return false;
        append(layout.clavicles[side],clavicleTargets[side],bindInverse);
    }
    return HandArmSkinning::ApplyAffine(channels,count,palette,964);
}
}
