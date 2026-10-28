static std::uint64_t ManualReloadEngineLifetime(std::uintptr_t player);
static std::uint64_t CurrentManualReloadEngineLifetime();
// Native commands are consumed only on return from the owned gun's existing
// HUD update. Input/render code publishes requests and immutable receipts.
namespace ManualReloadRuntime {
using namespace ManualReload;
struct NativeState {
    Owner owner;
    Ammo ammo;
    void* hud=nullptr;
    unsigned current=0,target=0,pending=0;
    bool allowed=false,quiet=false;
};
static SRWLOCK lock=SRWLOCK_INIT;
struct Shared {
    Session session;
    Mailbox mailbox;
    NativeState native;
    Ack receipt;
    Owner capacityOwner;
    Owner carriedOwner;Unit carriedUnit;
    Owner magazineOwner;Unit seatedUnit;bool magazineDetached=false,magazineSeated=false;
    unsigned capacity=0;
    ULONGLONG observedAt=0,queuedAt=0;
    bool nativeValid=false,inputAllowed=false,renderReady=false,restoreVisual=false;
    Owner visualOwner;
    Owner renderOwner;
    unsigned renderFrame=~0u;
    bool returningAttached=false;
    std::uint64_t revision=0;
    unsigned visualCount=~0u;
#if defined(METRO_TEST_HARNESS)
    bool trial=false;
    unsigned commands=0,automaticSuppressed=0,fireSuppressed=0;
    std::uint64_t lastAbort[24]={};
    std::uint64_t lastPresentation[16]={};
    unsigned abortSequence=0;
#endif
};
static Shared shared;
static BYTE* base=nullptr;
static bool installed=false,attempted=false;
static volatile PVOID fastWeapon=nullptr,fastPlayer=nullptr,fastEquipment=nullptr,fastConfiguration=nullptr;
static volatile LONG fastValid=0,fastEligible=0,fastBlocksFire=0,fastVisual=0,fastVisualCount=0;
static volatile LONG fastDetached=0;
static volatile LONG64 fastTick=0;
static thread_local unsigned automaticDepth=0;
using Auto=void(*)(void*);
using Request=void(*)(void*,int);
using Input=bool(*)(void*,int,int,int);
using Visual=void(*)(void*,unsigned);
using Transfer=int(*)(void*,int,int,int);
using Capacity=unsigned(*)(void*,int*);
static Auto originalAuto=nullptr;
static Request originalRequest=nullptr;
static Input originalInput=nullptr;
static Visual originalFollower=nullptr,originalVisibility=nullptr;
static Transfer transfer=nullptr;
static Capacity capacity=nullptr;

static void ClearFast(){
    InterlockedExchange(&fastEligible,0);InterlockedExchange(&fastBlocksFire,0);
    InterlockedExchange(&fastVisual,0);InterlockedExchange(&fastValid,0);
    InterlockedExchange(&fastDetached,0);
}
static bool FastOwner(void* weapon){
    if(!installed||!weapon||!InterlockedCompareExchange(&fastValid,0,0)
        ||weapon!=InterlockedCompareExchangePointer(&fastWeapon,nullptr,nullptr)
        ||GetTickCount64()-ULONGLONG(InterlockedCompareExchange64(&fastTick,0,0))>250)return false;
    __try {
        const auto root=*reinterpret_cast<BYTE**>(base+0xd01ea8);if(!root)return false;
        const auto holder=*reinterpret_cast<BYTE**>(root+0x38);if(!holder)return false;
        const auto reference=*reinterpret_cast<BYTE**>(holder+0xa0);if(!reference)return false;
        const auto player=*reinterpret_cast<BYTE**>(reference);if(!player)return false;
        const auto p=player-0xa0;
        if(p!=InterlockedCompareExchangePointer(&fastPlayer,nullptr,nullptr))return false;
        const auto e=*reinterpret_cast<BYTE**>(p+0xb70);
        if(!e||e!=InterlockedCompareExchangePointer(&fastEquipment,nullptr,nullptr)
            ||*reinterpret_cast<unsigned*>(e+0xe8)!=1)return false;
        const unsigned slot=*reinterpret_cast<WORD*>(e+0x6a0);if(!slot||slot>3)return false;
        const auto w=static_cast<BYTE*>(weapon);
        return *reinterpret_cast<WORD*>(e+0x100+(slot-1)*0x1e0)==1
            &&*reinterpret_cast<BYTE**>(e+0x48)==w+0x430
            &&*reinterpret_cast<const BYTE**>(w)==base+0xa454a0
            &&*reinterpret_cast<void**>(w+0x1b8)==InterlockedCompareExchangePointer(&fastConfiguration,nullptr,nullptr);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
#if defined(METRO_TEST_HARNESS)
// Cold failure receipt, updated only when an active physical session ends.
// Caller owns the existing short native-state lock. No formatting or I/O.
static void NoteAbortLocked(unsigned reason,std::uint64_t detail=0){
    if(!shared.session.Busy())return;
    const auto& n=shared.native;
    const std::uint64_t data[24]={++shared.abortSequence,G->frame_no,reason,detail,
        unsigned(shared.session.State()),n.owner.weapon,n.owner.epoch,n.owner.viewGeneration,n.owner.recenter,
        n.ammo.magazine,n.ammo.chamber,n.ammo.reserve,n.current,n.target,n.pending,
        shared.renderFrame,shared.observedAt,GetTickCount64(),shared.inputAllowed,shared.nativeValid,
        shared.returningAttached,shared.revision,shared.session.Pending().sequence,shared.commands};
    memcpy(shared.lastAbort,data,sizeof(data));
}
#else
static void NoteAbortLocked(unsigned,std::uint64_t=0){}
#endif
static void RememberCarriedLocked(){if(shared.session.HandHeld()&&shared.session.Carried().stock){shared.carriedOwner=shared.session.Identity();shared.carriedUnit=shared.session.Carried();}}
static bool SameMagazineGun(const Owner& a,const Owner& b){return a.player==b.player&&a.equipment==b.equipment&&a.weapon==b.weapon&&a.configuration==b.configuration&&a.inventoryReference==b.inventoryReference&&a.lifetime==b.lifetime;}
static void Abort(unsigned reason=0){
    ClearFast();AcquireSRWLockExclusive(&lock);
    NoteAbortLocked(reason);
    RememberCarriedLocked();
    if(shared.session.Busy())shared.restoreVisual=true;
    shared.session.Abort();shared.mailbox.Clear();shared.inputAllowed=false;shared.returningAttached=false;++shared.revision;
#if defined(METRO_TEST_HARNESS)
    shared.trial=false;
#endif
    ReleaseSRWLockExclusive(&lock);
}
static void PublishFast(const NativeState& native){
    bool eligible=false,busy=false,blocks=false,detached=false,valid=false;unsigned visual=0;ULONGLONG observed=0;
    AcquireSRWLockShared(&lock);
    valid=shared.nativeValid&&shared.native.owner==native.owner;observed=shared.observedAt;
    busy=shared.session.Busy();
    eligible=valid&&shared.inputAllowed&&shared.renderReady&&shared.renderOwner==native.owner
        &&(busy||G->frame_no-shared.renderFrame<=1);
#if defined(METRO_TEST_HARNESS)
    eligible=eligible||(valid&&shared.trial);
#endif
    blocks=shared.session.BlocksFire();
    const auto phase=shared.session.State();
    detached=busy&&!shared.returningAttached&&(phase==Phase::Extracting||phase==Phase::AwaitUnload||phase==Phase::Held||phase==Phase::Empty||phase==Phase::Inserting);
    visual=phase==Phase::Empty?(std::min)(native.ammo.capacity,native.ammo.reserve):shared.session.Carried().stock?shared.session.Carried().amount:native.ammo.magazine;
    ReleaseSRWLockShared(&lock);
    if(!valid){ClearFast();return;}
    InterlockedExchange(&fastValid,0);
    InterlockedExchangePointer(&fastWeapon,reinterpret_cast<void*>(native.owner.weapon));
    InterlockedExchangePointer(&fastPlayer,reinterpret_cast<void*>(native.owner.player));
    InterlockedExchangePointer(&fastEquipment,reinterpret_cast<void*>(native.owner.equipment));
    InterlockedExchangePointer(&fastConfiguration,reinterpret_cast<void*>(native.owner.configuration));
    InterlockedExchange64(&fastTick,LONG64(observed));
    InterlockedExchange(&fastVisualCount,LONG(visual));InterlockedExchange(&fastVisual,busy?1:0);
    InterlockedExchange(&fastBlocksFire,blocks?1:0);InterlockedExchange(&fastEligible,eligible?1:0);
    InterlockedExchange(&fastDetached,detached?1:0);
    InterlockedExchange(&fastValid,1);
}
static void HookAuto(void* weapon){
    const bool owned=FastOwner(weapon)&&InterlockedCompareExchange(&fastEligible,0,0)!=0;
    if(owned)++automaticDepth;
    originalAuto(weapon);
    if(owned)--automaticDepth;
}
static void HookRequest(void* weapon,int reason){
    bool skip=false;
    if(automaticDepth&&FastOwner(weapon)&&InterlockedCompareExchange(&fastEligible,0,0)){
        __try {const auto w=static_cast<BYTE*>(weapon);
            skip=*reinterpret_cast<unsigned*>(w+0x448)==0&&w[0xb38]==0
                &&(w[0xca8]==0||w[0xca8]==3)&&(w[0x708]==0||w[0x708]==5||w[0x708]==6);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    if(skip){
#if defined(METRO_TEST_HARNESS)
        AcquireSRWLockExclusive(&lock);++shared.automaticSuppressed;ReleaseSRWLockExclusive(&lock);
#endif
        return;
    }
    if(FastOwner(weapon)&&!automaticDepth)Abort(0x200);
    originalRequest(weapon,reason);
}
static bool HookInput(void* machine,int action,int flags,int argument){
    const auto weapon=static_cast<BYTE*>(machine)-0x700;
    if(FastOwner(weapon)){
        if(action==29&&(flags&1)&&InterlockedCompareExchange(&fastBlocksFire,0,0)){
#if defined(METRO_TEST_HARNESS)
            AcquireSRWLockExclusive(&lock);++shared.fireSuppressed;ReleaseSRWLockExclusive(&lock);
#endif
            return true;
        }
        // Use (35) always reaches Metro. Explicit native reload/type actions
        // release physical ownership before their existing eligibility logic.
        if(action==31||action==32||action==73||action==74)Abort(0x100+action);
    }
    return originalInput(machine,action,flags,argument);
}
static unsigned VisualCount(void* weapon,unsigned count){
    return FastOwner(weapon)&&InterlockedCompareExchange(&fastVisual,0,0)
        ?unsigned(InterlockedCompareExchange(&fastVisualCount,0,0)):count;
}
static void HookFollower(void* weapon,unsigned count){originalFollower(weapon,VisualCount(weapon,count));}
static void HookVisibility(void* weapon,unsigned count){originalVisibility(weapon,VisualCount(weapon,count));}

// Ignore another HUD while it is lowering; invalidate only a current active
// gun that fails this profile. No registry/hierarchy searches run in this path.
enum class ReadResult { Ignore, Unsupported, Valid };
static ReadResult Read(void* hud,NativeState& out){
    if(!base||!hud)return ReadResult::Ignore;
    __try {
        const auto table=*reinterpret_cast<const BYTE* const**>(hud);
        if(table[0x68/8]!=base+0x2b4070)return ReadResult::Ignore;
        const auto root=*reinterpret_cast<BYTE**>(base+0xd01ea8);if(!root)return ReadResult::Unsupported;
        const auto holder=*reinterpret_cast<BYTE**>(root+0x38);if(!holder)return ReadResult::Unsupported;
        const auto reference=*reinterpret_cast<BYTE**>(holder+0xa0);if(!reference)return ReadResult::Unsupported;
        const auto object=*reinterpret_cast<BYTE**>(reference);if(!object)return ReadResult::Unsupported;
        const auto player=object-0xa0;WeaponNativeSnapshot equipment{};
        if(!ReadWeaponNative(player,&equipment,base))return ReadResult::Unsupported;
        const auto e=static_cast<BYTE*>(equipment.equipment);
        const unsigned slot=*reinterpret_cast<WORD*>(e+0x6a0);if(!slot||slot>3)return ReadResult::Unsupported;
        const auto kind=*reinterpret_cast<WORD*>(e+0x100+(slot-1)*0x1e0);if(kind>3)return ReadResult::Unsupported;
        static const unsigned types[]={1,2,16,6};const auto item=*reinterpret_cast<BYTE**>(e+0x38+8*types[kind]);
        if(!item||item[0xaa]!=types[kind])return ReadResult::Unsupported;
        const auto weapon=item-0x430;
        if(*reinterpret_cast<void**>(static_cast<BYTE*>(hud)+0x110)!=weapon+8)return ReadResult::Ignore;
        const auto vt=*reinterpret_cast<const BYTE* const**>(weapon);
        if(kind!=1||reinterpret_cast<const BYTE*>(vt)!=base+0xa454a0
            ||vt[0x12e0/8]!=base+0x2f54f0||vt[0x1340/8]!=base+0x2c0a60
            ||vt[0x1348/8]!=base+0x2c0910||vt[0x10d0/8]!=base+0x2e7300||vt[0x10d8/8]!=base+0x2e72d0
            ||(*reinterpret_cast<const BYTE* const**>(weapon+0x700))[0]!=base+0x2e6230)return ReadResult::Unsupported;
        const auto configuration=*reinterpret_cast<BYTE**>(weapon+0x1b8);if(!configuration)return ReadResult::Unsupported;
        Owner owner;owner.player=reinterpret_cast<std::uintptr_t>(player);owner.equipment=reinterpret_cast<std::uintptr_t>(e);
        owner.weapon=reinterpret_cast<std::uintptr_t>(weapon);owner.configuration=reinterpret_cast<std::uintptr_t>(configuration);
        owner.inventoryReference=reinterpret_cast<std::uintptr_t>(reference);
        owner.lifetime=ManualReloadEngineLifetime(owner.player);if(!owner.lifetime)return ReadResult::Unsupported;
        AcquireSRWLockShared(&sEquipmentLock);owner.epoch=sEquipmentSnapshot.body.epoch;ReleaseSRWLockShared(&sEquipmentLock);
        owner.viewGeneration=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
        owner.recenter=GetControllerRecenterGeneration();
        unsigned maximum=0;AcquireSRWLockShared(&lock);
        if(shared.capacityOwner==owner)maximum=shared.capacity;ReleaseSRWLockShared(&lock);
        if(!maximum){int mode=1;maximum=capacity(weapon,&mode);if(!mode||maximum!=30)return ReadResult::Unsupported;
            AcquireSRWLockExclusive(&lock);shared.capacityOwner=owner;shared.capacity=maximum;ReleaseSRWLockExclusive(&lock);}
        const auto stockReference=*reinterpret_cast<BYTE**>(weapon+0xa50);if(!stockReference)return ReadResult::Unsupported;
        const auto stockObject=*reinterpret_cast<BYTE**>(stockReference);if(!stockObject)return ReadResult::Unsupported;
        const auto stock=stockObject-0xa0;const auto stockTable=*reinterpret_cast<const BYTE* const**>(stock);
        if(stockTable[0xe78/8]!=base+0x1ce444||stockTable[0xe70/8]!=base+0x2b2720)return ReadResult::Unsupported;
        NativeState next;next.owner=owner;next.hud=hud;next.current=weapon[0x708];next.target=weapon[0x70a]&127;next.pending=weapon[0x70b]&127;
        next.ammo.stock=reinterpret_cast<std::uintptr_t>(stock);next.ammo.magazine=*reinterpret_cast<unsigned*>(weapon+0x448);
        next.ammo.chamber=weapon[0xb38];next.ammo.reserve=*reinterpret_cast<unsigned*>(stock+0x4f4);
        next.ammo.capacity=maximum;next.ammo.type=weapon[0xca8];
        next.allowed=equipment.quiet&&equipment.kind==1&&equipment.pendingKind==1&&equipment.state==1&&equipment.pendingState==1;
        next.quiet=next.allowed&&next.current==0&&next.target==0&&next.pending==0;
        if(!owner.Valid()||!next.ammo.Valid())return ReadResult::Unsupported;
        out=next;return ReadResult::Valid;
    }__except(EXCEPTION_EXECUTE_HANDLER){return ReadResult::Unsupported;}
}
static bool TransferCommand(const Command& command,const NativeState& before,Ack& ack){
    ack.owner=command.owner;ack.sequence=command.sequence;ack.before=before.ammo;
    if(command.owner!=before.owner||!before.quiet||!command.expected.SamePool(before.ammo)
        ||command.expected.magazine!=before.ammo.magazine||command.expected.chamber!=before.ammo.chamber)return false;
    __try {
        ack.issued=true;
        transfer(reinterpret_cast<void*>(before.owner.weapon),command.action==Action::Unload?0x7fffffff:int(command.amount),1,command.action==Action::Unload?1:0);
        NativeState after;if(Read(before.hud,after)!=ReadResult::Valid||after.owner!=before.owner||!after.quiet)return false;
        ack.after=after.ammo;ack.verified=ack.before.SamePool(ack.after)&&ack.before.Total()==ack.after.Total();
        return ack.verified;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void Tick(void* hud){
    if(!installed||!VRMenu::ManualReloadActive())return;
    NativeState next;const auto read=Read(hud,next);if(read==ReadResult::Ignore)return;
    if(read!=ReadResult::Valid){Abort(0x300);AcquireSRWLockExclusive(&lock);shared.nativeValid=false;ReleaseSRWLockExclusive(&lock);return;}
    Command command;bool claimed=false;
    AcquireSRWLockExclusive(&lock);
    const bool wasBusy=shared.session.Busy();
    RememberCarriedLocked();
    shared.native=next;shared.nativeValid=true;shared.observedAt=GetTickCount64();
    if(wasBusy&&(shared.session.Identity()!=next.owner||!shared.session.NativeAmmo().SamePool(next.ammo)))NoteAbortLocked(0x500);
    shared.session.Observe(next.owner,next.ammo);
    if(SameMagazineGun(shared.magazineOwner,next.owner)){
        if(next.ammo.magazine){shared.magazineDetached=shared.magazineSeated=false;shared.seatedUnit={};}
        else if(next.quiet&&shared.session.State()==Phase::Ready){
            if(shared.magazineDetached)shared.session.RestoreEmptyMagazine();
            else if(shared.magazineSeated&&shared.session.RestoreSeated(next.owner,next.ammo,shared.seatedUnit)&&shared.session.Pending().Valid()){
                shared.mailbox.Publish(shared.session.Pending());shared.queuedAt=GetTickCount64();
            }
        }
    }
    if(wasBusy&&!shared.session.Busy())shared.restoreVisual=true;
    const auto phase=shared.session.State();
    const bool chamberShot=next.allowed&&(phase==Phase::Held||phase==Phase::Empty)&&next.ammo.magazine==0
        &&(next.current==0||next.current==5||next.current==6)
        &&(next.target==0||next.target==5||next.target==6)
        &&(next.pending==0||next.pending==5||next.pending==6);
    if(!next.quiet&&!chamberShot&&shared.session.Busy()){NoteAbortLocked(0x501);shared.session.Abort();shared.mailbox.Clear();shared.restoreVisual=true;}
    if(shared.session.Pending().Valid()&&next.quiet){
        if(GetTickCount64()-shared.queuedAt>500){
            Ack expired;expired.owner=shared.session.Identity();expired.sequence=shared.session.Pending().sequence;
            NoteAbortLocked(0x502);shared.session.Acknowledge(expired);shared.mailbox.Clear();shared.restoreVisual=true;
        }else claimed=shared.mailbox.Claim(next.owner,command);
    }
    ReleaseSRWLockExclusive(&lock);
    if(claimed){
        Ack ack;TransferCommand(command,next,ack);
        AcquireSRWLockExclusive(&lock);shared.receipt=ack;
        if(!ack.issued||!ack.verified)NoteAbortLocked(0x503);
        const bool accepted=shared.session.Acknowledge(ack);shared.mailbox.Clear();
        RememberCarriedLocked();
        if(accepted&&command.action==Action::Unload){shared.magazineOwner=ack.owner;shared.magazineDetached=true;shared.magazineSeated=false;shared.seatedUnit={};}
        if(accepted&&command.action==Action::Load){shared.magazineOwner=ack.owner;shared.magazineDetached=shared.magazineSeated=false;shared.seatedUnit={};}
#if defined(METRO_TEST_HARNESS)
        if(ack.issued)++shared.commands;
#endif
        if(!accepted||!shared.session.Busy())shared.restoreVisual=true;
        ReleaseSRWLockExclusive(&lock);
        // Re-read the authoritative result; never publish the command's old counts.
        if(Read(hud,next)!=ReadResult::Valid){Abort(0x301);return;}
        AcquireSRWLockExclusive(&lock);shared.native=next;shared.session.Observe(next.owner,next.ammo);ReleaseSRWLockExclusive(&lock);
    }
    PublishFast(next);
    unsigned count=next.ammo.magazine;bool apply=false;
    AcquireSRWLockExclusive(&lock);
    if(shared.session.Busy()){
        const auto phase=shared.session.State();count=phase==Phase::Empty?(std::min)(next.ammo.capacity,next.ammo.reserve):shared.session.Carried().stock?shared.session.Carried().amount:next.ammo.magazine;
        apply=shared.visualOwner!=next.owner||shared.visualCount!=count;
    }else apply=shared.restoreVisual;
    if(apply&&next.quiet){shared.visualOwner=next.owner;shared.visualCount=count;shared.restoreVisual=false;}else apply=false;
    ReleaseSRWLockExclusive(&lock);
    if(apply){__try {originalFollower(reinterpret_cast<void*>(next.owner.weapon),count);originalVisibility(reinterpret_cast<void*>(next.owner.weapon),count);}__except(EXCEPTION_EXECUTE_HANDLER){Abort(0x302);}}
}
}

static void ManualReloadNativeHudUpdate(void* hud){ManualReloadRuntime::Tick(hud);}
static void InstallManualReloadNative(){
    using namespace ManualReloadRuntime;
    if(attempted||!VRMenu::ManualReloadActive())return;
    base=reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));if(!base)return;attempted=true;
    static const BYTE autoBytes[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x01,0x48,0x8b,0xd9};
    static const BYTE inputBytes[]={0x48,0x83,0xec,0x28,0x44,0x8b,0xd2,0x41,0x83,0xea,0x20,0x74};
    static const BYTE requestBytes[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
    static const BYTE transferBytes[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48};
    static const BYTE capacityBytes[]={0x48,0x89,0x54,0x24,0x10,0x55,0x41,0x54,0x41,0x56,0x48,0x83};
    static const BYTE visualBytes[]={0x0f,0xb6,0x81,0x08,0x07,0,0,0x3c,0x36,0x77,0x10,0x49};
    SIZE_T ids[5]={};
    __try {
        if(memcmp(base+0x2b88c0,autoBytes,sizeof(autoBytes))||memcmp(base+0x2e6230,inputBytes,sizeof(inputBytes))
            ||memcmp(base+0x2baf00,requestBytes,sizeof(requestBytes))||memcmp(base+0x2f54f0,transferBytes,sizeof(transferBytes))
            ||memcmp(base+0x2c11e0,capacityBytes,sizeof(capacityBytes))||memcmp(base+0x2e7300,visualBytes,sizeof(visualBytes))
            ||memcmp(base+0x2e72d0,visualBytes,sizeof(visualBytes))){LogInfo("VRPose manual reload: unsupported native signatures\n");return;}
        DWORD error=0;
        error=cHookMgr.Hook(ids,reinterpret_cast<LPVOID*>(&originalAuto),base+0x2b88c0,HookAuto);
        if(!error)error=cHookMgr.Hook(ids+1,reinterpret_cast<LPVOID*>(&originalRequest),base+0x2baf00,HookRequest);
        if(!error)error=cHookMgr.Hook(ids+2,reinterpret_cast<LPVOID*>(&originalInput),base+0x2e6230,HookInput);
        if(!error)error=cHookMgr.Hook(ids+3,reinterpret_cast<LPVOID*>(&originalFollower),base+0x2e7300,HookFollower);
        if(!error)error=cHookMgr.Hook(ids+4,reinterpret_cast<LPVOID*>(&originalVisibility),base+0x2e72d0,HookVisibility);
        if(error){for(unsigned i=0;i<5;++i)if(ids[i])cHookMgr.Unhook(ids[i]);LogInfo("VRPose manual reload: native adapter unavailable error=%u\n",unsigned(error));return;}
        transfer=reinterpret_cast<Transfer>(base+0x2f54f0);capacity=reinterpret_cast<Capacity>(base+0x2c11e0);installed=true;
        LogInfo("VRPose manual reload: scoped native adapter ready\n");
    }__except(EXCEPTION_EXECUTE_HANDLER){for(unsigned i=0;i<5;++i)if(ids[i])cHookMgr.Unhook(ids[i]);ClearFast();}
}

#if defined(METRO_TEST_HARNESS)
extern "C" bool MetroManualReloadAbortState(std::uint64_t* out,unsigned words){
    if(!out||words<40)return false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    memcpy(out,ManualReloadRuntime::shared.lastAbort,sizeof(ManualReloadRuntime::shared.lastAbort));
    memcpy(out+24,ManualReloadRuntime::shared.lastPresentation,sizeof(ManualReloadRuntime::shared.lastPresentation));
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);return true;
}
// Cold private acceptance entry points. No transport, input simulation or
// diagnostics run unless a process-owned probe explicitly invokes one.
extern "C" bool MetroManualReloadTrial(unsigned action){
    using namespace ManualReloadRuntime;
    if(!installed||!VRMenu::ManualReloadActive())return false;
    bool result=false;AcquireSRWLockExclusive(&lock);
    if(shared.nativeValid&&shared.native.quiet&&GetTickCount64()-shared.observedAt<250){
        shared.session.Observe(shared.native.owner,shared.native.ammo);
        switch(action){
        case 0:result=shared.session.BeginExtraction(false);break;
        case 1:result=shared.session.FinishExtraction();break;
        case 2:result=shared.session.Stow();break;
        case 3:result=shared.session.PickUpFresh();break;
        case 4:result=shared.session.BeginInsertion();break;
        case 5:result=shared.session.FinishInsertion();break;
        case 6:result=shared.session.FinishCycle();break;
        case 7:shared.session.Abort();shared.mailbox.Clear();shared.restoreVisual=true;result=true;break;
        default:break;
        }
        if(result){shared.trial=action!=7;
            if(shared.session.Pending().Valid()){shared.mailbox.Publish(shared.session.Pending());shared.queuedAt=GetTickCount64();}}
    }
    ReleaseSRWLockExclusive(&lock);return result;
}
extern "C" bool MetroManualReloadState(std::uint64_t* out,unsigned words){
    using namespace ManualReloadRuntime;if(!out||words<32)return false;
    AcquireSRWLockShared(&lock);
    const auto& n=shared.native;const auto& receipt=shared.receipt;
    const std::uint64_t data[32]={installed?1u:0u,VRMenu::ManualReloadActive()?1u:0u,shared.nativeValid?1u:0u,shared.renderReady?1u:0u,
        n.owner.weapon,n.owner.player,n.owner.equipment,n.ammo.stock,n.ammo.magazine,n.ammo.chamber,n.ammo.reserve,n.ammo.capacity,n.ammo.type,
        n.current,n.target,n.pending,unsigned(shared.session.State()),shared.session.Carried().amount,shared.session.Pending().sequence,
        receipt.sequence,(receipt.issued?1u:0u)|(receipt.verified?2u:0u),shared.commands,shared.automaticSuppressed,shared.fireSuppressed,
        n.owner.epoch,n.owner.viewGeneration,n.owner.recenter,receipt.before.magazine,receipt.before.chamber,receipt.before.reserve,
        receipt.after.magazine,receipt.after.reserve};
    memcpy(out,data,sizeof(data));ReleaseSRWLockShared(&lock);return true;
}
#endif
