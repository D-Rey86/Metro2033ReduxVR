#include "HealingInjection.h"
// RVAs measured in the supported retail build. See animation-investigation.
static bool HealingNativeCodeMatches(const BYTE* base)
{
    if(!base)return false;
    {static const BYTE bytes[]={0x40,0x53,0x48,0x83,0xEC,0x40,0x0F,0x29,0x74,0x24,0x30,0x0F,0x57,0xC0,0x0F,0x29,0x7C,0x24,0x20,0x48,0x8B};if(memcmp(base+0x1F66F0,bytes,sizeof(bytes)))return false;}
    {static const BYTE bytes[]={0x40,0x53,0x48,0x83,0xEC,0x30,0x48,0x8B,0xD9,0x48,0x85,0xC9,0x74,0x24,0x48,0x81,0xC1,0xA0,0x00,0x00,0x00,0x48};if(memcmp(base+0x346ED0,bytes,sizeof(bytes)))return false;}
    {static const BYTE bytes[]={0x4C,0x8B,0xD1,0x85,0xD2,0x74,0x39,0x0F,0xB7,0x81,0xA0,0x06,0x00,0x00,0xFF,0xC8,0x69,0xC0,0xE0,0x01,0x00,0x00};if(memcmp(base+0x4FCDB0,bytes,sizeof(bytes)))return false;}
    {static const BYTE bytes[]={0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x6C,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};if(memcmp(base+0x63CB30,bytes,sizeof(bytes)))return false;}
    {static const BYTE bytes[]={0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8D,0x6C,0x24,0xC9,0x48,0x81,0xEC,0xB0,0x00,0x00,0x00};if(memcmp(base+0x6A5CB0,bytes,sizeof(bytes)))return false;}
    return true;
}
static bool HealingPlayNativeCue(void* player)
{
    const BYTE* base=sHealingNativeBase;
    __try {
        HealingCrashMark(31);
        void* manager=*(void**)(base+0xD01DF8);
        if(!manager||(*(const BYTE***)manager)[0x50/8]!=base+0x8681E0)return false;
        void* strings=*(void**)(base+0xD01C10);if(!strings)return false;
        // This helper resolves a sample relative to content\sounds, not a schema.
        // The 2033 schema prefix requests a nonexistent file and crashes the loader.
        static const char cue[]="interface\\medkit\\medkit_use_1";
        HealingCrashMark(32,(unsigned long long)strings);
        BYTE* name=((BYTE*(*)(void*,const char*,unsigned,unsigned))(base+0x63CB30))(
            strings,cue,unsigned(sizeof(cue)-1),0);
        HealingCrashMark(33,(unsigned long long)name);
        if(!name)return false;
        ((void(*)(void*,BYTE**,unsigned,const char*))(base+0x6A5CB0))(
            player,&name,0,"VR physical injection");
        HealingCrashMark(34);
        // Interned-string callers release exactly this reference after playback.
        InterlockedDecrement((volatile LONG*)(name+8));
        HealingCrashMark(35);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){HealingCrashMark(98,GetExceptionCode());return false;}
}
static void HealingNativeHeal(void* player,float duration,float strength)
{
    HealingCrashMark(20,(unsigned long long)player);
    ((void(*)(void*,float,float))(sHealingNativeBase+0x1F66F0))(player,duration,strength);
    HealingCrashMark(21);
}
static void HealingNativeConsume(void* medkit)
{
    HealingCrashMark(22,(unsigned long long)medkit);
    ((void(*)(void*))(sHealingNativeBase+0x346ED0))(medkit);
    HealingCrashMark(23);
}
static unsigned HealingInvokeWithoutAnimation(void* player,unsigned bits)
{
    const BYTE* base=sHealingNativeBase;
    __try {
        HealingCrashMark(10);
        if(!HealingNativeCodeMatches(base)){HealingCrashMark(11);return 0;}
        BYTE* p=(BYTE*)player;BYTE* equipment=*(BYTE**)(p+0xB70);
        const BYTE* const* evt=*(const BYTE* const**)equipment;
        const BYTE* const* pvt=*(const BYTE* const**)player;
        BYTE* medkit=*(BYTE**)(equipment+0x70)-0x430;
        const BYTE* const* mvt=*(const BYTE* const**)medkit;
        if(evt[0x1C0/8]!=base+0x4FCDB0||pvt[0x11C0/8]!=base+0x1F66F0
            ||pvt[0x1178/8]!=base+0x1CED78||mvt[0x2E8/8]!=base+0x346F70
            ||mvt[0xEA8/8]!=base+0x346A30)return 0;
        BYTE* ref=*(BYTE**)(medkit+0x118);
        BYTE* descriptor=*(BYTE**)(medkit+0x1B8);
        if(!ref||*(BYTE**)ref!=p+0xA0||!descriptor||!(*(float*)(p+0x308)>0))return 0;
        descriptor-=0xA8;
        unsigned& selected=*(unsigned*)(medkit+0x484);
        bool replaceIdleSelection=false;
        if(selected!=255){
#if defined(METRO_WEAPON_HOLSTER)
            // A loaded Prologue checkpoint may contain a valid index in this
            // field with no native medkit action. Normal native use assigns a
            // new index regardless of the old one. Only do so with a settled
            // primary (or deliberately empty hands) and no pending action.
            WeaponNativeSnapshot current{};
            if(selected>=5||!ReadWeaponNative(player,&current,base)||!current.quiet
                ||current.kind!=current.pendingKind||current.state!=current.pendingState
                ||!(WeaponHolster::EmptyPrimary(current.kind,current.state)
                    ||(WeaponHolster::PrimaryWeapon(current.kind)&&current.state==1)))return 0;
            replaceIdleSelection=true;
#else
            return 0;
#endif
        }
        HealingCrashMark(12,(unsigned long long)equipment,(unsigned long long)medkit,(unsigned long long)descriptor);
        const bool allowed=((int(*)(void*,int))(base+0x4FCDB0))(equipment,1)!=0;
        HealingCrashMark(13,allowed,selected,bits);
        const HealingInjection::Calls calls={
            HealingNativeHeal,
            HealingNativeConsume};
        return HealingInjection::Apply(player,medkit,bits,selected,
            *(float*)(descriptor+0x408),*(float*)(descriptor+0x40C),allowed,calls,replaceIdleSelection);
    } __except(EXCEPTION_EXECUTE_HANDLER){HealingCrashMark(99,GetExceptionCode());return 0;}
}
