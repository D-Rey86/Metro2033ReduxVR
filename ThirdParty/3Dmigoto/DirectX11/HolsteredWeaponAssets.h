#pragma once

#include "WeaponHolster.h"

namespace HolsteredWeaponAssets {
enum class Model : unsigned {
    Revolver, Kalash, Kalash2012, AKSU, Bastard, Duplet, Shambler, Bigun,
    VSV, Tikhar, Helsing, Hellbreath, Flamethrower, Abzats, Preved, RPK, Saiga, Count
};
constexpr bool AllowsOriginalLeftHandOrientation(Model model)
{
    return model == Model::Kalash || model == Model::Kalash2012
        || model == Model::AKSU || model == Model::VSV;
}
struct Part { unsigned vertices=0, indices=0; };
struct Visual {
    const wchar_t* folder;
    EquipmentBody::Point grip;
    Part parts[2];
};

// Grip landmarks in the original packed meshes. The render transform puts the
// actual handle at the same point as the input target, at native model scale.
constexpr Visual Models[] = {
    {L"revolver",     {0,-.104f,.024f},   {{2883,8523}}},
    {L"kalash",       {0,-.086f,-.213f},  {{7179,19221}}},
    {L"kalash2012",   {0,-.082f,.026f},   {{4696,14562},{1504,2796}}},
    {L"aksu",         {0,-.090f,-.222f},  {{7104,19161}}},
    {L"bastard",      {0,-.103f,-.067f},  {{5699,16251}}},
    {L"duplet",       {0,-.073f,.058f},   {{5949,18936}}},
    {L"shambler",     {0,-.096f,.031f},   {{5303,14340}}},
    {L"bigun",        {0,-.147f,-.263f},  {{10091,29190}}},
    {L"vsv",          {0,-.074f,-.048f},  {{4688,13329}}},
    {L"tikhar",       {0,-.125f,.004f},   {{7306,23202}}},
    {L"helsing",      {0,-.085f,-.084f},  {{4464,13626}}},
    {L"hellbreath",   {0,-.095f,.038f},   {{4467,15219},{1158,3204}}},
    {L"flame",        {0,-.100f,-.223f},  {{15519,48546}}},
    {L"abzats",       {0,-.092f,-.262f},  {{5093,12384},{2116,8760}}},
    {L"preved",       {0,-.109f,-.222f},  {{4103,14685}}},
    {L"rpk",          {0,-.081f,-.211f},  {{6245,18885},{1720,2418}}},
    {L"saiga",        {0,-.096f,-.226f},  {{4356,13032}}},
};
static_assert(sizeof(Models)/sizeof(Models[0])==static_cast<unsigned>(Model::Count));

inline EquipmentBody::Point BackpackGrip(Model model){
    auto point=WeaponHolster::BackpackGrip;
    // These three receivers have side profiles that cross the pack shell at
    // the standard mount. The extra clearance is measured from the packed meshes.
    if(model==Model::Kalash||model==Model::AKSU||model==Model::RPK)point.x=-.36f;
    return point;
}

inline bool AtBackpackWeapon(Model model,EquipmentBody::Point point,float margin=.055f){
    // Packed POSITION min/max for the same rigid parts drawn on the backpack.
    static constexpr int bounds[][6]={
        {-67,-352,-31,65,103,809}, {-60,-552,-1362,114,160,1298},
        {-77,-333,-934,76,220,1090}, {-68,-552,-1353,114,160,747},
        {-456,-363,-267,110,91,1339}, {-123,-348,-712,115,130,1600},
        {-138,-377,-732,137,257,1746}, {-209,-652,-1795,179,371,1306},
        {-54,-374,-992,140,192,1412}, {-131,-483,-821,92,69,2179},
        {-139,-248,-966,133,303,1442}, {-122,-360,-565,114,267,1232},
        {-565,-457,-857,363,361,3025}, {-420,-377,-845,270,339,2462},
        {-177,-459,-1423,333,214,2540}, {-60,-552,-1239,114,160,1682},
        {-64,-366,-1353,114,140,1388},
    };
    static_assert(sizeof(bounds)/sizeof(bounds[0])==static_cast<unsigned>(Model::Count));
    const auto index=static_cast<unsigned>(model);
    if(index>=static_cast<unsigned>(Model::Count)||!EquipmentBody::Finite(point))return false;
    const auto seat=BackpackGrip(model),grip=Models[index].grip;
    const float side=seat.x<0?-1.f:1.f;
    const float native[]={grip.x-side*(point.z-seat.z),grip.y+side*(point.x-seat.x),grip.z-(point.y-seat.y)};
    constexpr float unit=3.f/8192.f;
    float distance=0.f;
    for(unsigned axis=0;axis<3;++axis){
        const auto edge=(std::max)(bounds[index][axis]*unit-native[axis],native[axis]-bounds[index][axis+3]*unit);
        const auto gap=(std::max)(edge,0.f);
        distance+=gap*gap;
    }
    return distance<=margin*margin;
}

inline void Mount(float side,EquipmentBody::Point point,EquipmentBody::Point grip,float out[12]){
    // Muzzle down, receiver outboard. Keep the trigger grip at the same point
    // in the gesture and render paths as the backpack rolls with the wrist.
    const float pose[12]={0,side,0,point.x-side*grip.y,
         0,0,-1,point.y+grip.z,-side,0,0,point.z+side*grip.x};
    for(unsigned i=0;i<12;++i)out[i]=pose[i];
}
}
