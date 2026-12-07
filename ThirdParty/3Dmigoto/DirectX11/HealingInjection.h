#pragma once
#include <cmath>

namespace HealingInjection {
struct Calls {
    void (*heal)(void*,float,float);
    void (*consumeEvent)(void*);
};
// The VR injector replaces selection/animation. The native callbacks still own
// health restoration and inventory changes. Never replay a fabricated anim event.
inline unsigned Apply(void* player,void* medkit,unsigned bits,unsigned& selected,
    float duration,float strength,bool allowed,const Calls& calls,bool replaceIdleSelection=false)
{
    if(!allowed||!player||!medkit||!bits||(bits&~31u)
        ||(selected!=255&&!(replaceIdleSelection&&selected<5))
        ||!std::isfinite(duration)||!std::isfinite(strength)||duration<=0||strength<=0
        ||!calls.heal||!calls.consumeEvent)return 0;
    unsigned slot=0;while(!(bits&(1u<<slot)))++slot;
    selected=slot;
    calls.heal(player,duration,strength);
    calls.consumeEvent(medkit);
    return 1u<<slot;
}
inline bool Consumed(unsigned before,unsigned after,unsigned selectedBit)
{
    return selectedBit&&!(selectedBit&(selectedBit-1))&&(before&selectedBit)
        &&!(before&~31u)&&after==(before&~selectedBit);
}
}
