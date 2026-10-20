#pragma once
#include "BodyThrowableHeldGeometry.h"
#include "NativeVisualMount.h"
namespace MeleeKnifeGeometry {
constexpr float Unit=3.f/8192.f;
// Native wpn_knife.model, rigid knife_lowsg (66 vertices / 180 indices).
// Keep the authored blade axes. Align the measured handle AABB centre to the
// existing closed knife grip; neither a controller offset nor an outfit pose.
inline void ReferenceFromItem(unsigned hand,float out[12]){
    const float offset[12]={1,0,0,0,0,1,0,-13.5f*Unit,0,0,1,126.5f*Unit};
    NativeVisualReplay::MountMultiply(BodyThrowableHeldGeometry::ReferenceFromItem(hand,0),offset,out);
}
inline void MeshToMount(float out[12]){
    const float m[12]={1,0,0,.5f*Unit,0,0,-1,-.5f*Unit,0,1,0,.5f*Unit};
    std::memcpy(out,m,sizeof(m));
}
inline const float* PickupBounds(){
    // Handle vertices through packed Z=-116, transformed by MeshToMount.
    static const float b[6]={-9.5f*Unit,115.5f*Unit,-60.5f*Unit,
        9.5f*Unit,483.5f*Unit,69.5f*Unit};return b;
}
inline void BladePoints(float base[3],float tip[3]){
    base[0]=-.5f*Unit;base[1]=-.5f*Unit;base[2]=-58.f*Unit;
    tip[0]=-Unit;tip[1]=32.f*Unit;tip[2]=483.f*Unit;
}
}
