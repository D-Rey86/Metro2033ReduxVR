#pragma once
#include "NativeVisualMount.h"

// A canvas sleeve around the measured Kalash magazine. The mount is the
// magazine's palm contact, shared by BODY calibration, rendering and pickup.
namespace ReloadPouchGeometry {
constexpr unsigned VertexCount=258,IndexCount=1728;
constexpr float HalfWidth=188*3.f/8192,HalfDepth=57*3.f/8192,Bottom=-238*3.f/8192,Mouth=96*3.f/8192;
inline void Magazine(float scale,float out[12]){
    // Turn the broad side across the waist; keep the measured grasp at origin.
    const float m[12]={0,0,scale,-.035f*scale,0,scale,0,.11f*scale,-scale,0,0,0};
    std::memcpy(out,m,sizeof(m));
}
}
