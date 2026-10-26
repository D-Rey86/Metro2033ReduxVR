// Equipment cache type 7, confirmed by native count/pickup/consumption paths
// and live inventory transitions 0x1f (five) -> 0x1b (four).
#include "NextGenNativeHealing.h"
static const BYTE* const sHealingNativeBase=(const BYTE*)GetModuleHandleA(NULL);
static bool ReadHealingInventory(void* player,unsigned* bits)
{
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(NativeGameBuild::ExperimentalNextGen())return NextGenNativeHealing::ReadInventory(player,bits);
#endif
    const BYTE* const base=sHealingNativeBase;
    if(!player||!bits||!base)return false;
    __try {
        const BYTE* equipment=*(const BYTE**)((const BYTE*)player+0xB70);
        if(!equipment||!*(const unsigned*)(equipment+0xE8))return false;
        const BYTE* const* vt=*(const BYTE* const**)equipment;
        if(!vt||vt[0xC8/8]!=base+0x4F70D0)return false;
        const BYTE* item=*(const BYTE**)(equipment+0x70);
        if(!item)return false;
        vt=*(const BYTE* const**)item;
        if(!vt||vt[0x448/8]!=base+0x1D6440)return false;
        const unsigned value=*(const unsigned*)(item-0x430+0x478);
        if(value&~31u)return false;
        *bits=value;return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
