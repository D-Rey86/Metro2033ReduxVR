#pragma once
#include <cstdint>
#include <cstring>

// Exact native compact palettes, expressed in the detachable shell's chart.
// No packed vertex is decoded/repacked and no receiver triangle is replayed
// visibly. The first four palette words and instance material row keep their
// native bytes. Snapshots belong to the carried/dropped unit, not the gun HUD.
namespace ReloadMagazineAppearance {
constexpr unsigned PaletteFloats=964;
struct Snapshot {
    std::uint64_t lifetime=0;
    std::uintptr_t asset=0;
    unsigned mask=0;
    float palette[3][PaletteFloats]={};
    float material[3][4]={};
};
inline unsigned Slot(unsigned indices){return indices==19221?0:indices==7560?1:indices==810?2:3;}
// Native HUD-return visual controls sampled on the actual Kalash draw. Each
// count owns its authored cartridge/follower pose in the rigid shell's chart;
// no interpolation, guessed bullet spacing or mutation of the active gun.
struct FreshPoses {float bones[31][47][12]={};}; // global bones 2..48
inline bool ApplyFresh(const FreshPoses& poses,unsigned amount,Snapshot& out){
    if(amount>30||out.mask!=7)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4+2*12,poses.bones[amount][45],2*12*sizeof(float));
    for(unsigned part=1;part<3;++part)std::memcpy(out.palette[part]+4,poses.bones[amount],45*12*sizeof(float));
    return true;
}
}
