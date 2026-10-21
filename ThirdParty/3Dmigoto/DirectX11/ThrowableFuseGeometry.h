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
}
