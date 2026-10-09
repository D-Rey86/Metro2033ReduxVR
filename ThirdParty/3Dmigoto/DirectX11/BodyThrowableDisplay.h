#pragma once
#include <cstdint>

// Display policy only. Native item identities, inventory and holder contacts
// come from a verified adapter; this header never reads or changes game state.
namespace BodyThrowableDisplay {
enum Slot : unsigned { Knife, Grenade, StickyGrenade, Incendiary, Count };
constexpr unsigned All=(1u<<Count)-1u;
struct Stock {
    std::uint32_t counts[Count]={};
    unsigned known=0;
};
struct View {
    unsigned holders=0,items=0,counters=0;
};
inline View Evaluate(const Stock& stock,unsigned nearHolders,bool gameplayVisible,bool placementCalibration=false){
    View view;
    if(!gameplayVisible)return view;
    view.holders=All;
    // An unknown count is not an empty holder. Never show a guessed zero/item.
    view.counters=stock.known&nearHolders&All;
    for(unsigned i=0;i<Count;++i)
        if((stock.known&(1u<<i))&&stock.counts[i])view.items|=1u<<i;
    // Calibration previews every representative without inventing inventory.
    if(placementCalibration)view.items=All;
    return view;
}
// Exact unsigned count, at most ten digits plus terminator. Rebuild glyphs only
// when stock changes; all frames can reuse the same bounded character buffer.
inline unsigned CountText(std::uint32_t count,char out[11]){
    if(!out)return 0;
    char reversed[10];unsigned size=0;
    do{reversed[size++]=char('0'+count%10);count/=10;}while(count);
    for(unsigned i=0;i<size;++i)out[i]=reversed[size-1-i];
    out[size]=0;return size;
}
}
