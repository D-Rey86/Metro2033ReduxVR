#pragma once
#include "BodyThrowableDisplay.h"
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
namespace BodyThrowableGeometry {
// Proposed compact belt layout, separate from the accepted five-item layout.
// Metres in the existing inferred torso frame. Headset reach acceptance pending.
inline EquipmentBody::Point Anchor(unsigned slot){
    static const EquipmentBody::Point p[4]={{-.22f,-.54f,.13f},{.13f,-.54f,.13f},
        {.235f,-.54f,.13f},{.34f,-.54f,.13f}};
    return p[slot];
}
// Original packed bounds centres, native position scale 3/8192. Items authored
// along +Z hang vertically; rotate +Z to +Y with a proper (non-mirrored) basis.
// Holders use their original +Y orientation. No native skeleton animation.
inline void MeshToMount(unsigned mesh,float out[12]){
    static const float centres[6][3]={{-.5f,-9.5f,-.5f},{-.5f,-.5f,169.5f},{177.5f,-.5f,173.5f},
        {-.5f,-.5f,174.f},{-9.f,-37.5f,26.f},{-2.f,-309.5f,58.5f}};
    constexpr float unit=3.f/8192.f;
    const float item[12]={1,0,0,0,0,0,1,0,0,-1,0,0};
    // Knife's original +Z end is the single-point blade tip (packed Z=334),
    // while its broad handle ends at Z=-335. Store tip down, handle up.
    const float knife[12]={1,0,0,0,0,0,-1,0,0,1,0,0};
    const float holder[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    std::memcpy(out,mesh==0?knife:(mesh<4?item:holder),12*sizeof(float));
    for(unsigned r=0;r<3;++r)out[r*4+3]=-unit*(out[r*4]*centres[mesh][0]
        +out[r*4+1]*centres[mesh][1]+out[r*4+2]*centres[mesh][2]);
}
inline float HolderBacking(unsigned slot){
    // Original holder Z half-depth + rotated item's Y half-depth, plus 2mm.
    // Mount +Z is away from the viewer on the body front. This guarantees the
    // opaque holder cannot cover the representative item's front face.
    return ((slot?92.5f:75.f)+(slot?71.5f:56.5f))*(3.f/8192.f)+.002f;
}
// Contextual proximity is presentation only; it does not consume stock or
// claim a grab. Hysteresis keeps labels stable at the edge of the approach.
inline bool Near(EquipmentBody::Point palm,EquipmentBody::Point holder,bool previous){
    if(!EquipmentBody::Finite(palm)||!EquipmentBody::Finite(holder))return false;
    const float x=palm.x-holder.x,y=palm.y-holder.y,z=palm.z-holder.z;
    const float radius=previous?.19f:.16f;return x*x+y*y+z*z<=radius*radius;
}
}
