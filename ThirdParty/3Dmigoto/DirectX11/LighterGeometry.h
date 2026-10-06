#pragma once
#include "EquipmentBodyFrame.h"
namespace LighterVisual {
inline EquipmentBody::Point Anchor(){return {0.f,-.25f,.10f};}
// Closed native HUD mesh: packed bounds [-198,-75,-210]..[-109,45,256],
// native VS scale 3/8192. Centre and rotate authored +Z cap axis to body +Y.
inline const float* MeshToMount(){
    static const float m[12]={1,0,0,153.5f*3/8192,0,0,1,-23.f*3/8192,0,-1,0,-15.f*3/8192};return m;
}
}
