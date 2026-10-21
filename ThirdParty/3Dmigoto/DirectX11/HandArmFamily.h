#pragma once
#include <cstdint>

// Compact rows and triangle complements audited from each native outfit.
// All four assets use the same 56-bone authored skeleton. This describes
// routing only; geometry, clothing materials and bind data remain native.
namespace HandArmFamily {
enum class Kind : unsigned { Normal, Armory, Late, Opening };
constexpr unsigned Missing=~0u;
struct Range { unsigned start,count,side; };
struct Layout {
    unsigned indices;
    uint64_t geometry;
    unsigned twists[2][4],palms[2],forearms[2],upperarms[2],clavicles[2];
    Range sleeves[3];
    unsigned sleeveRanges;
};
inline const Layout& Get(Kind kind){
    static const Layout layouts[]={
        {12132,0x2C4CE141EDE7FAC7ull,{{45,48,Missing,Missing},{99,102,Missing,Missing}},
         {51,105},{Missing,Missing},{Missing,Missing},{Missing,Missing},{},0},
        {21762,0xC6FF578B96246D37ull,{{45,48,54,57},{105,108,114,117}},
         {51,111},{Missing,Missing},{Missing,Missing},{Missing,Missing},
         {{8010,660,1},{16002,2310,0},{18984,1650,1}},3},
        {17784,0x17EBD84F84E8390Full,{{51,54,63,66},{120,123,132,135}},
         {57,126},{48,117},{60,129},{0,69},{{0,3285,1},{6129,3285,0}},2},
        {21252,0x25D0965A8E14E2FAull,{{48,51,57,60},{111,114,120,123}},
         {54,117},{45,108},{Missing,Missing},{Missing,Missing},
         {{0,3453,1},{17088,3654,0}},2}
    };
    return layouts[static_cast<unsigned>(kind)];
}
}
