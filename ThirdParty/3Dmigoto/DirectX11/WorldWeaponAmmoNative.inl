namespace WorldWeaponAmmo {
using SetCount=void(*)(void*,int);
using SetLoaded=void(*)(void*,int,BYTE);
using Descriptor=const unsigned*(*)(const void*);

struct Load {
    unsigned rounds=0;
    BYTE chamber=0;
    unsigned id=0;
    SetLoaded set=nullptr;
};

static bool ReadLoad(BYTE* gun,Load& load,bool allowEmpty=false,const BYTE* owner=nullptr){
    if(!gun||!api.findAmmo||Type(gun)!=Supply::Weapon||Resolve(Pointer(gun+0xa0))!=gun
        ||Resolve(Pointer(gun+0x118))!=owner||!Pointer(gun+0x1b8))return false;
    const auto* table=Pointer(gun);
    const auto* setter=Pointer(table+0x1340);
    const auto* descriptor=Pointer(table+0xed0);
    // CWeapon's common count setter, the six-shot cylinder wrapper, and the
    // launcher subobject wrapper all expose the same counted operation.
    if(Pointer(table+0x1348)!=api.image+0x2c0910
        ||(setter!=api.image+0x2c0a60&&setter!=api.image+0x1ce3ac&&setter!=api.image+0x2dca80)
        ||(descriptor!=api.image+0x2c0db0&&descriptor!=api.image+0x1ce188))return false;
    const auto rounds=*reinterpret_cast<const unsigned*>(gun+0x448);
    const auto chamber=gun[0xb38];
    if(rounds>unsigned(INT_MAX)-chamber||(!allowEmpty&&!rounds&&!chamber))return false;
    const auto* id=reinterpret_cast<Descriptor>(descriptor)(gun);
    if(!id)return false;
    load={rounds,chamber,*id,setter==api.image+0x2c0a60?api.setMagazine:reinterpret_cast<SetLoaded>(setter)};
    return true;
}

struct Reserve {
    BYTE* object=nullptr;
    const unsigned* count=nullptr;
    SetCount set=nullptr;
    unsigned room=0;
    BYTE* payload=nullptr;
};

static bool ReadReserve(BYTE* player,unsigned id,Reserve& reserve){
    auto* equipment=PlayerEquipment(player);
    if(!equipment||Pointer(Pointer(equipment)+0xd0)!=api.image+0x4f7230
        ||Pointer(Pointer(equipment)+0x118)!=api.image+0x272510)return false;
    auto* payload=api.findAmmo(equipment,&id,0);
    if(!payload)return false;
    auto* ammo=payload-0x430;
    if(Resolve(Pointer(ammo+0x118))!=player)return false;
    Reserve next;
    if(Pointer(payload)==api.image+0xa0e420&&Type(ammo)==Supply::Ammo){
        next={ammo,reinterpret_cast<const unsigned*>(ammo+0x4f4),api.setAmmo};
    }else if(Pointer(payload)==api.image+0xa0fa80&&Type(ammo)==Supply::Bolt
        &&Pointer(Pointer(payload)+0x1f8)==api.image+0x1ea2f0
        &&Pointer(Pointer(payload)+0x200)==api.image+0x1ea2f8){
        // The Helsing reserve's native count and setter belong to its payload.
        next={payload,reinterpret_cast<const unsigned*>(payload+0x18c),
            reinterpret_cast<SetCount>(api.image+0x1ea2f0)};
    }else return false;
    unsigned available[2]={};
    api.ammoRoom(equipment,available,payload,1,0,0,nullptr);
    next.room=available[0];
    next.payload=payload;
    reserve=next;
    return true;
}

static void NotifyPickup(BYTE* player,const Reserve& reserve,unsigned amount){
    static constexpr BYTE nativePickup[]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x30,0x41,0x8b,0xd8};
    if(Pointer(player)!=api.image+0xa28e70||Pointer(Pointer(player)+0x1270)!=api.image+0x1fba00
        ||memcmp(api.image+0x1fba00,nativePickup,sizeof(nativePickup)))return;
    // Stock world-weapon unloading sends the acquired payload and delta
    // through this callback after updating the reserve.
    using Feedback=void(*)(BYTE*,const void*,unsigned);
    reinterpret_cast<Feedback>(api.image+0x1fba00)(player,reserve.payload,amount);
}

static void UpdateFeed(BYTE* gun,unsigned rounds){
    const auto* table=Pointer(gun);
    if(Pointer(table+0xec0)==api.image+0x2f35c0){
        // The Duplet tracks individual barrels in addition to its count.
        reinterpret_cast<SetCount>(api.image+0x2f39a0)(gun,0);
    }else if(table==api.image+0xa7a460){
        // Keep the Revolver's loaded chamber mask and graphics in agreement.
        reinterpret_cast<SetCount>(api.image+0x300930)(gun,int(rounds));
        using Show=void(*)(void*,unsigned,unsigned);
        reinterpret_cast<Show>(api.image+0x301010)(gun,rounds,gun[0xbf1]);
    }
    // These are the same two updates called by the native weapon unload path.
    reinterpret_cast<SetCount>(Pointer(table+0x10d8))(gun,int(rounds));
    reinterpret_cast<SetCount>(Pointer(table+0x10d0))(gun,int(rounds));
}

static BYTE* PracticeDrawnWeapon(BYTE* player){
    WeaponNativeSnapshot native{};
    if(!ReadWeaponNative(player,&native,api.image)||!native.settled||native.state!=1
        ||native.pendingKind!=native.kind||native.pendingState!=1)return nullptr;
    return ReadPrimaryWeapon(native,native.kind);
}

static bool EmptyPracticeWeapon(BYTE* player){
    auto* gun=PracticeDrawnWeapon(player);
    Load load;
    if(!ReadLoad(gun,load,true,player))return false;
    if(!load.rounds&&!load.chamber)return true;
    const auto* rounds=reinterpret_cast<const unsigned*>(gun+0x448);
    bool committed=false;
    __try {
        load.set(gun,0,load.chamber?1:0);
        committed=!*rounds&&!gun[0xb38];
        if(committed)UpdateFeed(gun,0);
    }__finally {
        if(!committed){
            if(gun[0xb38]!=load.chamber)
                load.set(gun,int(load.rounds+load.chamber),1);
            if(*rounds!=load.rounds)load.set(gun,int(load.rounds),0);
        }
    }
    return committed;
}

enum class PracticeReserveResult { Unavailable, Full, Refilled };

static PracticeReserveResult RefillPracticeReserve(BYTE* player,BYTE* gun){
    using Result=PracticeReserveResult;
    Load load;
    if(!ReadLoad(gun,load,true,player))return Result::Unavailable;
    Reserve reserve;
    if(!ReadReserve(player,load.id,reserve))return Result::Unavailable;
    const auto current=*reserve.count;
    if(current>unsigned(INT_MAX)||reserve.room>unsigned(INT_MAX)-current)return Result::Unavailable;
    if(!reserve.room)return current ? Result::Full : Result::Unavailable;
    const auto total=current+reserve.room;
    bool committed=false;
    __try {
        reserve.set(reserve.object,int(total));
        committed=*reserve.count==total;
    }__finally {
        if(!committed&&*reserve.count!=current)reserve.set(reserve.object,int(current));
    }
    return committed ? Result::Refilled : Result::Unavailable;
}

static bool Transfer(BYTE* gun,const Load& load,BYTE* player){
    Reserve reserve;
    if(!ReadReserve(player,load.id,reserve))return false;
    const auto current=*reserve.count;
    const auto amount=(std::min)(reserve.room,load.rounds+unsigned(load.chamber));
    if(!amount||current>unsigned(INT_MAX)||amount>unsigned(INT_MAX)-current)return false;
    const auto magazineTransfer=(std::min)(amount,load.rounds);
    const auto remaining=load.rounds-magazineTransfer;
    const auto chamber=BYTE(load.chamber-(amount-magazineTransfer));
    const bool changeChamber=chamber!=load.chamber;
    const auto* rounds=reinterpret_cast<const unsigned*>(gun+0x448);
    const auto total=current+amount;
    bool committed=false;
    __try {
        load.set(gun,int(changeChamber?chamber:remaining),changeChamber?1:0);
        if(*rounds==remaining&&gun[0xb38]==chamber){
            reserve.set(reserve.object,int(total));
            committed=*reserve.count==total;
        }
    }__finally {
        if(!committed){
            if(*reserve.count!=current)reserve.set(reserve.object,int(current));
            if(gun[0xb38]!=load.chamber)
                load.set(gun,int(load.rounds+load.chamber),1);
            if(*rounds!=load.rounds)load.set(gun,int(load.rounds),0);
        }
    }
    if(committed){
        UpdateFeed(gun,remaining);
        NotifyPickup(player,reserve,amount);
    }
    return committed;
}

static bool TakeAll(BYTE* gun,BYTE* player){
    Load load;
    return ReadLoad(gun,load)&&Transfer(gun,load,player);
}

}

// The common CWeapon Use callbacks receive the engine-selected target and
// the using actor. Keep the engine's aim, range and obstruction checks.
using WeaponUse=void(*)(BYTE*,const void*);
static WeaponUse originalWeaponUse[5]={};

static bool HandleWorldWeaponUse(BYTE* gun,const void* actorRef,bool press){
    if(!actorRef||!sVRSystem||!Allowed())return false;
    __try {
        if(!gun||Type(gun)!=Supply::Weapon||!PortableWeaponSlot(gun)
            ||Resolve(Pointer(gun+0x118)))return false;
        auto* actor=Resolve(Pointer(actorRef));
        void* player=nullptr;
        if(!actor||!ResolveMetroPlayer(&player)||actor!=player)return false;
        if(IsCampaignWeaponGrant(gun,actor))return false;
        if(IsMerchantDisplay(gun,Supply::Weapon))return true;
        if(press
            &&Resolve(swap.incoming.reference)!=gun
            &&Resolve(hands[0].hold.reference)!=gun&&Resolve(hands[1].hold.reference)!=gun
            &&WorldWeaponAmmo::TakeAll(gun,actor)){
            const unsigned sources=sGripInteractSources.load(std::memory_order_relaxed);
            if(sources==1||sources==2)
                QueueInteractionHaptic(sources==1?0u:1u,GameplayHaptics::Interaction::Collect);
        }
        // Keep native hold-to-equip separate from the VR ammo pickup.
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

template<unsigned Index>
static void ObserveWorldWeaponUse(BYTE* gun,const void* actorRef){
    if(!HandleWorldWeaponUse(gun,actorRef,Index==0))originalWeaponUse[Index](gun,actorRef);
}

static void InstallWorldWeaponUse(BYTE* base){
    static constexpr DWORD offsets[]={0x2a42e0,0x2a4440,0x2a4510,0x2a46e0,0x2a4850};
    static constexpr BYTE bytes[][12]={
        {0x40,0x53,0x56,0x41,0x56,0x48,0x83,0xec,0x50,0x80,0xb9,0xdd},
        {0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x30,0x80,0xb9},
        {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x20,0x56,0x57},
        {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x57},
        {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x57},
    };
    const WeaponUse hooks[]={ObserveWorldWeaponUse<0>,ObserveWorldWeaponUse<1>,ObserveWorldWeaponUse<2>,
        ObserveWorldWeaponUse<3>,ObserveWorldWeaponUse<4>};
    CNktHookLib::HOOK_INFO entries[ARRAYSIZE(hooks)]={};
    for(unsigned i=0;i<ARRAYSIZE(hooks);++i){
        auto* address=base+offsets[i];
        if(Pointer(base+0xa454a0+0x290+i*sizeof(void*))!=address
            ||memcmp(address,bytes[i],sizeof(bytes[i])))return;
        entries[i].lpProcToHook=address;
        entries[i].lpNewProcAddr=reinterpret_cast<LPVOID>(hooks[i]);
    }
    if(cHookMgr.Hook(entries,ARRAYSIZE(entries),NKTHOOKLIB_DontEnableHooks)!=ERROR_SUCCESS)return;
    for(unsigned i=0;i<ARRAYSIZE(entries);++i)
        originalWeaponUse[i]=reinterpret_cast<WeaponUse>(entries[i].lpCallOriginal);
    if(cHookMgr.EnableHook(entries,ARRAYSIZE(entries),TRUE)!=ERROR_SUCCESS)
        cHookMgr.Unhook(entries,ARRAYSIZE(entries));
}
