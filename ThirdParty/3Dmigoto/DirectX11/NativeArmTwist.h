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
        for(unsigned i=0;i<2;++i){
            if(i==1&&OpenDominantCuff(side)){
                // Both native meshes share this cuff ring. Skin it with the
                // actual open palm so it cannot fold across the tracked wrist.
                Affine inversePalm;
                if(!NativeVisualReplay::MountInverse(bindings->palmBind[side].m,inversePalm.m))return false;
                const auto palmSkin=HandFingerPose::Multiply(desired,inversePalm);
                const auto cuff=HandFingerPose::Multiply(palmSkin,bindings->jointBind[side*4+i]);
                if(!HandFingerPose::Rigid(cuff))return false;
                memcpy(staged[i],cuff.m,sizeof(cuff.m));
                continue;
            }
            const auto joint=A(targets[first+i]);if(!HandFingerPose::Rigid(joint))return false;
            double amount=Dot(Subtract(P(joint),P(lower)),axis)/length;
            if(!std::isfinite(amount)||amount < -1e-5 || amount > 1+1e-5)return false;
            if(amount<0)amount=0;if(amount>1)amount=1;
            Affine turn;if(!TwistAtPivot(axis,P(joint),next.angle*amount,turn))return false;
            const Affine posed=HandFingerPose::Multiply(turn,joint);
            if(!HandFingerPose::Rigid(posed))return false;
            memcpy(staged[first+i],posed.m,sizeof(posed.m));
        }
    }
    memcpy(targets,staged,sizeof(staged));*twist=next;*held=nextHeld;return true;
}
}
