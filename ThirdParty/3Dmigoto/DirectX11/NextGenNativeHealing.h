#pragma once
#include "NativeGameBuild.h"
#include "HealingInjection.h"

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
namespace NextGenNativeHealing {
inline const BYTE* Base(){return reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));}
inline bool CodeMatches(){
    static const bool valid=[](){const BYTE*b=Base();
        const BYTE heal[]={0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x40,0x0F,0x29,0x74,0x24,0x30};
        const BYTE consume[]={0x40,0x53,0x48,0x83,0xEC,0x30,0x48,0x8B,0xD9,0x48,0x85,0xC9,0x74,0x24,0x48,0x81};
        const BYTE gate[]={0x4C,0x8B,0xC9,0x85,0xD2,0x74,0x36,0x0F,0xB7,0x81,0xA0,0x06,0,0,0xFF,0xC8};
        return b&&!memcmp(b+0x1E5310,heal,sizeof(heal))&&!memcmp(b+0x330640,consume,sizeof(consume))
            &&!memcmp(b+0x4EA830,gate,sizeof(gate));
    }();return valid;
}
// Only this audited cache reader uses the Next-Gen player. Other equipment
// retains its existing build-specific guards and cannot inherit this resolver.
inline bool ReadInventory(void*player,unsigned*bits){
    if(!player||!bits||!NativeGameBuild::ExperimentalNextGen())return false;
    const BYTE*b=Base();
    __try{
        const BYTE*p=static_cast<const BYTE*>(player);
        if(*reinterpret_cast<const BYTE*const*>(p)!=b+0xA81F08)return false;
        const BYTE*equipment=*reinterpret_cast<const BYTE*const*>(p+0xB70);
        if(!equipment||!*reinterpret_cast<const unsigned*>(equipment+0xE8))return false;
        const BYTE*const*vt=*reinterpret_cast<const BYTE*const*const*>(equipment);
        if(vt!=reinterpret_cast<const BYTE*const*>(b+0xB2D218)||vt[0xC8/8]!=b+0x4E3B80)return false;
        const BYTE*item=*reinterpret_cast<const BYTE*const*>(equipment+0x70);
        if(!item||*reinterpret_cast<const BYTE*const*>(item)!=b+0xB0A860
            ||(*reinterpret_cast<const BYTE*const*const*>(item))[0x448/8]!=b+0x1C2A50)return false;
        const unsigned value=*reinterpret_cast<const unsigned*>(item-0x430+0x478);
        if(value&~31u)return false;*bits=value;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline void Heal(void*player,float duration,float strength){
    reinterpret_cast<void(*)(void*,float,float)>(const_cast<BYTE*>(Base()+0x1E5310))(player,duration,strength);
}
inline void Consume(void*medkit){
    reinterpret_cast<void(*)(void*)>(const_cast<BYTE*>(Base()+0x330640))(medkit);
}
inline unsigned InvokeWithoutAnimation(void*player,unsigned bits){
    if(!NativeGameBuild::ExperimentalNextGen()||!CodeMatches())return 0;
    const BYTE*b=Base();unsigned current=0;
    if(!ReadInventory(player,&current)||bits!=current)return 0;
    __try{
        BYTE*p=static_cast<BYTE*>(player),*equipment=*reinterpret_cast<BYTE**>(p+0xB70);
        BYTE*medkit=*reinterpret_cast<BYTE**>(equipment+0x70)-0x430;
        const BYTE*const*evt=*reinterpret_cast<const BYTE*const*const*>(equipment);
        const BYTE*const*pvt=*reinterpret_cast<const BYTE*const*const*>(p);
        const BYTE*const*mvt=*reinterpret_cast<const BYTE*const*const*>(medkit);
        if(evt[0x1C0/8]!=b+0x4EA830||pvt[0x11C8/8]!=b+0x1E5310||pvt[0x1180/8]!=b+0x1BB770
            ||mvt!=reinterpret_cast<const BYTE*const*>(b+0xB09950)
            ||mvt[0x2F0/8]!=b+0x3306E0||mvt[0xEB0/8]!=b+0x330050)return 0;
        BYTE*ref=*reinterpret_cast<BYTE**>(medkit+0x118);
        BYTE*descriptor=*reinterpret_cast<BYTE**>(medkit+0x1B8);
        if(!ref||*reinterpret_cast<BYTE**>(ref)!=p+0xA0||!descriptor||!(*reinterpret_cast<float*>(p+0x308)>0))return 0;
        descriptor-=0xA8;
        const bool allowed=reinterpret_cast<int(*)(void*,int)>(const_cast<BYTE*>(b+0x4EA830))(equipment,1)!=0;
        const HealingInjection::Calls calls={Heal,Consume};
        return HealingInjection::Apply(player,medkit,bits,*reinterpret_cast<unsigned*>(medkit+0x484),
            *reinterpret_cast<float*>(descriptor+0x408),*reinterpret_cast<float*>(descriptor+0x40C),allowed,calls);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline bool CueCodeMatches(){
    static const bool valid=[](){const BYTE*b=Base();
        const BYTE intern[]={0x48,0x89,0x5C,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
        const BYTE play[]={0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7C,0x24,0x20,0x55};
        return !memcmp(b+0x656DB0,intern,sizeof(intern))&&!memcmp(b+0x6D0D40,play,sizeof(play));
    }();return valid;
}
inline bool PlayCue(void*player){
    if(!player||!NativeGameBuild::ExperimentalNextGen()||!CueCodeMatches())return false;
    const BYTE*b=Base();
    __try{
        void*manager=*reinterpret_cast<void*const*>(b+0xFBD730);
        const BYTE*const*vt=manager?*reinterpret_cast<const BYTE*const*const*>(manager):nullptr;
        if(vt!=reinterpret_cast<const BYTE*const*>(b+0xE5B100)||vt[0x60/8]!=b+0x8A9A10||vt[0x68/8]!=b+0x8A93E0)return false;
        void*strings=*reinterpret_cast<void*const*>(b+0xFBD588);if(!strings)return false;
        static const char cue[]="interface\\medkit\\medkit_use_1";
        BYTE*name=reinterpret_cast<BYTE*(*)(void*,const char*,unsigned,unsigned)>(const_cast<BYTE*>(b+0x656DB0))(
            strings,cue,unsigned(sizeof(cue)-1),0);
        if(!name)return false;
        reinterpret_cast<void(*)(void*,BYTE**,unsigned,const char*)>(const_cast<BYTE*>(b+0x6D0D40))(
            player,&name,0,"VR physical injection");
        InterlockedDecrement(reinterpret_cast<volatile LONG*>(name+8));return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
#endif
