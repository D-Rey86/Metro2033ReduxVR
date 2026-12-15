#pragma once
#include "ControllerGripPose.h"

// The opening and late outfits pin the wrist to the controller before the
// authored hand basis is applied. Their saved axes are Y, Z, X in game space.
namespace WristCalibration {
inline void Local(const float p[3],const float angles[3],float out[12]) {
    const float cp=std::cos(angles[0]),sp=std::sin(angles[0]);
    const float cr=std::cos(angles[1]),sr=std::sin(angles[1]);
    const float ct=std::cos(angles[2]),st=std::sin(angles[2]);
    const float m[12]={cp*cr,-cp*sr*ct+sp*st,cp*sr*st+sp*ct,p[0],
        sr,cr*ct,-cr*st,p[1],-sp*cr,sp*sr*ct+cp*st,-sp*sr*st+cp*ct,p[2]};
    std::memcpy(out,m,sizeof(m));
}
inline bool Match(const float controller[12],const float frozen[12],
    float position[3],float rotation[3]) {
    float inverse[12],local[12],target[12];
    if(!ControllerGripPose::Rigid(controller)||!ControllerGripPose::Rigid(frozen)
        ||!NativeVisualReplay::MountInverse(controller,inverse))return false;
    Local(position,rotation,local);
    NativeVisualReplay::MountMultiply(frozen,local,target);
    NativeVisualReplay::MountMultiply(inverse,target,local);
    if(!ControllerGripPose::Rigid(local))return false;
    const float angles[3]={std::atan2(-local[8],local[0]),
        std::atan2(local[4],std::hypot(local[0],local[8])),std::atan2(-local[6],local[5])};
    // Use the same limits as the game's two wrist calibration loaders.
    for(unsigned i=0;i<3;++i)
        if(std::fabs(angles[i])>1.5f||std::fabs(local[i*4+3])>.75f)return false;
    for(unsigned i=0;i<3;++i){position[i]=local[i*4+3];rotation[i]=angles[i];}
    return true;
}
}
