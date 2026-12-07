#pragma once
#include "WeaponHolster.h"

namespace ManualReloadShoulder {
// Restore the original waist supply, visual and placement controls together.
constexpr bool UseWaistPouch = true;

inline EquipmentBody::Point Center(bool leftHanded){
    auto center = WeaponHolster::Shoulder{}.centre;
    if(!leftHanded)center.x = -center.x;
    return center;
}

inline bool ContainsLocal(EquipmentBody::Point local, int side){
    local.x *= side;
    const WeaponHolster::Shoulder shoulder;
    return local.z < 0.f && local.x >= shoulder.centre.x * .5f
        && shoulder.Contains(local, shoulder.radius);
}

inline bool Contains(const EquipmentBody::Frame& body, EquipmentBody::Point supportHand,
    bool leftHanded){
    return body.valid && ContainsLocal(body.ToLocal(supportHand), leftHanded ? 1 : -1);
}
}
