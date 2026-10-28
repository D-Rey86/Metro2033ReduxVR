#pragma once
#include <cstdint>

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
}
