#pragma once
#include "SharedBodyGrab.h"
#include "HealingGeometry.h"

namespace HealingVisual {
// Accepted left grip (including its clearance), unposed with the preferred
// left palm skin and reflected across native model X. Reflect grip X as well
// to keep the syringe rigid/right-handed; +Y still points index -> little.
// Reproduced by Tools/audit_healing_right_grip.py. Normal and late-visible
// named palm binds agree; their palette row indices differ.
inline const float* RightBindFromGrip(){
    static const float m[12]={
        .52925226f,-.30003183f,-.79364507f,.89033791f,
        .79551252f,-.14980078f,.58712835f,-.02331521f,
        -.29504595f,-.94209370f,.15939668f,.01805810f};
    return m;
}
inline bool RightModelGripAtPalm(const float* palette,unsigned floats,unsigned palm,float out[12]){
    const unsigned start=(palm+1)*4;
    if(!out||!palette||floats<start+12||!NativeVisualReplay::MountFinite(palette+start,12))return false;
    float inverse[12];
    if(!NativeVisualReplay::MountInverse(palette+start,inverse))return false;
    NativeVisualReplay::MountMultiply(palette+start,RightBindFromGrip(),out);
    return NativeVisualReplay::MountFinite(out,12);
}
inline bool RightModelGrip(const float* palette,unsigned floats,bool late,float out[12]){
    return RightModelGripAtPalm(palette,floats,late?126u:105u,out);
}
// Same inverse head/eye/world-scale convention as the accepted left grip.
// ControllerPoint undoes scale for geometry bounds; item bases stay native-sized.
inline bool RightControllerGrip(const float controllerModel[12],const float modelGrip[12],float scale,float out[12]){
    if(!out||!std::isfinite(scale)||scale<=0||!NativeVisualReplay::MountFinite(modelGrip,12)
        ||!NativeVisualReplay::MountFinite(controllerModel,12))return false;
    NativeVisualReplay::MountMultiply(controllerModel,modelGrip,out);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)out[r*4+c]*=scale;
    return NativeVisualReplay::MountFinite(out,12);
}
inline EquipmentBody::Point RightTrackingTip(const float pose[12],float scale){
    const auto tip=Tip(pose);
    return {pose[3]+(tip.x-pose[3])/scale,pose[7]+(tip.y-pose[7])/scale,pose[11]+(tip.z-pose[11])/scale};
}
}
