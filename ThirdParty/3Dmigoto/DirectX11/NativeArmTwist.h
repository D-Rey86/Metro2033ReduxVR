#pragma once
#include "NativeArmCore.h"
// Experimental explicit linear pronation policy on the measured lower deformers.
// No palm/upper-arm target changes. Caller owns continuity and reset epochs.
namespace ArmForearmTwist06 {
using namespace ArmGeometryCore06;
inline bool ApplySide(unsigned side,float targets[4][12],const float wrist[12],const SleeveTwist* previous,double seconds,SleeveTwist* twist,bool* held){
    if(side>1||!targets||!wrist||!twist||!held)return false;
    const auto* bindings=Bindings();if(!bindings)return false;float staged[4][12];memcpy(staged,targets,sizeof(staged));SleeveTwist next;bool nextHeld=false;
    {
        const unsigned first=0;
        const Affine lower=TargetHinge(side,1,A(targets[first]));
        const Affine mappedPalm=FitAttachment(side,1,lower,HandFingerPose::Multiply(lower,Rig().palmFromLower[side]));
        const Affine desired=A(wrist);
        if(!HandFingerPose::Rigid(lower)||!HandFingerPose::Rigid(desired)
            ||Length(Subtract(P(mappedPalm),P(desired)))>2e-5)return false;
        const Vector limb=Subtract(P(desired),P(lower));Vector axis;
        const double length=Length(limb);if(!Normalize(limb,axis))return false;
        float inverse[12];if(!NativeVisualReplay::MountInverse(mappedPalm.m,inverse))return false;
        const Affine residual=HandFingerPose::Multiply(desired,A(inverse));
        if(!HandArmRetarget::BoundedSleeveTwist(residual,axis,previous,seconds,next,nextHeld))return false;
        next.cuffValid=false;
        for(unsigned i=0;i<2;++i){
            const auto joint=A(targets[first+i]);if(!HandFingerPose::Rigid(joint))return false;
            double amount=Dot(Subtract(P(joint),P(lower)),axis)/length;
            if(!std::isfinite(amount)||amount < -1e-5 || amount > 1+1e-5)return false;
            if(amount<0)amount=0;if(amount>1)amount=1;
            Affine turn;if(!TwistAtPivot(axis,P(joint),next.angle*amount,turn))return false;
            const Affine posed=HandFingerPose::Multiply(turn,joint);
            if(!HandFingerPose::Rigid(posed))return false;
            if(side==1&&i==1&&family==HandArmFamily::Kind::Normal){
                Affine cuff;
                if(OpenDominantCuff(side)){
                    // The normal sleeve and hand share a seam. Split the bend
                    // from the proximal skin to the palm at the calibrated wrist.
                    const auto skin=HandFingerPose::Multiply(A(staged[first]),bindings->inverseBind[side*4]);
                    const auto expected=HandFingerPose::Multiply(skin,bindings->palmBind[side]);
                    float undo[12];
                    if(!NativeVisualReplay::MountInverse(expected.m,undo))return false;
                    const auto q=HandFingerPose::Rotation(HandFingerPose::Multiply(A(undo),desired));
                    const double sign=q.w<0?-1.:1.;
                    const Vector direction={q.x*sign,q.y*sign,q.z*sign};
                    const double sine=Length(direction);
                    // Measured on the normal rig across the full pose sweep.
                    constexpr double cuffShare=.38;
                    Vector rotation=sine>1e-7?Scale(direction,cuffShare*2.*std::atan2(sine,std::fabs(q.w))/sine):Vector{};
                    // Limit the local change when the shortest arc flips at 180 degrees.
                    if(previous&&previous->cuffValid){
                        const Vector change=Subtract(rotation,previous->cuffRotation);
                        const double distance=Length(change),step=SleeveAngularStep(seconds);
                        if(distance>step)rotation=Add(previous->cuffRotation,Scale(change,step/distance));
                    }
                    next.cuffRotation=rotation;
                    next.cuffValid=true;
                    Affine frame=expected;
                    if(Length(rotation)>1e-7){
                        Affine bend;
                        if(!TwistAtPivot(rotation,{},Length(rotation),bend))return false;
                        frame=HandFingerPose::Multiply(expected,bend);
                    }
                    frame.m[3]=desired.m[3];frame.m[7]=desired.m[7];frame.m[11]=desired.m[11];
                    if(!NativeVisualReplay::MountInverse(bindings->palmBind[side].m,undo))return false;
                    cuff=HandFingerPose::Multiply(HandFingerPose::Multiply(frame,A(undo)),bindings->jointBind[side*4+i]);
                }else if(!StretchAtPivot(posed,stretchAxes[side][1],stretchFactors[side][1],cuff))return false;
                memcpy(staged[first+i],cuff.m,sizeof(cuff.m));
                continue;
            }
            memcpy(staged[first+i],posed.m,sizeof(posed.m));
        }
    }
    memcpy(targets,staged,sizeof(staged));*twist=next;*held=nextHeld;return true;
}
}
