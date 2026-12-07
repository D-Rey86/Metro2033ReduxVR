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
    bool allowed=false,quiet=false,bastard=false,bullpup=false,beltBox=false,vsv=false,tikhar=false,helsing=false,hellbreath=false,flame=false,extended=false;
    unsigned kind=0;
};
static SRWLOCK lock=SRWLOCK_INIT;
struct MagazineState {
    enum class Position { Attached, Detached, Seated };
    Owner owner;
    Unit seated;
    Position position=Position::Attached;
};
struct Shared {
    Session session;
    Mailbox mailbox;
    NativeState native;
    Ack receipt;
    Owner capacityOwner;
    Owner carriedOwner;Unit carriedUnit;
    // Metro stores one weapon per inventory kind. Each retains its own
    // acknowledged magazine position while another weapon is drawn.
    MagazineState magazines[4];
    unsigned capacity=0;std::uint64_t capacityVisualIdentity=0;
    Owner pouchOwner;
    bool pouchMilitary=false;
    ULONGLONG observedAt=0,queuedAt=0;
    bool nativeValid=false,inputAllowed=false,renderReady=false,restoreVisual=false,mechanismBlocks=false;
    Owner visualOwner;
    Owner renderOwner;
    unsigned renderFrame=~0u;
    bool returningAttached=false;
    std::uint64_t revision=0;
    unsigned visualCount=~0u;
};
static Shared shared;
static BYTE* base=nullptr;
static bool installed=false,attempted=false,abzatsInstalled=false,tikharInstalled=false,helsingInstalled=false,hellbreathInstalled=false,flameInstalled=false;
static volatile PVOID fastWeapon=nullptr,fastPlayer=nullptr,fastEquipment=nullptr,fastConfiguration=nullptr;
static volatile LONG fastValid=0,fastBlocksFire=0,fastVisual=0,fastVisualCount=0;
static volatile LONG fastDetached=0;
static volatile LONG64 fastTick=0;
using Auto=void(*)(void*);
using AutoOnDraw=int(*)(void*);
using SetTarget=void(*)(void*,unsigned char);
using Request=void(*)(void*,int);
using Input=bool(*)(void*,int,int,int);
using Visual=void(*)(void*,unsigned);
using Transfer=int(*)(void*,int,int,int);
using Capacity=unsigned(*)(void*,int*);
static Auto originalAuto=nullptr;
static AutoOnDraw originalAutoOnDraw=nullptr;
static SetTarget originalSetTarget=nullptr;
static Request originalRequest=nullptr;
static Input originalInput=nullptr;
static Visual originalFollower=nullptr,originalVisibility=nullptr,originalAbzatsVisibility=nullptr;
static Input originalAbzatsInput=nullptr,originalTikharInput=nullptr,originalFlameInput=nullptr;
static Visual originalTikharFollower=nullptr,originalTikharVisibility=nullptr;
static Transfer transfer=nullptr,bastardTransfer=nullptr;
static Capacity capacity=nullptr;
static thread_local void* manualTypeMachine=nullptr;

static Stock PouchStock(const Ammo& ammo,bool military){
    return ammo.StockFor(ammo.selectable?(military?3u:0u):ammo.type);
}
static unsigned PreviewCount(const Ammo& ammo,const Session& session){
    // This count drives native geometry qualification. The pouch renders its
    // selected count separately, so moving the trigger cannot change it.
    if(session.State()==Phase::Empty)
        return (std::min)(ammo.capacity,(std::max)(ammo.reserve,ammo.alternate.reserve));
    return session.Carried().stock?session.Carried().amount:ammo.magazine;
}

static void ClearFast(){
    InterlockedExchange(&fastBlocksFire,0);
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
        const unsigned kind=*reinterpret_cast<WORD*>(e+0x100+(slot-1)*0x1e0);
        const auto spec=ManualReloadNativeProfile::Find(std::uintptr_t(*reinterpret_cast<const BYTE**>(w)-base),kind);
        return spec.Valid()&&(!spec.ordinaryAmmo||(spec.input==0x3024d0?abzatsInstalled:((spec.input==0x2e3a70&&flameInstalled)||(spec.input==0x304c50&&hellbreathInstalled)||(spec.input==0x2cb9b0&&tikharInstalled&&(spec.capacity!=8||helsingInstalled)))))&&*reinterpret_cast<WORD*>(e+0x100+(slot-1)*0x1e0)==spec.kind
            &&*reinterpret_cast<BYTE**>(e+spec.InventoryOffset())==w+0x430
            &&*reinterpret_cast<void**>(w+0x1b8)==InterlockedCompareExchangePointer(&fastConfiguration,nullptr,nullptr);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void RememberCarriedLocked(){if(shared.session.HandHeld()&&shared.session.Carried().stock){shared.carriedOwner=shared.session.Identity();shared.carriedUnit=shared.session.Carried();}}
static bool SameMagazineGun(const Owner& a,const Owner& b){return a.player==b.player&&a.equipment==b.equipment&&a.weapon==b.weapon&&a.configuration==b.configuration&&a.inventoryReference==b.inventoryReference&&a.lifetime==b.lifetime;}
static bool MagazineDetachedLocked(const NativeState& native){
    const auto& magazine=shared.magazines[native.kind];
    return !native.ammo.magazine&&magazine.position==MagazineState::Position::Detached
        &&SameMagazineGun(magazine.owner,native.owner);
}
static void Abort(unsigned=0){
    ClearFast();AcquireSRWLockExclusive(&lock);
    RememberCarriedLocked();
    if(shared.session.Busy())shared.restoreVisual=true;
    shared.session.Abort();shared.mailbox.Clear();shared.inputAllowed=false;shared.returningAttached=false;shared.mechanismBlocks=false;
    shared.pouchMilitary=false;++shared.revision;
    ReleaseSRWLockExclusive(&lock);
}
static void PublishFast(const NativeState& native){
    bool busy=false,blocks=false,detached=false,valid=false;unsigned visual=0;ULONGLONG observed=0;
    AcquireSRWLockShared(&lock);
    valid=shared.nativeValid&&shared.native.owner==native.owner;observed=shared.observedAt;
    busy=shared.session.Busy();
    blocks=shared.session.BlocksFire()||shared.mechanismBlocks;
    const auto phase=shared.session.State();
    detached=busy&&!shared.returningAttached&&(phase==Phase::Extracting||phase==Phase::AwaitUnload||phase==Phase::Held||phase==Phase::Empty||phase==Phase::Inserting);
    visual=PreviewCount(native.ammo,shared.session);
    ReleaseSRWLockShared(&lock);
    if(!valid){ClearFast();return;}
    InterlockedExchange(&fastValid,0);
    InterlockedExchangePointer(&fastWeapon,reinterpret_cast<void*>(native.owner.weapon));
    InterlockedExchangePointer(&fastPlayer,reinterpret_cast<void*>(native.owner.player));
    InterlockedExchangePointer(&fastEquipment,reinterpret_cast<void*>(native.owner.equipment));
    InterlockedExchangePointer(&fastConfiguration,reinterpret_cast<void*>(native.owner.configuration));
    InterlockedExchange64(&fastTick,LONG64(observed));
    InterlockedExchange(&fastVisualCount,LONG(visual));InterlockedExchange(&fastVisual,busy?1:0);
    InterlockedExchange(&fastBlocksFire,blocks?1:0);
    InterlockedExchange(&fastDetached,detached?1:0);
    InterlockedExchange(&fastValid,1);
}
// Native auto-reload can run during draw and before the first HUD/render
// receipt. Use the live player and equipment identity at the native seam.
static bool SuppressAutomatic(void* weapon)
{
    if (!weapon) return false;
    __try {
        const auto w = static_cast<const BYTE*>(weapon);
        const auto owner = *reinterpret_cast<const BYTE* const*>(w + 0x118);
        const auto equipment = *reinterpret_cast<const void* const*>(w + 0x4b8);
        if (!owner || !equipment) return false;
        const auto root = *reinterpret_cast<const BYTE* const*>(base + 0xd01ea8);
        const auto holder = root ? *reinterpret_cast<const BYTE* const*>(root + 0x38) : nullptr;
        const auto reference = holder ? *reinterpret_cast<const BYTE* const*>(holder + 0xa0) : nullptr;
        const auto player = reference ? *reinterpret_cast<const BYTE* const*>(reference) : nullptr;
        if (!player || *reinterpret_cast<const BYTE* const*>(owner) != player
            || *reinterpret_cast<const void* const*>(player - 0xa0 + 0xb70) != equipment)
            return false;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void HookAuto(void* weapon)
{
    if (!SuppressAutomatic(weapon)) originalAuto(weapon);
}

static int HookAutoOnDraw(void* weapon)
{
    if (!SuppressAutomatic(weapon)) return originalAutoOnDraw(weapon);

    return 0;
}

static void HookSetTarget(void* machine, unsigned char target)
{
    // The native type selectors tail-call target 49. Only the synchronous
    // owned physical load defers that animation to the manual reload.
    if(target==49&&machine==manualTypeMachine)return;
    // These empty-trigger paths request reload state 9 directly, even
    // after the weapon's automatic reload call has been suppressed.
    const auto caller = _ReturnAddress();
    if (target == 9 && (caller == base + 0x2f2b42 || caller == base + 0x300bc6)
        && SuppressAutomatic(static_cast<BYTE*>(machine) - 0x700)) {

        return;
    }
    originalSetTarget(machine, target);
}

static void HookRequest(void* weapon,int reason){
    if(FastOwner(weapon))Abort(0x200);
    ManualReloadLooseRuntime::RevolverExplicit(weapon);
    originalRequest(weapon,reason);
}
static bool HandleInput(void* machine,int action,int flags,int argument,Input original,bool secondary){
    const auto weapon=static_cast<BYTE*>(machine)-0x700;
    if(FastOwner(weapon)){
        if((action==29||(secondary&&action==30))&&(flags&1)&&InterlockedCompareExchange(&fastBlocksFire,0,0)){
            return true;
        }
        // Use (35) always reaches Metro. Explicit native reload/type actions
        // release physical ownership before their existing eligibility logic.
        if(action==31||action==32||action==73||action==74)Abort(0x100+action);
    }
    return original(machine,action,flags,argument);
}
static bool HookInput(void* m,int a,int f,int p){return HandleInput(m,a,f,p,originalInput,false);}
static bool HookFlameInput(void* m,int a,int f,int p){return HandleInput(m,a,f,p,originalFlameInput,false);}
static bool HookTikharInput(void* m,int a,int f,int p){return HandleInput(m,a,f,p,originalTikharInput,false);}
static bool HookAbzatsInput(void* m,int a,int f,int p){return HandleInput(m,a,f,p,originalAbzatsInput,true);}
static unsigned VisualCount(void* weapon,unsigned count){
    return FastOwner(weapon)&&InterlockedCompareExchange(&fastVisual,0,0)
        ?unsigned(InterlockedCompareExchange(&fastVisualCount,0,0)):count;
}
static void HookFollower(void* weapon,unsigned count){originalFollower(weapon,VisualCount(weapon,count));}
static void HookVisibility(void* weapon,unsigned count){originalVisibility(weapon,VisualCount(weapon,count));}
static void HookTikharFollower(void* w,unsigned count){originalTikharFollower(w,VisualCount(w,count));}
static void HookTikharVisibility(void* w,unsigned count){originalTikharVisibility(w,VisualCount(w,count));}
static void HookAbzatsVisibility(void* weapon,unsigned count){originalAbzatsVisibility(weapon,VisualCount(weapon,count));}

// Ignore another HUD while it is lowering; invalidate only a current active
// gun that fails this profile. No registry/hierarchy searches run in this path.
enum class ReadResult { Ignore, Unsupported, Valid };
// Arrow stock has its own native class and count API, not the rifle A50 cache.
// The lookup searches the equipment's item array. Firing can replace its first
// matching item while the old arrow object still has a valid class and methods.
static Owner arrowStockOwner;
static BYTE* arrowStock=nullptr;
static BYTE* const* arrowStockItems=nullptr;
static unsigned arrowStockItemCount=0,arrowStockIndex=0;
static BYTE* ArrowStock(const Owner& owner,BYTE* weapon,bool refresh=false){
    const auto equipment=*reinterpret_cast<BYTE**>(weapon+0x4b8);
    if(reinterpret_cast<std::uintptr_t>(equipment)!=owner.equipment)return nullptr;
    const auto items=*reinterpret_cast<BYTE* const**>(equipment+0xf0);
    const unsigned count=*reinterpret_cast<const WORD*>(equipment+0xfa);
    if(!items||!count)return nullptr;
    if(refresh||arrowStockOwner!=owner||!arrowStock||items!=arrowStockItems||count!=arrowStockItemCount
        ||items[arrowStockIndex]!=arrowStock){
        using Descriptor=void*(*)(void*);using Lookup=BYTE*(*)(void*,void*,int);
        const auto table=*reinterpret_cast<const BYTE* const**>(weapon);
        if(table[0xed0/8]!=base+0x2c0db0)return nullptr;
        const auto equipmentTable=*reinterpret_cast<const BYTE* const**>(equipment);
        if(reinterpret_cast<const BYTE*>(equipmentTable)!=base+0xad7c30||equipmentTable[0xd0/8]!=base+0x4f7230)return nullptr;
        auto descriptor=reinterpret_cast<Descriptor>(const_cast<BYTE*>(table[0xed0/8]))(weapon);
        if(descriptor!=weapon+0xb28)return nullptr;
        auto resolved=reinterpret_cast<Lookup>(const_cast<BYTE*>(equipmentTable[0xd0/8]))(equipment,descriptor,0);
        arrowStock=nullptr;
        if(!resolved)return nullptr;
        unsigned index=0;
        while(index<count&&items[index]!=resolved)++index;
        if(index==count)return nullptr;
        arrowStockOwner=owner;arrowStock=resolved;arrowStockItems=items;arrowStockItemCount=count;arrowStockIndex=index;
    }
    if(!arrowStock)return nullptr;const auto table=*reinterpret_cast<const BYTE* const**>(arrowStock);
    if(reinterpret_cast<const BYTE*>(table)!=base+0xa0fa80||table[0x1f8/8]!=base+0x1ea2f0||table[0x200/8]!=base+0x1ea2f8){arrowStock=nullptr;return nullptr;}
    return arrowStock;
}
static Stock AlternateRifleStock(const Owner& owner,BYTE* weapon,unsigned type,bool refresh=false){
    struct Cache {
        Owner owner;
        BYTE* const* items=nullptr;
        BYTE* item=nullptr;
        unsigned count=0,index=0,type=0;
    };
    static thread_local Cache cache;
    auto* equipment=reinterpret_cast<BYTE*>(owner.equipment);
    const auto items=*reinterpret_cast<BYTE* const**>(equipment+0xf0);
    const auto count=*reinterpret_cast<const WORD*>(equipment+0xfa);
    if(!items||!count)return {};
    if(refresh||cache.owner!=owner||cache.type!=type||cache.items!=items||cache.count!=count
        ||(cache.item&&items[cache.index]!=cache.item)){
        cache={owner,items,nullptr,count,0,type};
        const auto table=*reinterpret_cast<const BYTE* const**>(equipment);
        if(reinterpret_cast<const BYTE*>(table)!=base+0xad7c30||table[0xd0/8]!=base+0x4f7230)return {};
        using Lookup=BYTE*(*)(void*,void*,int);
        const auto lookup=reinterpret_cast<Lookup>(base+0x4f7230);
        auto* item=lookup(equipment,weapon+(type==3?0xc98:0xb28),0);
        if(!item)return {};
        unsigned index=0;
        while(index<count&&items[index]!=item)++index;
        if(index==count)return {};
        cache.item=item;cache.index=index;
    }
    if(!cache.item)return {};
    const auto table=*reinterpret_cast<const BYTE* const**>(cache.item);
    if(reinterpret_cast<const BYTE*>(table)!=base+0xa0e420||table[0x418/8]!=base+0x1d6440)return {};
    // The qualified accessor is the native -0x430 item-to-stock adjustment.
    const auto stock=cache.item-0x430;
    const auto stockTable=*reinterpret_cast<const BYTE* const**>(stock);
    if(reinterpret_cast<const BYTE*>(stockTable)!=base+0xa0d4e0
        ||stockTable[0xe78/8]!=base+0x1ce444||stockTable[0xe70/8]!=base+0x2b2720)return {};
    return {reinterpret_cast<std::uintptr_t>(stock),*reinterpret_cast<const unsigned*>(stock+0x4f4)};
}
// Exhibition's training setup forces the Bastard into the active slot while
// expressly allowing that primary slot. Reloading can use the held weapon
// without taking over the authored equipment selection.
static bool TrainingAllowsHeldReload(const BYTE* player,const BYTE* equipment,unsigned slot){
    const auto* record=equipment+0x100+(slot-1)*0x1e0;
    if(*reinterpret_cast<const WORD*>(record+0x12)!=3||*reinterpret_cast<const WORD*>(equipment+0x6c2)!=3)
        return false;
    const auto count=*reinterpret_cast<const volatile WORD*>(player+0x15d2);
    const auto capacity=*reinterpret_cast<const volatile WORD*>(player+0x15d0);
    const auto entries=*reinterpret_cast<const BYTE* volatile const*>(player+0x15c8);
    if(!entries||!count||count>capacity)return false;
    const auto* entry=entries+(count-1)*24;
    const auto owner=*reinterpret_cast<const BYTE* volatile const*>(entry);
    if(!owner||*reinterpret_cast<const BYTE* const*>(owner)!=base+0xb5c020
        ||*reinterpret_cast<const volatile DWORD*>(entry+8)!=1||owner[0x81]!=1||owner[0x6a]!=1)
        return false;
    MemoryBarrier();
    return *reinterpret_cast<const volatile LONG*>(player+0x15dc)==0
        &&count==*reinterpret_cast<const volatile WORD*>(player+0x15d2)
        &&entries==*reinterpret_cast<const BYTE* volatile const*>(player+0x15c8)
        &&owner==*reinterpret_cast<const BYTE* volatile const*>(entry);
}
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
        const bool bastard=reinterpret_cast<const BYTE*>(vt)==base+0xa41b90;
        const bool bullpup=reinterpret_cast<const BYTE*>(vt)==base+0xa5d970;
        const bool beltBox=reinterpret_cast<const BYTE*>(vt)==base+0xa7dd60;
        const bool vsv=reinterpret_cast<const BYTE*>(vt)==base+0xa4ff50;
        const bool tikhar=reinterpret_cast<const BYTE*>(vt)==base+0xa64450;
        const bool flame=reinterpret_cast<const BYTE*>(vt)==base+0xa6f4b0;
        const bool hellbreath=reinterpret_cast<const BYTE*>(vt)==base+0xa81990;
        const bool helsing=reinterpret_cast<const BYTE*>(vt)==base+0xa67ec0;
        const auto spec=ManualReloadNativeProfile::Find(std::uintptr_t(reinterpret_cast<const BYTE*>(vt)-base),kind);
        if(!spec.Valid()||(beltBox&&!abzatsInstalled)||(tikhar&&!tikharInstalled)||(helsing&&!helsingInstalled)||(hellbreath&&!hellbreathInstalled)||(flame&&!flameInstalled)||kind!=spec.kind||types[kind]!=spec.pool
            ||vt[0x12e0/8]!=base+spec.transfer||vt[0x1340/8]!=base+0x2c0a60
            ||vt[0x1348/8]!=base+0x2c0910||vt[0x10d0/8]!=base+spec.follower||vt[0x10d8/8]!=base+spec.visibility
            ||(!spec.ordinaryAmmo&&vt[0xec0/8]!=base+0x2e6630)
            ||(*reinterpret_cast<const BYTE* const**>(weapon+0x700))[0]!=base+spec.input
            ||((beltBox||tikhar||helsing||hellbreath||flame)&&(vt[0xec0/8]!=base+(helsing?0x2cf740:0x2c0080)||vt[0x13d8/8]!=base+0x1ced94)))return ReadResult::Unsupported;
        const auto configuration=*reinterpret_cast<BYTE**>(weapon+0x1b8);if(!configuration)return ReadResult::Unsupported;
        Owner owner;owner.player=reinterpret_cast<std::uintptr_t>(player);owner.equipment=reinterpret_cast<std::uintptr_t>(e);
        owner.weapon=reinterpret_cast<std::uintptr_t>(weapon);owner.configuration=reinterpret_cast<std::uintptr_t>(configuration);
        owner.inventoryReference=reinterpret_cast<std::uintptr_t>(reference);
        owner.lifetime=ManualReloadEngineLifetime(owner.player);if(!owner.lifetime)return ReadResult::Unsupported;
        AcquireSRWLockShared(&sEquipmentLock);owner.epoch=sEquipmentSnapshot.body.epoch;ReleaseSRWLockShared(&sEquipmentLock);
        owner.viewGeneration=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
        owner.recenter=GetControllerRecenterGeneration();
        std::uint64_t visualIdentity=0;AcquireSRWLockShared(&WorldCollisionRuntime::lock);visualIdentity=WorldCollisionRuntime::gun.identity;ReleaseSRWLockShared(&WorldCollisionRuntime::lock);
        unsigned maximum=0;AcquireSRWLockShared(&lock);
        if(shared.capacityOwner==owner&&shared.capacityVisualIdentity==visualIdentity)maximum=shared.capacity;ReleaseSRWLockShared(&lock);
        if(!maximum){int mode=1;maximum=capacity(weapon,&mode);if(!mode||!spec.AcceptsCapacity(maximum))return ReadResult::Unsupported;
            AcquireSRWLockExclusive(&lock);shared.capacityOwner=owner;shared.capacity=maximum;shared.capacityVisualIdentity=visualIdentity;ReleaseSRWLockExclusive(&lock);}
        // These are the same embedded descriptor and per-weapon unlimited
        // flag used by the Bastard's native transfer. That branch deliberately
        // clears the finite stock reference and loads directly into the gun.
        const unsigned ammoType=spec.ordinaryAmmo?0:weapon[0xca8];
        const bool unlimited=bastard&&weapon[0xbe0]!=0&&vt[0x13d8/8]==base+0x2e6060
            &&!(weapon[(ammoType==2||ammoType==3?0xbf8:0xa88)+0x7c]&8);
        const bool allowed=equipment.kind==spec.kind&&equipment.pendingKind==spec.kind
            &&equipment.state==1&&equipment.pendingState==1
            &&(equipment.quiet||PracticeAllowsHeldWeapon(equipment)||
                (unlimited&&equipment.settled&&TrainingAllowsHeldReload(player,e,slot)));
        BYTE* stock=nullptr;
        if(helsing){
            // Only bind a new item for the local gun once the firing state is
            // settled. A projectile can temporarily satisfy the arrow lookup.
            const auto rounds=*reinterpret_cast<const unsigned*>(weapon+0x448);
            bool shotSettled=false;
            if(allowed&&!weapon[0x708]&&!(weapon[0x70a]&127)&&!(weapon[0x70b]&127)){
                AcquireSRWLockShared(&lock);
                shotSettled=shared.native.owner==owner&&(!shared.native.quiet||shared.native.ammo.magazine!=rounds);
                ReleaseSRWLockShared(&lock);
            }
            stock=ArrowStock(owner,weapon,shotSettled);if(!stock)return ReadResult::Unsupported;
        }
        else if(!unlimited){
            const auto stockReference=*reinterpret_cast<BYTE**>(weapon+0xa50);if(!stockReference)return ReadResult::Unsupported;
            const auto stockObject=*reinterpret_cast<BYTE**>(stockReference);if(!stockObject)return ReadResult::Unsupported;
            stock=stockObject-0xa0;const auto stockTable=*reinterpret_cast<const BYTE* const**>(stock);
            if(flame&&reinterpret_cast<const BYTE*>(stockTable)!=base+0xa0d4e0)return ReadResult::Unsupported;
            if(stockTable[0xe78/8]!=base+0x1ce444||stockTable[0xe70/8]!=base+0x2b2720)return ReadResult::Unsupported;
        }
        NativeState next;next.owner=owner;next.extended=!bastard&&!bullpup&&!beltBox&&!vsv&&!tikhar&&!helsing&&!hellbreath&&!flame&&maximum==45;next.hud=hud;next.bastard=bastard;next.bullpup=bullpup;next.beltBox=beltBox;next.vsv=vsv;next.tikhar=tikhar;next.helsing=helsing;next.hellbreath=hellbreath;next.flame=flame;next.current=weapon[0x708];next.target=weapon[0x70a]&127;next.pending=weapon[0x70b]&127;
        // The gun identity is an opaque pool token in unlimited mode. A fresh
        // magazine can supply up to one capacity without using finite stock.
        next.ammo.stock=unlimited?owner.weapon:reinterpret_cast<std::uintptr_t>(stock);
        next.ammo.magazine=*reinterpret_cast<unsigned*>(weapon+0x448);
        next.ammo.chamber=weapon[0xb38];next.ammo.reserve=unlimited?maximum:*reinterpret_cast<unsigned*>(stock+(helsing?0x18c:0x4f4));
        next.ammo.fuel=flame;next.ammo.capacity=maximum;next.ammo.cycleWhenEmpty=spec.cycleWhenEmpty;next.ammo.type=ammoType;
        next.ammo.unlimited=unlimited;
        next.ammo.selectable=!unlimited&&!spec.ordinaryAmmo&&vt[0x14c0/8]==base+0x2e6aa0&&vt[0x14c8/8]==base+0x2e6af0
            &&vt[0xed8/8]==base+0x1dc144;
        if(next.ammo.selectable&&(next.ammo.type==0||next.ammo.type==3)){
            next.ammo.alternate=AlternateRifleStock(owner,weapon,next.ammo.type==0?3:0);
            if(next.ammo.alternate.item==next.ammo.stock||next.ammo.alternate.reserve>0x7fffffffu)next.ammo.alternate={};
        }
        next.allowed=allowed;next.kind=kind;
        next.quiet=next.allowed&&next.current==0&&next.target==0&&next.pending==0;
        if(!owner.Valid()||!next.ammo.Valid())return ReadResult::Unsupported;
        out=next;return ReadResult::Valid;
    }__except(EXCEPTION_EXECUTE_HANDLER){return ReadResult::Unsupported;}
}
static bool SwitchAndLoad(const Command& command,const NativeState& before,Transfer load,Ack& ack){
    const auto& ammo=before.ammo;
    const auto& unit=command.unit;
    auto* weapon=reinterpret_cast<BYTE*>(before.owner.weapon);
    if(!ammo.selectable||ammo.magazine||!command.amount||command.amount>ammo.capacity
        ||ammo.Total()>0x7fffffffu||manualTypeMachine||!originalInput||!originalSetTarget)return false;
    const auto stock=AlternateRifleStock(before.owner,weapon,unit.type,true);
    if(!stock.item||stock.item!=unit.stock||stock.reserve!=ammo.alternate.reserve||command.amount>stock.reserve)return false;
    ack.issued=true;
    auto* machine=weapon+0x700;
    manualTypeMachine=machine;
    __try {
        originalInput(machine,unit.type==3?73:74,1,0);
    }__finally{
        manualTypeMachine=nullptr;
    }
    if(weapon[0xca8]!=(unit.type==3?1:2))return false;
    // The native typed unload reconciles the old chamber and selects the
    // new stock. A subsequent bounded fill is the existing physical load.
    load(weapon,0x7fffffff,1,1);
    NativeState empty;
    if(Read(before.hud,empty)!=ReadResult::Valid||empty.owner!=before.owner||!empty.quiet
        ||empty.ammo.type!=unit.type||empty.ammo.stock!=stock.item||empty.ammo.reserve!=stock.reserve
        ||empty.ammo.magazine||empty.ammo.chamber||!empty.ammo.ReturnedStock(ammo))return false;
    load(weapon,int(command.amount),1,0);
    NativeState after;
    if(Read(before.hud,after)!=ReadResult::Valid||after.owner!=before.owner||!after.quiet)return false;
    ack.after=after.ammo;
    const unsigned loaded=ack.after.magazine+ack.after.chamber;
    ack.verified=empty.ammo.SamePool(ack.after)&&ack.after.Total()==stock.reserve&&loaded&&loaded<=command.amount
        &&ack.after.ReturnedStock(ammo);
    return ack.verified;
}
static bool TransferCommand(const Command& command,const NativeState& before,Ack& ack){
    ack.owner=command.owner;ack.sequence=command.sequence;ack.before=before.ammo;
    if(command.owner!=before.owner||!before.quiet||!command.expected.SamePool(before.ammo)
        ||command.expected.magazine!=before.ammo.magazine||command.expected.chamber!=before.ammo.chamber)return false;
    __try {
        const auto commandTransfer=before.tikhar?reinterpret_cast<Transfer>(base+0x2ce640):before.vsv?reinterpret_cast<Transfer>(base+0x2f6850):before.bullpup?reinterpret_cast<Transfer>(base+0x2f9680):before.bastard?bastardTransfer:transfer;
        if(!commandTransfer)return false;
        if(command.action==Action::Load&&command.unit.type!=before.ammo.type)
            return SwitchAndLoad(command,before,commandTransfer,ack);
        ack.issued=true;
        if(before.flame){
            auto* weapon=reinterpret_cast<BYTE*>(before.owner.weapon);const auto ref=*reinterpret_cast<BYTE**>(weapon+0xa50);if(!ref)return false;auto* stock=*reinterpret_cast<BYTE**>(ref)-0xa0;
            if(reinterpret_cast<std::uintptr_t>(stock)!=before.ammo.stock)return false;
            const bool unload=command.action==Action::Unload;
            const unsigned amount=unload?before.ammo.magazine:command.amount;
            if((!unload&&(amount>before.ammo.reserve||amount>before.ammo.capacity-before.ammo.magazine))
                ||(unload&&std::uint64_t(before.ammo.reserve)+amount>0x7fffffffu))return false;
            using SetMagazine=void(*)(void*,int,int);using SetStock=void(*)(void*,int);
            const float pressure=*reinterpret_cast<const float*>(weapon+0xbf0);
            reinterpret_cast<SetMagazine>(base+0x2c0a60)(weapon,int(unload?0:before.ammo.magazine+amount),0);
            reinterpret_cast<SetStock>(base+0x2b2720)(stock,int(unload?before.ammo.reserve+amount:before.ammo.reserve-amount));
            reinterpret_cast<Visual>(base+0x1ea620)(weapon,unload?0:before.ammo.magazine+amount);
            if(memcmp(&pressure,weapon+0xbf0,sizeof(pressure)))return false;
        }else if(before.hellbreath){
            auto* weapon=reinterpret_cast<BYTE*>(before.owner.weapon);const auto ref=*reinterpret_cast<BYTE**>(weapon+0xa50);if(!ref)return false;auto* stock=*reinterpret_cast<BYTE**>(ref)-0xa0;
            if(reinterpret_cast<std::uintptr_t>(stock)!=before.ammo.stock)return false;
            const bool unload=command.action==Action::Unload;
            const unsigned amount=unload?before.ammo.magazine:command.amount;
            if((!unload&&(amount>before.ammo.reserve||amount>before.ammo.capacity-before.ammo.magazine))
                ||(unload&&std::uint64_t(before.ammo.reserve)+amount>0x7fffffffu))return false;
            using SetMagazine=void(*)(void*,int,int);using SetStock=void(*)(void*,int);
            const float pressure=*reinterpret_cast<const float*>(weapon+0xbf0);
            reinterpret_cast<SetMagazine>(base+0x2c0a60)(weapon,int(unload?0:before.ammo.magazine+amount),0);
            reinterpret_cast<SetStock>(base+0x2b2720)(stock,int(unload?before.ammo.reserve+amount:before.ammo.reserve-amount));
            const unsigned count=unload?0:before.ammo.magazine+amount;reinterpret_cast<Visual>(base+0x305190)(weapon,count);reinterpret_cast<Visual>(base+0x2c4220)(weapon,count);
            if(memcmp(&pressure,weapon+0xbf0,sizeof(pressure)))return false;
        }else if(before.helsing){
            auto* weapon=reinterpret_cast<BYTE*>(before.owner.weapon);auto* stock=ArrowStock(before.owner,weapon,true);
            if(reinterpret_cast<std::uintptr_t>(stock)!=before.ammo.stock)return false;
            const bool unload=command.action==Action::Unload;
            const unsigned amount=unload?before.ammo.magazine:command.amount;
            if((!unload&&(amount>before.ammo.reserve||amount>before.ammo.capacity-before.ammo.magazine))
                ||(unload&&std::uint64_t(before.ammo.reserve)+amount>0x7fffffffu))return false;
            using SetMagazine=void(*)(void*,int,int);using SetStock=void(*)(void*,int);
            const float pressure=*reinterpret_cast<const float*>(weapon+0xbf0);
            reinterpret_cast<SetMagazine>(base+0x2c0a60)(weapon,int(unload?0:before.ammo.magazine+amount),0);
            reinterpret_cast<SetStock>(base+0x1ea2f0)(stock,int(unload?before.ammo.reserve+amount:before.ammo.reserve-amount));
            reinterpret_cast<Visual>(base+0x2cfb90)(weapon,0);
            if(memcmp(&pressure,weapon+0xbf0,sizeof(pressure)))return false;
        }else if(command.action==Action::Unload){
            // The full reload wrapper can select another ammo type when empty.
            // Its native unload entry returns rounds without that selection.
            // Read() qualifies these exact vtable entries before any command.
            using Unload=void(*)(void*,int);
            const auto entry=(before.beltBox||before.tikhar)?0x2c0080:0x2e6630;
            reinterpret_cast<Unload>(base+entry)(reinterpret_cast<void*>(before.owner.weapon),0);
        }else (before.beltBox?reinterpret_cast<Transfer>(base+0x302700):commandTransfer)(reinterpret_cast<void*>(before.owner.weapon),command.action==Action::Unload?0x7fffffff:int(command.amount),1,command.action==Action::Unload?1:0);
        NativeState after;if(Read(before.hud,after)!=ReadResult::Valid||after.owner!=before.owner||!after.quiet)return false;
        ack.after=after.ammo;ack.verified=ack.before.TransferPreservedSupply(ack.after);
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
    shared.session.Observe(next.owner,next.ammo);
    auto& magazine=shared.magazines[next.kind];
    if(SameMagazineGun(magazine.owner,next.owner)){
        if(next.ammo.magazine)magazine={};
        else if(next.quiet&&shared.session.State()==Phase::Ready){
            if(magazine.position==MagazineState::Position::Detached)shared.session.RestoreEmptyMagazine();
            else if(magazine.position==MagazineState::Position::Seated&&shared.session.RestoreSeated(next.owner,next.ammo,magazine.seated)&&shared.session.Pending().Valid()){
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
    if(!next.quiet&&!chamberShot&&shared.session.Busy()){shared.session.Abort();shared.mailbox.Clear();shared.restoreVisual=true;}
    if(shared.session.Pending().Valid()&&next.quiet){
        if(GetTickCount64()-shared.queuedAt>500){
            Ack expired;expired.owner=shared.session.Identity();expired.sequence=shared.session.Pending().sequence;
            shared.session.Acknowledge(expired);shared.mailbox.Clear();shared.restoreVisual=true;
        }else claimed=shared.mailbox.Claim(next.owner,command);
    }
    ReleaseSRWLockExclusive(&lock);
    if(claimed){
        Ack ack;TransferCommand(command,next,ack);
        AcquireSRWLockExclusive(&lock);shared.receipt=ack;
        const bool accepted=shared.session.Acknowledge(ack);shared.mailbox.Clear();
        RememberCarriedLocked();
        if(accepted&&command.action==Action::Unload)magazine={ack.owner,{},MagazineState::Position::Detached};
        if(accepted&&command.action==Action::Load)magazine={};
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
        count=PreviewCount(next.ammo,shared.session);
        // The native redraw can replace the preview palette even when the
        // weapon identity and desired count match the last submitted preview.
        apply=shared.restoreVisual||shared.visualOwner!=next.owner||shared.visualCount!=count;
    }else apply=shared.restoreVisual;
    if(apply&&next.quiet){shared.visualOwner=next.owner;shared.visualCount=count;shared.restoreVisual=false;}else apply=false;
    ReleaseSRWLockExclusive(&lock);
    if(apply){__try {
        if(next.flame)reinterpret_cast<Visual>(base+0x1ea620)(reinterpret_cast<void*>(next.owner.weapon),next.ammo.magazine);
        else if(next.hellbreath){reinterpret_cast<Visual>(base+0x305190)(reinterpret_cast<void*>(next.owner.weapon),count);originalTikharVisibility(reinterpret_cast<void*>(next.owner.weapon),count);}
        else if(next.helsing)reinterpret_cast<Visual>(base+0x2cfb90)(reinterpret_cast<void*>(next.owner.weapon),count);
        else if(next.tikhar){originalTikharFollower(reinterpret_cast<void*>(next.owner.weapon),count);originalTikharVisibility(reinterpret_cast<void*>(next.owner.weapon),count);}
        else if(next.vsv)reinterpret_cast<Visual>(base+0x2f6900)(reinterpret_cast<void*>(next.owner.weapon),count);
        else if(next.beltBox)originalAbzatsVisibility(reinterpret_cast<void*>(next.owner.weapon),count);
        else{originalFollower(reinterpret_cast<void*>(next.owner.weapon),count);originalVisibility(reinterpret_cast<void*>(next.owner.weapon),count);}
    }__except(EXCEPTION_EXECUTE_HANDLER){Abort(0x302);}}
}
}

static bool ManualReloadPneumaticNativeHookInstalled(){return ManualReloadRuntime::installed&&ManualReloadRuntime::tikharInstalled;}
static bool ManualReloadFlamePumpNativeHookInstalled(){return ManualReloadRuntime::installed&&ManualReloadRuntime::flameInstalled;}
static bool ManualReloadHellbreathChargeNativeHookInstalled(){return ManualReloadRuntime::installed&&ManualReloadRuntime::hellbreathInstalled;}
static bool ManualReloadPneumaticBlocked(){
    using namespace ManualReloadRuntime;const auto weapon=InterlockedCompareExchangePointer(&fastWeapon,nullptr,nullptr);
    return VRMenu::ManualReloadActive()&&FastOwner(weapon)&&InterlockedCompareExchange(&fastBlocksFire,0,0)!=0;
}
static void ManualReloadNativeHudUpdate(void* hud){ManualReloadRuntime::Tick(hud);ManualReloadLooseRuntime::Tick(hud);}
static void InstallManualReloadNative(){
    using namespace ManualReloadRuntime;
    if(attempted||!VRMenu::ManualReloadActive())return;
    base=reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));if(!base)return;attempted=true;
    static const BYTE autoBytes[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x01,0x48,0x8b,0xd9};
    static const BYTE autoOnDrawBytes[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x01,0x48,0x8b,0xd9};
    static const BYTE dupletDryReloadCall[]={0xe8,0x7e,0x94,0xf7,0xff};
    static const BYTE revolverAutoCall[]={0xe8,0xfa,0xb3,0xf6,0xff};
    static const BYTE setTargetBytes[]={0x80,0x61,0x0a,0x80,0x80,0xe2,0x7f,0x08,0x51,0x0a,0xc3};
    static const BYTE inputBytes[]={0x48,0x83,0xec,0x28,0x44,0x8b,0xd2,0x41,0x83,0xea,0x20,0x74};
    static const BYTE requestBytes[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
    static const BYTE transferBytes[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48};
    static const BYTE bastardTransferBytes[]={0x48,0x89,0x5c,0x24,0x20,0x41,0x54,0x41,0x56,0x41,0x57,0x48};
    static const BYTE capacityBytes[]={0x48,0x89,0x54,0x24,0x10,0x55,0x41,0x54,0x41,0x56,0x48,0x83};
    static const BYTE visualBytes[]={0x0f,0xb6,0x81,0x08,0x07,0,0,0x3c,0x36,0x77,0x10,0x49};
    SIZE_T ids[7]={};
    __try {
        if(memcmp(base+0x2b88c0,autoBytes,sizeof(autoBytes))||memcmp(base+0x2e6230,inputBytes,sizeof(inputBytes))
            ||memcmp(base+0x2baa90,autoOnDrawBytes,sizeof(autoOnDrawBytes))
            ||memcmp(base+0x2f2b3d,dupletDryReloadCall,sizeof(dupletDryReloadCall))
            ||memcmp(base+0x300bc1,revolverAutoCall,sizeof(revolverAutoCall))
            ||memcmp(base+0x26bfc0,setTargetBytes,sizeof(setTargetBytes))
            ||memcmp(base+0x2baf00,requestBytes,sizeof(requestBytes))||memcmp(base+0x2f54f0,transferBytes,sizeof(transferBytes))
            ||memcmp(base+0x2e62c0,bastardTransferBytes,sizeof(bastardTransferBytes))
            ||memcmp(base+0x2c11e0,capacityBytes,sizeof(capacityBytes))||memcmp(base+0x2e7300,visualBytes,sizeof(visualBytes))
            ||memcmp(base+0x2e72d0,visualBytes,sizeof(visualBytes))){LogInfo("VRPose manual reload: unsupported native signatures\n");return;}
        DWORD error=0;
        error=cHookMgr.Hook(ids,reinterpret_cast<LPVOID*>(&originalAuto),base+0x2b88c0,HookAuto);
        if(!error)error=cHookMgr.Hook(ids+1,reinterpret_cast<LPVOID*>(&originalRequest),base+0x2baf00,HookRequest);
        if(!error)error=cHookMgr.Hook(ids+2,reinterpret_cast<LPVOID*>(&originalInput),base+0x2e6230,HookInput);
        if(!error)error=cHookMgr.Hook(ids+3,reinterpret_cast<LPVOID*>(&originalFollower),base+0x2e7300,HookFollower);
        if(!error)error=cHookMgr.Hook(ids+4,reinterpret_cast<LPVOID*>(&originalVisibility),base+0x2e72d0,HookVisibility);
        if(!error)error=cHookMgr.Hook(ids+5,reinterpret_cast<LPVOID*>(&originalAutoOnDraw),base+0x2baa90,HookAutoOnDraw);
        if(!error)error=cHookMgr.Hook(ids+6,reinterpret_cast<LPVOID*>(&originalSetTarget),base+0x26bfc0,HookSetTarget);
        if(error){for(auto id:ids)if(id)cHookMgr.Unhook(id);LogInfo("VRPose manual reload: native adapter unavailable error=%u\n",unsigned(error));return;}
        transfer=reinterpret_cast<Transfer>(base+0x2f54f0);bastardTransfer=reinterpret_cast<Transfer>(base+0x2e62c0);
        capacity=reinterpret_cast<Capacity>(base+0x2c11e0);installed=true;
        ManualReloadLooseRuntime::Install();
        // A failed new-family hook leaves every previously supported gun intact.
        static const BYTE abzatsInput[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89};
        static const BYTE abzatsVisual[]={0x40,0x53,0x57,0x48,0x83,0xec,0x28,0x8b,0xfa,0x48,0x8b,0xd9};
        SIZE_T extra[2]={};
        if(!memcmp(base+0x3024d0,abzatsInput,sizeof(abzatsInput))&&!memcmp(base+0x302fc0,abzatsVisual,sizeof(abzatsVisual))){
            DWORD failure=cHookMgr.Hook(extra,reinterpret_cast<LPVOID*>(&originalAbzatsInput),base+0x3024d0,HookAbzatsInput);
            if(!failure)failure=cHookMgr.Hook(extra+1,reinterpret_cast<LPVOID*>(&originalAbzatsVisibility),base+0x302fc0,HookAbzatsVisibility);
            if(failure){for(auto id:extra)if(id)cHookMgr.Unhook(id);}
            else abzatsInstalled=true;
        }
        // These are the measured pneumatic input and native visual functions.
        // A failed pneumatic-family install leaves earlier weapon hooks intact.
        static const BYTE tikharInput[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89},tikharFollower[]={0x40,0x55,0x56,0x41,0x56,0x48,0x83,0xec,0x60,0x44,0x8b,0xf2},tikharVisibility[]={0x40,0x53,0x55,0x56,0x48,0x83,0xec,0x30,0x8b,0xea,0x48,0x8d},tikharTransfer[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
        SIZE_T pneumatic[3]={};
        if(!memcmp(base+0x2cb9b0,tikharInput,sizeof(tikharInput))&&!memcmp(base+0x2c4060,tikharFollower,sizeof(tikharFollower))
            &&!memcmp(base+0x2c4220,tikharVisibility,sizeof(tikharVisibility))&&!memcmp(base+0x2ce640,tikharTransfer,sizeof(tikharTransfer))){
            DWORD failure=cHookMgr.Hook(pneumatic,reinterpret_cast<LPVOID*>(&originalTikharInput),base+0x2cb9b0,HookTikharInput);
            if(!failure)failure=cHookMgr.Hook(pneumatic+1,reinterpret_cast<LPVOID*>(&originalTikharFollower),base+0x2c4060,HookTikharFollower);
            if(!failure)failure=cHookMgr.Hook(pneumatic+2,reinterpret_cast<LPVOID*>(&originalTikharVisibility),base+0x2c4220,HookTikharVisibility);
            if(failure){for(auto id:pneumatic)if(id)cHookMgr.Unhook(id);}
            else tikharInstalled=true;
        }
        // Same measured pneumatic input hook; no duplicate hook is installed.
        static const BYTE helsingTransfer[]={0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x48,0x83,0xec,0x20,0x48};
        static const BYTE helsingSetMagazine[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89};
        static const BYTE helsingSetStock[]={0x89,0x91,0x8c,0x01,0x00,0x00,0xc3,0xcc,0x8b,0x81,0x8c,0x01};
        static const BYTE helsingVisibility[]={0x40,0x57,0x48,0x83,0xec,0x30,0x48,0x8b,0xf9,0xe8,0x32,0x4a};
        helsingInstalled=tikharInstalled
            &&!memcmp(base+0x2cf5d0,helsingTransfer,sizeof(helsingTransfer))
            &&!memcmp(base+0x2c0a60,helsingSetMagazine,sizeof(helsingSetMagazine))
            &&!memcmp(base+0x1ea2f0,helsingSetStock,sizeof(helsingSetStock))
            &&!memcmp(base+0x2cfb90,helsingVisibility,sizeof(helsingVisibility))
            ;
        // Hellbreath wrapper reaches the existing pneumatic input hook.
        static const BYTE hellbreathInput[]={0xe9,0x5b,0x6d,0xfc,0xff,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc};
        static const BYTE hellbreathTransfer[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48};
        static const BYTE hellbreathFollower[]={0xb8,0x01,0x00,0x00,0x00,0x85,0xd2,0x0f,0x44,0xd0,0xe9,0xc1};
        hellbreathInstalled=tikharInstalled
            &&!memcmp(base+0x304c50,hellbreathInput,sizeof(hellbreathInput))
            &&!memcmp(base+0x304c70,hellbreathTransfer,sizeof(hellbreathTransfer))
            &&!memcmp(base+0x305190,hellbreathFollower,sizeof(hellbreathFollower))
            ;
        // Flame handles firing in its wrapper before reaching the shared
        // pneumatic input. Intercept that exact wrapper, not only2CB9B0.
        static const BYTE flameInput[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89};
        static const BYTE flameTransfer[]={0xe9,0xab,0xa9,0xfd,0xff,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc};
        static const BYTE flameFollower[]={0xe9,0x9b,0xa0,0x0f,0x00,0xcc,0xcc,0xcc,0x48,0x81,0xe9,0xf0};
        if(tikharInstalled
            &&!memcmp(base+0x2e3a70,flameInput,sizeof(flameInput))
            &&!memcmp(base+0x2e01d0,flameTransfer,sizeof(flameTransfer))
            &&!memcmp(base+0x1ea620,flameFollower,sizeof(flameFollower))
            ){SIZE_T hook=0;flameInstalled=!cHookMgr.Hook(&hook,reinterpret_cast<LPVOID*>(&originalFlameInput),base+0x2e3a70,HookFlameInput);if(!flameInstalled&&hook)cHookMgr.Unhook(hook);}
    }__except(EXCEPTION_EXECUTE_HANDLER){for(auto id:ids)if(id)cHookMgr.Unhook(id);ClearFast();}
}
