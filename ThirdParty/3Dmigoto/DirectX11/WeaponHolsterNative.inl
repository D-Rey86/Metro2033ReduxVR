// Opt-in prototype. Native equipment requests run on the existing input
// dispatcher; completed equipment state and rendering remain engine-owned.
static volatile LONG sWeaponHolsterPending=0;
static volatile LONG sWeaponHolsterOwned=0;
static volatile PVOID sWeaponHolsterEquipment=NULL;
static volatile LONG sWeaponHolsterTick=0;
static volatile LONG sWeaponHolsterCompleted=0;
static volatile LONG sWeaponFreePrimaryEmpty=0;
// The native hand palette continues changing while Metro puts the gun away.
static std::atomic<bool> sStableWeaponGrip{false};
static volatile LONG sWeaponHolsterSavedKind=0xffff;
static volatile LONG sWeaponHolsterBodyMounts=0;
constexpr LONG kToggleSavedWeapon=1, kFirstWeaponSelection=2, kSwapBackpackWeapon=kFirstWeaponSelection+3;
constexpr LONG kAutoStowWeapon = kSwapBackpackWeapon + 1;
static std::atomic<unsigned> sHolsteredWeaponVisualReady{0};
struct StoredWeaponLoadout {
    unsigned frame=~0u;
    unsigned drawn=WeaponHolster::NoWeapon;
    WeaponHolster::Layout layout;
    HolsteredWeaponAssets::Model visuals[3]={};
};
static StoredWeaponLoadout sStoredWeaponLoadout;
static std::atomic<unsigned> sOriginalLeftHandWeaponFrame{~0u};
static void* sWeaponMountEquipment=nullptr;
static WeaponHolster::Inventory sWeaponMountInventory;
static WeaponHolster::Layout sWeaponMountLayout;
static WeaponHolster::BackpackSwap sQueuedBackpackSwap, sBackpackSwapInFlight;
static const void* sQueuedReleasedWeapon = nullptr;
struct HolsterVisualIdentity {
    const BYTE *weapon=nullptr,*table=nullptr,*name=nullptr;
    HolsteredWeaponAssets::Model model=HolsteredWeaponAssets::Model::Count;
};
static HolsterVisualIdentity sHolsterVisualIdentities[3];
// The frame poll and native input dispatcher may run on different threads.
// Never observe or cancel a half-written request. Neither path waits on a lock.
static volatile LONG sWeaponHolsterBusy=0;
static WeaponHolster::Press sWeaponShoulderPress;
static WeaponHolster::GripRelease sAutoHolsterGrip;
static std::atomic<bool> sAutoHolsterGripHeld{false};
static WeaponHolster::EntryFeedback sWeaponShoulderFeedback;
static BYTE* sWeaponHolsterNativeBase=NULL;
typedef void*(*tWeaponPrimaryFallback)(void*,void*,int,int);
static tWeaponPrimaryFallback sWeaponPrimaryFallback=NULL;
typedef void(*tWeaponEquipmentCommit)(void*,int,BYTE,int,int,int,int,int);
static tWeaponEquipmentCommit sWeaponEquipmentCommit=NULL;
static bool WeaponHolsterSuppressFire(){return InterlockedCompareExchange(&sWeaponHolsterOwned,0,0)!=0;}
bool UsesOriginalLeftHandWeaponOrientation(){
    if (!VRMenu::OriginalLeftHandGunsActive()) return false;
    const unsigned frame = sOriginalLeftHandWeaponFrame.load(std::memory_order_relaxed);
    return frame != ~0u && G->frame_no - frame <= 1;
}
static bool AutoHolsterGripHeld(){
    return VRMenu::GetSettings().autoHolster && sAutoHolsterGripHeld.load(std::memory_order_relaxed);
}

static void ResetAutoHolsterGrip(){
    sAutoHolsterGrip = {};
    sAutoHolsterGripHeld.store(false, std::memory_order_relaxed);
}

static void ResetWeaponHolster(){
    sStableWeaponGrip.store(false,std::memory_order_relaxed);
    InterlockedExchange(&sWeaponHolsterOwned,0);
    InterlockedExchange(&sWeaponHolsterPending,0);
    InterlockedExchange(&sWeaponHolsterCompleted,0);
    InterlockedExchange(&sWeaponFreePrimaryEmpty,0);
    InterlockedExchangePointer(&sWeaponHolsterEquipment,NULL);
    InterlockedExchange(&sWeaponHolsterSavedKind,0xffff);
    InterlockedExchange(&sWeaponHolsterBodyMounts,0);
    sStoredWeaponLoadout={};
    sOriginalLeftHandWeaponFrame.store(~0u, std::memory_order_relaxed);
    sQueuedBackpackSwap={};
    sBackpackSwapInFlight={};
    sQueuedReleasedWeapon = nullptr;
    ResetAutoHolsterGrip();
    for(auto& identity:sHolsterVisualIdentities)identity={};
}
struct WeaponNativeSnapshot {
    void* equipment;
    WORD kind,pendingKind;
    BYTE state,pendingState;
    bool quiet,settled;
};
static bool NativeLayerAllowsTrackedWeapons(const BYTE* player,const BYTE* base){
    if(!player||!base)return false;
    __try {
        const auto* layer=*reinterpret_cast<const BYTE* const volatile*>(player+0x15C8);
        if(!layer||*reinterpret_cast<const volatile LONG*>(player+0x15DC)
            ||*reinterpret_cast<const volatile WORD*>(player+0x15D0)!=1
            ||*reinterpret_cast<const volatile WORD*>(player+0x15D2)!=1)return false;
        const auto* node=*reinterpret_cast<const BYTE* const volatile*>(layer);
        if(!node||*reinterpret_cast<const BYTE* const*>(node)!=base+0xB5C020
            ||*reinterpret_cast<const volatile DWORD*>(layer+8)!=1
            ||*reinterpret_cast<const volatile DWORD*>(layer+16)!=1
            ||node[0x81]!=1||node[0x68]!=1||node[0x69]!=1||node[0x6A]!=1||node[0x78]!=1)return false;
        MemoryBarrier();
        return !*reinterpret_cast<const volatile LONG*>(player+0x15DC)
            &&*reinterpret_cast<const volatile WORD*>(player+0x15D2)==1
            &&*reinterpret_cast<const BYTE* const volatile*>(player+0x15C8)==layer
            &&*reinterpret_cast<const BYTE* const volatile*>(layer)==node;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool ReadWeaponNative(void* player,WeaponNativeSnapshot* out,const BYTE* nativeBase=nullptr){
    if(!player||!out)return false;
    __try {
        const BYTE* base=nativeBase?nativeBase:sWeaponHolsterNativeBase;
        BYTE* e=*(BYTE**)((BYTE*)player+0xB70);
        void** vt=e?*(void***)e:NULL;
        if(!base||!vt||vt[0x48/8]!=base+0x4F8D30||vt[0xC8/8]!=base+0x4F70D0
            ||vt[0x230/8]!=base+0x4FE470||*(DWORD*)(e+0xE8)!=1)return false;
        const WORD slot=*(WORD*)(e+0x6A0);
        if(slot<1||slot>3)return false;
        const BYTE* record=e+0x100+(slot-1)*0x1E0;
        WeaponNativeSnapshot next={e,*(WORD*)record,*(WORD*)(e+0x6B0),record[2],e[0x6B2],false,false};
        next.settled=*(LONG*)((BYTE*)player+0x15DC)==0&&*(void**)(e+0x6E0)==NULL;
        BYTE* manager=*(BYTE**)(base+0xD01E50);
        BYTE* menu=manager?*(BYTE**)(manager+8):NULL;
        next.settled=next.settled&&menu&&*(DWORD*)(menu+0x128)==0;
        for(unsigned i=0x1A;i<=0x21;++i)
            if(i==0x1A?(record[i]!=0xFF||e[0x6B0+i]!=0xFF):(record[i]!=0||e[0x6B0+i]!=0))next.settled=false;
        const WORD allowed=*reinterpret_cast<const WORD*>(record+0x12);
        const WORD pendingAllowed=*reinterpret_cast<const WORD*>(e+0x6C2);
        // A live inventory layer can leave every weapon and the inventory UI
        // available. Validate its native node before admitting grip commands.
        next.quiet=next.settled&&((!allowed&&!pendingAllowed&&!*reinterpret_cast<const WORD*>(static_cast<BYTE*>(player)+0x15D2))
            ||(allowed==1&&pendingAllowed==1&&NativeLayerAllowsTrackedWeapons(static_cast<BYTE*>(player),base)));
        if(e!=*(BYTE**)((BYTE*)player+0xB70)||slot!=*(WORD*)(e+0x6A0))return false;
        *out=next;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static constexpr BYTE kPrimaryWeaponPools[]={1,2,16};
static bool NativePrimarySlotsVacant(const WeaponNativeSnapshot& native){
    const auto* equipment=static_cast<const BYTE*>(native.equipment);
    for(const auto pool:kPrimaryWeaponPools){
        if(*reinterpret_cast<const void* const*>(equipment+0x38+8*pool))return false;
    }
    return true;
}
// Exhibition keeps an inventory layer active at the training counter.
// The player can switch between the loan and the starting revolver there.
static bool TrainingAllowsHeldModel(const BYTE* base,const BYTE* player,const BYTE* equipment,unsigned slot){
    if(!base||!player||!equipment||slot<1||slot>3)return false;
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
static BYTE* ReadPrimaryWeapon(const WeaponNativeSnapshot& native,unsigned kind){
    if(!WeaponHolster::PrimaryWeapon(kind))return nullptr;
    __try {
        const unsigned pool=kPrimaryWeaponPools[kind];
        auto* const payload=*reinterpret_cast<BYTE* const*>(static_cast<BYTE*>(native.equipment)+0x38+8*pool);
        return payload&&payload[0xaa]==pool?payload-0x430:nullptr;
    }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}

// Keep the exception local to the two training models. Do not relax the
// shared inventory checks for pickups, scripts or any other restriction layer.
static bool ExhibitionTrainingPair(const BYTE* base,const BYTE* player,const WeaponNativeSnapshot& native){
    if(!base||!native.settled||native.quiet)return false;
    __try {
        const auto* e=static_cast<const BYTE*>(native.equipment);
        if(!TrainingAllowsHeldModel(base,player,e,*reinterpret_cast<const WORD*>(e+0x6a0)))return false;
        const BYTE* loan=ReadPrimaryWeapon(native,1);
        const BYTE* sidearm=ReadPrimaryWeapon(native,0);
        return loan&&sidearm&&*reinterpret_cast<const BYTE* const*>(loan)==base+0xa41b90
            &&*reinterpret_cast<const WORD*>(loan+0x108)==64777&&loan[0xbe0]
            &&*reinterpret_cast<const BYTE* const*>(sidearm)==base+0xa7a460&&sidearm[0xbe0]
            &&!*reinterpret_cast<const void* const*>(e+0xb8);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool ReadHolsterState(void* player,WeaponNativeSnapshot& native){
    if(!ReadWeaponNative(player,&native))return false;
    // Only the holster poll and its dispatch see this local permission. Check
    // again at dispatch so a queued request cannot cross a script transition.
    if((native.kind<2||(WeaponHolsterSuppressFire()&&WeaponHolster::EmptyPrimary(native.kind,native.state)))
        &&ExhibitionTrainingPair(sWeaponHolsterNativeBase,static_cast<const BYTE*>(player),native))
        native.quiet=true;
    return true;
}

using NativeAttachmentEnabled=bool (*)(const BYTE*,int);
static NativeAttachmentEnabled ResolveNativeAttachmentEnabled(const BYTE* base){
    static constexpr BYTE signature[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
    const auto* target=base+0x2d0bb0;
    static const auto enabled=memcmp(target,signature,sizeof(signature))?nullptr:
        reinterpret_cast<NativeAttachmentEnabled>(target);
    return enabled;
}

static LONG ReadActiveScopeScaleMilli(const BYTE** hellbreathOptic=nullptr, bool hellbreathOnly=false){
    constexpr LONG unmagnified=1000;
    const auto* base=sWeaponHolsterNativeBase;
    void* player=nullptr;
    WeaponNativeSnapshot native{};
    if(!base||!ResolveMetroPlayer(&player)||!ReadWeaponNative(player,&native,base)||native.state!=1)
        return unmagnified;
    const auto enabled=ResolveNativeAttachmentEnabled(base);
    if(!enabled)return unmagnified;
    using MountedTurretNative::Pointer;
    __try {
        const auto* weapon=ReadPrimaryWeapon(native,native.kind);
        if(!weapon||(hellbreathOnly&&Pointer(weapon)!=base+0xa81990))return unmagnified;
        const auto count=*reinterpret_cast<const WORD*>(weapon+0xb82);
        const auto* parts=reinterpret_cast<const BYTE* const*>(Pointer(weapon+0xb78));
        if(!parts||count>32)return unmagnified;
        for(unsigned i=0;i<count;++i){
            const auto* part=parts[i];
            if(!part||Pointer(part)!=base+0xaa85e0)continue;
            const auto* config=Pointer(part+0x1b8);
            if(!config)continue;
            // Stock attachment config IDs from the 2x and 4x upgrade records.
            // Hellbreath and sniper optics use the same 4x lens asset.
            const auto configId=*reinterpret_cast<const DWORD*>(config+4);
            LONG scale;
            switch(configId){
            case 0x665b2889: // weapon_scope
            case 0xf3da7a78: // weapon_optics_tihar
                scale=1744;
                break;
            case 0x47a5a1b1: // weapon_optics_hellbreath
            case 0x3dda1af5: // weapon_optics_sniper
                scale=3488;
                break;
            default:
                continue;
            }
            const auto* parent=Pointer(part+0x118);
            const auto* binding=Pointer(part+0x660);
            if(!parent||Pointer(parent)!=weapon+0xa0||!binding||Pointer(binding)!=weapon+0xa0)continue;
            // The native attachment predicate checks the equipped option mask.
            // Its read-only mode skips the attachment's activation callback.
            if(enabled(part,1)){
                if(hellbreathOptic&&configId==0x47a5a1b1)*hellbreathOptic=part;
                return scale;
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return unmagnified;
}

static HolsteredWeaponAssets::Model HolsterVisualModel(const BYTE* table,const BYTE* name){
    using Model=HolsteredWeaponAssets::Model;
    if(WorldCollisionNative::ModelPrefix(name,"wpn_preved"))return Model::Preved;
    if(WorldCollisionNative::ModelPrefix(name,"wpn_rpk"))return Model::RPK;
    if(WorldCollisionNative::ModelPrefix(name,"wpn_saiga"))return Model::Saiga;
    switch(table-sWeaponHolsterNativeBase){
    case 0xa7a460: return Model::Revolver;
    case 0xa454a0:
        return WorldCollisionNative::ModelPrefix(name,"wpn_aksu")?Model::AKSU:Model::Kalash;
    case 0xa5d970: return Model::Kalash2012;
    case 0xa41b90: return Model::Bastard;
    case 0xa769f0: return Model::Duplet;
    case 0xa72fe0:
        return WorldCollisionNative::ModelPrefix(name,"wpn_bigun")?Model::Bigun:Model::Shambler;
    case 0xa4ff50: return Model::VSV;
    case 0xa64450: return Model::Tikhar;
    case 0xa67ec0: return Model::Helsing;
    case 0xa81990: return Model::Hellbreath;
    case 0xa6f4b0: return Model::Flamethrower;
    case 0xa7dd60: return Model::Abzats;
    default: return Model::Count;
    }
}
static WeaponHolster::Inventory ReadHolsterInventory(const WeaponNativeSnapshot& native,
    HolsteredWeaponAssets::Model* visuals=nullptr){
    WeaponHolster::Inventory inventory;
    __try {
        for(unsigned kind=0;kind<3;++kind){
            const auto* weapon=ReadPrimaryWeapon(native,kind);
            if(!weapon){
                if(visuals)sHolsterVisualIdentities[kind]={};
                continue;
            }
            const auto* table=*reinterpret_cast<const BYTE* const*>(weapon);
            if(table<sWeaponHolsterNativeBase+0xa3fd20||table>sWeaponHolsterNativeBase+0xb0fd80)continue;
            inventory.present|=1u<<kind;
            if(table==sWeaponHolsterNativeBase+0xa7a460)inventory.revolvers|=1u<<kind;
            if(visuals){
                const auto* name=*reinterpret_cast<const BYTE* const*>(weapon+0x1b0);
                auto& identity=sHolsterVisualIdentities[kind];
                if(identity.weapon!=weapon||identity.table!=table||identity.name!=name)
                    identity={weapon,table,name,HolsterVisualModel(table,name)};
                visuals[kind]=identity.model;
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
    return inventory;
}

static WeaponHolster::Layout& WeaponMountsFor(void* equipment,WeaponHolster::Inventory inventory){
    if(equipment!=sWeaponMountEquipment||inventory.present!=sWeaponMountInventory.present
        ||inventory.revolvers!=sWeaponMountInventory.revolvers){
        sWeaponMountEquipment=equipment;
        sWeaponMountInventory=inventory;
        sWeaponMountLayout=WeaponHolster::PlaceWeapons(inventory);
        sBackpackSwapInFlight={};
    }
    return sWeaponMountLayout;
}

void SetHolsteredWeaponVisualReady(unsigned model){
    if(model<static_cast<unsigned>(HolsteredWeaponAssets::Model::Count))
        sHolsteredWeaponVisualReady.fetch_or(1u<<model,std::memory_order_relaxed);
}

static bool StowedRevolverForPlacement(){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return false;
    const auto loadout=sStoredWeaponLoadout;
    InterlockedExchange(&sWeaponHolsterBusy,0);
    const unsigned kind=loadout.layout[WeaponHolster::Mount::Hip];
    return G->frame_no-loadout.frame<=1&&WeaponHolster::PrimaryWeapon(kind)&&kind!=loadout.drawn
        &&loadout.visuals[kind]==HolsteredWeaponAssets::Model::Revolver
        &&(sHolsteredWeaponVisualReady.load(std::memory_order_relaxed)
            &(1u<<static_cast<unsigned>(HolsteredWeaponAssets::Model::Revolver)));
}

static EquipmentBody::Point RelativeToHipGrip(WeaponHolster::Mount mount,EquipmentBody::Point point){
    if(mount!=WeaponHolster::Mount::Hip)return point;
    const auto stock=EquipmentLayout::Anchor(EquipmentLayout::Revolver);
    const float side=VRMenu::LeftHandedActive()?-1.f:1.f;
    AcquireSRWLockShared(&sEquipmentLayoutLock);
    const auto& position=sEquipmentLayout.mounts[EquipmentLayout::Revolver];
    point.x+=stock.x-side*position[3];
    point.y+=stock.y-position[7];
    point.z+=stock.z-position[11];
    ReleaseSRWLockShared(&sEquipmentLayoutLock);
    return point;
}

#if defined(METRO_SHARED_BODY_GRAB)
static bool ReadBackpackWeaponContact(const EquipmentSnapshot& snapshot,const StoredWeaponLoadout& loadout,
    HolsteredWeaponAssets::Model& model,EquipmentBody::Point& local){
    const unsigned slot=loadout.layout[WeaponHolster::Mount::Backpack];
    if(!snapshot.rightValid||!WeaponHolster::PrimaryWeapon(slot))return false;
    model=loadout.visuals[slot];
    const unsigned asset=static_cast<unsigned>(model);
    if(asset>=static_cast<unsigned>(HolsteredWeaponAssets::Model::Count)
        ||!(sHolsteredWeaponVisualReady.load(std::memory_order_relaxed)&(1u<<asset)))return false;
    BackpackCarry::Sample pack;
    float inverse[12];
    if(!GetBackpackSample(snapshot.body,pack)||pack.owner!=0
        ||!NativeVisualReplay::MountInverse(pack.pose.m,inverse))return false;
    const auto transform=[&](unsigned row){const float* m=inverse+row*4;
        return m[0]*snapshot.right[3]+m[1]*snapshot.right[7]+m[2]*snapshot.right[11]+m[3];};
    local={transform(0),transform(1),transform(2)};
    return true;
}

static bool BackpackWeaponOwnsDirectGrip(const EquipmentSnapshot& snapshot){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return false;
    const auto loadout=sStoredWeaponLoadout;
    InterlockedExchange(&sWeaponHolsterBusy,0);
    HolsteredWeaponAssets::Model model;
    EquipmentBody::Point local;
    // Keep the extra reach padding available for a weapon in open space.
    // Where it overlaps the mask's reach, require closer contact with the gun.
    return G->frame_no-loadout.frame<=1&&ReadBackpackWeaponContact(snapshot,loadout,model,local)
        &&HolsteredWeaponAssets::AtBackpackWeapon(model,local,.025f);
}
#endif

unsigned GetHolsteredWeaponVisuals(HolsteredWeaponVisual (&out)[4]){
    if(VRMenu::GetSettings().gamepadMode||IsJournalPresented()
        ||InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return 0;
    const auto loadout=sStoredWeaponLoadout;
    InterlockedExchange(&sWeaponHolsterBusy,0);
    EquipmentSnapshot snapshot;
    if(loadout.frame!=G->frame_no||!GetEquipmentSnapshot(snapshot))return 0;
    float trackingFromBody[12];
    if(!snapshot.body.ItemTransform({},trackingFromBody))return 0;
    const float dominant=VRMenu::LeftHandedActive()?-1.f:1.f;
    using Mount=WeaponHolster::Mount;
    unsigned count=0;
    // Shoulder mounts are grip targets only. Keep their long guns out of the view.
    constexpr Mount visibleMounts[]={Mount::Hip,Mount::Backpack};
    for(const auto mount:visibleMounts){
        if(mount==Mount::Backpack&&IsEquipmentCalibrationActive())continue;
        const unsigned kind=loadout.layout[mount];
        if(!WeaponHolster::PrimaryWeapon(kind))continue;
        const auto model=static_cast<unsigned>(loadout.visuals[kind]);
        if(model>=static_cast<unsigned>(HolsteredWeaponAssets::Model::Count))continue;
        const float* parent=trackingFromBody;
        float hipPose[12];
        auto point=WeaponHolster::BodyGrip(mount);
        if(mount==Mount::Hip){
            if(!EquipmentMount(EquipmentLayout::Revolver,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::Revolver),hipPose))continue;
            parent=hipPose;
            point={};
        }
#if defined(METRO_SHARED_BODY_GRAB)
        BackpackCarry::Sample pack;
        if(mount==Mount::Backpack){
            if(!GetBackpackSample(snapshot.body,pack)||pack.owner<0)continue;
            point=HolsteredWeaponAssets::BackpackGrip(loadout.visuals[kind]);
            parent=pack.pose.m;
        }
#else
        if(mount==Mount::Backpack)continue;
#endif
        if(mount!=Mount::Backpack)point.x*=dominant;
        const float side=mount==Mount::Hip?dominant:point.x<0?-1.f:1.f;
        float local[12],tracking[12];
        HolsteredWeaponAssets::Mount(side,point,HolsteredWeaponAssets::Models[model].grip,local);
        NativeVisualReplay::MountMultiply(parent,local,tracking);
        if(!NativeVisualReplay::TrackingModelToHead(snapshot.head,tracking,TrackingWorldScale(),out[count].mount))continue;
        out[count].model=model;
        out[count++].stowed=kind!=loadout.drawn;
    }
    return count;
}
static void* HookedWeaponPrimaryFallback(void* equipment,void* record,int flags,int alternate){
    // The only direct caller is the native request normalizer. Allow it to
    // resolve every ordinary request; suppress replacement solely for our
    // empty-primary request on the current player's equipment.
    void* result=sWeaponPrimaryFallback(equipment,record,flags,alternate);
    if(WeaponHolsterSuppressFire()&&equipment==InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,NULL,NULL)
        &&(DWORD)(GetTickCount()-(DWORD)InterlockedCompareExchange(&sWeaponHolsterTick,0,0))<250){
        __try {
            const BYTE* r=(const BYTE*)record;
            const BYTE type=result?*((const BYTE*)result+0xAA):0xFF;
            if(r&&WeaponHolster::EmptyPrimary(*(WORD*)r,r[2])&&(type==1||type==2||type==16))return NULL;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    return result;
}
static void InstallWeaponHolsterNative(){
    static bool attempted=false;
    if(attempted)return;
    BYTE* base=(BYTE*)GetModuleHandleA(NULL);
    if(!base)return;
    sWeaponHolsterNativeBase=base;
    static const BYTE pick[]={0x44,0x89,0x44,0x24,0x18,0x53,0x57,0x41,0x55,0x48,0x83,0xEC,0x40};
    static const BYTE commit[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    if(memcmp(base+0x4F82F0,pick,sizeof(pick))||memcmp(base+0x502E00,commit,sizeof(commit)))return;
    attempted=true;SIZE_T id=0;
    const DWORD error=cHookMgr.Hook(&id,(LPVOID*)&sWeaponPrimaryFallback,base+0x4F82F0,HookedWeaponPrimaryFallback);
    if(!error&&sWeaponPrimaryFallback)sWeaponEquipmentCommit=(tWeaponEquipmentCommit)(base+0x502E00);
    LogInfo("VRPose weapon holster: native request adapter ready=%u error=%u\n",sWeaponEquipmentCommit?1u:0u,(unsigned)error);
}
static void DispatchWeaponHolsterLocked(){
    const LONG request=InterlockedExchange(&sWeaponHolsterPending,0);
    const auto swap=sQueuedBackpackSwap;
    sQueuedBackpackSwap={};
    const auto* releasedWeapon = sQueuedReleasedWeapon;
    sQueuedReleasedWeapon = nullptr;
    if(!request||!sWeaponEquipmentCommit)return;
    if(VRMenu::IsOpen()||IsPauseMenuExpected()||IsNativeMainMenuActive()||IsJournalPresented())return;
    void* player=NULL;WeaponNativeSnapshot native={};
    if(!ResolveMetroPlayer(&player)||!ReadHolsterState(player,native)||!native.quiet
        ||native.equipment!=InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,NULL,NULL))return;
    const bool owned=WeaponHolsterSuppressFire();
    const unsigned savedKind=(unsigned)InterlockedCompareExchange(&sWeaponHolsterSavedKind,0,0);
    const bool backpackSwap=request==kSwapBackpackWeapon;
    const bool autoStow = request == kAutoStowWeapon;
    if (autoStow && (!releasedWeapon || owned || !VRMenu::GetSettings().autoHolster
        || !IsGameplayModeActive() || IsInventoryMenuHeld() || ScriptedHandPerformanceActive()
        || ReadPrimaryWeapon(native, native.kind) != releasedWeapon)) return;
    const bool select = request >= kFirstWeaponSelection && !autoStow;
    const unsigned target=backpackSwap?swap.packed:
        select?unsigned(request-kFirstWeaponSelection):savedKind;
    const bool draw=select||owned;
    if(select){
        const auto inventory=ReadHolsterInventory(native);
        if(!WeaponHolster::PrimaryWeapon(target)||!(inventory.present&(1u<<target))
            ||native.kind==target
            ||!(WeaponHolster::FreeHandPrimary(native.kind,native.state,native.pendingKind,native.pendingState,native.quiet)
                ||WeaponHolster::ToggleAllowed(false,0,native.kind,native.state,native.pendingKind,native.pendingState)))return;
        if(backpackSwap&&(native.kind!=swap.carried||swap.CarriedMount(WeaponMountsFor(native.equipment,inventory))
                ==WeaponHolster::Mount::Count))return;
    }else if(!WeaponHolster::ToggleAllowed(draw,savedKind,native.kind,native.state,native.pendingKind,native.pendingState))return;
    BYTE* e=(BYTE*)native.equipment;
    __try {
        InterlockedExchange(&sWeaponFreePrimaryEmpty,0);
        sStableWeaponGrip.store(false,std::memory_order_relaxed);
        if(draw){
            InterlockedExchange(&sWeaponHolsterOwned,0);
            InterlockedExchange(&sWeaponHolsterCompleted,0);
            *(WORD*)(e+0x6B0)=(WORD)target;e[0x6B2]=1;
        }else {
            InterlockedExchange(&sWeaponHolsterSavedKind,native.kind);
            InterlockedExchange(&sWeaponHolsterCompleted,0);
            InterlockedExchange(&sWeaponHolsterOwned,1);
            *(WORD*)(e+0x6B0)=0xFFFF;e[0x6B2]=0xFF;
        }
        // Same update entry/arguments used after native weapon selection.
        sWeaponEquipmentCommit(e,0,0xFF,1,0,1,0,0);
        if(backpackSwap&&select)sBackpackSwapInFlight=swap;
    }__except(EXCEPTION_EXECUTE_HANDLER){
        __try {*(WORD*)(e+0x6B0)=native.pendingKind;e[0x6B2]=native.pendingState;}
        __except(EXCEPTION_EXECUTE_HANDLER){}
        ResetWeaponHolster();
    }
}
static void DispatchWeaponHolster(){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return;
    __try {DispatchWeaponHolsterLocked();}
    __finally {InterlockedExchange(&sWeaponHolsterBusy,0);}
}
static bool UpdateWeaponShoulderLocked(bool haveRight,bool grip,bool blocked,bool physicalGrip,
    bool autoBlocked,bool autoReleaseBlocked){
    InstallWeaponHolsterNative();
#if defined(METRO_CONTROLLER_GRIP_HANDS)
    if(MountedTurretKeepsHolster()){
        InterlockedExchange(&sWeaponHolsterTick,LONG(GetTickCount()));
        sOriginalLeftHandWeaponFrame.store(~0u, std::memory_order_relaxed);
        ResetAutoHolsterGrip();
        sWeaponShoulderPress.Update(false,true,~0u,0,grip,{},{});
        sWeaponShoulderFeedback.Update(false,0);return false;
    }
#endif
    EquipmentSnapshot pose={};void* player=NULL;WeaponNativeSnapshot native={};
    const bool context=!VRMenu::GetSettings().gamepadMode&&IsGameplayModeActive()&&!IsNativeMainMenuActive()
        &&!ScriptedHandPerformanceActive()
        &&ResolveMetroPlayer(&player)&&ReadHolsterState(player,native);
    if(!context){ResetWeaponHolster();sWeaponShoulderPress.Update(false,true,~0u,0,grip,{},{});
        sWeaponShoulderFeedback.Update(false,0);return false;}
    if(native.equipment!=InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,NULL,NULL)){
        ResetWeaponHolster();InterlockedExchangePointer(&sWeaponHolsterEquipment,native.equipment);
    }
    if(WeaponHolsterSuppressFire()){
        if(WeaponHolster::EmptyPrimary(native.kind,native.state))InterlockedExchange(&sWeaponHolsterCompleted,1);
        // A native selection, refusal, or authored restoration wins even if
        // the empty state was never reached. This also releases fire ownership
        // after the fallback lease expires during a long frame stall.
        else if(WeaponHolster::PrimaryWeapon(native.kind)&&native.state==1
            &&native.pendingKind==native.kind&&native.pendingState==1){
            ResetWeaponHolster();InterlockedExchangePointer(&sWeaponHolsterEquipment,native.equipment);
        }
    }
    sStableWeaponGrip.store(native.quiet && !WeaponHolsterSuppressFire()
        && WeaponHolster::PrimaryWeapon(native.kind) && native.state==1
        && native.kind==native.pendingKind && native.pendingState==1,std::memory_order_relaxed);
    // A fresh unarmed campaign checkpoint can retain a draw request for an
    // empty slot. It cannot furnish a gun or a transition for the free hand.
    const bool emptyWithVacantSelection=native.quiet
        &&WeaponHolster::EmptyPrimary(native.kind,native.state)
        &&WeaponHolster::PrimaryWeapon(native.pendingKind)&&native.pendingState==1
        &&NativePrimarySlotsVacant(native);
    InterlockedExchange(&sWeaponFreePrimaryEmpty,
        (emptyWithVacantSelection||WeaponHolster::FreeHandPrimary(
            native.kind,native.state,native.pendingKind,native.pendingState,native.quiet))?1:0);
    const DWORD now=GetTickCount();InterlockedExchange(&sWeaponHolsterTick,(LONG)now);
    const bool poseValid=haveRight&&GetEquipmentSnapshot(pose)&&pose.rightValid&&pose.body.valid;
    const EquipmentBody::Point hand{pose.right[3],pose.right[7],pose.right[11]};
    auto p=pose.body.ToLocal(hand);
    // Evaluate the same measured shoulder volume on the dominant side.
    if(VRMenu::LeftHandedActive())p.x=-p.x;
    const bool unavailable=blocked||!native.quiet||!sWeaponEquipmentCommit||IsPauseMenuExpected()||IsJournalPresented();
    using Mount=WeaponHolster::Mount;
    StoredWeaponLoadout loadout;
    loadout.frame=G->frame_no;
    loadout.drawn=native.pendingState==1?native.pendingKind:native.state==1?native.kind:WeaponHolster::NoWeapon;
    auto& assignment=WeaponMountsFor(native.equipment,ReadHolsterInventory(native,loadout.visuals));
    // The engine owns draw completion. Mounts move only when the expected
    // weapon is in hand. An interrupted or refused selection keeps both mounts.
    if(sBackpackSwapInFlight&&native.settled&&native.kind==native.pendingKind&&native.state==native.pendingState){
        if(native.kind==sBackpackSwapInFlight.packed&&native.state==1)sBackpackSwapInFlight.Apply(assignment);
        sBackpackSwapInFlight={};
    }
    loadout.layout=assignment;
    sStoredWeaponLoadout=loadout;
    if (VRMenu::OriginalLeftHandGunsActive()) {
        // Use the completed weapon identity, including the variant split for
        // AKSU and RPK, from the same inventory sample as the holster meshes.
        const bool supported = native.state == 1 && WeaponHolster::PrimaryWeapon(native.kind)
            && HolsteredWeaponAssets::AllowsOriginalLeftHandOrientation(loadout.visuals[native.kind]);
        sOriginalLeftHandWeaponFrame.store(supported ? G->frame_no : ~0u, std::memory_order_relaxed);
    }
    if (!unavailable && poseValid && WeaponHolster::PrimaryWeapon(loadout.drawn))
        QueueTutorial(VRTutorials::Tip::Holsters);
    const auto& layout=loadout.layout;
    unsigned target=WeaponHolster::NoWeapon;
    bool targetOnBody=false,targetOnPack=false;
    WeaponHolster::BackpackSwap swap;
    unsigned bodyMounts=0;
    bool insideRelease=false;
    for(unsigned i=0;i<static_cast<unsigned>(Mount::Backpack);++i){
        const auto mount=static_cast<Mount>(i);
        if(!WeaponHolster::PrimaryWeapon(layout[mount]))continue;
        bodyMounts|=1u<<i;
        const bool shoulder=WeaponHolster::IsShoulderMount(mount);
        const auto contact=RelativeToHipGrip(mount,p);
        const bool reached=shoulder?WeaponHolster::AtShoulderReach(mount,contact):WeaponHolster::AtBodyMount(mount,contact);
        insideRelease|=reached||WeaponHolster::AtBodyMount(mount,contact,true);
        if(reached){target=layout[mount];targetOnBody=true;}
    }
    InterlockedExchange(&sWeaponHolsterBodyMounts,LONG(bodyMounts));
#if defined(METRO_SHARED_BODY_GRAB)
    const unsigned packSlot=layout[Mount::Backpack];
    HolsteredWeaponAssets::Model model;
    EquipmentBody::Point packContact;
    if(poseValid&&ReadBackpackWeaponContact(pose,loadout,model,packContact)){
        insideRelease|=HolsteredWeaponAssets::AtBackpackWeapon(model,packContact,.09f);
        if(HolsteredWeaponAssets::AtBackpackWeapon(model,packContact)){
            target=packSlot;
            targetOnBody=false;
            targetOnPack=true;
            if(loadout.drawn==native.kind&&WeaponHolster::PrimaryWeapon(loadout.drawn)){
                swap={native.kind,packSlot};
                if(swap.CarriedMount(layout)==Mount::Count)swap={};
            }
        }
    }
#endif
    const bool canStow = WeaponHolster::ToggleAllowed(false,0,native.kind,native.state,
        native.pendingKind,native.pendingState);
    // Apply the wider stow reach after direct weapon selection. A stow can
    // use the current weapon's shoulder or a spare shoulder.
    if(poseValid && !WeaponHolster::PrimaryWeapon(target) && canStow
        && WeaponHolster::AtShoulderForStow(layout,native.kind,p)){
        target=native.kind;
        targetOnBody=true;
        insideRelease=true;
    }
    const bool inside=WeaponHolster::PrimaryWeapon(target);
    const bool canChoose=!sBackpackSwapInFlight&&
        (WeaponHolster::FreeHandPrimary(native.kind,native.state,native.pendingKind,native.pendingState,native.quiet)
        ||canStow);
    bool throwable=false;
#if defined(METRO_PHYSICAL_THROWABLES)
    if(grip&&targetOnBody&&sWeaponShoulderPress.Ready(inside,true)&&poseValid&&!unavailable
        &&canChoose&&!WeaponHolster::PrimaryWeapon(loadout.drawn))
        throwable=AvailableBodyThrowablePickup(pose,1,nullptr)>=0;
#endif
    const bool pressed=sWeaponShoulderPress.UpdateVolume(poseValid,unavailable||!canChoose||throwable,
        sHealingInputRightIndex,pose.body.epoch,grip,inside,insideRelease,targetOnBody||targetOnPack);
    if(pressed){
        const LONG request=swap?kSwapBackpackWeapon:
            target==native.kind?kToggleSavedWeapon:kFirstWeaponSelection+LONG(target);
        if(!InterlockedCompareExchange(&sWeaponHolsterPending,request,0))sQueuedBackpackSwap=swap;
    }
    if (VRMenu::GetSettings().autoHolster) {
        const bool trackGrip = poseValid && !autoBlocked && !pressed && !sBackpackSwapInFlight
            && !IsPauseMenuExpected() && !IsJournalPresented() && !IsInventoryMenuHeld()
            && native.state == 1;
        const auto* weapon = trackGrip ? ReadPrimaryWeapon(native, native.kind) : nullptr;
        const bool released = sAutoHolsterGrip.Update(weapon, sHealingInputRightIndex,
            pose.body.epoch, pose.recenter, physicalGrip);
        sAutoHolsterGripHeld.store(sAutoHolsterGrip.Holding(), std::memory_order_relaxed);
        if (released && !autoReleaseBlocked && native.quiet && sWeaponEquipmentCommit
            && WeaponHolster::ToggleAllowed(false, 0, native.kind, native.state, native.pendingKind, native.pendingState)
            && !InterlockedCompareExchange(&sWeaponHolsterPending, kAutoStowWeapon, 0))
            sQueuedReleasedWeapon = weapon;
    } else if (sAutoHolsterGrip.Holding()) {
        ResetAutoHolsterGrip();
    }
    const bool feedbackReady=sVRSystem&&poseValid&&!unavailable
        &&sHealingInputRightIndex<vr::k_unMaxTrackedDeviceCount
        &&sWeaponShoulderPress.Ready(inside,targetOnBody||targetOnPack)&&canChoose&&!throwable
        &&!InterlockedCompareExchange(&sWeaponHolsterPending,0,0);
    if(sWeaponShoulderFeedback.Update(feedbackReady,now))
        sVRSystem->TriggerHapticPulse(sHealingInputRightIndex,0,1800);
    return pressed;
}
static bool UpdateWeaponShoulder(bool haveRight,bool grip,bool blocked,bool physicalGrip=false,
    bool autoBlocked=true,bool autoReleaseBlocked=true){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return false;
    __try {return UpdateWeaponShoulderLocked(haveRight,grip,blocked,physicalGrip,autoBlocked,autoReleaseBlocked);}
    __finally {InterlockedExchange(&sWeaponHolsterBusy,0);}
}
#if defined(METRO_SHARED_BODY_GRAB)
// The broad mask-removal head sphere overlaps the requested head/shoulder
// draw area. Reserve that area while we own the holster; retained ownership and
// measured filter contact still take priority in the shared router.
// Only atomic ownership is read here: the press state remains behind its
// existing busy gate. An unarmed repeat in this area must not remove the mask.
static bool WeaponShoulderDrawAreaOwned(const EquipmentSnapshot& snapshot,bool exactGrip=false){
    if(!IsNativePrimaryEmptyForFreeHand())return false;
    auto point=snapshot.body.ToLocal({snapshot.right[3],snapshot.right[7],snapshot.right[11]});
    if(VRMenu::LeftHandedActive())point.x=-point.x;
    const unsigned mounts=unsigned(InterlockedCompareExchange(&sWeaponHolsterBodyMounts,0,0));
    for(unsigned i=0;i<static_cast<unsigned>(WeaponHolster::Mount::Backpack);++i){
        const auto mount=static_cast<WeaponHolster::Mount>(i);
        if(!(mounts&(1u<<i)))continue;
        const auto contact=RelativeToHipGrip(mount,point);
        if(exactGrip?WeaponHolster::AtBodyGrip(mount,contact):
            WeaponHolster::IsShoulderMount(mount)?WeaponHolster::AtShoulderReach(mount,contact):
            WeaponHolster::AtBodyMount(mount,contact))return true;
    }
    return false;
}
#endif
