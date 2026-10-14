#pragma once
#include "NativeArmCore.h"
// Experimental explicit linear pronation policy on the measured lower deformers.
// No palm/upper-arm target changes. Caller owns continuity and reset epochs.
namespace ArmForearmTwist06 {
using namespace ArmGeometryCore06;
inline bool ApplySide(unsigned side,float targets[4][12],const float wrist[12],const double* previous,double* angle,bool* held){
    if(side>1||!targets||!wrist||!angle||!held)return false;
    const auto* bindings=Bindings();if(!bindings)return false;float staged[4][12];memcpy(staged,targets,sizeof(staged));double next;bool nextHeld=false;
    {
        const unsigned first=0;
        const Affine lower=HandFingerPose::Multiply(A(targets[first]),A(bindings->hingeFromTwist[side*2].m));
        const Affine mappedPalm=HandFingerPose::Multiply(lower,Rig().palmFromLower[side]);
        const Affine desired=A(wrist);
        if(!HandFingerPose::Rigid(lower)||!HandFingerPose::Rigid(desired)
            ||Length(Subtract(P(mappedPalm),P(desired)))>2e-5)return false;
        const Vector limb=Subtract(P(desired),P(lower));Vector axis;
        const double length=Length(limb);if(!Normalize(limb,axis))return false;
        float inverse[12];if(!NativeVisualReplay::MountInverse(mappedPalm.m,inverse))return false;
        const Affine residual=HandFingerPose::Multiply(desired,A(inverse));double wrapped;
        if(!HandArmRetarget::Twist(residual,axis,wrapped)){
            if(!previous||!std::isfinite(*previous))return false;
            next=*previous;nextHeld=true;
        }else{
            next=wrapped;
            if(previous&&!UnwrapNear(wrapped,*previous,next))return false;
        }
        for(unsigned i=0;i<2;++i){
            const auto joint=A(targets[first+i]);if(!HandFingerPose::Rigid(joint))return false;
            double amount=Dot(Subtract(P(joint),P(lower)),axis)/length;
            if(!std::isfinite(amount)||amount < -1e-5 || amount > 1+1e-5)return false;
            if(amount<0)amount=0;if(amount>1)amount=1;
            Affine turn;if(!TwistAtPivot(axis,P(joint),next*amount,turn))return false;
            const Affine posed=HandFingerPose::Multiply(turn,joint);
            if(!HandFingerPose::Rigid(posed))return false;
            memcpy(staged[first+i],posed.m,sizeof(posed.m));
        }
    }
    memcpy(targets,staged,sizeof(staged));*angle=next;*held=nextHeld;return true;
}
}
