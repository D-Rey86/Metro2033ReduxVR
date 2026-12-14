namespace ManualReloadLooseRuntime {
using namespace ManualReloadBreakAction;
struct Native {
    Owner owner;
    Ammo ammo;
    const BYTE* hud=nullptr;
    const BYTE* resource=nullptr;
    unsigned state=0;
    bool allowed=false,quiet=false,revolver=false,shambler=false,bigun=false,quad=false;
};
static SRWLOCK lock=SRWLOCK_INIT;
static Native native;
static Session session;
static bool installed=false,revolverInstalled=false,shamblerInstalled=false,bigunInstalled=false,attempted=false,valid=false,automaticAllowed=false,renderReady=false;
static bool geometryReady=false;
static Owner geometryOwner;
static bool quadInstalled=false;
static volatile LONG barrelAttachmentMask=0;
static Owner renderOwner,capacityOwner;
static unsigned cachedCapacity=0;
static unsigned cachedAttachmentCount=~0u;
static unsigned cachedCapacityMarker=~0u;
static ULONGLONG observed=0;
static std::uint64_t claimedSequence=0;
static float angle=0;
static ManualReloadShambler::Mechanism shamblerMechanism;
static ManualReloadShambler::Pose shamblerPose;
static Owner shamblerOwner,bigunOwner;
static ManualReloadBigun::Mechanism bigunMechanism;
static volatile LONG bigunActive=0;
static Owner bigunVisibilityOwner;
static std::uint64_t bigunRevision=0;
static unsigned bigunReadyFrame=~0u;
static unsigned shamblerPoseCycles=~0u;
static float shamblerPoseDistance=-1;static bool shamblerPoseReturning=false;
static void RefreshShamblerPoseLocked(){
    if(shamblerPoseCycles!=shamblerMechanism.cycles||shamblerPoseDistance!=shamblerMechanism.distance||shamblerPoseReturning!=shamblerMechanism.returning){
        ManualReloadShambler::PumpPose(shamblerMechanism.distance,shamblerMechanism.returning,shamblerPose,shamblerMechanism.cycles);
        shamblerPoseCycles=shamblerMechanism.cycles;shamblerPoseDistance=shamblerMechanism.distance;shamblerPoseReturning=shamblerMechanism.returning;
    }
}

static ManualReloadRuntime::Auto originalAuto=nullptr;
static ManualReloadRuntime::Input originalInput=nullptr;
static ManualReloadRuntime::Input originalRevolverInput=nullptr,originalSharedWeaponInput=nullptr;
static BYTE* base=nullptr;
static const BYTE* sharedInputImage=nullptr;
static ManualReloadRuntime::Input baseWeaponInput=nullptr;
static bool (*cylinderUnlimited)(const BYTE*)=nullptr;
static void Abort(){
    AcquireSRWLockExclusive(&lock);session.Abort();automaticAllowed=false;angle=0;if(native.shambler){shamblerMechanism.Reset();RefreshShamblerPoseLocked();}if(native.bigun){bigunMechanism.Reset();++bigunRevision;}ReleaseSRWLockExclusive(&lock);
}
static bool Owns(const Native& current){
    if(!installed||!current.owner.Valid())return false;
    __try {
        const auto root=*reinterpret_cast<BYTE**>(base+0xd01ea8);if(!root)return false;
        const auto holder=*reinterpret_cast<BYTE**>(root+0x38);if(!holder)return false;
        const auto reference=*reinterpret_cast<BYTE**>(holder+0xa0);if(!reference||reinterpret_cast<std::uintptr_t>(reference)!=current.owner.inventoryReference)return false;
        const auto object=*reinterpret_cast<BYTE**>(reference);if(!object||reinterpret_cast<std::uintptr_t>(object-0xa0)!=current.owner.player)return false;
        const auto equipment=*reinterpret_cast<BYTE**>(object-0xa0+0xb70);
        if(!equipment||reinterpret_cast<std::uintptr_t>(equipment)!=current.owner.equipment||*reinterpret_cast<unsigned*>(equipment+0xe8)!=1)return false;
        const unsigned slot=*reinterpret_cast<WORD*>(equipment+0x6a0);
        const auto weapon=reinterpret_cast<const BYTE*>(current.owner.weapon);
        if(!current.hud||*reinterpret_cast<const BYTE* const*>(current.hud+0x110)!=weapon+8)return false;
        const auto modelRef=*reinterpret_cast<const BYTE* const*>(current.hud+8);if(!modelRef)return false;
        const auto model=*reinterpret_cast<const BYTE* const*>(modelRef);if(!model)return false;
        if(*reinterpret_cast<const BYTE* const*>(model+8)!=current.resource||!current.resource||current.resource[0x89]!=ManualReloadLoose::Count(current.revolver,current.shambler,current.bigun))return false;
        if(slot<1||slot>3)return false;
        const unsigned kind=*reinterpret_cast<WORD*>(equipment+0x100+(slot-1)*0x1e0),pool=ManualReloadNativeProfile::Pool(kind);
        return pool&&*reinterpret_cast<const BYTE**>(equipment+0x38+pool*8)==weapon+0x430
            &&*reinterpret_cast<const BYTE* const*>(weapon)==base+((current.shambler||current.bigun)?0xa72fe0:current.revolver?0xa7a460:0xa769f0)
            &&*reinterpret_cast<const std::uintptr_t*>(weapon+0x1b8)==current.owner.configuration
            &&current.owner.lifetime==CurrentManualReloadEngineLifetime()
            &&current.owner.recenter==GetControllerRecenterGeneration()
            &&current.owner.viewGeneration==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool Read(void* hud,Native& result){
    if(!base||!hud)return false;
    __try {
        const auto root=*reinterpret_cast<BYTE**>(base+0xd01ea8);if(!root)return false;
        const auto holder=*reinterpret_cast<BYTE**>(root+0x38);if(!holder)return false;
        const auto reference=*reinterpret_cast<BYTE**>(holder+0xa0);if(!reference)return false;
        const auto object=*reinterpret_cast<BYTE**>(reference);if(!object)return false;
        const auto player=object-0xa0;WeaponNativeSnapshot equipment{};
        if(!ReadWeaponNative(player,&equipment,base))return false;
        const auto e=static_cast<BYTE*>(equipment.equipment);
        const unsigned type=ManualReloadNativeProfile::Pool(equipment.kind);if(!type)return false;
        const auto item=*reinterpret_cast<BYTE**>(e+0x38+type*8);if(!item||item[0xaa]!=type)return false;
        const auto weapon=item-0x430;
        if(*reinterpret_cast<BYTE**>(static_cast<BYTE*>(hud)+0x110)!=weapon+8)return false;
        const auto table=*reinterpret_cast<const BYTE* const**>(weapon);
        const bool revolver=reinterpret_cast<const BYTE*>(table)==base+0xa7a460;
        if(revolver&&!revolverInstalled)return false;
        const bool shambler=reinterpret_cast<const BYTE*>(table)==base+0xa72fe0;
        if(shambler&&!shamblerInstalled)return false;
        if(reinterpret_cast<const BYTE*>(table)!=base+(shambler?0xa72fe0:revolver?0xa7a460:0xa769f0)||table[0x12e0/8]!=base+(shambler?0x2ecc40:0x2bab80)
            ||table[0x1340/8]!=base+(shambler?0x1ce3ac:0x2c0a60)||table[0x1348/8]!=base+0x2c0910
            ||table[0x13d8/8]!=base+0x1ced94
            ||(*reinterpret_cast<const BYTE* const**>(weapon+0x700))[0]!=base+(shambler?0x2bfb80:revolver?0x3000c0:0x2f2560))return false;
        const auto configuration=*reinterpret_cast<BYTE**>(weapon+0x1b8);if(!configuration)return false;
        Native next;next.hud=static_cast<const BYTE*>(hud);next.revolver=revolver;next.shambler=shambler;
        next.owner.player=reinterpret_cast<std::uintptr_t>(player);next.owner.equipment=reinterpret_cast<std::uintptr_t>(e);
        next.owner.weapon=reinterpret_cast<std::uintptr_t>(weapon);next.owner.configuration=reinterpret_cast<std::uintptr_t>(configuration);
        next.owner.inventoryReference=reinterpret_cast<std::uintptr_t>(reference);
        next.owner.lifetime=ManualReloadEngineLifetime(next.owner.player);
        AcquireSRWLockShared(&sEquipmentLock);next.owner.epoch=sEquipmentSnapshot.body.epoch;ReleaseSRWLockShared(&sEquipmentLock);
        next.owner.recenter=GetControllerRecenterGeneration();next.owner.viewGeneration=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
        const unsigned attachmentCount=*reinterpret_cast<const WORD*>(weapon+0xb82);
        // Native2C11E0 reads this exact Duplet configuration field. The owned
        // fixture exercised2->4 without changing the attachment count. Treat
        // it as a cheap invalidation token; the native accessor still decides.
        const unsigned capacityMarker=(!revolver&&!shambler)?*reinterpret_cast<const unsigned*>(configuration-0xa8+0x1250):0;
        unsigned maximum=0;AcquireSRWLockShared(&lock);if(capacityOwner==next.owner&&cachedAttachmentCount==attachmentCount&&cachedCapacityMarker==capacityMarker)maximum=cachedCapacity;ReleaseSRWLockShared(&lock);
        if(!maximum){int mode=1;maximum=ManualReloadRuntime::capacity(weapon,&mode);if(!mode||!maximum||maximum>128)return false;
            AcquireSRWLockExclusive(&lock);capacityOwner=next.owner;cachedCapacity=maximum;cachedAttachmentCount=attachmentCount;cachedCapacityMarker=capacityMarker;ReleaseSRWLockExclusive(&lock);}
        next.quad=!revolver&&!shambler&&maximum==4&&quadInstalled;
        if(maximum!=((revolver||shambler)?6u:next.quad?4u:2u))return false;
        const auto model=*reinterpret_cast<const BYTE* const* const*>(static_cast<BYTE*>(hud)+8);
        if(!model||!model[0])return false;next.resource=*reinterpret_cast<const BYTE* const*>(model[0]+8);
        if(!next.resource)return false;
        next.bigun=shambler&&next.resource[0x89]==25;next.shambler=shambler&&!next.bigun;
        if(next.resource[0x89]!=ManualReloadLoose::Count(revolver,next.shambler,next.bigun))return false;
        if((next.bigun&&!bigunInstalled)||(shambler&&table[0x10d8/8]!=base+0x2ed720))return false;
        // The stock transfer drops A50 before loading. Its unlimited branch
        // leaves A50 empty and credits only the native loaded-shell count.
        // The Exhibition revolver still has a finite stock reference on
        // entry, but Metro drops it on the first training transfer.
        const bool training=revolver&&equipment.kind==0&&ExhibitionTrainingPair(base,player,equipment);
        next.ammo.unlimited=(shambler||training)&&cylinderUnlimited&&table[0x13d8/8]==base+0x1ced94
            &&!(weapon[0xa88+0x7c]&8)&&cylinderUnlimited(weapon);
        if(next.ammo.unlimited){
            next.ammo.stock=next.owner.weapon;
            next.ammo.reserve=maximum;
        }else{
            const auto stockRef=*reinterpret_cast<BYTE**>(weapon+0xa50);if(!stockRef)return false;
            const auto stockObject=*reinterpret_cast<BYTE**>(stockRef);if(!stockObject)return false;
            const auto stock=stockObject-0xa0;const auto stockTable=*reinterpret_cast<const BYTE* const**>(stock);
            if(stockTable[0xe78/8]!=base+0x1ce444||stockTable[0xe70/8]!=base+0x2b2720)return false;
            next.ammo.stock=reinterpret_cast<std::uintptr_t>(stock);
            next.ammo.reserve=*reinterpret_cast<const unsigned*>(stock+0x4f4);
        }
        next.ammo.capacity=maximum;
        next.ammo.rounds=*reinterpret_cast<unsigned*>(weapon+0x448);
        // Both exact classes use the ordinary inline ammo descriptor via
        // virtual13D8=1CED94. CA8 belongs to the rifle subclass, not these guns.
        // The fresh native stock identity owns the ammo pool and any changes.
        if(shambler){
            if(next.ammo.rounds>6||weapon[0xb38])return false;next.ammo.present=weapon[0xbf0];
        }else if(revolver){
            if(next.ammo.rounds>6||weapon[0xb38])return false;
            const unsigned live=(1u<<next.ammo.rounds)-1u;
            next.ammo.present=weapon[0xbf1];
            // Re-entering Exhibition restores the campaign count but can
            // leave the previous training display mask. Complete only this
            // snapshot's missing live slots. Keep spent slots and native data.
            if(training&&next.ammo.unlimited&&weapon[0x708]==0)
                next.ammo.present|=live;
            next.ammo.spent=next.ammo.present&~live;
        }else for(unsigned side=0;side<(next.quad?4u:2u);++side){if(weapon[0xbf0+side])next.ammo.present|=1u<<side;if(weapon[0xbf4+side])next.ammo.spent|=1u<<side;}
        next.state=weapon[0x708];
        next.allowed=(equipment.quiet||PracticeAllowsHeldWeapon(equipment)||(training&&next.ammo.unlimited))&&equipment.pendingKind==equipment.kind
            &&equipment.state==1&&equipment.pendingState==1;
        next.quiet=next.allowed&&next.state==0&&(weapon[0x70a]&127)==0&&(weapon[0x70b]&127)==0;
        if(!next.owner.Valid()||!next.owner.lifetime||!next.ammo.Valid())return false;
        result=next;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool Automatic(void* weapon,bool* blocks=nullptr,bool revolverOnly=false){
    Native current;bool allowed=false;ULONGLONG tick=0;
    AcquireSRWLockShared(&lock);current=native;tick=observed;
    allowed=valid&&(!revolverOnly||current.revolver||current.shambler||current.bigun)&&automaticAllowed&&renderReady&&geometryReady&&renderOwner==current.owner
        &&(!current.bigun||G->frame_no-bigunReadyFrame<=1);
    if(blocks)*blocks=session.BlocksFire()||angle>.001f||(current.shambler&&shamblerMechanism.needed)||(current.bigun&&bigunMechanism.BlocksFire());
    ReleaseSRWLockShared(&lock);
    return allowed&&reinterpret_cast<void*>(current.owner.weapon)==weapon&&GetTickCount64()-tick<=250&&Owns(current);
}
static bool RevolverAutomatic(void* weapon){return Automatic(weapon,nullptr,true);}
static void RevolverExplicit(void* weapon){if(RevolverAutomatic(weapon))Abort();}
static void HookAuto(void* weapon){
    if (!ManualReloadRuntime::SuppressAutomatic(weapon)) originalAuto(weapon);
}
static bool HandleInput(void* machine,int action,int flags,int argument,ManualReloadRuntime::Input original){
    bool blocks=false;const auto weapon=static_cast<BYTE*>(machine)-0x700;
    if(Automatic(weapon,&blocks)){
        // Native2F2560 routes29 to a single shot and30 to both barrels.
        if((action==29||action==30)&&(flags&1)&&blocks)return true;
        if(action==31||action==32||action==73||action==74)Abort();
    }
    return original(machine,action,flags,argument);
}
static bool HookInput(void* machine,int action,int flags,int argument){return HandleInput(machine,action,flags,argument,originalInput);}
static bool HookRevolverInput(void* machine,int action,int flags,int argument){
    auto* weapon=static_cast<BYTE*>(machine)-0x700;
    // The Revolver can enter reload directly from an empty trigger press,
    // without using the shared auto-reload request or target-state setter.
    if(action==29&&(flags&1)&&VRMenu::ManualReloadActive()){
        __try {
            if(!*reinterpret_cast<const unsigned*>(weapon+0x448)&&ManualReloadRuntime::SuppressAutomatic(weapon)){
                const auto reference=*reinterpret_cast<const BYTE* const*>(weapon+0xa50);
                const auto item=reference?*reinterpret_cast<const BYTE* const*>(reference):nullptr;
                AcquireSRWLockShared(&lock);
                const bool training=valid&&native.revolver&&native.ammo.unlimited
                    &&native.owner.weapon==reinterpret_cast<std::uintptr_t>(weapon);
                ReleaseSRWLockShared(&lock);
                if(training||(item&&*reinterpret_cast<const unsigned*>(item-0xa0+0x4f4))){
                    QueueDryFireHaptic();
                    return true;
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    return HandleInput(machine,action,flags,argument,originalRevolverInput);
}
static bool HookSharedWeaponInput(void* machine,int action,int flags,int argument){
    const auto* weapon=static_cast<const BYTE*>(machine)-0x700;
    bool gripUse=false;
    bool shambler=false;
    __try {
        if(action==35&&argument==0x10d&&sVRSystem&&!VRMenu::GetSettings().gamepadMode&&IsGameplayModeActive()){
            const auto* owner=*reinterpret_cast<const BYTE* const*>(weapon+0x118);
            const auto* root=*reinterpret_cast<const BYTE* const*>(sharedInputImage+0xd01ea8);
            const auto* local=root?*reinterpret_cast<const BYTE* const*>(root+0x38):nullptr;
            gripUse=owner&&local&&*reinterpret_cast<const BYTE* const*>(owner)==local+0xa0;
        }
        shambler=shamblerInstalled&&*reinterpret_cast<const BYTE* const*>(weapon)==base+0xa72fe0;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    // Controller Use requests a reload before falling back to CWeapon input.
    // Grip goes to that normal fallback directly.
    if(gripUse)return baseWeaponInput(machine,action,flags,argument);
    if(shambler)return HandleInput(machine,action,flags,argument,originalSharedWeaponInput);
    return originalSharedWeaponInput(machine,action,flags,argument);
}
static void InstallSharedWeaponInput(){
    static bool attempted=false;
    if(attempted)return;
    attempted=true;
    const auto* image=reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    if(!image)return;
    static const BYTE inputBytes[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89};
    static const BYTE baseBytes[]={0x48,0x89,0x74,0x24,0x20,0x57,0x41,0x54,0x41,0x57,0x48,0x83,0xec,0x20};
    if(memcmp(image+0x2bfb80,inputBytes,sizeof(inputBytes))||memcmp(image+0x2a5270,baseBytes,sizeof(baseBytes)))return;
    sharedInputImage=image;
    baseWeaponInput=reinterpret_cast<ManualReloadRuntime::Input>(image+0x2a5270);
    SIZE_T hook=0;
    if(cHookMgr.Hook(&hook,reinterpret_cast<LPVOID*>(&originalSharedWeaponInput),
        const_cast<BYTE*>(image)+0x2bfb80,HookSharedWeaponInput)){
        if(hook)cHookMgr.Unhook(hook);
        baseWeaponInput=nullptr;
    }
}
static void TickBigunIndex(const Native& current){
    if(!current.bigun||!current.quiet||!Owns(current))return;
    bool issue=false;std::uint64_t revision=0;
    AcquireSRWLockExclusive(&lock);
    if(native.owner==current.owner&&!session.Pending().Valid()&&bigunMechanism.ClaimIndex()){
        issue=true;revision=++bigunRevision;
    }
    ReleaseSRWLockExclusive(&lock);
    if(issue){
        __try {
            auto* weapon=reinterpret_cast<BYTE*>(current.owner.weapon);const unsigned before=weapon[0xbf3];
            if(before<6){
                // Exact native mechanical index function. Six idle calls in
                // the owned flat fixture conserved ammo/state, advanced one
                // position each, and restored the original pose/counter.
                reinterpret_cast<void(*)(void*)>(base+0x2ed5f0)(weapon);
                const unsigned after=weapon[0xbf3];Native verified;
                if(Read(const_cast<BYTE*>(current.hud),verified)&&verified.owner==current.owner&&verified.quiet&&verified.ammo==current.ammo){
                    AcquireSRWLockExclusive(&lock);
                    if(native.owner==current.owner&&bigunRevision==revision){bigunMechanism.AcceptIndex(before,after);++bigunRevision;}
                    ReleaseSRWLockExclusive(&lock);
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    unsigned target=~0u;bool waiting=false;
    AcquireSRWLockShared(&lock);waiting=native.owner==current.owner&&bigunMechanism.indexAcknowledged&&!bigunMechanism.indexSettled;target=bigunMechanism.nativeIndex;ReleaseSRWLockShared(&lock);
    if(!waiting)return;
    bool settled=false;
    __try {
        const auto* skin=*reinterpret_cast<const float* const*>(current.resource+0x50);float inverse[12],relative[12];
        const auto* stop=ManualReloadBigun::NativeIndexStop(target);
        if(skin&&stop&&NativeVisualReplay::MountInverse(skin+21*36+12,inverse)){
            NativeVisualReplay::MountMultiply(inverse,skin+12,relative);settled=ManualReloadVisual::Near(relative,stop);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(settled){AcquireSRWLockExclusive(&lock);
        if(native.owner==current.owner&&bigunMechanism.nativeIndex==target&&bigunMechanism.SettleIndex())++bigunRevision;
        ReleaseSRWLockExclusive(&lock);}
}
static void Tick(void* hud){
    if(!installed||!VRMenu::ManualReloadActive())return;
    __try {if(!hud)return;const auto receiver=*reinterpret_cast<const BYTE* const*>(static_cast<BYTE*>(hud)+0x110);
        if(!receiver)return;const auto table=*reinterpret_cast<const BYTE* const*>(receiver-8);
        if(table!=base+0xa769f0&&table!=base+0xa7a460&&table!=base+0xa72fe0)return;
    }__except(EXCEPTION_EXECUTE_HANDLER){return;}
    Native next;if(!Read(hud,next))return;
    Command command;
    AcquireSRWLockExclusive(&lock);
    // A loose round stays in the hand through the outgoing draw state as
    // well as the incoming weapon. A pending seat still belongs to its gun.
    if(session.Held()&&!session.Pending().Valid()&&native.owner.lifetime==next.owner.lifetime
        &&(!next.allowed||!ManualReloadRuntime::SameMagazineGun(native.owner,next.owner))){
        native.allowed=native.quiet=automaticAllowed=false;
        ReleaseSRWLockExclusive(&lock);return;
    }
    if(next.bigun&&native.owner==next.owner&&native.resource!=next.resource){renderReady=false;renderOwner={};bigunVisibilityOwner={};}
    if(!valid||native.owner!=next.owner){
        session.Invalidate();angle=0;automaticAllowed=renderReady=false;renderOwner={};
        geometryOwner={};
        InterlockedExchange(&barrelAttachmentMask,0);
        if(next.bigun){
            if(!ManualReloadRuntime::SameMagazineGun(bigunOwner,next.owner))bigunMechanism.Reset();
            bigunOwner=next.owner;angle=bigunMechanism.opening;++bigunRevision;
        }
        if(next.shambler){
            if(!ManualReloadRuntime::SameMagazineGun(shamblerOwner,next.owner))shamblerMechanism.Reset();
            shamblerOwner=next.owner;angle=shamblerMechanism.distance;RefreshShamblerPoseLocked();
        }
    }
    native=next;valid=true;observed=GetTickCount64();session.Observe(next.owner,next.ammo);
    InterlockedExchange(&bigunActive,next.bigun?1:0);
    if(next.bigun&&(next.state==5||next.state==6)){bigunMechanism.Reset();angle=0;++bigunRevision;}
    // The first-shell pump belongs to this gun across ordinary draw/holster
    // transitions. A native load/fire that changes that one-round state owns
    // the mechanism again; explicit native reload requests also abort above.
    if(next.shambler&&shamblerMechanism.needed&&next.ammo.rounds!=1){shamblerMechanism.Reset();angle=0;RefreshShamblerPoseLocked();}
    if(!next.quiet&&next.state!=5&&next.state!=6&&next.state!=67&&next.state!=68){
        session.Abort();angle=next.bigun?bigunMechanism.opening:next.shambler?shamblerMechanism.distance:0;automaticAllowed=false;
    }
    if(next.quiet&&session.Pending().Valid()&&session.Pending().sequence!=claimedSequence){command=session.Pending();claimedSequence=command.sequence;}
    ReleaseSRWLockExclusive(&lock);
    TickBigunIndex(next);
    if(next.bigun&&next.quiet){
        bool refresh=false;AcquireSRWLockShared(&lock);
        refresh=bigunVisibilityOwner!=next.owner&&renderReady&&geometryReady&&renderOwner==next.owner;
        ReleaseSRWLockShared(&lock);
        if(refresh&&Owns(next)){
            __try {reinterpret_cast<void(*)(void*)>(base+0x2ed720)(reinterpret_cast<void*>(next.owner.weapon));
                AcquireSRWLockExclusive(&lock);if(native.owner==next.owner)bigunVisibilityOwner=next.owner;ReleaseSRWLockExclusive(&lock);
            }__except(EXCEPTION_EXECUTE_HANDLER){}
        }
    }
    if(!command.Valid())return;
    Ack ack;ack.owner=command.owner;ack.sequence=command.sequence;ack.before=next.ammo;
    if(command.owner==next.owner&&command.expected==next.ammo&&Owns(next)&&(!(next.revolver||next.shambler||next.bigun)||command.side==next.ammo.rounds)){
        __try {
            auto* weapon=reinterpret_cast<BYTE*>(next.owner.weapon);
            if(next.shambler||next.bigun){
                ack.issued=true;reinterpret_cast<ManualReloadRuntime::Transfer>(base+0x2ecc40)(weapon,1,1,0);
                // The transfer updates the six-bit mask, but the HUD route
                // may update only one model slot. Apply the complete mask
                // to both shared cylinder rigs before publishing the count.
                reinterpret_cast<void(*)(void*)>(base+0x2ed720)(weapon);
            }else if(next.revolver){
                ack.issued=true;
                reinterpret_cast<ManualReloadRuntime::Transfer>(base+0x2bab80)(weapon,1,1,0);
                using Mask=void(*)(void*,unsigned);using Show=void(*)(void*,unsigned,unsigned);
                reinterpret_cast<Mask>(base+0x300930)(weapon,*reinterpret_cast<unsigned*>(weapon+0x448));
                reinterpret_cast<Show>(base+0x301010)(weapon,*reinterpret_cast<unsigned*>(weapon+0x448),weapon[0xbf1]);
            }else if(next.quad){
                // Native load2BAB80 plus native finalizer2F39A0:16 live controls
                // cover all initial counts0..3/reserve1..4 without state writes.
                ack.issued=true;reinterpret_cast<ManualReloadRuntime::Transfer>(base+0x2bab80)(weapon,int(command.amount),1,0);
                reinterpret_cast<void(*)(void*,int)>(base+0x2f39a0)(weapon,0);
            }else{
                using Load=void(*)(void*,int);ack.issued=true;
                reinterpret_cast<Load>(base+0x2f3530)(weapon,int(command.side));
            }
            Native after;if(Read(hud,after)&&after.owner==next.owner&&after.quiet){ack.after=after.ammo;next=after;}
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    AcquireSRWLockExclusive(&lock);
    if(native.owner==command.owner&&session.Pending().sequence==command.sequence){
        if(!session.Acknowledge(ack))angle=0;
        else if(next.quad){
            UpdateQuadHeldAppearanceLocked();
        }
        else if(next.bigun){bigunMechanism.Loaded(ack.before.rounds);angle=bigunMechanism.opening;++bigunRevision;}
        else if(next.shambler){
            session.SetOpen(false);shamblerMechanism.Loaded(ack.before.rounds);
            angle=shamblerMechanism.distance;RefreshShamblerPoseLocked();
        }
        native=next;
    }
    ReleaseSRWLockExclusive(&lock);
}
static void Install(){
    if(attempted||!VRMenu::ManualReloadActive()||!ManualReloadRuntime::installed)return;
    attempted=true;base=ManualReloadRuntime::base;
    static const BYTE autoBytes[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0xe8};
    static const BYTE inputBytes[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x10,0x57,0x48};
    static const BYTE loadBytes[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x18,0x57,0x48};
    static const BYTE revolverInputBytes[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    static const BYTE maskBytes[]={0xc6,0x81,0xf1,0x0b,0,0,0};
    static const BYTE showBytes[]={0x44,0x88,0x44,0x24,0x18,0x88,0x54,0x24,0x10};
    SIZE_T hooks[2]={};
    __try {
        if(memcmp(base+0x2f3f60,autoBytes,sizeof(autoBytes))||memcmp(base+0x2f2560,inputBytes,sizeof(inputBytes))
            ||memcmp(base+0x2f3530,loadBytes,sizeof(loadBytes)))return;
        DWORD error=cHookMgr.Hook(hooks,reinterpret_cast<LPVOID*>(&originalAuto),base+0x2f3f60,HookAuto);
        if(!error)error=cHookMgr.Hook(hooks+1,reinterpret_cast<LPVOID*>(&originalInput),base+0x2f2560,HookInput);
        if(error){for(auto hook:hooks)if(hook)cHookMgr.Unhook(hook);return;}
        installed=true;
        static const BYTE quadNormalizeBytes[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x01};
        quadInstalled=!memcmp(base+0x2f39a0,quadNormalizeBytes,sizeof(quadNormalizeBytes));
        // Independently qualified inherited Shambler input; failure cannot
        // withdraw the existing two loose-ammunition weapon implementations.
        static const BYTE cylinderVisibilityBytes[]={0x40,0x57,0x48,0x83,0xec,0x30,0x48,0x8b,0xf9,0xe8};
        shamblerInstalled=originalSharedWeaponInput&&baseWeaponInput
            &&!memcmp(base+0x2ed720,cylinderVisibilityBytes,sizeof(cylinderVisibilityBytes));
        static const BYTE unlimitedCall[]={0xe8,0x0c,0x9b,0,0,0x84,0xc0,0x0f,0x95,0xc0};
        if(shamblerInstalled&&!memcmp(base+0x2bacbf,unlimitedCall,sizeof(unlimitedCall)))
            cylinderUnlimited=reinterpret_cast<bool(*)(const BYTE*)>(base+0x2c47d0);
        static const BYTE bigunIndexBytes[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x60};
        bigunInstalled=shamblerInstalled&&!memcmp(base+0x2ed5f0,bigunIndexBytes,sizeof(bigunIndexBytes));
        RefreshShamblerPoseLocked();
        // Additional class qualification cannot withdraw the working Duplet.
        if(!memcmp(base+0x3000c0,revolverInputBytes,sizeof(revolverInputBytes))
            &&!memcmp(base+0x300930,maskBytes,sizeof(maskBytes))&&!memcmp(base+0x301010,showBytes,sizeof(showBytes))){
            SIZE_T hook=0;
            if(!cHookMgr.Hook(&hook,reinterpret_cast<LPVOID*>(&originalRevolverInput),base+0x3000c0,HookRevolverInput))revolverInstalled=true;
            else if(hook)cHookMgr.Unhook(hook);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){for(auto hook:hooks)if(hook)cHookMgr.Unhook(hook);}
}
}
