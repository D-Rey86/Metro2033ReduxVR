#pragma once
#include "BodyThrowableHeldGeometry.h"
#include "NativeVisualMount.h"
namespace MeleeKnifeGeometry {
constexpr float Unit=3.f/8192.f;
constexpr unsigned VertexCount=1857,IndexCount=5436;
// Selected first-person macheta.model, both opaque LOD0 parts. Authored blade
// direction is -X, thickness Y. Part 1 is the wooden grip: its exact centre is
// (206.5,-.5,5.5). Register that centre to the accepted closed knife grip.
inline void ReferenceFromItem(unsigned hand,float out[12],bool reverse=false){
    const float offset[12]={0,1,0,0,0,0,-1,-4.f*Unit,-1,0,0,33.f*Unit};
    NativeVisualReplay::MountMultiply(BodyThrowableHeldGeometry::ReferenceFromItem(hand,0),offset,out);
    if(reverse){
        // Half turn around the wooden handle centre, about authored Z. Keeping
        // Z preserves the knuckle guard on the finger side in both grips.
        // T(centre) * Rz(pi) * T(-centre), without trigonometric drift.
        const float flip[12]={-1,0,0,413.f*Unit,0,-1,0,-Unit,0,0,1,0};
        float result[12];NativeVisualReplay::MountMultiply(out,flip,result);
        std::memcpy(out,result,sizeof(result));
    }
}
inline const float* HoldingJointCurls(unsigned hand,bool late=false){
    // Object-fitted native finger endpoints. The right thumb needs independent
    // joints to tuck beside the pommel instead of crossing its steel guard.
    static const float curls[3][15]={
        {.55f,.55f,.55f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f},
        {.8f,0.f,.5f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f},
        {.4f,.4f,.4f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f,.9f}};
    return hand<2?curls[late&&hand==0?2:hand]:nullptr;
}
inline const float* HoldingThumbRotation(unsigned hand,bool late){
    // The thicker right Ranger glove needs 5 degrees of thumb-base abduction
    // about its local Y. Measured with both actual blade/guard orientations.
    static const float rotate[12]={.996194698f,0,.087155743f,0,0,1,0,0,-.087155743f,0,.996194698f,0};
    return hand==1&&late?rotate:nullptr;
}
inline void MeshToMount(float out[12]){
    // Preserve the existing stored handle centre (0,299.5,4.5)*Unit, so a
    // saved body/arm mount does not move its handle when the model changes.
    const float m[12]={0,1,0,.5f*Unit,1,0,0,93.f*Unit,0,0,-1,10.f*Unit};
    std::memcpy(out,m,sizeof(m));
}
inline const float* PickupBounds(){
    // Exact wooden-grip bounds, transformed by MeshToMount. Neither the blade
    // nor the large knuckle guard can steal a neighbouring item's pickup.
    static const float b[6]={-25.5f*Unit,151.f*Unit,-43.f*Unit,
        25.5f*Unit,448.f*Unit,52.f*Unit};return b;
}
inline void BladePoints(float base[3],float tip[3]){
    // Last blade-only cross-section before X=0, and the actual blade tip.
    base[0]=-Unit;base[1]=-.5f*Unit;base[2]=-20.f*Unit;
    tip[0]=-821.f*Unit;tip[1]=0;tip[2]=55.f*Unit;
}
inline const float* CollisionBounds(bool blade){
    // Both opaque LOD0 parts clipped at native X=0. The positive-X half
    // includes the wooden grip and guard; it retains ordinary NPC collision.
    // Guard high-Z is rounded outward from the exact edge intersection
    // 1299/22 native packed units. No placement/aim calibration changes.
    static const float bounds[2][6]={{0,-44*Unit,-195*Unit,461*Unit,44*Unit,60*Unit},
        {-821*Unit,-12*Unit,-67*Unit,0,11*Unit,67*Unit}};
    return bounds[blade?1:0];
}
}
