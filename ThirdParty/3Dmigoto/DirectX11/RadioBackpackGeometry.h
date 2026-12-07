#pragma once
#include "EquipmentBodyFrame.h"

namespace RadioBackpackGeometry {
using EquipmentBody::Point;

// The Blender source and game both use metres, with the outer panel at -Z.
constexpr Point TopGrip{0.f,.109296391f,-.072f};
// Centre of the right descending section of the native handle mesh.
constexpr Point RightSupportGrip{.093f,.071f,-.072f};
constexpr Point Journal{0.f,-.071f,-.223258870f};
constexpr Point Filter{0.f,-.224f,-.350144127f};
constexpr float FilterRadius=.08695f;
constexpr float FilterHalfDepth=.05181884765625f;
constexpr Point Mask{-.213f,-.222f,-.263112446f};
constexpr Point Charger{.199f,-.140f,-.151696704f};
constexpr Point Grenade{-.100f,-.390f,-.272708197f};
constexpr Point Sticky{0.f,-.414f,-.299994012f};
constexpr Point Incendiary{.100f,-.390f,-.272641464f};
constexpr Point Unassigned{0.f,-.220f,-.270f};
constexpr float MaskSideDegrees=-12.f;
constexpr float ChargerSideDegrees=-104.f;

// Approved Blender mounts converted to each native item's attachment space.
constexpr float MaskPose[12]={.135039046f,.660968244f,.738163531f,-.235651493f,
    .554826140f,.566797435f,-.609022617f,-.296503246f,-.820933878f,.491794288f,-.290182650f,-.306708217f};
constexpr float ChargerPose[12]={-.411141932f,-.529919207f,.741719663f,Charger.x,
    -.256909937f,.848048151f,.463477790f,Charger.y,-.874619782f,0,-.484809548f,Charger.z};
constexpr float FilterPose[12]={-1,0,0,Filter.x,0,.874619722f,.484809607f,Filter.y,
    0,.484809607f,-.874619722f,Filter.z};
constexpr float GrenadePose[12]={1,0,0,Grenade.x,0,1,0,Grenade.y,0,0,1,Grenade.z};
constexpr float StickyPose[12]={1,0,0,Sticky.x,0,1,0,Sticky.y,0,0,1,Sticky.z};
constexpr float IncendiaryPose[12]={1,0,0,Incendiary.x,0,1,0,Incendiary.y,0,0,1,Incendiary.z};
}
