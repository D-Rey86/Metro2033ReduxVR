#pragma once
#include "ArmEquipmentMount.h"

namespace ArmEquipment {
inline Placement DefaultKnifePlacement(){
    // Dustin's saved forearm calibration, accepted 2026-10-19. Keep the
    // measured local chart for both saved placements and Reset Placement.
    Placement p;p.segment=Forearm;
    p.local={{0.18971096f,0.975465477f,-0.111701459f,-0.109567642f,
        -0.933365524f,0.143866479f,-0.328837723f,0.0350923017f,
        -0.304698944f,0.166641593f,0.937754631f,-0.0921561718f}};
    return p;
}
}
