#pragma once
#include "NativeGameBuild.h"
#include "FilterTime.h"

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
namespace NextGenNativeFilter {
// Exact Next-Gen equipment cache and ownership. Never retain inventory pointers
// across calls or enable the Legacy resolver for unrelated equipment.
inline bool Inventory(void*player,const BYTE**maskOut,const BYTE**reserveOut){
    if(!player||!NativeGameBuild::ExperimentalNextGen())return false;
    const BYTE*b=reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    __try{
        const BYTE*p=static_cast<const BYTE*>(player);
        if(*reinterpret_cast<const BYTE*const*>(p)!=b+0xA81F08)return false;
        const BYTE*e=*reinterpret_cast<const BYTE*const*>(p+0xB70);
        if(!e||!*reinterpret_cast<const unsigned*>(e+0xE8))return false;
        const BYTE*const*vt=*reinterpret_cast<const BYTE*const*const*>(e);
        if(vt!=reinterpret_cast<const BYTE*const*>(b+0xB2D218)
            ||vt[0xC8/8]!=b+0x4E3B80||vt[0x180/8]!=b+0x4E5950)return false;
        const BYTE*mask=*reinterpret_cast<const BYTE*const*>(e+0x58);
        const BYTE*reserve=*reinterpret_cast<const BYTE*const*>(e+0x78);
        if(!mask||!reserve||mask[0xAA]!=4||reserve[0xAA]!=8)return false;
        vt=*reinterpret_cast<const BYTE*const*const*>(mask);
        if(vt!=reinterpret_cast<const BYTE*const*>(b+0xAFB9B0)||vt[0x430/8]!=b+0x1C2A50)return false;
        vt=*reinterpret_cast<const BYTE*const*const*>(reserve);
        if(vt!=reinterpret_cast<const BYTE*const*>(b+0xB0CEB8)
            ||vt[0x200/8]!=b+0x1D75B0||vt[0x470/8]!=b+0x1C2A50)return false;
        if(maskOut)*maskOut=mask;if(reserveOut)*reserveOut=reserve;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline int Seconds(void*player){
    const BYTE*mask=nullptr,*reserve=nullptr;
    if(!Inventory(player,&mask,&reserve))return -1;
    __try{return FilterTime::Seconds(*reinterpret_cast<const float*>(reserve+0x250),
        *reinterpret_cast<const float*>(mask+0x1C),*reinterpret_cast<const float*>(mask+0x24));
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
inline bool CodeMatches(){
    const BYTE*b=reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    static const bool code=[b](){
        const BYTE expected[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x10,
            0x57,0x48,0x83,0xEC,0x30,0x8B,0xF2,0x48,0x8B,0xD9};
        return !memcmp(b+0x32ACA0,expected,sizeof(expected));
    }();
    return code;
}
inline bool Replace(void*player){
    const BYTE*mask=nullptr,*reserve=nullptr;
    if(!Inventory(player,&mask,&reserve)||!CodeMatches())return false;
    const BYTE*b=reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    __try{
        const BYTE*actor=mask-0x430;
        if(*reinterpret_cast<const BYTE*const*>(actor)!=b+0xAFAA90)return false;
        const BYTE*ref=*reinterpret_cast<const BYTE*const*>(actor+0x118);
        if(!ref||*reinterpret_cast<const BYTE*const*>(ref)!=static_cast<const BYTE*>(player)+0xA0)return false;
        return reinterpret_cast<int(*)(void*,int)>(const_cast<BYTE*>(b+0x32ACA0))(
            const_cast<BYTE*>(actor),1)!=0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
#endif
