#pragma once
#include "NativeGameBuild.h"

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
namespace NextGenNativeEquipment {
inline bool DispatchNightVision(void *player) {
    if(!player || !NativeGameBuild::ExperimentalNextGen())return false;
    const auto base=reinterpret_cast<const unsigned char *>(GetModuleHandleW(nullptr));
    __try {
        const auto equipment=*reinterpret_cast<unsigned char *const *>(
            static_cast<const unsigned char *>(player)+0xB70);
        if(!equipment || !*reinterpret_cast<const unsigned *>(equipment+0xE8))return false;
        const auto table=*reinterpret_cast<const unsigned char *const *const *>(equipment);
        const unsigned char signature[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,
            0x48,0x89,0x74,0x24,0x18,0x57,0x41,0x56,0x41,0x57,0x48,0x83,0xEC,0x40};
        if(table!=reinterpret_cast<const unsigned char *const *>(base+0xB2D218)
            ||table[0x48/8]!=base+0x4E5B00
            ||std::memcmp(base+0x4E5B00,signature,sizeof(signature)))return false;
        // Native action43 retains inventory, current animation and transition
        // guards. Dispatch only at the existing XInput consumer boundary.
        return reinterpret_cast<bool (__fastcall *)(void *,int,int)>(
            const_cast<unsigned char *>(base+0x4E5B00))(equipment,43,1);
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool ToggleVerifiedFlashlight(const unsigned char *base,void *player) {
    __try {
        const auto reference=*reinterpret_cast<const unsigned char *const *>(
            static_cast<const unsigned char *>(player)+0x1760);
        const auto target=reference?*reinterpret_cast<const unsigned char *const *>(reference):nullptr;
        if(!target)return false;
        const auto torch=target-0xA0;
        const auto table=*reinterpret_cast<const unsigned char *const *const *>(torch);
        if(table!=reinterpret_cast<const unsigned char *const *>(base+0xA6E848)
            ||table[0x750/8]!=base+0x2D5D0 ||table[0xE60/8]!=base+0x322FF0)return false;
        reinterpret_cast<void (__fastcall *)(void *)>(const_cast<unsigned char *>(base+0x1E54D0))(player);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// STATIC + LIVE: the native player action resolves its managed torch, checks
// the script restriction stack, invokes E60, updates the light and notifies the
// player. Calling that action retains more native authority than setting flags.
inline bool ToggleFlashlight() {
    void *player=nullptr;
    if(!NativeGameBuild::ResolveExperimentalCameraPlayer(&player))return false;
    const auto base=reinterpret_cast<const unsigned char *>(GetModuleHandleW(nullptr));
    static const bool verified=[base](){
        const unsigned char action[]={0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20,
            0x48,0x8B,0xF9,0x48,0x81,0xC1,0x60,0x17,0,0};
        const unsigned char guard[]={0x80,0xB9,0xD8,0x15,0,0,0,0x4C,0x8B,0xC1};
        return !std::memcmp(base+0x1E54D0,action,sizeof(action))
            &&!std::memcmp(base+0x1EC0B0,guard,sizeof(guard));
    }();
    return verified&&ToggleVerifiedFlashlight(base,player);
}
}
#endif
