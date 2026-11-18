#if !defined(METRO_GAS_MASK_VISUAL)
#include "HealingNativeRead.inl"
#endif
#include "CorpseLootPouch.h"
namespace ImmersivePickup {
using namespace WorldContact;

// The native entity registry includes authored supplies on container bones,
// which are absent from both the spatial grid and PhysX while attached.
struct Entry { unsigned short id; BYTE padding[6]; BYTE* entity; };
static_assert(sizeof(Entry)==16, "Metro entity registry entry");

struct Api {
    BYTE* image=nullptr;
    void* (*assign)(void**,void*)=nullptr;
    NativeReparentEntity changeParent=nullptr;
    void (*attachToBone)(void*,void*,unsigned short,const float*,int,int,int)=nullptr;
    void (*suspendBody)(void*)=nullptr;
    void (*move)(void*,const float*)=nullptr;
    void (*pressUse)(void*,const void*)=nullptr;
    void (*releaseUse)(void*,const void*)=nullptr;
    const BYTE* physics=nullptr;
    int (*maskEligible)(void*,void*,int,int*,int,int)=nullptr;
    void (*equipMask)(void*,void*)=nullptr;
    BYTE* (*findAmmo)(void*,const void*,int)=nullptr;
    void* (*ammoRoom)(void*,void*,const void*,int,int,int,void*)=nullptr;
    void (*setAmmo)(void*,int)=nullptr;
    void (*setMagazine)(void*,int,BYTE)=nullptr;
};
static Api api;
static void InstallWorldPickupPrompt(BYTE* base);
static void InstallWorldItemUse(BYTE* base);
static bool attempted=false;
#if defined(METRO_WEAPON_HOLSTER)
static const BYTE* stockWeaponPickupReturn=nullptr;
static void InstallWorldWeaponUse(BYTE* base);
#endif
static bool Initialize(){
    if(attempted)return api.image!=nullptr;
    attempted=true;
    auto* base=reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));
    const auto* physics=reinterpret_cast<const BYTE*>(GetModuleHandleA("PhysX3_x64.dll"));
    if(!base||!physics)return false;
    static const BYTE assign[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x85,0xd2};
    static const BYTE parent[]={0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x57,0x48,0x83,0xec,0x38};
    static const BYTE bone[]={0x4c,0x8b,0xdc,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57};
    static const BYTE body[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x8b,0x89,0x18,0x03};
    static const BYTE move[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x70,0x48,0x8b,0xd9};
    static const BYTE registry[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24};
    static const BYTE use[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x48,0x81,0xec,0x80,0x00};
    static const BYTE maskEligible[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    static const BYTE equipMask[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xda,0x48,0x85,0xc9};
    static const BYTE findAmmo[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20,0x44,0x0f,0xb7,0x91,0xfa};
    static const BYTE ammoRoom[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57};
    static const BYTE setAmmo[]={0x40,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xf9,0x89,0x91,0xf4,4,0,0};
    static const BYTE setMagazine[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
    const auto changeParent=sNativeReparentEntity?sNativeReparentEntity:
        (!memcmp(base+0x6b1040,parent,sizeof(parent))?reinterpret_cast<NativeReparentEntity>(base+0x6b1040):nullptr);
    if(!changeParent||memcmp(base+0x238de0,assign,sizeof(assign))
        ||memcmp(base+0x6a8b40,bone,sizeof(bone))||memcmp(base+0x2333d0,body,sizeof(body))
        ||memcmp(base+0x7187d0,move,sizeof(move))||memcmp(base+0x6843c0,registry,sizeof(registry)))return false;
    api={base,reinterpret_cast<decltype(api.assign)>(base+0x238de0),
        changeParent,
        reinterpret_cast<decltype(api.attachToBone)>(base+0x6a8b40),
        reinterpret_cast<decltype(api.suspendBody)>(base+0x2333d0),
        reinterpret_cast<decltype(api.move)>(base+0x7187d0),nullptr,nullptr,physics};
#if defined(METRO_WEAPON_HOLSTER)
    static constexpr BYTE stockWeaponPickup[]={0xe8,0x71,0xc3,0x02,0x00,0x48,0x8b,0x4d,0xb0};
    if(sNativeReparentEntity&&!memcmp(base+0x684cca,stockWeaponPickup,sizeof(stockWeaponPickup)))
        stockWeaponPickupReturn=base+0x684ccf;
#endif
    if(!memcmp(base+0x235230,use,sizeof(use))&&!memcmp(base+0x2353a0,use,sizeof(use))){
        api.pressUse=reinterpret_cast<decltype(api.pressUse)>(base+0x235230);
        api.releaseUse=reinterpret_cast<decltype(api.releaseUse)>(base+0x2353a0);
    }
    if(!memcmp(base+0x3422f0,maskEligible,sizeof(maskEligible))&&!memcmp(base+0x340f30,equipMask,sizeof(equipMask))){
        api.maskEligible=reinterpret_cast<decltype(api.maskEligible)>(base+0x3422f0);
        api.equipMask=reinterpret_cast<decltype(api.equipMask)>(base+0x340f30);
    }
    if(!memcmp(base+0x4f7230,findAmmo,sizeof(findAmmo))&&!memcmp(base+0x272510,ammoRoom,sizeof(ammoRoom))
        &&!memcmp(base+0x2b2720,setAmmo,sizeof(setAmmo))
        &&!memcmp(base+0x2c0a60,setMagazine,sizeof(setMagazine))){
        api.findAmmo=reinterpret_cast<decltype(api.findAmmo)>(base+0x4f7230);
        api.ammoRoom=reinterpret_cast<decltype(api.ammoRoom)>(base+0x272510);
        api.setAmmo=reinterpret_cast<decltype(api.setAmmo)>(base+0x2b2720);
        api.setMagazine=reinterpret_cast<decltype(api.setMagazine)>(base+0x2c0a60);
    }
#if defined(METRO_WEAPON_HOLSTER)
    InstallWorldWeaponUse(base);
#endif
    InstallWorldPickupPrompt(base);
    if(api.pressUse)InstallWorldItemUse(base);
    return true;
}

enum class Supply { None, Medkit, Filter, Ammo, Bolt, Throwable, Weapon, Diary, GasMask, Magazine, SafeKey, CorpseLoot, CorpseGrab, WeaponAmmo };
static BYTE* Pointer(const void* p){return *static_cast<BYTE* const*>(p);}
static BYTE* Resolve(const void* cell){
    const auto* payload=cell?Pointer(cell):nullptr;
    if(!payload)return nullptr;
    auto* entity=const_cast<BYTE*>(payload)-0xa0;
    return Pointer(entity+0xa0)==cell?entity:nullptr;
}
static Supply Type(const BYTE* p){
    const auto* type=Pointer(p);
    if(type==api.image+0xab3870)return Supply::Medkit;
    if(type==api.image+0xab5ec0)return Supply::Filter;
    if(type==api.image+0xa0d4e0)return Supply::Ammo;
    if(type==api.image+0xa0eb60)return Supply::Bolt;
    if(type==api.image+0xaa2a00&&api.equipMask)return Supply::GasMask;
    if(type==api.image+0xaa85e0&&api.findAmmo)return Supply::Magazine;
    if(type==api.image+0xa85180||type==api.image+0xa88070||type==api.image+0xa94f20)
        return Supply::Throwable;
    if(type==api.image+0xa102c0&&api.pressUse){
        const auto* name=Pointer(p+0x1b0);
        const auto* visual=Pointer(p+0x100);
        if(name&&visual&&Pointer(visual)==api.image+0xc0c310){
            const auto length=*reinterpret_cast<const DWORD*>(name+0xc);
            const auto* model=Pointer(visual+0x70);
            if(length>6&&!memcmp(name+0x14,"diary_",6)
                &&NativeEntityNameEquals(model,"dynamic\\objects\\d6_items\\tech_book_01@uniq"))
                return Supply::Diary;
            // The glowing world key owns the pickup script. The key displayed
            // in the safe has its own actor and remains part of the safe.
            if(length>8&&!memcmp(name+0x14,"key_use_",8)
                &&NativeEntityNameEquals(model,"dynamic\\objects\\props34\\key_ribbon_01@glow"))
                return Supply::SafeKey;
        }
    }
#if defined(METRO_WEAPON_HOLSTER)
    // Qualified Legacy CWeapon family. The primary-slot check below also
    // excludes objects with a different role in the native equipment array.
    if(type>=api.image+0xa3fd20&&type<=api.image+0xb0fd80
        &&Pointer(type+0x2b8)==api.image+0x2a49b0
        &&Pointer(type+0xf8)==api.image+0x2bc140
        &&Pointer(type+0x6e8)==api.image+0x1d6430)return Supply::Weapon;
#endif
    return Supply::None;
}
#if defined(METRO_WEAPON_HOLSTER)
static bool PortableWeaponSlot(const BYTE* gun){
    const BYTE slot=gun[0x4da];
    return slot==1||slot==2||slot==16;
}
static bool IsHunterStartingRevolver(const BYTE* gun,BYTE* player){
    // This authored world revolver is Hunter's first weapon. The chapter
    // expects an inventory pickup before the player has any weapon to swap.
    if(Pointer(gun)!=api.image+0xa7a460
        ||!NativeEntityNameEquals(Pointer(gun+0x1b0),"wpn_revolver_0036"))return false;
    WeaponNativeSnapshot native={};
    if(!ReadWeaponNative(player,&native,api.image)||!WeaponHolster::EmptyPrimary(native.kind,native.state))return false;
    const auto* equipment=static_cast<const BYTE*>(native.equipment);
    return !Pointer(equipment+0x40)&&!Pointer(equipment+0x48)&&!Pointer(equipment+0xb8);
}
static bool BlockStockWeaponPickup(BYTE* gun,const void* parent,const void* caller){
    if(caller!=stockWeaponPickupReturn||!gun||!parent||!sVRSystem||!VRMenu::ImmersivePickupsActive()
        ||VRMenu::GetSettings().gamepadMode||!IsGameplayModeActive())return false;
    // The native queue also attaches campaign loadouts. Respect authored
    // inventory restrictions even if gameplay is already active in the mod.
    // Shoulder swaps bypass this filter through the reparent trampoline.
    __try {
        if(Type(gun)!=Supply::Weapon||!PortableWeaponSlot(gun)||Resolve(Pointer(gun+0x118)))return false;
        auto* destination=Resolve(Pointer(parent));
        void* player=nullptr;
        return destination&&ResolveMetroPlayer(&player)&&destination==player
            &&*reinterpret_cast<const WORD*>(destination+0x15D2)==0
            &&!IsHunterStartingRevolver(gun,destination);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
#endif
static Affine Transform(const BYTE* entity){
    const auto* m=reinterpret_cast<const float*>(entity+0xc0);
    Affine pose;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)pose.m[4*r+c]=m[4*c+r];
    return pose;
}
static bool Move(BYTE* entity,const Affine& pose){
    alignas(16) float m[16]={};
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)m[4*c+r]=pose.m[4*r+c];
    m[15]=1;
    if(!PhysicalThrowables::RigidNativePose(m)){
        WorldCollisionQuery::Transform rigid;
        float scale[3];
        if(!WorldStaticContact::MeshPose(m,rigid,scale))return false;
    }
    // The native scene jobs guard the same entity matrix with a reentrant
    // thread-id lock. A busy object can wait for the next input frame.
    auto* lock=reinterpret_cast<volatile LONG*>(entity+0xa8);
    const LONG thread=LONG(GetCurrentThreadId());
    const LONG previous=InterlockedCompareExchange(lock,thread,0);
    if(previous&&previous!=thread)return false;
    __try {api.move(entity,m);}
    __finally {if(!previous)InterlockedExchange(lock,0);}
    return true;
}
static void Parent(BYTE* entity,BYTE* parent,BYTE flags){
    void* source=nullptr;
    void* destination=nullptr;
    if(parent)api.assign(&destination,parent);
    __try {api.changeParent(entity,&source,&destination,&flags);}
    __finally {api.assign(&destination,nullptr);api.assign(&source,nullptr);}
}
static bool ScriptedPickup(Supply kind){
    return kind==Supply::Diary||kind==Supply::SafeKey;
}
static bool ScriptedPickupAvailable(const BYTE* entity){
    return (entity[0x10d]&0x20)!=0;
}

struct Sample {
    Affine hand;
    Vec requested;
    bool valid=false,body=false,shoulder=false;
    Vec drivePalm;
    Affine trackingFromHand;
};
namespace CorpseGrab { static bool DrivePalm(unsigned hand,unsigned frame,Vec& point); }
struct WeaponAim {
    Vec origin,forward;
    bool valid=false;
};
struct Input {
    GripInteract::Hand buttons[2]={{GripInteract::NoDevice,false,false},{GripInteract::NoDevice,false,false}};
    Sample hands[2];
    unsigned frame=~0u,recenter=0,generation=0;
    unsigned long long epoch=0;
    DWORD tick=0;
    float scale=1;
    std::uint32_t presses[2]={};
    std::uint32_t lastSupportPress=0;
    WeaponAim aim;
    EquipmentBody::Frame body;
};
static SRWLOCK inputLock=SRWLOCK_INIT;
static Input input;
static std::atomic<unsigned> occupied{0};
static GripInteract::WorldPress worldPresses[2];
static std::atomic<std::uint32_t> passedPresses[2]{};
static std::atomic<std::uint64_t> supportPressResults{0};
static GripInteract::WorldPressResults ReadSupportPressResults(){
    return GripInteract::WorldPressResults(supportPressResults.load(std::memory_order_acquire));
}
static std::atomic<void*> contactException[2]{{nullptr},{nullptr}};
static unsigned dispatchFrame=~0u;
static bool ConsumeBodyContact(const EquipmentBody::Frame& body,const float raw[3]){
    const auto p=body.ToLocal({raw[0],raw[1],raw[2]});
    return std::fabs(p.x)<=.31f&&p.y>=-.68f&&p.y<=-.18f&&p.z>=.03f&&p.z<=.34f;
}
static bool Allowed(){
    return VRMenu::ImmersivePickupsActive()&&IsGameplayModeActive()&&!IsNativeMainMenuCached()
        &&!IsPauseMenuExpected()&&!IsInventoryMenuHeld()&&!IsJournalPresented()
        &&!VRMenu::IsOpen()&&!VRMenu::GetSettings().gamepadMode;
}
static bool ImmersiveWeaponAmmo(){
    return VRMenu::ActiveWeaponAmmoMode()!=VRMenu::PickupMode::Grip;
}
static bool GripWeaponAmmo(){
    return VRMenu::ActiveWeaponAmmoMode()!=VRMenu::PickupMode::Immersive;
}
static bool ImmersiveWorldItems(){
    return VRMenu::ActiveWorldItemsMode()!=VRMenu::PickupMode::Grip;
}
static bool GripWorldItems(){
    return VRMenu::ActiveWorldItemsMode()!=VRMenu::PickupMode::Immersive;
}
static unsigned Publish(GripInteract::Hand support,GripInteract::Hand weapon,std::uint32_t& supportPress){
    supportPress=0;
    if(!Allowed()){
        for(auto& press:worldPresses)press.Update({GripInteract::NoDevice,false,false},false);
        return 0;
    }
    EquipmentSnapshot snapshot;
    if(!GetEquipmentSnapshot(snapshot,1))return 0;
    Input next;
    next.buttons[0]=support;next.buttons[1]=weapon;
    next.frame=G->frame_no;next.tick=GetTickCount();
    next.recenter=snapshot.recenter;next.epoch=snapshot.body.epoch;
    next.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    next.scale=GetTrackingWorldScale();
    next.body=snapshot.body;
    PhysicalThrowables::HandFrame frames[2];
    AcquireSRWLockShared(&sPhysicalHandFrameLock);
    frames[0]=sPhysicalHandFrames[0];frames[1]=sPhysicalHandFrames[1];
    ReleaseSRWLockShared(&sPhysicalHandFrameLock);
    const bool aimPickup=(support.empty&&support.down)||(weapon.empty&&weapon.down);
    for(unsigned i=0;i<2;++i){
        const auto& frame=frames[i];
        if(!frame.Matches(next.frame,next.recenter,next.buttons[i].device,next.epoch,next.generation))continue;
        if(aimPickup&&!next.aim.valid){
            const auto* rotation=frame.worldFromHeadRotation;
            const auto* origin=frame.worldHeadOrigin;
            next.aim={{origin[0],origin[1],origin[2]},{rotation[2],rotation[5],rotation[8]},true};
        }
        float submitted[12],world[16],raw[3];
        const auto identity=HandFingerPose::Identity();
        auto& hand=next.hands[i];
        if(!frame.ItemFromReference(identity.m,submitted,world,raw,hand.trackingFromHand.m))continue;
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)hand.hand.m[4*r+c]=world[4*c+r];
        hand.drivePalm=Position(hand.hand);
        CorpseGrab::DrivePalm(i,frame.frame,hand.drivePalm);
        hand.requested={frame.requestedPalm[0],frame.requestedPalm[1],frame.requestedPalm[2]};
        hand.valid=WorldCollisionQuery::Finite(hand.requested);
        hand.body=ConsumeBodyContact(snapshot.body,raw);
#if defined(METRO_WEAPON_HOLSTER)
        hand.shoulder=WeaponHolster::DroppedWeaponShoulder(snapshot.body.ToLocal({raw[0],raw[1],raw[2]}));
#endif
    }
    unsigned suppress=0;
    for(unsigned i=0;i<2;++i){
        auto& press=worldPresses[i];
        press.Update(next.buttons[i],next.hands[i].valid);
        next.presses[i]=press.Current();
        if(press.SuppressesBody(passedPresses[i].load(std::memory_order_acquire)))suppress|=1u<<i;
    }
    supportPress=next.presses[0];
    // A release can arrive before the native thread sees the held snapshot.
    // Retain its sequence so that thread can finish ruling out world contact.
    next.lastSupportPress=worldPresses[0].sequence;
    AcquireSRWLockExclusive(&inputLock);input=next;ReleaseSRWLockExclusive(&inputLock);
    return suppress;
}

struct Candidate {
    BYTE* entity=nullptr;
    BYTE* parent=nullptr;
    void* blocker=nullptr;
    Affine pose;
    Vec low,high;
    Supply kind=Supply::None;
};
#if defined(METRO_WEAPON_HOLSTER)
static WorldAmmoShape AmmoShape(unsigned id);
#endif
static const BYTE* SupplyBoxVisual(const BYTE* parent);
static float Contact(const Candidate& item,Vec palm,Vec* point=nullptr){
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(item.pose.m,inverse.m))return FLT_MAX;
    const auto local=Point(inverse,palm);
    const auto clamp=[](float value,float low,float high){return (std::max)(low,(std::min)(value,high));};
    const auto closest=Point(item.pose,{
        clamp(local.x,item.low.x,item.high.x),clamp(local.y,item.low.y,item.high.y),
        clamp(local.z,item.low.z,item.high.z)});
    if(point)*point=closest;
    return Length(Sub(closest,palm));
}
static bool ReadCandidate(BYTE* entity,BYTE* player,BYTE* otherHeld,Candidate& out){
    if(!entity||entity==otherHeld||Resolve(Pointer(entity+0xa0))!=entity)return false;
    const auto kind=Type(entity);
    if(kind==Supply::None)return false;
    const auto visual=Pointer(entity+0x100);
    if(!visual||Pointer(visual)!=api.image+0xc0c310||!Pointer(entity+0x88)
        ||(entity[0x10d]&2))return false;
    const auto owner=Resolve(Pointer(entity+0x118));
    if(owner==player)return false;
    if(ScriptedPickup(kind)&&(owner||!ScriptedPickupAvailable(entity)))return false;
    if(kind==Supply::GasMask&&owner&&!SupplyBoxVisual(owner))return false;
    if(kind==Supply::Magazine){
        // The world AK has a separate magazine actor on bone 61.
        if(!ImmersiveWeaponAmmo()||!otherHeld||owner!=otherHeld||Pointer(owner)!=api.image+0xa454a0
            ||Pointer(Pointer(owner)+0xed0)!=api.image+0x2c0db0
            ||!*reinterpret_cast<const unsigned*>(owner+0x448)
            ||*reinterpret_cast<const WORD*>(entity+0x120)!=61
            ||!NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\hud\\weapon\\att\\att_magazin_1"))return false;
    }
    if(kind==Supply::Ammo||kind==Supply::Bolt||kind==Supply::Throwable){
        // Authored NPC equipment and script attachments share the ammo class.
        // Loose rounds and the identified supply box are world pickups.
        if(owner&&!SupplyBoxVisual(owner))return false;
        if(kind==Supply::Ammo&&*reinterpret_cast<const int*>(entity+0x4f4)<=0)return false;
        if(kind==Supply::Bolt&&(entity[0x4da]!=17||Pointer(entity+0x430)!=api.image+0xa0fa80
            ||!NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\wpn\\arrow")
            ||*reinterpret_cast<const int*>(entity+0x5bc)<=0))return false;
        if(kind==Supply::Throwable){
            // State 14 is the inventory/idle world representation. The live
            // fuse and projectile states must stay outside the pickup path.
            const BYTE slot=entity[0x4da];
            if(entity[0x708]!=14||(slot!=0&&slot!=3&&slot!=9&&slot!=13)
                ||!*reinterpret_cast<const unsigned*>(entity+0xb1c))return false;
        }
    }
#if defined(METRO_WEAPON_HOLSTER)
    if(kind==Supply::Weapon&&(owner||!PortableWeaponSlot(entity)))return false;
#endif
    const auto lo=*reinterpret_cast<const Vec*>(visual+0x30),hi=*reinterpret_cast<const Vec*>(visual+0x40);
    const auto pose=Transform(entity);
    if(!HandFingerPose::Finite(pose)||!WorldCollisionQuery::Finite(lo)||!WorldCollisionQuery::Finite(hi)
        ||lo.x>hi.x||lo.y>hi.y||lo.z>hi.z)return false;
    out={entity,owner,nullptr,pose,lo,hi,kind};
    return true;
}
static const BYTE* SupplyBoxVisual(const BYTE* parent){
    if(!parent||Pointer(parent)!=api.image+0xa102c0)return nullptr;
    const auto* visual=Pointer(parent+0x100);
    if(!visual||Pointer(visual)!=api.image+0xc0c310)return nullptr;
    const auto* name=Pointer(visual+0x70);
    return NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_01")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_02")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_03")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_04")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_05")?visual:nullptr;
}
static bool OpenSupplyBox(const BYTE* visual){
    const auto get=reinterpret_cast<const BYTE*(*)(const BYTE*)>(api.image+0xe8f30);
    const auto* skin=get(visual);
    if(!skin||Pointer(skin)!=api.image+0xbfeeb0||skin[0x89]!=2)return false;
    const auto* pose=reinterpret_cast<const float*>(Pointer(skin+0x50));
    if(!pose)return false;
    if(!NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\objects\\misc\\locker_01")){
        // The Prologue box and tall lockers use a vertical hinge. Their
        // first bone has X along the closed lid and Z along the hinge.
        // Require the panel to have swung at least 30 degrees before a
        // hand reaching for its contents can ignore the coarse body.
        return std::fabs(pose[6]-1.f)<.01f&&std::isfinite(pose[0])&&pose[0]<=.8660254f;
    }
    // The first bone is the lid of this model. Match the fully open pose
    // measured in Dry before permitting this box's simplified collision hull.
    return std::fabs(pose[5]-.93248f)<.025f&&std::fabs(pose[6]+.36122f)<.045f
        &&std::fabs(pose[7]-.23617f)<.025f&&std::fabs(pose[11]-.23837f)<.025f;
}
static void* BlockingBody(const Candidate& item){
    const auto* box=SupplyBoxVisual(item.parent);
    if(box&&OpenSupplyBox(box))return Pointer(item.parent+0xa0);
    if(Pointer(item.entity+0x318))return Pointer(item.entity+0xa0);
    return nullptr;
}
static float AimDistance(const Candidate& item,const WeaponAim& aim,float limit,float margin){
    Affine local;
    if(!NativeVisualReplay::MountInverse(item.pose.m,local.m))return FLT_MAX;
    const auto origin=Point(local,aim.origin);
    const auto direction=Sub(Point(local,Add(aim.origin,aim.forward)),origin);
    const float start[]={origin.x,origin.y,origin.z},travel[]={direction.x,direction.y,direction.z};
    const float low[]={item.low.x,item.low.y,item.low.z},high[]={item.high.x,item.high.y,item.high.z};
    float first=0,last=limit;
    for(unsigned axis=0;axis<3;++axis){
        const float enter=low[axis]-margin-start[axis],leave=high[axis]+margin-start[axis];
        if(std::fabs(travel[axis])<1.e-6f){
            if(enter>0||leave<0)return FLT_MAX;
            continue;
        }
        const float a=enter/travel[axis],b=leave/travel[axis];
        first=(std::max)(first,(std::min)(a,b));
        last=(std::min)(last,(std::max)(a,b));
        if(first>last)return FLT_MAX;
    }
    return first;
}
static Candidate Select(BYTE* player,BYTE* otherHeld,const Sample& hand,float scale,
    const WeaponAim& aim,Candidate& aimed,float& aimDistance){
    Candidate best,blocked;
    float bestDistance=.09f*scale,blockedDistance=bestDistance;
    const bool aimGuns=aim.valid&&GripWeaponAmmo(),aimSupplies=aim.valid;
    auto* registry=Pointer(api.image+0xd022d0);
    if(!registry)return best;
    auto* lock=reinterpret_cast<volatile LONG*>(registry+8);
    if(InterlockedCompareExchange(lock,-1,0)!=0)return best;
    __try {
        const auto* table=*reinterpret_cast<const Entry* const*>(registry+0x10);
        const unsigned count=*reinterpret_cast<const unsigned short*>(registry+0x1a);
        const auto palm=Position(hand.hand);
        for(unsigned i=0;table&&i<count;++i){
            auto* entity=table[i].entity;
            if(!entity||table[i].id!=*reinterpret_cast<unsigned short*>(entity+0x108))continue;
            const auto origin=*reinterpret_cast<const Vec*>(entity+0xf0);
            const auto visibleDelta=Sub(origin,palm),requestedDelta=Sub(origin,hand.requested);
            const float limit=scale*scale;
            const bool nearHand=Dot(visibleDelta,visibleDelta)<=limit||Dot(requestedDelta,requestedDelta)<=limit;
            // Use render bounds on authored pickups that lack a PhysX body.
            const auto aimDelta=Sub(origin,aim.origin);
            const bool nearAim=(aimGuns||aimSupplies)&&Dot(aimDelta,aimDelta)<=9.f*limit;
            if(!nearHand&&!nearAim)continue;
            Candidate item;
            if(!ReadCandidate(entity,player,otherHeld,item))continue;
            const auto* box=SupplyBoxVisual(item.parent);
            if(box&&!OpenSupplyBox(box))continue;
            if(nearAim&&(item.kind==Supply::Weapon?aimGuns:aimSupplies&&item.kind!=Supply::Magazine)){
                const float distance=AimDistance(item,aim,aimDistance,.02f*scale);
                if(distance<aimDistance){aimed=item;aimDistance=distance;}
            }
            if(!nearHand)continue;
            const float direct=Contact(item,palm);
            if(direct<bestDistance){bestDistance=direct;best=item;}
            const float raw=Contact(item,hand.requested);
            if(raw<blockedDistance){blockedDistance=raw;blocked=item;}
        }
    } __finally {InterlockedExchange(lock,0);}
    if(best.entity)return best;
    if(blocked.entity&&VRMenu::WorldCollisionActive()){
        blocked.blocker=BlockingBody(blocked);
    }
    return blocked;
}

struct Hold {
    void* reference=nullptr;
    void* source=nullptr;
    void* approach=nullptr;
    BYTE* player=nullptr;
    Affine pose,original,fromHand;
    Vec low,high;
    alignas(16) float attachment[12]={};
    unsigned short bone=0xffff;
    Supply kind=Supply::None;
    unsigned rounds=0;
    unsigned hand=0;
    unsigned ammoId=0;
    BYTE chamber=0;
    bool ammoPulledFree=false;
    bool bodyApproach=false;
#if defined(METRO_WEAPON_HOLSTER)
    WeaponHolster::DroppedWeaponApproach shoulder;
#endif
};
struct Hand {
    Hold hold;
    void* target=nullptr;
    void* blocker=nullptr;
    void* clickTarget=nullptr;
    DWORD clickStart=0;
    unsigned device=GripInteract::NoDevice;
    unsigned remaining=0;
    bool armed=false,claimed=false,releasedClick=false;
};
static thread_local bool physicalPickupUse=false;
static void UsePhysicalPickup(BYTE* entity,const void* held,const void* actor){
    const bool previous=physicalPickupUse;
    physicalPickupUse=true;
    __try {
        api.pressUse(entity,actor);
        if(auto* live=Resolve(held))api.releaseUse(live,actor);
    }__finally {physicalPickupUse=previous;}
}
static bool StowScriptedPickup(const Hold& hold,BYTE* entity,BYTE* player){
    if(!ScriptedPickupAvailable(entity))return true;
    void* reference=nullptr;
    api.assign(&reference,player);
    if(!reference)return false;
    bool collected=false;
    __try {
        UsePhysicalPickup(entity,hold.reference,&reference);
        const auto* live=Resolve(hold.reference);
        collected=!live||!ScriptedPickupAvailable(live);
    }__finally {api.assign(&reference,nullptr);}
    return collected;
}
static Hand hands[2];
static unsigned long long epoch=0;
static unsigned generation=0,recenter=0;

static bool Sweep(BYTE* player,Vec from,Vec to,float radius,const void* ignore,const void* other,
    WorldCollisionQuery::Hit& hit,bool& blocked){
    WorldCollisionNative::Context native;
    if(!WorldCollisionNative::Read(native,api.image,api.physics)||native.player!=player)return false;
    native.filter.ignoredBody=ignore;native.filter.secondIgnoredBody=other;
    const auto travel=Sub(to,from);
    const float distance=Length(travel);
    if(distance<=.001f){blocked=false;return true;}
    WorldCollisionQuery::Transform pose;pose.p=from;
    WorldCollisionQuery::Capsule capsule;capsule.radius=radius;
    auto query=[&](){return bool(WorldCollisionQuery::Query(native.scene,native.filter,capsule,
        pose,Mul(travel,1.f/distance),distance,0.f,hit,blocked));};
    return WorldCollisionNative::Locked(native,query);
}
#include "CorpseLootNative.inl"
#include "CorpseGrabNative.inl"

static bool Reachable(BYTE* player,const Candidate& item,const Sample& hand,float scale,const void* ignore){
    Vec closest;
    const auto palm=Position(hand.hand);
    // With the exact box excluded, the closed hand's floor clearance can
    // leave its palm just above the small supply. The sightline is still
    // swept against every other solid between the palm and the item.
    const float reach=(ignore?.10f:.09f)*scale;
    if(Contact(item,palm,&closest)>reach)return false;
    WorldCollisionQuery::Hit hit;bool blocked=false;
    return Sweep(player,palm,closest,.006f*scale,Pointer(item.entity+0xa0),ignore,hit,blocked)&&!blocked;
}
static bool Place(BYTE* entity,const Hold& hold,float scale,BYTE* player){
    Affine pose=hold.pose;
    const auto center=Point(pose,Mul(Add(hold.low,hold.high),.5f));
    WorldCollisionQuery::Hit hit;bool blocked=false;
    if(!Sweep(player,center,Add(center,{0,-3.f*scale,0}),.015f*scale,nullptr,nullptr,hit,blocked)
        ||!blocked||hit.normal.y<.55f||hit.distance<0)return false;
    float bottom=pose.m[7];
    const float low[]={hold.low.x,hold.low.y,hold.low.z},high[]={hold.high.x,hold.high.y,hold.high.z};
    for(unsigned c=0;c<3;++c)bottom+=(std::min)(pose.m[4+c]*low[c],pose.m[4+c]*high[c]);
    pose.m[7]+=hit.position.y-bottom+.003f*scale;
    return Move(entity,pose);
}
static void Return(BYTE* entity,const Hold& hold){
    Move(entity,hold.original);
    auto* owner=Resolve(hold.source);
    if(owner&&hold.bone!=0xffff)api.attachToBone(entity,owner,hold.bone,hold.attachment,0,0,0);
}
static void ReleaseReferences(Hold& hold){
    if(!hold.reference)return;
    if(hold.source)api.assign(&hold.source,nullptr);
    if(hold.approach)api.assign(&hold.approach,nullptr);
    api.assign(&hold.reference,nullptr);
    hold={};
}

struct MaskSwap {
    Hold incoming;
    void* previous=nullptr;
    DWORD started=0;
};
static MaskSwap maskSwap;
static BYTE* PlayerEquipment(BYTE* player){
    auto* equipment=Pointer(player+0xb70);
    if(!equipment||Pointer(equipment)!=api.image+0xad7c30
        ||*reinterpret_cast<const DWORD*>(equipment+0xe8)!=1)return nullptr;
    return equipment;
}
static bool QueueMaskSwap(Hold& hold,BYTE* entity,BYTE* player,float scale,bool click){
    const auto* focused=Resolve(Pointer(player+0x10a8));
    if(maskSwap.incoming.reference||(focused&&(!click||focused!=entity||player[0x10b0])))return false;
    auto* equipment=PlayerEquipment(player);
    if(!equipment||Pointer(Pointer(equipment)+0x170)!=api.image+0x272900)return false;
    int refusal=0;
    if(api.maskEligible(entity,player,1,&refusal,1,0)!=1||refusal)return false;
    auto* payload=Pointer(equipment+0x58);
    if(payload){
        auto* previous=payload-0x430;
        const auto* visual=Pointer(previous+0x100);
        if(Type(previous)!=Supply::GasMask||Pointer(payload)!=api.image+0xaa3920
            ||Resolve(Pointer(previous+0x118))!=player||!visual||Pointer(visual)!=api.image+0xc0c310)return false;
        Hold placement;
        placement.pose=hold.pose;
        placement.low=*reinterpret_cast<const Vec*>(visual+0x30);
        placement.high=*reinterpret_cast<const Vec*>(visual+0x40);
        api.assign(&maskSwap.previous,previous);
        Parent(previous,nullptr,2);
        if(Pointer(equipment+0x58)){
            api.assign(&maskSwap.previous,nullptr);
            return false;
        }
        if(!Place(previous,placement,scale,player))Move(previous,hold.original);
    }
    maskSwap.incoming=hold;hold={};
    maskSwap.started=GetTickCount();
    api.equipMask(entity,player);
    return true;
}
static void AdvanceMaskSwap(BYTE* player){
    if(!maskSwap.incoming.reference)return;
    const bool samePlayer=player&&player==maskSwap.incoming.player;
    auto* incoming=Resolve(maskSwap.incoming.reference);
    auto* equipment=samePlayer?PlayerEquipment(player):nullptr;
    auto* equipped=equipment?Pointer(equipment+0x58):nullptr;
    const bool accepted=incoming&&equipped==incoming+0x430;
    if(samePlayer&&incoming&&!accepted&&GetTickCount()-maskSwap.started<=1500)return;
    if(accepted)QueueInteractionHaptic(maskSwap.incoming.hand,GameplayHaptics::Interaction::Collect);
    if(samePlayer&&equipment&&!equipped){
        auto* previous=Resolve(maskSwap.previous);
        if(previous&&!Resolve(Pointer(previous+0x118)))api.equipMask(previous,player);
    }
    if(samePlayer&&incoming&&!accepted&&!Resolve(Pointer(incoming+0x118)))Return(incoming,maskSwap.incoming);
    if(maskSwap.previous)api.assign(&maskSwap.previous,nullptr);
    ReleaseReferences(maskSwap.incoming);
    maskSwap={};
}

#if defined(METRO_WEAPON_HOLSTER)
struct WeaponSwap {
    Hold incoming;
    void* displaced=nullptr;
    unsigned slot=0xffff;
    DWORD start=0;
    bool holstered=false,requestedDraw=false,committed=false;
};
static WeaponSwap swap;
static BYTE* SlotWeapon(const WeaponNativeSnapshot& native,unsigned kind){
    static const unsigned pools[]={1,2,16};
    if(!WeaponHolster::PrimaryWeapon(kind))return nullptr;
    auto* payload=Pointer(static_cast<BYTE*>(native.equipment)+0x38+8*pools[kind]);
    return payload?payload-0x430:nullptr;
}
static bool RequestHolsterToggle(){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return false;
    __try {
        if(InterlockedCompareExchange(&sWeaponHolsterPending,1,0))return false;
        DispatchWeaponHolsterLocked();
        return true;
    }__finally {InterlockedExchange(&sWeaponHolsterBusy,0);}
}
static bool QueueWeaponSwap(Hold& hold,BYTE* entity,BYTE* player,float scale){
    if(swap.incoming.reference)return false;
    WeaponNativeSnapshot native={};
    if(!sWeaponEquipmentCommit||!ReadWeaponNative(player,&native)||!native.quiet)return false;
    const bool holstered=WeaponHolsterSuppressFire()&&WeaponHolster::EmptyPrimary(native.kind,native.state);
    const unsigned slot=holstered?unsigned(InterlockedCompareExchange(&sWeaponHolsterSavedKind,0,0)):native.kind;
    if(!WeaponHolster::PrimaryWeapon(slot)||!WeaponHolster::ToggleAllowed(holstered,slot,
        native.kind,native.state,native.pendingKind,native.pendingState))return false;
    auto* old=SlotWeapon(native,slot);
    if(!old||Type(old)!=Supply::Weapon||Resolve(Pointer(old+0x118))!=player)return false;
    // The native replacement leaves the old gun where the incoming gun was.
    // Give the transaction a measured supported world placement first.
    if(!Place(entity,hold,scale,player))return false;
    api.assign(&swap.displaced,old);
    swap.incoming=hold;hold={};
    swap.slot=slot;swap.start=GetTickCount();swap.holstered=holstered;
    return true;
}
static void CompleteWeaponSwap(){
    ReleaseReferences(swap.incoming);
    if(swap.displaced)api.assign(&swap.displaced,nullptr);
    swap={};
}
static void AdvanceWeaponSwap(BYTE* player,bool active){
    if(!swap.incoming.reference)return;
    auto* incoming=Resolve(swap.incoming.reference);
    auto* old=Resolve(swap.displaced);
    if(!active||player!=swap.incoming.player||!incoming||GetTickCount()-swap.start>4000){
        CompleteWeaponSwap();
        return;
    }
    WeaponNativeSnapshot native={};
    if(!ReadWeaponNative(player,&native)||!native.quiet)return;
    auto* selected=SlotWeapon(native,swap.slot);
    if(swap.committed){
        // Stock pickup commits asynchronously. Wait for the actual slot and
        // ownership change before using the existing holster request again.
        if(selected!=incoming||Resolve(Pointer(incoming+0x118))!=player
            ||(old&&Resolve(Pointer(old+0x118))))return;
        if(swap.holstered&&(native.kind!=swap.slot||!WeaponHolster::ToggleAllowed(false,swap.slot,
            native.kind,native.state,native.pendingKind,native.pendingState)||!RequestHolsterToggle()))return;
        QueueInteractionHaptic(swap.incoming.hand,GameplayHaptics::Interaction::Swap);
        CompleteWeaponSwap();
        return;
    }
    if(selected!=old||!old||Resolve(Pointer(incoming+0x118))){CompleteWeaponSwap();return;}
    if(swap.holstered&&!swap.requestedDraw){
        if(WeaponHolsterSuppressFire()&&WeaponHolster::ToggleAllowed(true,swap.slot,
            native.kind,native.state,native.pendingKind,native.pendingState))
            swap.requestedDraw=RequestHolsterToggle();
        return;
    }
    if(native.kind!=swap.slot||!WeaponHolster::ToggleAllowed(false,swap.slot,
        native.kind,native.state,native.pendingKind,native.pendingState))return;
    swap.committed=true;
    swap.start=GetTickCount();
    Parent(incoming,player,0);
}
#endif

#if defined(METRO_WEAPON_HOLSTER)
#include "WorldWeaponAmmoNative.inl"
#endif

static void FinishMagazine(BYTE* magazine,const Hold& hold,BYTE* player,bool stow){
    auto* gun=Resolve(hold.source);
    if(!gun||Pointer(gun)!=api.image+0xa454a0||hold.bone!=61)return;
    // Restore the native attachment before its magazine count is changed.
    api.attachToBone(magazine,gun,hold.bone,hold.attachment,0,0,0);
#if defined(METRO_WEAPON_HOLSTER)
    if(stow&&Resolve(Pointer(magazine+0x118))==gun&&WorldWeaponAmmo::Transfer(gun,hold,player))
        QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
#endif
}

static bool ThrowableFits(const BYTE* entity,BYTE* player){
    const BYTE kind=entity[0x4da];
    const auto* description=Pointer(entity+0x440);
    const auto* equipment=Pointer(player+0xb70);
    if(!description||!equipment||Pointer(equipment)!=api.image+0xad7c30||kind>13)return false;
    const auto* stock=Pointer(equipment+0x38+8*kind);
    const unsigned current=stock?*reinterpret_cast<const unsigned*>(stock+0x6ec):0;
    const auto maximum=*reinterpret_cast<const unsigned*>(description+0x44);
    const auto count=*reinterpret_cast<const unsigned*>(entity+0xb1c);
    return current<=maximum&&count<=maximum-current;
}
static bool CollectSupply(Hold& hold,BYTE* entity,BYTE* player,float scale,bool click){
    if(hold.kind==Supply::GasMask)return QueueMaskSwap(hold,entity,player,scale,click);
    if(hold.kind==Supply::Weapon)return false;
    unsigned medkits=0;
    if((hold.kind==Supply::Medkit&&(!ReadHealingInventory(player,&medkits)||medkits==31))
        ||(hold.kind==Supply::Throwable&&!ThrowableFits(entity,player)))return false;
    if(ScriptedPickup(hold.kind)){
        if(!StowScriptedPickup(hold,entity,player))return false;
        QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
    }else{
        Parent(entity,player,0);
        auto* live=Resolve(hold.reference);
        if(live&&Resolve(Pointer(live+0x118))!=player)return false;
        QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
    }
    return true;
}
static bool StowSupplyAtBody(Hand& hand,const Sample& sample,const Input& state,BYTE* entity,BYTE* player){
    auto& hold=hand.hold;
    if(!ImmersiveWorldItems()||!state.body.valid)return false;
    if(hold.kind!=Supply::Medkit&&hold.kind!=Supply::Filter&&hold.kind!=Supply::Ammo
        &&hold.kind!=Supply::Bolt&&hold.kind!=Supply::Throwable)return false;
    const auto centre=Point(sample.trackingFromHand,Point(hold.fromHand,Mul(Add(hold.low,hold.high),.5f)));
    const float position[]={centre.x,centre.y,centre.z};
    const bool atBody=sample.body||ConsumeBodyContact(state.body,position);
    const bool arrived=atBody&&hold.bodyApproach;
    hold.bodyApproach=!atBody;
    if(!arrived||!CollectSupply(hold,entity,player,state.scale,false))return false;
    ReleaseReferences(hold);
    return true;
}
static void ClickSupply(unsigned role,const Candidate& item,BYTE* player,float scale){
    Hold hold;
    api.assign(&hold.reference,item.entity);
    if(!hold.reference)return;
    hold.kind=item.kind;hold.player=player;hold.hand=role;
    hold.pose=hold.original=item.pose;
    hold.low=item.low;hold.high=item.high;
    CollectSupply(hold,item.entity,player,scale,true);
    ReleaseReferences(hold);
}
static void Finish(Hold& hold,BYTE* player,bool release,bool stow,float scale,bool shoulder=false){
    if(!hold.reference)return;
    if(hold.kind==Supply::CorpseGrab){
        CorpseGrab::Release(hold.hand);
        ReleaseReferences(hold);
        return;
    }
    auto* entity=Resolve(hold.reference);
    if(hold.kind==Supply::CorpseLoot){
        if(release&&stow&&ImmersiveWorldItems()&&player==hold.player&&CorpseLoot::Available(entity,player)){
            UseCorpseLoot(entity,player,hold.reference);
            if(!CorpseLoot::Available(Resolve(hold.reference),player))
                QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
        }
        ReleaseReferences(hold);
        return;
    }
#if defined(METRO_WEAPON_HOLSTER)
    if(hold.kind==Supply::WeaponAmmo){
        if(release&&stow&&ImmersiveWeaponAmmo()&&hold.ammoPulledFree&&hold.player==player
            &&WorldWeaponAmmo::Transfer(entity,hold,player))
            QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
        ReleaseReferences(hold);
        return;
    }
#endif
    if(entity&&Type(entity)==hold.kind&&hold.player==player&&!Resolve(Pointer(entity+0x118))){
        if(hold.kind==Supply::Magazine){
            FinishMagazine(entity,hold,player,release&&stow&&ImmersiveWeaponAmmo());
            ReleaseReferences(hold);
            return;
        }
#if defined(METRO_WEAPON_HOLSTER)
        if(hold.kind==Supply::Weapon){
            const bool equip=release&&hold.shoulder.CanStow(shoulder);
            const bool unload=release&&stow&&ImmersiveWeaponAmmo();
            if(release&&(stow||equip)&&IsHunterStartingRevolver(entity,player)){
                Parent(entity,player,0);
                if(!Resolve(hold.reference)||Resolve(Pointer(entity+0x118))==player){
                    QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
                    ReleaseReferences(hold);
                    return;
                }
            }
            if(equip||unload){
                // Re-seat a loose magazine before changing its parent gun or
                // transferring the complete load in one operation.
                for(auto& hand:hands){
                    auto& part=hand.hold;
                    if((part.kind==Supply::Magazine&&Resolve(part.source)==entity)
                        ||(part.kind==Supply::WeaponAmmo&&Resolve(part.reference)==entity))
                        Finish(part,player,false,false,scale);
                }
                if(equip&&QueueWeaponSwap(hold,entity,player,scale))return;
                if(unload&&WorldWeaponAmmo::TakeAll(entity,player))
                    QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
            }
            if(!release||!Place(entity,hold,scale,player))Return(entity,hold);
            ReleaseReferences(hold);
            return;
        }
#endif
        const bool collected=release&&stow&&ImmersiveWorldItems()
            &&CollectSupply(hold,entity,player,scale,false);
        if(!collected){
            auto* live=Resolve(hold.reference);
            if(live&&(!release||!Place(live,hold,scale,player)))Return(live,hold);
        }
    }
    ReleaseReferences(hold);
}
static bool Grab(unsigned role,Hand& hand,const Candidate& item,const Sample& sample,BYTE* player,bool fromBlocker){
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(sample.hand.m,inverse.m))return false;
    for(const auto& h:hands)if(Resolve(h.hold.reference)==item.entity)return false;
    if(Resolve(maskSwap.incoming.reference)==item.entity||Resolve(maskSwap.previous)==item.entity)return false;
#if defined(METRO_WEAPON_HOLSTER)
    if(Resolve(swap.incoming.reference)==item.entity||Resolve(swap.displaced)==item.entity)return false;
#endif
    Hold next;
#if defined(METRO_WEAPON_HOLSTER)
    if(item.kind==Supply::Magazine){
        WorldWeaponAmmo::Load load;
        if(!WorldWeaponAmmo::ReadLoad(item.parent,load)||!load.rounds)return false;
        WorldWeaponAmmo::Remember(load,next);
    }
#endif
    api.assign(&next.reference,item.entity);
    if(item.parent)api.assign(&next.source,item.parent);
    if(fromBlocker&&item.parent)api.assign(&next.approach,item.parent);
    next.player=player;next.kind=item.kind;next.hand=role;
    next.low=item.low;next.high=item.high;
    next.original=next.pose=item.pose;
    next.fromHand=Product(inverse,item.pose);
    if(item.kind==Supply::CorpseLoot){
        if(!next.reference||!CorpseLoot::Available(item.entity,player)){
            ReleaseReferences(next);
            return false;
        }
        hand.hold=next;
        QueueInteractionHaptic(role,GameplayHaptics::Interaction::Grip);
        return true;
    }
    next.bone=*reinterpret_cast<const unsigned short*>(item.entity+0x120);
    memcpy(next.attachment,item.entity+0x160,sizeof(next.attachment));
    if(item.parent)Parent(item.entity,nullptr,2); // Suppress the detached body's automatic spawn.
    api.suspendBody(item.entity);
    if(Pointer(item.entity+0x318)||Resolve(Pointer(item.entity+0x118))){
        Finish(next,player,false,false,1.f);return false;
    }
    hand.hold=next;
    QueueInteractionHaptic(role,GameplayHaptics::Interaction::Grip);
    return true;
}
static void ClearTarget(Hand& hand){
    if(hand.target)api.assign(&hand.target,nullptr);
    if(hand.blocker)api.assign(&hand.blocker,nullptr);
}
static void ClearClickTarget(Hand& hand){
    if(hand.clickTarget)api.assign(&hand.clickTarget,nullptr);
}
static void Step(unsigned index,const Input& state,BYTE* player){
    auto& hand=hands[index];
    hand.releasedClick=false;
    const auto buttons=state.buttons[index];
    const auto& sample=state.hands[index];
    void* excluded=nullptr;
    if(hand.device!=buttons.device){
        Finish(hand.hold,player,false,false,state.scale);ClearTarget(hand);
        ClearClickTarget(hand);
        hand={};hand.device=buttons.device;
    }
    if(hand.hold.reference){
#if defined(METRO_WEAPON_HOLSTER)
        if(hand.hold.kind==Supply::Weapon&&buttons.down)
            hand.hold.shoulder.Track(sample.valid,sample.shoulder);
#endif
        if(hand.hold.kind==Supply::CorpseGrab){
            if(!buttons.down||!sample.valid||!CorpseGrab::Follow(index,sample.drivePalm))
                Finish(hand.hold,player,false,false,state.scale);
        }
#if defined(METRO_WEAPON_HOLSTER)
        else if(hand.hold.kind==Supply::WeaponAmmo){
            auto& hold=hand.hold;
            auto* gun=Resolve(hold.reference);
            if(gun&&sample.valid){
                hold.pose=sample.hand;
                const auto origin=Point(Transform(gun),Position(hold.fromHand));
                if(!hold.ammoPulledFree&&Length(Sub(Position(sample.hand),origin))>=.09f*state.scale){
                    hold.ammoPulledFree=true;
                    if(sVRSystem&&buttons.device<vr::k_unMaxTrackedDeviceCount)
                        sVRSystem->TriggerHapticPulse(buttons.device,0,700);
                }
            }
            if(!buttons.down)Finish(hold,player,sample.valid,sample.body,state.scale);
        }
#endif
        else if(sample.valid&&buttons.device!=GripInteract::NoDevice){
            auto* object=Resolve(hand.hold.reference);
            const bool pouch=hand.hold.kind==Supply::CorpseLoot;
            if(object&&(pouch?CorpseLoot::IsBody(object):Type(object)==hand.hold.kind&&!Resolve(Pointer(object+0x118)))){
                hand.hold.pose=Product(sample.hand,hand.hold.fromHand);
                if(buttons.down){
                    if(!pouch){
                        if(StowSupplyAtBody(hand,sample,state,object,player)){
                            contactException[index].store(nullptr,std::memory_order_relaxed);
                            return;
                        }
                        Move(object,hand.hold.pose);
                    }
                    if(hand.hold.approach&&Length(Sub(sample.requested,Position(hand.hold.original)))<.24f*state.scale)
                        excluded=hand.hold.approach;
                }else Finish(hand.hold,player,true,sample.body,state.scale,sample.shoulder);
            }else Finish(hand.hold,player,false,false,state.scale);
        }else if(!buttons.down)Finish(hand.hold,player,false,false,state.scale);
    }
    if(!buttons.down){
        if(hand.clickTarget&&!hand.hold.reference&&!GripWorldItems()
            &&DWORD(state.tick-hand.clickStart)<=250){
            Candidate item;
            if(ReadCandidate(Resolve(hand.clickTarget),player,Resolve(hands[1-index].hold.reference),item)){
                ClickSupply(index,item,player,state.scale);
                hand.releasedClick=true;
            }
        }
        ClearClickTarget(hand);
        ClearTarget(hand);hand.remaining=0;hand.armed=true;hand.claimed=false;
    }else if(!hand.hold.reference&&buttons.device!=GripInteract::NoDevice){
        if(hand.armed){hand.armed=false;hand.remaining=buttons.empty&&state.presses[index]?5:0;}
        if(hand.remaining&&buttons.empty){
            const bool retry=hand.target!=nullptr;
            if(!retry)--hand.remaining;
            if(sample.valid){
                const auto pouch=retry?Candidate{}:CorpseLoot::Target(index,sample,state.scale);
                const bool touchingPouch=pouch.entity&&Contact(pouch,Position(sample.hand))<=.0001f*state.scale;
                // A direct touch still selects the visible loot pouch. Otherwise
                // a reachable ragdoll surface owns the grip ahead of loose items.
                if(touchingPouch&&Reachable(player,pouch,sample,state.scale,nullptr))
                    hand.claimed=Grab(index,hand,pouch,sample,player,false);
                if(!retry&&!hand.claimed){
                    hand.claimed=CorpseGrab::Grab(index,hand,sample,player,state.scale);
                    if(hand.claimed)QueueInteractionHaptic(index,GameplayHaptics::Interaction::Grip);
                }
                if(hand.claimed){
                    hand.remaining=0;
                    ClearTarget(hand);
                    contactException[index].store(nullptr,std::memory_order_relaxed);
                    return;
                }
                Candidate item,aimed;
                float aimDistance=2.f*state.scale;
                auto* otherHeld=Resolve(hands[1-index].hold.reference);
                if(retry){
                    if(ReadCandidate(Resolve(hand.target),player,otherHeld,item)
                        &&(!hand.blocker||BlockingBody(item)==hand.blocker))item.blocker=hand.blocker;
                    else item={};
                }else item=Select(player,otherHeld,sample,state.scale,state.aim,aimed,aimDistance);
#if defined(METRO_WEAPON_HOLSTER)
                if(!retry&&ImmersiveWeaponAmmo()&&item.kind!=Supply::Magazine&&state.buttons[1-index].down
                    &&WorldWeaponAmmo::Begin(index,hand,hands[1-index].hold,sample,player,state.scale)){
                    hand.claimed=true;
                    hand.remaining=0;
                    ClearTarget(hand);
                    contactException[index].store(nullptr,std::memory_order_relaxed);
                    return;
                }
#endif
                const bool quickFallback=!GripWorldItems()&&aimed.entity&&aimed.kind!=Supply::Weapon;
                if((!item.entity||quickFallback)&&aimed.entity){
                    WorldCollisionQuery::Hit hit;
                    bool blocked=false;
                    const auto target=Add(state.aim.origin,Mul(state.aim.forward,aimDistance));
                    const auto* visual=SupplyBoxVisual(aimed.parent);
                    const auto* openBox=visual&&OpenSupplyBox(visual)?Pointer(aimed.parent+0xa0):nullptr;
                    if(Sweep(player,state.aim.origin,target,.006f*state.scale,Pointer(aimed.entity+0xa0),openBox,hit,blocked)
                        &&!blocked){
#if defined(METRO_WEAPON_HOLSTER)
                        if(aimed.kind==Supply::Weapon){
                            if(WorldWeaponAmmo::TakeAll(aimed.entity,player))
                                QueueInteractionHaptic(index,GameplayHaptics::Interaction::Collect);
                        }
                        else
#endif
                        if(quickFallback){
                            // Immersive grabs resolve first. Only an unused short
                            // squeeze can collect the supply targeted by the click.
                            api.assign(&hand.clickTarget,aimed.entity);
                            hand.clickStart=state.tick;
                        }else ClickSupply(index,aimed,player,state.scale);
                        if(!quickFallback){
                            hand.claimed=true;
                            hand.remaining=0;
                            ClearTarget(hand);
                            contactException[index].store(nullptr,std::memory_order_relaxed);
                            return;
                        }
                    }
                }
                if(item.entity){
                    // A squeeze aimed at a supply stays a physical pickup
                    // attempt even when its hand placement is obstructed.
                    const void* ignore=retry?item.blocker:nullptr;
                    if(Reachable(player,item,sample,state.scale,ignore)){
                        if(!ImmersiveWorldItems()&&item.kind!=Supply::Weapon&&item.kind!=Supply::Magazine){
                            ClickSupply(index,item,player,state.scale);
                            hand.claimed=true;
                        }else{
                            hand.claimed=Grab(index,hand,item,sample,player,ignore!=nullptr);
                            excluded=hand.hold.approach;
                        }
                        hand.remaining=0;
                    }else{
                        if(!retry&&VRMenu::WorldCollisionActive()&&!item.blocker)item.blocker=BlockingBody(item);
                        if(hand.remaining&&Contact(item,sample.requested)<.09f*state.scale){
                            if(!retry){
                                api.assign(&hand.target,item.entity);
                                if(item.blocker)api.assign(&hand.blocker,Resolve(item.blocker));
                            }
                            hand.remaining=1;
                            excluded=hand.blocker;
                        }else hand.remaining=0;
                    }
                }else hand.remaining=0;
                if(!hand.hold.reference&&!hand.remaining&&!retry&&!touchingPouch){
                    if(pouch.entity&&Reachable(player,pouch,sample,state.scale,nullptr))
                        hand.claimed=Grab(index,hand,pouch,sample,player,false);
                }
                if(hand.claimed)ClearClickTarget(hand);
            }
        }else hand.remaining=0;
        if(!hand.remaining)ClearTarget(hand);
    }
    contactException[index].store(excluded,std::memory_order_relaxed);
}
static unsigned Dispatch(){
    static bool active=false;
    const bool enabled=VRMenu::ImmersivePickupsActive();
    if(!enabled&&!active&&!maskSwap.incoming.reference)return 0;
    Input state;
    AcquireSRWLockShared(&inputLock);state=input;ReleaseSRWLockShared(&inputLock);
    const bool valid=enabled&&Allowed()&&GetTickCount()-state.tick<150&&state.epoch&&state.generation
        &&std::isfinite(state.scale)&&state.scale>0&&state.recenter==GetControllerRecenterGeneration();
    if(!api.image&&(!valid||!Initialize()))return 0;
    active=valid;
    void* local=nullptr;
    if(state.frame!=dispatchFrame||!valid){
        dispatchFrame=state.frame;
        ResolveMetroPlayer(&local);
        auto* player=static_cast<BYTE*>(local);
        AdvanceMaskSwap(player);
        const bool changed=epoch!=state.epoch||generation!=state.generation||recenter!=state.recenter;
#if defined(METRO_WEAPON_HOLSTER)
        AdvanceWeaponSwap(player,valid&&!changed);
#endif
        for(unsigned i=0;i<2;++i){
            auto& hand=hands[i];
            if(!valid||changed||(hand.hold.reference&&hand.hold.player!=player)){
                contactException[i].store(nullptr,std::memory_order_relaxed);
                Finish(hand.hold,player,false,false,state.scale);ClearTarget(hand);ClearClickTarget(hand);hand={};
            }
        }
        CorpseLoot::Update(state,valid&&ImmersiveWorldItems()?player:nullptr,changed);
        if(valid&&player)for(unsigned i=0;i<2;++i)Step(i,state,player);
        for(unsigned i=0;valid&&i<2;++i)
            if(state.presses[i]&&!hands[i].claimed&&!hands[i].remaining&&!hands[i].clickTarget)
                passedPresses[i].store(state.presses[i],std::memory_order_release);
        if(valid&&state.lastSupportPress&&(!state.presses[0]||hands[0].claimed
            ||(!hands[0].remaining&&!hands[0].clickTarget))){
            const auto prior=supportPressResults.load(std::memory_order_relaxed);
            const auto result=GripInteract::WorldPressResults(prior).Finish(state.lastSupportPress,
                hands[0].releasedClick||(state.presses[0]&&hands[0].claimed));
            if(result!=prior)supportPressResults.store(result,std::memory_order_release);
        }
        CorpseLoot::PublishVisuals(state,valid&&player);
        epoch=state.epoch;generation=state.generation;recenter=state.recenter;
        occupied.store((hands[0].hold.reference?1:0)|(hands[1].hold.reference?2:0),std::memory_order_relaxed);
    }
    if(!valid)return 0;
    return ((hands[0].claimed||hands[0].remaining||hands[0].clickTarget)?1u:0u)
        |((hands[1].claimed||hands[1].remaining||hands[1].clickTarget)?2u:0u);
}
static bool WorldSupply(BYTE* entity,BYTE* player,Supply kind){
    if(kind==Supply::Weapon||kind==Supply::Magazine)return false;
    if(kind==Supply::None)return CorpseLoot::IsBody(entity)&&CorpseLoot::HasAttachments(entity);
    Candidate item;
    return ReadCandidate(entity,player,nullptr,item);
}
static bool FocusedWorldPickup(BYTE* player,bool prompt){
    if(!api.image||!player||!Allowed())return false;
    __try {
        auto* entity=Resolve(Pointer(player+0x10a8));
        if(!entity)return false;
        const auto kind=Type(entity);
#if defined(METRO_WEAPON_HOLSTER)
        if(kind==Supply::Weapon)
            return prompt&&!GripWeaponAmmo()&&PortableWeaponSlot(entity)&&!Resolve(Pointer(entity+0x118));
#endif
        return !GripWorldItems()&&WorldSupply(entity,player,kind);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

static bool BlockStockWorldItemUse(BYTE* entity,const void* actor){
    if(physicalPickupUse||GripWorldItems()||!entity||!actor||!Allowed())return false;
    __try {
        auto* user=Resolve(Pointer(actor));
        void* player=nullptr;
        return user&&ResolveMetroPlayer(&player)&&user==player&&WorldSupply(entity,user,Type(entity));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
using ItemUse=void(*)(BYTE*,const void*);
static ItemUse originalWorldItemUse[2]={};
template<unsigned Index>
static void ObserveWorldItemUse(BYTE* entity,const void* actor){
    // Native locker interaction recurses into the same Use callbacks on its
    // contents. Let the locker open while its supplies remain grabbable.
    if(!BlockStockWorldItemUse(entity,actor))originalWorldItemUse[Index](entity,actor);
}
static void InstallWorldItemUse(BYTE* base){
    const auto press=reinterpret_cast<ItemUse>(api.pressUse),release=reinterpret_cast<ItemUse>(api.releaseUse);
    if(Pointer(base+0xab3870+0x290)!=reinterpret_cast<BYTE*>(press)
        ||Pointer(base+0xab3870+0x2a0)!=reinterpret_cast<BYTE*>(release))return;
    CNktHookLib::HOOK_INFO entries[]={
        {0,reinterpret_cast<LPVOID>(press),reinterpret_cast<LPVOID>(ObserveWorldItemUse<0>),nullptr},
        {0,reinterpret_cast<LPVOID>(release),reinterpret_cast<LPVOID>(ObserveWorldItemUse<1>),nullptr},
    };
    if(cHookMgr.Hook(entries,ARRAYSIZE(entries),NKTHOOKLIB_DontEnableHooks)!=ERROR_SUCCESS)return;
    for(unsigned i=0;i<ARRAYSIZE(entries);++i)
        originalWorldItemUse[i]=reinterpret_cast<ItemUse>(entries[i].lpCallOriginal);
    if(cHookMgr.EnableHook(entries,ARRAYSIZE(entries),TRUE)!=ERROR_SUCCESS)
        cHookMgr.Unhook(entries,ARRAYSIZE(entries));
}

using PickupPrompt=void(*)(BYTE*,int,int);
static PickupPrompt originalPickupPrompt=nullptr;
static void ObserveWorldPickupPrompt(BYTE* player,int focused,int suppress){
    const bool hide=FocusedWorldPickup(player,true);
    originalPickupPrompt(player,hide?1:focused,hide?1:suppress);
}
static void InstallWorldPickupPrompt(BYTE* base){
    static constexpr BYTE entry[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
    static constexpr BYTE getText[]={0xff,0x90,0x70,0x02,0,0,0x48,0x8b,0x44,0x24,0x48};
    static constexpr BYTE hideHud[]={0xe8,0xfc,0x95,0xee,0xff};
    if(memcmp(base+0x3ae540,entry,sizeof(entry))||memcmp(base+0x3ae677,getText,sizeof(getText))
        ||memcmp(base+0x3ae6cf,hideHud,sizeof(hideHud)))return;
    SIZE_T id=0;
    cHookMgr.Hook(&id,reinterpret_cast<LPVOID*>(&originalPickupPrompt),base+0x3ae540,ObserveWorldPickupPrompt);
}
}

static bool ImmersiveItemOwnsNativeGrip(){
    void* player=nullptr;
    return !ImmersivePickup::GripWorldItems()&&ResolveMetroPlayer(&player)
        &&ImmersivePickup::FocusedWorldPickup(static_cast<BYTE*>(player),false);
}

static bool CorpseHandTrackingEyeParent(bool right,unsigned frame,float out[12]){
    using namespace ImmersivePickup::CorpseGrab;
    const unsigned index=right?1:0;
    if(!(active.load(std::memory_order_relaxed)&(1u<<index)))return false;
    AcquireSRWLockShared(&contactLock);
    const auto& c=contacts[index];
    const bool valid=c.renderFrame==frame;
    if(valid)memcpy(out,c.unpinnedEyeModel.m,48);
    ReleaseSRWLockShared(&contactLock);
    return valid;
}

bool IsCorpseGripActive(bool left){
    return (ImmersivePickup::CorpseGrab::active.load(std::memory_order_relaxed)&(left?1u:2u))!=0;
}

void RecordCorpseGripReach(bool left,const float offset[3],float reach){
    ImmersivePickup::CorpseGrab::RecordArmReach(left?0u:1u,G->frame_no,{offset[0],offset[1],offset[2]},reach);
}

static const float* LimitCorpseDragVelocity(const float* velocity,float dt,float limited[3]){
    return ImmersivePickup::CorpseGrab::LimitPlayerVelocity(velocity,dt,limited);
}

bool PinCorpseHandInEyeChart(bool left,float parent[12],const float reference[12],float outDelta[12]){
    using namespace WorldCollisionRig;
    const unsigned role=left?0:1;
    if(!(ImmersivePickup::CorpseGrab::active.load(std::memory_order_relaxed)&(1u<<role))
        ||!G->vrCachedViewValid||!ImmersivePickup::Allowed())return false;
    Affine model,grip,worldFromEye,palm,attached,eyeFromWorld,inverse;
    memcpy(model.m,parent,48);
    memcpy(grip.m,reference,48);
    const auto mounted=Product(model,grip);
    const float scale=Length({mounted.m[0],mounted.m[4],mounted.m[8]});
    if(!Root(mounted,{},scale,palm,NativeVisualReplay::ReversesWinding(mounted.m))
        ||!NativeVisualReplay::MountInverse(G->vrCachedView3x4,worldFromEye.m)
        ||!ImmersivePickup::CorpseGrab::Pin(role,G->frame_no,Product(worldFromEye,palm),model,attached))
        return false;
    memcpy(eyeFromWorld.m,G->vrCachedView3x4,48);
    if(!NativeVisualReplay::MountInverse(palm.m,inverse.m))return false;
    const auto delta=Product(Product(eyeFromWorld,attached),inverse);
    const auto corrected=Product(delta,model);
    if(!HandFingerPose::Rigid(delta)||!HandFingerPose::Finite(corrected))return false;
    memcpy(outDelta,delta.m,48);
    memcpy(parent,corrected.m,48);
    return true;
}

unsigned GetCorpseLootPouches(float poses[2][12]){
    return ImmersivePickup::CorpseLoot::GetVisuals(poses);
}

#if defined(METRO_WEAPON_HOLSTER)
bool GetWorldAmmoVisual(WorldAmmoVisual& out){
    using namespace ImmersivePickup;
    if(!Allowed())return false;
    AcquireSRWLockShared(&inputLock);
    const auto frame=CorpseLoot::visuals.frame;
    const auto ammo=CorpseLoot::visuals.ammo;
    ReleaseSRWLockShared(&inputLock);
    if(!ammo.count||G->frame_no-frame>1)return false;
    out=ammo;
    return true;
}
#endif

static unsigned DispatchImmersivePickups(){
    static volatile LONG dispatching=0,claimed=0;
    if(InterlockedCompareExchange(&dispatching,1,0))
        return unsigned(InterlockedCompareExchange(&claimed,0,0));
    unsigned result=0;
    __try {
        __try {result=ImmersivePickup::Dispatch();}
        __except(EXCEPTION_EXECUTE_HANDLER){}
        InterlockedExchange(&claimed,LONG(result));
    } __finally {InterlockedExchange(&dispatching,0);}
    return result;
}
static unsigned ImmersivePickupHands(){
    return ImmersivePickup::occupied.load(std::memory_order_relaxed);
}
static bool ImmersivePickupCollision(const void* reference,unsigned role){
    return role<2&&reference==ImmersivePickup::contactException[role].load(std::memory_order_relaxed);
}
