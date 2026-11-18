#pragma once
#include "WeaponHolster.h"

namespace ManualReloadShoulder {
// Restore the original waist supply, visual and placement controls together.
constexpr bool UseWaistPouch = false;

inline EquipmentBody::Point Center(bool leftHanded){
    auto center = WeaponHolster::Shoulder{}.centre;
    if(!leftHanded)center.x = -center.x;
    return center;
}

inline bool Contains(const EquipmentBody::Frame& body, EquipmentBody::Point supportHand,
    bool leftHanded){
    if(!body.valid)return false;
    auto local = body.ToLocal(supportHand);
    if(!leftHanded)local.x = -local.x;
    const WeaponHolster::Shoulder shoulder;
    return local.z < 0.f && local.x >= shoulder.centre.x * .5f
        && shoulder.Contains(local, shoulder.radius);
}
}
