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
// ControllerPoint undoes scale for geometry bounds; keep the item in tracking metres too.
inline bool RightControllerGrip(const float controllerModel[12],const float modelGrip[12],float out[12]){
    if(!out||!NativeVisualReplay::MountFinite(modelGrip,12)
        ||!NativeVisualReplay::MountFinite(controllerModel,12))return false;
    NativeVisualReplay::MountMultiply(controllerModel,modelGrip,out);
    return NativeVisualReplay::MountFinite(out,12);
}
}
