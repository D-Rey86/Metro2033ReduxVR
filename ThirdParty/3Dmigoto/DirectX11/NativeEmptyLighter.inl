// Independent native lighter actor, type 19. Metro owns its animation, hands,
// flame, light and teardown. We retain only which equipment we opened it on.
static volatile PVOID sStandaloneLighterEquipment=nullptr;
static BYTE* NativeLighterItem(void* player,const BYTE* equipment){
    const BYTE* base=sHealingNativeBase;
    if(!player||!equipment||!base)return nullptr;
    BYTE* item=*(BYTE* const*)(equipment+0x38+19*8);
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    const bool nextGen=NativeGameBuild::ExperimentalNextGen();
    if(nextGen){
        if(!item||item[0xAA]!=19||*(const BYTE**)item!=base+0xAF6520)return nullptr;
    }else
#endif
    if(!item||item[0xAA]!=19||*(const BYTE**)item!=base+0xA9E4F0)return nullptr;
    BYTE** owner=*(BYTE***)(item-0x318);
    if(!owner||*owner!=(BYTE*)player+0xA0)return nullptr;
    return item;
}
static bool OwnsStandaloneLighter(const BYTE* equipment){
    return equipment==InterlockedCompareExchangePointer(&sStandaloneLighterEquipment,nullptr,nullptr);
}
static BYTE* EmptyPrimaryLighterItem(void* player,const BYTE* equipment){
#if defined(METRO_WEAPON_HOLSTER)
    if(!WeaponHolsterSuppressFire()
        ||equipment!=InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,nullptr,nullptr)
        ||!InterlockedCompareExchange(&sWeaponFreePrimaryEmpty,0,0)
        ||(DWORD)(GetTickCount()-(DWORD)InterlockedCompareExchange(&sWeaponHolsterTick,0,0))>=250)return nullptr;
    return NativeLighterItem(player,equipment);
#else
    (void)player;(void)equipment;return nullptr;
#endif
}
static bool DispatchStandaloneLighter(void* player,BYTE* equipment,bool opening){
#if defined(METRO_WEAPON_HOLSTER)
    WeaponNativeSnapshot state={};
    if(!ReadWeaponNative(player,&state)||state.equipment!=equipment||!state.quiet
        ||*(void**)(equipment+0x6D8)||*(WORD*)(equipment+0x87A))return false;
    if(opening){
        if(!LighterVisual::EmptyPrimaryStowed(state.kind,state.state,state.pendingKind,state.pendingState)
            ||!EmptyPrimaryLighterItem(player,equipment))return false;
    }else if(!OwnsStandaloneLighter(equipment)){
        if(!LighterVisual::EmptyPrimaryStowed(state.kind,state.state,state.pendingKind,state.pendingState)
            ||!EmptyPrimaryLighterItem(player,equipment))return false;
    }
    BYTE* item=NativeLighterItem(player,equipment);if(!item)return false;
    const BYTE* base=sHealingNativeBase;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(NativeGameBuild::ExperimentalNextGen()){
        static const bool verified=[base](){
            static const BYTE activate[]={0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
            static const BYTE close[]={0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9};
            return !memcmp(base+0x323F50,activate,sizeof(activate))
                &&!memcmp(base+0x324060,close,sizeof(close));
        }();
        void** vt=*(void***)item;
        // Measured standalone actor contract: permission rejects draw/stow
        // and native transitions; open/close retain its native state machine.
        if(!verified||vt[0xD0/8]!=base+0x323F50||vt[0xE8/8]!=base+0x324060
            ||vt[0x1D0/8]!=base+0x1BB0E8||!((int(*)(void*))vt[0x1D0/8])(item))return false;
        ((void(*)(void*))vt[(opening?0xD0:0xE8)/8])(item);
        InterlockedExchangePointer(&sStandaloneLighterEquipment,equipment);
        return true;
    }
#endif
    static const BYTE activate[]={0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
    static const BYTE close[]={0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9};
    if(memcmp(base+0x33A440,activate,sizeof(activate))||memcmp(base+0x33A570,close,sizeof(close)))return false;
    void** vt=*(void***)item;
    // Native transition permission excludes draw/stow/flick animations (1/2/6/7).
    if(vt[0x1D0/8]!=base+0x1CE728||!((int(*)(void*))vt[0x1D0/8])(item))return false;
    ((void(*)(void*))(base+(opening?0x33A440:0x33A570)))(item);
    // Retain stow ownership through the native close animation. ReadLighterOut
    // releases it only after the actor actually becomes hidden.
    InterlockedExchangePointer(&sStandaloneLighterEquipment,equipment);
    return true;
#else
    (void)player;(void)equipment;(void)opening;return false;
#endif
}
