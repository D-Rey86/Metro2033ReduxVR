#pragma once
// Exact distal wick-end centres from the installed native grenade meshes.
// Shared by the existing fuse visual and the physical lighter contact.
namespace ThrowableFuseGeometry {
constexpr float Unit=3.f/8192.f;
inline const float* PackedTip(unsigned item){
    static const float tips[3][3]={{10.f/3.f,-50.f/3.f,651},{180.5f,-14,655},{3,-14,656}};
    return item>=1&&item<=3?tips[item-1]:nullptr;
}
inline bool Tip(unsigned item,float out[3]){
    const float* tip=PackedTip(item);if(!out||!tip)return false;
    for(unsigned r=0;r<3;++r)out[r]=tip[r]*Unit;
    return true;
}
// Exact bounds of the separate 128-vertex wick component in each native mesh.
// Contact covers its complete length; the body/cap components are excluded.
inline const float* WickBounds(unsigned item){
    static const float bounds[3][6]={{-13*Unit,-24*Unit,314*Unit,18*Unit,14*Unit,651*Unit},
        {164*Unit,-24*Unit,318*Unit,196*Unit,14*Unit,655*Unit},
        {-13*Unit,-24*Unit,319*Unit,18*Unit,14*Unit,656*Unit}};
    return item>=1&&item<=3?bounds[item-1]:nullptr;
}
}
