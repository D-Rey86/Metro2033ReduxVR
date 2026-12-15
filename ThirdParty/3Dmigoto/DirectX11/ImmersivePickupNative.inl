#if !defined(METRO_GAS_MASK_VISUAL)
#include "HealingNativeRead.inl"
#endif
#include "WorldPickupAim.h"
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
static void InstallContainerCapsuleGeometry(BYTE* base);
static void InstallContainerHinges(BYTE* base);
static bool attempted=false;
#if defined(METRO_WEAPON_HOLSTER)
static const BYTE* stockWeaponPickupReturn=nullptr;
using ArmoryUse=void(*)(BYTE*,const void*);
static ArmoryUse queueArmoryWeaponTake=nullptr,pressArmoryMaskUse=nullptr,releaseArmoryMaskUse=nullptr;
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
    static constexpr BYTE takeWeapon[]={0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xda,0x48,0x85,0xc9,0x74,0x24};
    if(*reinterpret_cast<BYTE**>(base+0xa41b90+0x2b8)==base+0x2a49b0
        &&!memcmp(base+0x2a49b0,takeWeapon,sizeof(takeWeapon)))
        queueArmoryWeaponTake=reinterpret_cast<ArmoryUse>(base+0x2a49b0);
    static constexpr BYTE maskPress[]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0xc6,0x81,0x84,0x06};
    static constexpr BYTE maskRelease[]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x30,0x80,0xb9,0x84,0x06};
    if(*reinterpret_cast<BYTE**>(base+0xaa2a00+0x290)==base+0x340fe0
        &&*reinterpret_cast<BYTE**>(base+0xaa2a00+0x2a0)==base+0x3410d0
        &&!memcmp(base+0x340fe0,maskPress,sizeof(maskPress))
        &&!memcmp(base+0x3410d0,maskRelease,sizeof(maskRelease))){
        pressArmoryMaskUse=reinterpret_cast<ArmoryUse>(base+0x340fe0);
        releaseArmoryMaskUse=reinterpret_cast<ArmoryUse>(base+0x3410d0);
    }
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
    InstallContainerCapsuleGeometry(base);
    if(api.pressUse)InstallWorldItemUse(base);
    InstallContainerHinges(base);
    return true;
}

enum class Supply { None, Medkit, Filter, Ammo, Bolt, Throwable, Weapon, Diary, GasMask, Magazine, SafeKey, CorpseGrab=12, WeaponMechanism, LooseProp };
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
    return NativePrimarySlotsVacant(native);
}
static bool ExhibitionBastard(const BYTE* gun){
    return gun&&Pointer(gun)==api.image+0xa41b90&&gun[0x4da]==2
        &&*reinterpret_cast<const WORD*>(gun+0x108)==64777
        &&NativeEntityNameEquals(Pointer(gun+0x1b0),"wpn_ubludok_fx_0003");
}
static bool ExhibitionArmory(BYTE* player,WeaponNativeSnapshot& native){
    // A live chapter can still have the revolver pending when the Armory
    // offers the rifle. That value is a weapon selection, not an offer flag.
    return *reinterpret_cast<const WORD*>(player+0x15d2)==2
        &&ReadWeaponNative(player,&native,api.image);
}
static bool IsExhibitionBastardHandoff(const BYTE* gun,BYTE* player){
    WeaponNativeSnapshot native={};
    return ExhibitionBastard(gun)&&!(gun[0x10d]&2)&&gun[0x4dd]&&gun[0x4de]
        &&ExhibitionArmory(player,native)
        &&!Pointer(static_cast<const BYTE*>(native.equipment)+0x48);
}
static bool IsExhibitionArmorySupply(const BYTE* item,Supply kind,BYTE* player){
    const auto id=*reinterpret_cast<const WORD*>(item+0x108);
    const auto* name=Pointer(item+0x1b0);
    const bool mask=kind==Supply::GasMask&&id==1065&&NativeEntityNameEquals(name,"gasmask_0002");
    const bool kit=kind==Supply::Medkit&&id==64292&&NativeEntityNameEquals(name,"actor_medkit_0002");
    WeaponNativeSnapshot native={};
    return (mask||kit)&&ExhibitionArmory(player,native)&&ExhibitionBastard(ReadPrimaryWeapon(native,1));
}
static bool IsCampaignWeaponGrant(const BYTE* gun,BYTE* player){
    return IsHunterStartingRevolver(gun,player)||IsExhibitionBastardHandoff(gun,player);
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
            &&!IsCampaignWeaponGrant(gun,destination);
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
    // Stock Use clears the script object's interactable bit on collection.
    // The upper bits in this byte cycle during the native update.
    return (entity[0x10d]&1)!=0;
}

struct WeaponAim {
    Vec origin,forward;
    bool valid=false;
};
struct Sample {
    Affine hand;
    Vec requested;
    bool valid=false,body=false,shoulder=false,controllerValid=false,wornGearContact=false;
    Vec drivePalm;
    Affine trackingFromHand;
    WeaponAim aim;
    Affine worldFromController;
#if defined(METRO_WEAPON_HOLSTER)
    WeaponHolster::Mount weaponShoulder=WeaponHolster::Mount::Count;
#endif
};
namespace CorpseGrab { static bool DrivePalm(unsigned hand,unsigned frame,Vec& point); }
namespace ContainerHinge { static bool Held(unsigned index); }
struct Input {
    GripInteract::Hand buttons[2]={{GripInteract::NoDevice,false,false},{GripInteract::NoDevice,false,false}};
    Sample hands[2];
    unsigned frame=~0u,recenter=0,generation=0;
    unsigned long long epoch=0;
    DWORD tick=0;
    float scale=1;
    std::uint32_t presses[2]={};
#if defined(METRO_WEAPON_HOLSTER)
    bool swapHeldWeapon=false;
#endif
    WeaponAim aim;
    EquipmentBody::Frame body;
};
static SRWLOCK inputLock=SRWLOCK_INIT;
static std::atomic<unsigned> looseContactHands{0};
static Input input;
static std::atomic<unsigned> occupied{0};
#if defined(METRO_WEAPON_HOLSTER)
static std::atomic<bool> looseSupportWeapon{false};
#endif
static GripInteract::WorldPress worldPresses[2];
static std::atomic<std::uint32_t> passedPresses[2]{};
static std::atomic<void*> contactException[2]{{nullptr},{nullptr}};
static std::atomic<const void*> cargoContactException[2]{{nullptr},{nullptr}};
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
static bool ImmersiveWorldItems(){
    return VRMenu::ActiveWorldItemsMode()!=VRMenu::PickupMode::Grip;
}
static unsigned Publish(GripInteract::Hand support,GripInteract::Hand weapon){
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
    for(unsigned i=0;i<2;++i){
        const auto& frame=frames[i];
        if(!frame.Matches(next.frame,next.recenter,next.buttons[i].device,next.epoch,next.generation))continue;
        if(!next.aim.valid){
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
        if(hand.valid&&next.buttons[i].down&&(next.buttons[i].empty||ContainerHinge::Held(i))){
            Affine headFromController;
            if(NativeVisualReplay::TrackingItemToHead(frame.trackingFromHeadPose,frame.trackingFromControllerPose,
                    next.scale,headFromController.m)){
                // Use the same centered world chart for either eye and the
                // compositor controller pose before hand animation or pinning.
                const auto* r=frame.worldFromHeadRotation;
                const auto* t=frame.worldHeadOrigin;
                const Affine worldFromHead={{r[0],r[1],r[2],t[0],r[3],r[4],r[5],t[1],r[6],r[7],r[8],t[2]}};
                hand.worldFromController=Product(worldFromHead,headFromController);
                hand.controllerValid=true;
            }
        }
        float aim[12];
        if(hand.valid&&next.buttons[i].empty
            &&(GetControllerAttachmentPoseHeadRelative(i==0,ControllerGripPose::Space::Aim,aim)
                ||GetControllerHandModelPoseHeadRelative(i==0,aim))){
            hand.aim={Position(hand.hand),WorldPickupAim::Forward(frame.worldFromHeadRotation,aim),true};
        }
        hand.body=ConsumeBodyContact(snapshot.body,raw);
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_WEAPON_HOLSTER)
        if(hand.valid&&next.buttons[i].down&&next.buttons[i].empty)
            hand.wornGearContact=(i==1&&snapshot.rightValid&&WeaponShoulderDrawAreaOwned(snapshot))
                ||AvailableBodyThrowablePickup(snapshot,i,nullptr)>=0;
#endif
#if defined(METRO_WEAPON_HOLSTER)
        auto local=snapshot.body.ToLocal({raw[0],raw[1],raw[2]});
        if(VRMenu::LeftHandedActive())local.x=-local.x;
        hand.weaponShoulder=WeaponHolster::DroppedWeaponMount(local);
        hand.shoulder=WeaponHolster::IsShoulderMount(hand.weaponShoulder);
#endif
    }
    unsigned suppress=0;
    for(unsigned i=0;i<2;++i){
        auto& press=worldPresses[i];
        bool eligible=next.hands[i].valid;
#if defined(METRO_GAS_MASK_VISUAL)
        // A world pickup can reserve the entire squeeze before worn equipment
        // receives it. Give measured syringe and dominant charger contacts
        // their existing equipment routes at the start of the press.
        if(eligible&&press.armed&&next.buttons[i].down&&next.buttons[i].empty){
            eligible=!GripTouchesWornSyringe(snapshot,i==1,next.scale);
#if defined(METRO_SHARED_BODY_GRAB)
            if(eligible&&i==1&&IsNativePrimaryEmptyForFreeHand()&&RightChargerContact(snapshot)){
                void* player=nullptr;
                eligible=!ResolveMetroPlayer(&player)||!ChargerDrawAvailable(player);
            }
#endif
        }
#endif
        press.Update(next.buttons[i],eligible);
        next.presses[i]=press.Current();
        if(press.SuppressesBody(passedPresses[i].load(std::memory_order_acquire)))suppress|=1u<<i;
    }
#if defined(METRO_WEAPON_HOLSTER)
    // The equipped weapon owns the dominant hand draw. Its controller can
    // still supply a valid Grip click without an empty-hand pickup pose.
    next.swapHeldWeapon=weapon.down&&!weapon.empty&&support.down&&snapshot.rightValid
        &&looseSupportWeapon.load(std::memory_order_acquire)&&!NativeScriptedHandAssemblyActive();
    if(next.swapHeldWeapon)suppress|=2u;
#endif
    looseContactHands.store((next.buttons[0].empty?1u:0u)|(next.buttons[1].empty?2u:0u),std::memory_order_relaxed);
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
namespace WorldManualUnload {
static bool MagazineAttachment(const BYTE* magazine,const BYTE* gun);
static unsigned FindMagazine(const BYTE* entity,const BYTE* player);
}
#endif
static const BYTE* SupplyBoxVisual(const BYTE* parent);
namespace CorpseLoot { static bool IsBody(const BYTE* entity); }
static bool AuthoredSupplySupport(const BYTE* entity,const BYTE* parent,Supply kind){
    if((kind!=Supply::Ammo&&kind!=Supply::Bolt)||!ScriptedPickupAvailable(entity))return false;
    if(CorpseLoot::IsBody(parent))return true;
    if(Pointer(parent)!=api.image+0xa102c0)return false;
    const auto* visual=Pointer(parent+0x100);
    if(!visual||Pointer(visual)!=api.image+0xc0c310)return false;
    const auto* model=Pointer(visual+0x70);
    // Both supplies use these same authored supports. Keep the tray's live
    // availability gate and accept dummy mounts only when they have no body.
    if(NativeEntityNameEquals(model,"dynamic\\objects\\box\\bamper_use"))
        return ScriptedPickupAvailable(parent);
    return !Pointer(parent+0x318)&&NativeEntityNameEquals(model,"dynamic\\objects\\box\\dummy_01");
}
static bool IsMerchantAmmoDisplay(const BYTE* entity){
    // Exchange menus reference their display actors as stock. Match the authored
    // ID and name because ordinary dropped ammo uses the same native class.
    struct Display { WORD id; const char* name; };
    static constexpr Display displays[]={
        // Exhibition
        {64716,"ammo_545x39_fmj_0327"},{64527,"ammo_545x39_fmj_0328"},
        {64735,"ammo_545x39_fmj_0329"},{64737,"ammo_545x39_fmj_0330"},
        {64677,"ammo_545x39_fmj_0332"},{56621,"ammo_545x39_fmj_0333"},
        // Riga
        {31755,"12_70_ex_0000"},{32015,"12_70_ex_0001"},{31751,"12_70_ex_0002"},
        {31758,"5_45_ex_0000"},{31757,"5_45_ex_0001"},{32010,"044_ex_0000"},
        {32521,"044_ex_0001"},{32013,"044_ex_0002"},{32009,"044_ex_0003"},
        // Market
        {362,"12_70_buy_0003"},{424,"12_70_buy_0004"},{781,"12_70_buy_0005"},
        {623,"5_45_buy_0005"},{663,"5_45_buy_0006"},{684,"5_45_buy_0007"},
        {34820,"44_buy_0008"},{57628,"44_buy_0009"},{658,"44_buy_0010"},
        {57635,"44_buy_0011"},{32018,"15mm_buy_0004"},{708,"15mm_buy_0005"},
        // Armory
        {1892,"12_70_buy_0006"},{1893,"12_70_buy_0007"},{1894,"12_70_buy_0008"},
        {2094,"5_45_buy_0008"},{2095,"5_45_buy_0009"},{1897,"5_45_buy_0010"},
        {57866,"44_buy_0012"},{57867,"44_buy_0013"},{1895,"44_buy_0014"},
        {34823,"44_buy_0015"},{32526,"15mm_buy_0006"},{1896,"15mm_buy_0007"},
        // Polis
        {18958,"12_70_buy_0000"},{18960,"12_70_buy_0001"},{18957,"12_70_buy_0002"},
        {18955,"5_45_buy_0000"},{18951,"5_45_buy_0001"},{18963,"044_buy_0000"},
        {18962,"044_buy_0001"},{18961,"044_buy_0002"},{18959,"044_buy_0003"},
        {18964,"15mm_buy_0000"},{18965,"15mm_buy_0001"},
    };
    const auto id=*reinterpret_cast<const WORD*>(entity+0x108);
    const auto* name=Pointer(entity+0x1b0);
    for(const auto& display:displays){
        if(id==display.id&&NativeEntityNameEquals(name,display.name,strlen(display.name)))return true;
    }
    return false;
}

template<size_t N>
static bool MerchantDisplayName(const BYTE* name,const char (&prefix)[N],unsigned last,bool unnumbered=false,
    unsigned* matchedIndex=nullptr){
    if(unnumbered&&NativeEntityNameEquals(name,prefix,N-1))return true;
    if(!name||*reinterpret_cast<const DWORD*>(name+0xc)!=N+4||memcmp(name+0x14,prefix,N-1)
        ||name[0x14+N-1]!='_')return false;
    unsigned index=0;
    for(unsigned digit=0;digit<4;++digit){
        const unsigned value=unsigned(name[0x14+N+digit])-'0';
        if(value>9)return false;
        index=index*10+value;
    }
    if(index>last)return false;
    if(matchedIndex)*matchedIndex=index;
    return true;
}

static bool IsMerchantDisplay(const BYTE* entity,Supply kind){
    if(kind==Supply::Ammo)return IsMerchantAmmoDisplay(entity);
    if(kind!=Supply::Bolt&&kind!=Supply::Medkit&&kind!=Supply::Filter
        &&kind!=Supply::Throwable&&kind!=Supply::Weapon)return false;
    const auto* name=Pointer(entity+0x1b0);
    const auto id=*reinterpret_cast<const WORD*>(entity+0x108);
    // Normal world-item names are reused by some shelf actors. Match their
    // authored IDs too, since those names also appear on ordinary loot.
    if(kind==Supply::Bolt){
        if(MerchantDisplayName(name,"arrow_buy",9999))return true;
        // Riga's boxed bolt display, in order of the name suffix.
        static constexpr WORD rigaDisplay[]={1347,1340,1323,1335,1815,1345,1326,1330,1792,
            1322,1344,1339,1324,1333,1338,1342,1337,1336,1332,1334,1325,1331,1343,1329,1328,1327};
        unsigned index;
        return MerchantDisplayName(name,"wpn_arrow",std::size(rigaDisplay)-1,false,&index)&&id==rigaDisplay[index];
    }
    if(kind==Supply::Medkit)return MerchantDisplayName(name,"medkit_buy",17,true)
        ||(id==1353&&NativeEntityNameEquals(name,"medkit_0080"))
        ||(id==1577&&NativeEntityNameEquals(name,"medkit_0082"))
        ||(id==697&&NativeEntityNameEquals(name,"medkit_0113"))
        ||(id==1115&&NativeEntityNameEquals(name,"medkit_0075"));
    if(kind==Supply::Filter)return MerchantDisplayName(name,"filter_buy",25)
        ||(id==60172&&NativeEntityNameEquals(name,"filter_0039"))
        ||(id==60417&&NativeEntityNameEquals(name,"filter_0038"));
    if(kind==Supply::Throwable){
        if(MerchantDisplayName(name,"dagger_buy",9)||MerchantDisplayName(name,"grenade_buy",15)
            ||MerchantDisplayName(name,"wpn_dagger_buy",2,true)||MerchantDisplayName(name,"wpn_dynamite_buy",1,true)
            ||MerchantDisplayName(name,"wpn_sticky_dynamite_buy",1,true))return true;
        if((id==19982&&NativeEntityNameEquals(name,"wpn_dagger_0492"))
            ||(id==40715&&NativeEntityNameEquals(name,"wpn_dynamite_0666")))return true;
        static constexpr WORD flameDisplay[]={7438,7696,7942,0,8766,10508,0,9220}; // Market 0033–0040
        unsigned index;
        return (MerchantDisplayName(name,"wpn_flame_grenage",65,false,&index)
            &&((index>=33&&index<=40&&flameDisplay[index-33]&&id==flameDisplay[index-33])
                ||(index==59&&id==8771)||(index==60&&id==8970)||(index==61&&id==9505)
                ||(index==62&&id==9993)||(index==65&&id==20744)));
    }
    // Purchased weapons keep the merchant's actor name even after being
    // carried into another chapter and dropped. The saved loose Shambler
    // has the carried-item and world-interact bits (0x10100); the authored
    // market display has the display bit (0x2000) with neither of those bits.
    constexpr DWORD carriedDrop=0x10100,display=0x2000;
    if((*reinterpret_cast<const DWORD*>(entity+0x10c)&(carriedDrop|display))==carriedDrop)return false;
    return NativeEntityNameEquals(name,"wpn_uboynicheg_buy")||NativeEntityNameEquals(name,"wpn_ak_buy")
        ||NativeEntityNameEquals(name,"wpn_vsv_buy");
}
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
static bool ReadCandidate(BYTE* entity,const BYTE* player,BYTE* otherHeld,Candidate& out){
    if(!entity||entity==otherHeld||Resolve(Pointer(entity+0xa0))!=entity)return false;
    const auto kind=Type(entity);
    if(kind==Supply::None)return false;
    const auto visual=Pointer(entity+0x100);
    if(!visual||Pointer(visual)!=api.image+0xc0c310||!Pointer(entity+0x88)
        ||(entity[0x10d]&2))return false;
    const auto owner=Resolve(Pointer(entity+0x118));
    if(owner==player||(!owner&&IsMerchantDisplay(entity,kind)))return false;
    if(ScriptedPickup(kind)&&(owner||!ScriptedPickupAvailable(entity)))return false;
    if(kind==Supply::GasMask&&owner&&!SupplyBoxVisual(owner))return false;
    if(kind==Supply::Magazine){
#if defined(METRO_WEAPON_HOLSTER)
        if(!ImmersiveWeaponAmmo())return false;
        if(owner){
            if(owner!=otherHeld||!WorldManualUnload::MagazineAttachment(entity,owner)
                ||!*reinterpret_cast<const unsigned*>(owner+0x448))return false;
        }else if(WorldManualUnload::FindMagazine(entity,player)==~0u)return false;
#else
        return false;
#endif
    }
    if(kind==Supply::Ammo||kind==Supply::Bolt||kind==Supply::Throwable){
        // Authored NPC equipment and script attachments share the ammo class.
        // Corpse loot and authored world trays can be collected by hand.
        if(owner&&!SupplyBoxVisual(owner)&&!AuthoredSupplySupport(entity,owner,kind))return false;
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
enum class ContainerArc { Legacy, X, NegativeZ, SlideZ };
struct SupplyPanel {
    Vec handle,low,high;
    float limit;
    bool lid;
    float nominalClosed=0.f;
    ContainerArc arc=ContainerArc::Legacy;
    unsigned bones=2,children=0;
    float closedZ=0.f,slideX=0.f,slideYaw=0.f;
};
static const SupplyPanel* MetalCasePanel(const BYTE* model){
    if(!WorldCollisionNative::ModelPrefix(model,"dynamic\\objects\\box\\metal_boxes\\box_metal_"))return nullptr;
    // Bounds from weighted lid vertices. Opening limits come from native
    // idle/open samples. A mask identifies latch bones carried by the lid.
    static constexpr struct { const char* model; SupplyPanel panel; } cases[]={
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_1",
            {{-.43616f,.37738f,0.f},{-.43616f,.33618f,-.21460f},{.43945f,.41858f,.21423f},
                2.0942104f,true,.1339809f,ContainerArc::NegativeZ,4,6}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_3",
            {{0.f,.22852f,-.22632f},{-.59912f,.20984f,-.22632f},{.59875f,.24719f,.22998f},
                2.0975243f,true,.1880689f,ContainerArc::X}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_4",
            {{-.01831f,.24811f,.07654f},{-.74304f,.17871f,-.16003f},{.74268f,.27502f,.17432f},
                2.1000472f,true,0.f,ContainerArc::X}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_5",
            {{0.f,.20819f,-.24609f},{-.42664f,.19739f,-.24609f},{.42627f,.21899f,.31055f},
                2.0769960f,true,.0371642f,ContainerArc::X,4}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_6",
            {{0.f,.15802f,-.29187f},{-.22229f,.09229f,-.29187f},{.22192f,.22375f,.30432f},
                2.0952828f,true,0.f,ContainerArc::X}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_7",
            {{.03588f,.16626f,-.23511f},{-.22083f,.14392f,-.23511f},{.29260f,.18860f,.25891f},
                2.0711450f,true,.0006713f,ContainerArc::X,4}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_8",
            {{0.f,.20124f,-.18054f},{-.46399f,.18164f,-.18054f},{.46362f,.22083f,.28015f},
                2.0939111f,true,0.f,ContainerArc::X,4,6}},
        {"dynamic\\objects\\box\\metal_boxes\\box_metal_9",
            {{.00073f,.25873f,.00678f},{-.22229f,.14465f,-.14722f},{.22192f,.29517f,.15271f},
                2.0038572f,true,0.f,ContainerArc::X}},
    };
    for(const auto& entry:cases)
        if(NativeEntityNameEquals(model,entry.model,strlen(entry.model)))return &entry.panel;
    return nullptr;
}
static void PanelAxes(const SupplyPanel& panel,unsigned& first,unsigned& second){
    first=panel.lid?1u:0u;
    second=panel.arc==ContainerArc::NegativeZ?0u:2u;
}
static bool CampaignSafeModel(const BYTE* model){
    return NativeEntityNameEquals(model,"dynamic\\objects\\shkaf\\seif_01")
        ||NativeEntityNameEquals(model,"dynamic\\objects\\shkaf\\seif_02")
        ||NativeEntityNameEquals(model,"dynamic\\objects\\shkaf\\seif_02@grey")
        ||NativeEntityNameEquals(model,"dynamic\\objects\\shkaf\\seif_02@poloski")
        ||NativeEntityNameEquals(model,"dynamic\\objects\\shkaf\\seif_02@side_marks");
}
static bool D6CoverModel(const BYTE* model){
    return NativeEntityNameEquals(model,"dynamic\\objects\\d6_items\\krishka_02");
}
constexpr float D6CoverClosedZ=-.9279f;
constexpr float D6CoverTravel=1.695f;
static const BYTE* SupplyBoxVisual(const BYTE* parent){
    if(!parent||Pointer(parent)!=api.image+0xa102c0)return nullptr;
    const auto* visual=Pointer(parent+0x100);
    if(!visual||Pointer(visual)!=api.image+0xc0c310)return nullptr;
    const auto* name=Pointer(visual+0x70);
    return NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_01")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_02")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_02@red")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_02@mox")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_03")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_04")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_05")
        ||NativeEntityNameEquals(name,"dynamic\\objects\\misc\\locker_06")
        ||CampaignSafeModel(name)||D6CoverModel(name)||MetalCasePanel(name)?visual:nullptr;
}
static bool VdnhSlidingDoorModel(const BYTE* model){
    return NativeEntityNameEquals(model,"dynamic\\objects\\door\\vdnh\\door_vdnh_02");
}
static const BYTE* InteractivePanelVisual(const BYTE* entity){
    if(const auto* box=SupplyBoxVisual(entity))return box;
    if(!entity||Pointer(entity)!=api.image+0xa102c0)return nullptr;
    const auto* visual=Pointer(entity+0x100);
    return visual&&Pointer(visual)==api.image+0xc0c310&&VdnhSlidingDoorModel(Pointer(visual+0x70))
        ?visual:nullptr;
}
static bool VisualCoversPickup(const Candidate& item,const BYTE* prop,const BYTE* visual,bool unknownCovers=false){
    Affine local;
    if(!NativeVisualReplay::MountInverse(Transform(prop).m,local.m))return unknownCovers;
    const auto anchor=Point(local,Position(item.pose));
    const auto lo=*reinterpret_cast<const Vec*>(visual+0x30);
    const auto hi=*reinterpret_cast<const Vec*>(visual+0x40);
    if(!WorldCollisionQuery::Finite(lo)||!WorldCollisionQuery::Finite(hi)||!WorldCollisionQuery::Finite(anchor))return unknownCovers;
    constexpr float edge=.06f;
    return anchor.x>=lo.x-edge&&anchor.x<=hi.x+edge
        &&anchor.y>=lo.y-edge&&anchor.y<=hi.y+edge
        &&anchor.z>=lo.z-edge&&anchor.z<=hi.z+edge;
}
static const BYTE* CoveringSupplyBox(const Candidate& item){
    const auto* visual=SupplyBoxVisual(item.parent);
    if(!visual)return nullptr;
    // Authored items can be attached to a nearby entity for scripting even
    // when they are outside its cabinet. Closing that cabinet cannot cover them.
    return VisualCoversPickup(item,item.parent,visual,true)?visual:nullptr;
}

// The door hinge (grab and open-hand push) keeps the red case's original
// 30 degree gate. Only pickups use the lower one.
static bool OpenSupplyBox(const BYTE* visual,float redCaseOpenCosine=.9659258f){
    const auto get=reinterpret_cast<const BYTE*(*)(const BYTE*)>(api.image+0xe8f30);
    const auto* skin=get(visual);
    if(!skin||Pointer(skin)!=api.image+0xbfeeb0)return false;
    const auto* pose=reinterpret_cast<const float*>(Pointer(skin+0x50));
    if(!pose)return false;
    const auto* model=Pointer(visual+0x70);
    if(CampaignSafeModel(model)){
        if(!std::isfinite(pose[12])||!std::isfinite(pose[14])||std::fabs(pose[17]-1.f)>=.01f)return false;
        // The two-bone cabinet opens toward positive hinge yaw. Its closed
        // idle is on the negative side of the bind pose. The four-bone safe
        // uses a different bind pose and opens away from its +90 degree rest.
        if(NativeEntityNameEquals(model,"dynamic\\objects\\shkaf\\seif_01"))
            return skin[0x89]==2&&pose[14]>=.35f;
        return skin[0x89]==4&&pose[12]>=.5f;
    }
    if(D6CoverModel(model))
        return skin[0x89]==2&&std::isfinite(pose[11])&&pose[11]-D6CoverClosedZ>.5f;
    if(const auto* panel=MetalCasePanel(model)){
        if(skin[0x89]!=panel->bones)return false;
        unsigned first,second;PanelAxes(*panel,first,second);
        const auto* matrix=pose+12;
        const unsigned axis=3-first-second;
        const float cosine=matrix[first*4+first],sine=matrix[second*4+first];
        // The same parent shell is ignored only after the lid clears the
        // compartment. Other solids still take part in the pickup sweep.
        return std::fabs(matrix[axis*5]-1.f)<.01f&&std::fabs(cosine*cosine+sine*sine-1.f)<.02f
            &&cosine<=.5f&&sine>=0.f;
    }
    if(skin[0x89]!=2)return false;
    if(WorldCollisionNative::ModelPrefix(model,"dynamic\\objects\\misc\\locker_02")){
        // The red case's first bone rotates away from the opening. The prologue
        // tower box rests 19.7 degrees open (measured), a 16 cm gap a hand fits
        // through, so its contents count as reachable from 15 degrees, not 30.
        return std::fabs(pose[6]-1.f)<.01f&&std::isfinite(pose[0])&&pose[0]<=redCaseOpenCosine;
    }
    if(!NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_01")){
        // The first bone's skinning matrix gives the actual door yaw relative
        // to its closed bind pose.
        return std::fabs(pose[17]-1.f)<.01f&&std::isfinite(pose[14])&&pose[14]<=-.8660254f;
    }
    // Dry and Hunter leave this lid open at different angles. Keep its
    // contents reachable throughout the exposed part of the physical arc.
    if(!(std::fabs(pose[7]-.23617f)<.025f&&std::fabs(pose[11]-.23837f)<.025f))return false;
    return pose[5]<=.94f&&pose[6]<=-.34f;
}
static bool IsContainerShell(const void* owner,const void* shape){
    const auto* part=static_cast<const BYTE*>(owner);
    if(*reinterpret_cast<const WORD*>(part+0x28)!=1)return false;
    const auto table=*static_cast<const void* const* const*>(shape);
    const auto type=reinterpret_cast<unsigned(*)(const void*)>(table[5]);
    return table[5]==api.physics+0x7e260&&type(shape)==3;
}

struct CapsuleBox {
    Vec center,half,axes[3];
};
static_assert(sizeof(CapsuleBox)==60,"Native character controller box layout");
using ReadCapsuleBox=CapsuleBox*(*)(CapsuleBox*,const void*);
static ReadCapsuleBox originalCapsuleBox=nullptr;

struct ContainerAperture {
    const void* shape=nullptr;
    unsigned frame=0;
    Vec origin,center,right,rear;
    float halfWidth=0;
};
static thread_local ContainerAperture capsuleApertures[4];
static thread_local const void* apertureController=nullptr;
static constexpr float capsuleContactOffset=.025f;

static void RememberContainerAperture(const void* shape,const CapsuleBox& box,const float* transform,bool open){
    if(!G)return;
    if(apertureController!=sLocalPlayerCapsuleController){
        apertureController=sLocalPlayerCapsuleController;
        for(auto& aperture:capsuleApertures)aperture={};
    }
    const unsigned frame=G->frame_no;
    auto* slot=&capsuleApertures[0];
    for(auto& aperture:capsuleApertures){
        if(aperture.shape==shape){
            if(!open){aperture={};return;}
            slot=&aperture;
            break;
        }
        if(!aperture.shape||(slot->shape&&frame-aperture.frame>frame-slot->frame))
            slot=&aperture;
    }
    if(!open)return;
    *slot={shape,frame,{transform[12],transform[13],transform[14]},box.center,
        {transform[0],transform[1],transform[2]},{transform[8],transform[9],transform[10]},box.half.x};
}

static bool FitLocker04Door(CapsuleBox& box,const BYTE* entity,const BYTE* visual){
    const auto* skin=Pointer(visual+0x100);
    const auto* palette=skin&&Pointer(skin)==api.image+0xbfeeb0&&skin[0x89]==2?Pointer(skin+0x50):nullptr;
    if(!palette)return false;
    Affine door;
    memcpy(door.m,palette+48,sizeof(door.m));
    const auto world=Product(Transform(entity),door);
    // Bounds of the locker_04 mesh weighted to the door bone.
    constexpr Vec low={-.2157f,.0564f,-.29517f},high={.21753f,2.10059f,-.28052f};
    CapsuleBox fitted{};
    fitted.center=Point(world,Mul(Add(low,high),.5f));
    if(!WorldCollisionQuery::Finite(fitted.center))return false;
    float widths[3]={high.x-low.x,high.y-low.y,high.z-low.z};
    for(unsigned axis=0;axis<3;++axis){
        const Vec direction={world.m[axis],world.m[4+axis],world.m[8+axis]};
        const auto length=Length(direction);
        if(!std::isfinite(length)||length<.9f||length>1.1f)return false;
        fitted.axes[axis]=Mul(direction,1.f/length);
        widths[axis]*=.5f*length;
    }
    fitted.half={widths[0],widths[1],widths[2]};
    box=fitted;
    return true;
}

static void FitOpenContainer(CapsuleBox& box,const void* shape){
    const bool redShell=std::fabs(box.half.y-.1208533f)<.001f;
    const bool tallDoor=std::fabs(box.half.x-.2447535f)<.001f
        &&std::fabs(box.half.y-1.0479064f)<.001f&&std::fabs(box.half.z-.0300064f)<.001f;
    if(!redShell&&!tallDoor)return;
    const auto* owner=*reinterpret_cast<const void* const*>(static_cast<const BYTE*>(shape)+16);
    const auto* reference=WorldCollisionNative::BodyReference(owner,api.image+0xbfe8a0);
    if(!reference)return;
    const auto* entity=Resolve(reference);
    const auto* visual=SupplyBoxVisual(entity);
    // Metro still sweeps the player capsule when hand collision is disabled.
    // Keep the open container's measured aperture in both modes.
    if(!visual||!Allowed()||!ImmersiveWorldItems())return;
    const auto* model=Pointer(visual+0x70);
    const auto* matrix=reinterpret_cast<const float*>(entity+0xc0);
    const Vec rear={matrix[8],matrix[9],matrix[10]};
    if(tallDoor){
        if(*reinterpret_cast<const WORD*>(static_cast<const BYTE*>(owner)+0x28)!=0
            ||!(NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_03")
                ||NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_04")
                ||NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_05")))return;
        const bool open=OpenSupplyBox(visual);
        RememberContainerAperture(shape,box,matrix,open);
        if(open&&NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_04")
            &&FitLocker04Door(box,entity,visual))return;
        if(!open||!(std::fabs(Dot(rear,box.axes[0]))>.985f))return;
        const auto* controller=static_cast<const BYTE*>(sLocalPlayerCapsuleController);
        const auto* capsule=Pointer(controller+0xc8);
        if(!capsule)return;
        const float radius=*reinterpret_cast<const float*>(capsule+0x10c);
        if(!(std::fabs(radius-.35f)<.001f))return;
        const Vec right={matrix[0],matrix[1],matrix[2]};
        const auto fromLocker=Sub(*reinterpret_cast<const Vec*>(capsule+0xe8),
            *reinterpret_cast<const Vec*>(entity+0xf0));
        const float lateral=Dot(fromLocker,right),depth=Dot(fromLocker,rear);
        // Give the centre of the player capsule room to line up with the
        // aperture between the jamb and the fully open door. The standard
        // door box still applies on the hinge side and behind the locker.
        if(lateral>=-.23f&&lateral<=.11f&&depth>=-1.25f&&depth<=-.25f)
            box.center=Add(box.center,Mul(right,radius-.13f));
        return;
    }
    if(!IsContainerShell(owner,shape)||!NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_02"))return;
    const bool open=OpenSupplyBox(visual);
    RememberContainerAperture(shape,box,matrix,open);
    if(!open)return;
    // The open case's native solid box covers its whole 24 cm depth.
    // Keep its rear face and the 56 packed vertex units of its back wall.
    // The other CCT shapes still resolve the door and adjoining level.
    constexpr float rearHalf=28.f*3.f/8192.f;
    if(!WorldCollisionQuery::Finite(rear)||std::fabs(Dot(rear,box.axes[1]))<.998f)return;
    box.center=Add(box.center,Mul(rear,box.half.y-rearHalf));
    box.half.y=rearHalf;
}
static CapsuleBox* ObserveCapsuleBox(CapsuleBox* out,const void* shape){
    auto* result=originalCapsuleBox(out,shape);
    if(sLocalPlayerCapsuleController&&result==out&&result&&shape){
        __try {FitOpenContainer(*result,shape);}
        __except(EXCEPTION_EXECUTE_HANDLER){}
    }
    return result;
}

struct CapsuleSweep {
    const void* vtable;
    Vec center;
    float halfHeight,radius,shaftHeight;
};
static_assert(offsetof(CapsuleSweep,radius)==0x18&&sizeof(CapsuleSweep)==0x20,
    "Native character controller sweep layout");
using MoveCapsuleSweep=void(*)(void*,CapsuleSweep*,const Vec*,unsigned,float,void*,float,void*);
static MoveCapsuleSweep originalCapsuleSweep=nullptr;
static thread_local bool sweepingOpenAperture=false;
static thread_local bool sweepingLocalBody=false;
static thread_local float sweepStartSoleHeight=0.f;
static bool FitLocalPlayerSweep(void* controller,CapsuleSweep& sweep){
    if(!G||Pointer(static_cast<const BYTE*>(sLocalPlayerCapsuleController)+0xc8)!=controller
        ||sweep.vtable!=api.image+0xc15440||std::fabs(sweep.radius-.35f)>=.001f
        ||std::fabs(sweep.halfHeight-(sweep.radius+sweep.shaftHeight*.5f))>=.001f)return false;
    float apertureRadius=sweep.radius;
    if(apertureController==sLocalPlayerCapsuleController){
        for(const auto& aperture:capsuleApertures){
            if(!aperture.shape||G->frame_no-aperture.frame>3)continue;
            const Vec relative=Sub(sweep.center,aperture.origin);
            const float depth=Dot(relative,aperture.rear);
            const float entrance=2*(sweep.radius+aperture.halfWidth);
            // At an angle the edge of the capsule reaches the opening first.
            const float lateralReach=aperture.halfWidth+sweep.radius+capsuleContactOffset;
            if(depth>=0||depth<=-entrance
                ||std::fabs(Dot(relative,aperture.right))>lateralReach
                ||std::fabs(sweep.center.y-aperture.center.y)>sweep.halfHeight)continue;
            apertureRadius=(std::min)(apertureRadius,aperture.halfWidth-capsuleContactOffset);
        }
    }
    const bool openAperture=apertureRadius<sweep.radius;
    constexpr float vrBodyRadius=.29f;
    const float fitted=IsGameplayModeActive()?(std::min)(apertureRadius,vrBodyRadius):apertureRadius;
    if(fitted>=sweep.radius)return false;
    // Give the player a little more reach without changing the height,
    // the persistent controller shape or the plane that supports the body.
    sweep.shaftHeight+=2*(sweep.radius-fitted);
    sweep.radius=fitted;
    return openAperture;
}
static void ObserveCapsuleSweep(void* controller,CapsuleSweep* sweep,const Vec* movement,
    unsigned flags,float timeStep,void* filters,float threshold,void* obstacles){
    if(!sLocalPlayerCapsuleController||!sweep||_ReturnAddress()!=api.image+0x8a0ce7){
        originalCapsuleSweep(controller,sweep,movement,flags,timeStep,filters,threshold,obstacles);
        return;
    }
    const bool previous=sweepingOpenAperture;
    const bool previousBody=sweepingLocalBody;
    const float previousSole=sweepStartSoleHeight;
    __try {
        sweepingLocalBody=IsGameplayModeActive()
            &&Pointer(static_cast<const BYTE*>(sLocalPlayerCapsuleController)+0xc8)==controller;
        if(sweepingLocalBody)sweepStartSoleHeight=sweep->center.y-sweep->halfHeight;
        sweepingOpenAperture=FitLocalPlayerSweep(controller,*sweep);
    }
    __except(EXCEPTION_EXECUTE_HANDLER){sweepingOpenAperture=sweepingLocalBody=false;}
    __try {originalCapsuleSweep(controller,sweep,movement,flags,timeStep,filters,threshold,obstacles);}
    __finally {
        sweepingOpenAperture=previous;
        sweepingLocalBody=previousBody;
        sweepStartSoleHeight=previousSole;
    }
}
struct TouchedCapsuleBox {
    unsigned type,padding;
    const void* shape;
    Vec origin;
    unsigned originPadding;
    CapsuleBox box;
};
static_assert(offsetof(TouchedCapsuleBox,box)==0x20&&sizeof(TouchedCapsuleBox)==96,
    "Native capsule contact box layout");
using SweepAgainstBox=bool(*)(void*,const CapsuleSweep*,const TouchedCapsuleBox*,
    const Vec*,const Vec*,void*);
static SweepAgainstBox originalSweepAgainstBox=nullptr;
struct TouchedCharacterCapsule {
    unsigned type,padding;
    const BYTE* controller;
    Vec origin;
    unsigned originPadding;
    Vec first,second;
    float radius;
    unsigned tailPadding;
};
static_assert(sizeof(TouchedCharacterCapsule)==64 && offsetof(TouchedCharacterCapsule,first)==32,
    "Native character contact layout");
using SweepAgainstCharacter=bool(*)(void*,const CapsuleSweep*,const TouchedCharacterCapsule*,const Vec*,const Vec*,void*);
static SweepAgainstCharacter originalSweepAgainstCharacter=nullptr;
static std::atomic<unsigned> dryGuardSlot{~0u};

static bool IsDryGuard(const BYTE* actor){
    return actor&&Pointer(actor)==api.image+0xa2a220&&NativeEntityNameEquals(Pointer(actor+0x1b0),"sortirman");
}
static const BYTE* DryGuardForContact(const BYTE* player,const BYTE* contact){
    // The PhysX character's shape has no user data. Round-trip the actual
    // focused actor (or the nearby registry entry) to the contacted character.
    const BYTE* actor=Resolve(Pointer(player+0x10a8));
    if(!IsDryGuard(actor)){
        const unsigned slot=dryGuardSlot.load(std::memory_order_relaxed);
        const auto* registry=Pointer(api.image+0xd022d0);
        if(!registry||slot>=*reinterpret_cast<const unsigned short*>(registry+0x1a))return nullptr;
        const auto* table=*reinterpret_cast<const Entry* const*>(registry+0x10);
        if(!table)return nullptr;
        const auto& entry=table[slot];
        actor=entry.entity;
        if(!IsDryGuard(actor)||entry.id!=*reinterpret_cast<const unsigned short*>(actor+0x108))return nullptr;
    }
    const auto* wrapper=Pointer(actor+0x4f8);
    const auto* controller=wrapper?Pointer(wrapper+8):nullptr;
    return controller&&Pointer(controller)==api.image+0xbfde30&&Pointer(controller+0xc8)==contact
        &&Resolve(WorldCollisionNative::ControllerReference(controller))==actor?actor:nullptr;
}
static bool RearGuardDisplacement(const CapsuleSweep& playerSweep,const TouchedCharacterCapsule& other,Vec& shift){
    if(other.type!=0||!other.controller||std::fabs(other.radius-.35f)>.001f)return false;
    const auto* player=Resolve(WorldCollisionNative::ControllerReference(sLocalPlayerCapsuleController));
    const auto* guard=player?DryGuardForContact(player,other.controller):nullptr;
    if(!guard||!IsConnectedCampaignWorld("2033\\l11_dry")||*reinterpret_cast<const float*>(guard+0x308)<=0.f)return false;
    const Vec forward=*reinterpret_cast<const Vec*>(guard+0xe0);
    const Vec offset=Sub(playerSweep.center,*reinterpret_cast<const Vec*>(guard+0xf0));
    if(Dot(offset,forward)>=0.f||std::fabs(offset.x*forward.z-offset.z*forward.x)>other.radius)return false;
    const auto* visual=Pointer(guard+0x100);
    const auto* skin=visual?Pointer(visual+0x100):nullptr;
    const auto* pose=skin&&skin[0x89]==113?Pointer(skin+0x50):nullptr;
    if(!pose)return false;
    const float torso=*reinterpret_cast<const float*>(pose+30*144+44);
    if(!(torso>.26f&&torso<1.3f))return false;
    shift=Mul(forward,(std::min)(.30f,torso-.26f));
    shift.y=0;
    return WorldCollisionQuery::Finite(shift);
}
static bool ObserveSweepAgainstCharacter(void* solver,const CapsuleSweep* sweep,const TouchedCharacterCapsule* other,
    const Vec* center,const Vec* direction,void* result){
    if(sweepingLocalBody&&sweep&&other&&_ReturnAddress()==api.image+0x89f436){
        Vec shift{};
        bool fitted=false;
        __try {fitted=RearGuardDisplacement(*sweep,*other,shift);}
        __except(EXCEPTION_EXECUTE_HANDLER){}
        if(fitted){
            alignas(16) auto adjusted=*other;
            adjusted.first=Add(adjusted.first,shift);
            adjusted.second=Add(adjusted.second,shift);
            return originalSweepAgainstCharacter(solver,sweep,&adjusted,center,direction,result);
        }
    }
    return originalSweepAgainstCharacter(solver,sweep,other,center,direction,result);
}
static bool PrologueLockerRestrictor(const TouchedCapsuleBox& touched){
    const auto& box=touched.box;
    if(touched.type!=2||!touched.shape||std::fabs(box.half.x-2.999382f)>.002f
        ||std::fabs(box.half.y-1.792435f)>.002f||std::fabs(box.half.z-.325142f)>.002f
        ||box.axes[0].x<.9999f||box.axes[1].y<.9999f||box.axes[2].z<.9999f)return false;
    const auto center=Add(touched.origin,box.center);
    if(std::fabs(center.x-225.140869f)>.002f||std::fabs(center.y+12.181788f)>.002f
        ||std::fabs(center.z+160.602905f)>.002f)return false;
    const auto* owner=Pointer(static_cast<const BYTE*>(touched.shape)+0x10);
    return owner&&Pointer(owner)==api.image+0xbfafa0;
}
static float DrySeatInset(const TouchedCapsuleBox& touched){
    const auto& box=touched.box;
    if(touched.type!=2||!touched.shape||std::fabs(box.half.x-.60f)>.002f
        ||std::fabs(box.half.y-2.f)>.002f||std::fabs(box.half.z-1.83f)>.002f
        ||box.axes[0].z>-.9999f||box.axes[1].y<.9999f||box.axes[2].x<.9999f)return 0.f;
    const auto center=Add(touched.origin,box.center);
    if(std::fabs(center.y+2.361335f)>.002f||std::fabs(center.z-17.069252f)>.002f)return 0.f;
    const auto* owner=Pointer(static_cast<const BYTE*>(touched.shape)+0x10);
    if(!owner||Pointer(owner)!=api.image+0xbfafa0)return 0.f;
    // Aisle edge of the lower seat mesh on bed_selfmade3 and bed_selfmade4.
    // Fit only the invisible front face. Keep the rear, floor and side limits.
    const float front=center.z-box.half.x;
    if(std::fabs(center.x+66.704803f)<.002f)return 16.715334f-front;
    if(std::fabs(center.x+71.370766f)<.002f)return 16.693981f-front;
    return 0.f;
}
static bool DeadCityGateRestrictor(const TouchedCapsuleBox& touched){
    const auto& box=touched.box;
    if(touched.type!=2||!touched.shape||std::fabs(box.half.x-1.013711f)>.001f
        ||std::fabs(box.half.y-8.665073f)>.001f||std::fabs(box.half.z-4.547749f)>.001f
        ||box.axes[1].y<.9999f||std::fabs(box.axes[0].x+.707846f)>.001f
        ||std::fabs(box.axes[0].z-.706366f)>.001f)return false;
    const auto center=Add(touched.origin,box.center);
    if(std::fabs(center.x-34.15675f)>.002f||std::fabs(center.y-1.05861f)>.002f
        ||std::fabs(center.z-64.44433f)>.002f)return false;
    const auto* owner=Pointer(static_cast<const BYTE*>(touched.shape)+0x10);
    return owner&&Pointer(owner)==api.image+0xbfafa0;
}
static bool SweepDeadCityGate(void* solver,const CapsuleSweep* sweep,const TouchedCapsuleBox& gate,
    const Vec* center,const Vec* direction,void* result){
    // The player-only restrictor projects 1.55 m into the street in front of
    // static_2069. Split it at the ends of the authored gate. Keep the full
    // end blocks, rear face and height, with a continuous solid across them.
    constexpr float start=-4.02691f,end=2.36269f,front=.53834f;
    struct Hit {Vec point,normal;float distance;unsigned face;};
    static_assert(sizeof(Hit)==32&&offsetof(Hit,distance)==24,"Native character sweep hit");
    Hit closest={};
    closest.distance=static_cast<const Hit*>(result)->distance;
    bool hit=false;
    auto part=[&](float left,float right,float nearFace){
        alignas(16) TouchedCapsuleBox piece=gate;
        auto& b=piece.box;
        b.center=Add(b.center,Add(Mul(b.axes[2],(left+right)*.5f),Mul(b.axes[0],(nearFace+b.half.x)*.5f)));
        b.half.z=(right-left)*.5f;
        b.half.x=(b.half.x-nearFace)*.5f;
        alignas(16) Hit candidate={};
        candidate.distance=closest.distance;candidate.face=~0u;
        if(originalSweepAgainstBox(solver,sweep,&piece,center,direction,&candidate)
            &&candidate.distance<closest.distance){closest=candidate;hit=true;}
    };
    part(-gate.box.half.z,start,-gate.box.half.x);
    part(start,end,front);
    part(end,gate.box.half.z,-gate.box.half.x);
    if(hit)memcpy(result,&closest,sizeof(closest));
    return hit;
}
static bool FitOpenLowLocker(const TouchedCapsuleBox& touched,const CapsuleSweep& sweep,TouchedCapsuleBox& fitted){
    const auto& box=touched.box;
    if(touched.type!=2||!touched.shape||box.axes[1].y<.999f
        ||std::fabs(box.half.x-.5399945f)>.001f||std::fabs(box.half.y-.1201209f)>.001f
        ||std::fabs(box.half.z-.2426221f)>.001f)return false;
    const Vec center=Add(touched.origin,box.center);
    // Keep the lid as a landing surface when the player's feet start above it.
    // The native controller raises its temporary sweep during a step attempt.
    if(sweepStartSoleHeight>=center.y+box.half.y-capsuleContactOffset)return false;
    const auto* owner=Pointer(static_cast<const BYTE*>(touched.shape)+0x10);
    const auto* reference=owner?WorldCollisionNative::BodyReference(owner,api.image+0xbfe8a0):nullptr;
    const auto* entity=reference?Resolve(reference):nullptr;
    const auto* visual=entity?SupplyBoxVisual(entity):nullptr;
    if(!visual||!NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\objects\\misc\\locker_01")
        ||!OpenSupplyBox(visual)||!ImmersiveWorldItems())return false;
    const auto* matrix=reinterpret_cast<const float*>(entity+0xc0);
    const Vec right={matrix[0],matrix[1],matrix[2]},rear={matrix[8],matrix[9],matrix[10]};
    const Vec fromCase=Sub(sweep.center,center);
    if(std::fabs(Dot(fromCase,right))>box.half.x||Dot(fromCase,rear)>box.half.z-.0194f)return false;
    // The solid hull includes empty air above the inner floor. At a reachable
    // open chest its front rim otherwise lifts the standing player by 25 cm.
    // Retain the actual bottom slab, measured on the fixed bone of locker_01.
    constexpr float floorHalf=(.0194092f+.0003662f)*.5f;
    fitted=touched;
    fitted.box.center=Sub(box.center,Mul(box.axes[1],box.half.y-floorHalf));
    fitted.box.half.y=floorHalf;
    return true;
}
static bool ObserveSweepAgainstBox(void* solver,const CapsuleSweep* sweep,const TouchedCapsuleBox* box,
    const Vec* center,const Vec* direction,void* contact){
    if((sweepingLocalBody||sweepingOpenAperture)&&box&&_ReturnAddress()==api.image+0x89f436){
        alignas(16) TouchedCapsuleBox fitted;
        bool prologue=false,openChest=false,gate=false;
        float seatInset=0.f;
        __try {
            prologue=sweepingOpenAperture&&PrologueLockerRestrictor(*box);
            if(!prologue&&sweepingLocalBody){
                gate=contact&&DeadCityGateRestrictor(*box);
                if(!gate)seatInset=DrySeatInset(*box);
            }
            if(prologue||seatInset>0.f)fitted=*box;
            else if(sweepingLocalBody&&sweep)openChest=FitOpenLowLocker(*box,*sweep,fitted);
        }__except(EXCEPTION_EXECUTE_HANDLER){prologue=openChest=gate=false;seatInset=0.f;}
        if(gate)return SweepDeadCityGate(solver,sweep,*box,center,direction,contact);
        if(openChest)return originalSweepAgainstBox(solver,sweep,&fitted,center,direction,contact);
        if(prologue){
            // This invisible volume begins in front of the Prologue lockers.
            // Keep its rear at the wall and give the open aperture its depth.
            constexpr float rearHalf=capsuleContactOffset*.5f;
            fitted.box.center.z+=fitted.box.half.z-rearHalf;
            fitted.box.half.z=rearHalf;
            return originalSweepAgainstBox(solver,sweep,&fitted,center,direction,contact);
        }
        if(seatInset>0.f){
            fitted.box.center.z+=seatInset*.5f;
            fitted.box.half.x-=seatInset*.5f;
            return originalSweepAgainstBox(solver,sweep,&fitted,center,direction,contact);
        }
    }
    return originalSweepAgainstBox(solver,sweep,box,center,direction,contact);
}
static void InstallContainerCapsuleGeometry(BYTE* base){
    static constexpr BYTE entry[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x57,0x48,0x81,0xec,0xd0,0,0,0};
    static constexpr BYTE shapeRead[]={0xff,0x50,0x40,0xf3,0x44,0x0f,0x10,0x6c,0x24,0x38};
    if(memcmp(base+0x1249e0,entry,sizeof(entry))||memcmp(base+0x124a79,shapeRead,sizeof(shapeRead)))return;
    SIZE_T id=0;
    cHookMgr.Hook(&id,reinterpret_cast<LPVOID*>(&originalCapsuleBox),base+0x1249e0,ObserveCapsuleBox);
    static constexpr BYTE sweepCall[]={0xe8,0xb9,0xcb,0xff,0xff,0x48,0x83,0xc4,0x68,0xc3};
    static constexpr BYTE sweepEntry[]={0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,
        0x55,0x57,0x41,0x54,0x41,0x57};
    if(!originalCapsuleBox||memcmp(base+0x8a0ce2,sweepCall,sizeof(sweepCall))
        ||memcmp(base+0x89d8a5,sweepEntry,sizeof(sweepEntry)))return;
    SIZE_T sweepId=0;
    cHookMgr.Hook(&sweepId,reinterpret_cast<LPVOID*>(&originalCapsuleSweep),base+0x89d8a0,ObserveCapsuleSweep);
    static constexpr BYTE boxDispatch[]={0x41,0xff,0xd2,0x84,0xc0,0x74,0x65};
    if(!originalCapsuleSweep||Pointer(base+0xcee868)!=base+0x8a01f0
        ||*reinterpret_cast<const unsigned*>(base+0xbd03a0)!=sizeof(TouchedCapsuleBox)
        ||memcmp(base+0x89f433,boxDispatch,sizeof(boxDispatch)))return;
    SIZE_T boxSweepId=0;
    cHookMgr.Hook(&boxSweepId,reinterpret_cast<LPVOID*>(&originalSweepAgainstBox),base+0x8a01f0,ObserveSweepAgainstBox);
    if(Pointer(base+0xcee858)==base+0x89f500
        &&*reinterpret_cast<const unsigned*>(base+0xbd0398)==sizeof(TouchedCharacterCapsule)){
        SIZE_T characterId=0;
        cHookMgr.Hook(&characterId,reinterpret_cast<LPVOID*>(&originalSweepAgainstCharacter),base+0x89f500,ObserveSweepAgainstCharacter);
    }
}

static const BYTE* SharedSupplyTrolley(const Candidate& item,const BYTE* player){
    if(!SupplyBoxVisual(item.parent))return nullptr;
    const auto* trolley=Resolve(Pointer(item.parent+0x118));
    if(!trolley||Pointer(trolley)!=api.image+0xa1b030)return nullptr;
    const auto* seat=Resolve(Pointer(player+0x118));
    if(!seat||(seat!=trolley&&Resolve(Pointer(seat+0x118))!=trolley))return nullptr;
    const auto* visual=Pointer(trolley+0x100);
    return visual&&NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\objects\\drezina\\drezina")?trolley:nullptr;
}

static const BYTE* OpenAmmoTrolley(const Candidate& item,const BYTE* player){
    if(item.kind!=Supply::Ammo)return nullptr;
    const auto* trolley=SharedSupplyTrolley(item,player);
    const auto* box=trolley?CoveringSupplyBox(item):nullptr;
    return box&&OpenSupplyBox(box)?trolley:nullptr;
}

static bool TrolleyHull(const BYTE* trolley,const void* reference){
    const auto* entity=Resolve(reference);
    if(!entity)return false;
    if(entity==trolley)return true;
    if(Resolve(Pointer(entity+0x118))!=trolley)return false;
    const auto* visual=Pointer(entity+0x100);
    return visual&&NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\objects\\drezina\\drezina_phys");
}

static void* BlockingBody(const Candidate& item){
    const auto* box=CoveringSupplyBox(item);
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
static constexpr float SupplyGripReach=.09f;
static constexpr float ExhibitionKitReach=.14f;
static bool OfferedTrainingKit(const Candidate& item,BYTE* player){
#if defined(METRO_WEAPON_HOLSTER)
    return item.kind==Supply::Medkit && IsExhibitionArmorySupply(item.entity,item.kind,player);
#else
    return false;
#endif
}

namespace LooseProp {
static bool CanSelect(BYTE* entity);
}

static bool ReadLooseProp(BYTE* entity,Candidate& out){
    // Only the native persistent-body branch keeps the actor in the scene
    // when suspended. Leave authored interactions and attached parts alone.
    if(Pointer(entity)!=api.image+0xa102c0||!Pointer(entity+0x318)
        ||!(entity[0x324]&1)
        ||(entity[0x10d]&3)||Resolve(Pointer(entity+0x118))
        ||*reinterpret_cast<const WORD*>(entity+0x15a))return false;
    const auto* visual=Pointer(entity+0x100);
    if(!visual||Pointer(visual)!=api.image+0xc0c310||InteractivePanelVisual(entity))return false;
    const auto low=*reinterpret_cast<const Vec*>(visual+0x30);
    const auto high=*reinterpret_cast<const Vec*>(visual+0x40);
    const auto size=Sub(high,low);
    if(!WorldCollisionQuery::Finite(size)||size.x<=0||size.y<=0||size.z<=0
        ||(std::max)({size.x,size.y,size.z})>.9f)return false;
    out={entity,nullptr,nullptr,Transform(entity),low,high,Supply::LooseProp};
    return true;
}

static float LooseGripDistance(const Candidate& item,const Sample& sample,float scale){
    const float palmDistance=Contact(item,Position(sample.hand));
    if(palmDistance<=.085f*scale)return palmDistance;
    // The physical palm stops outside the prop by its collision hull's
    // thickness. The raw palm must still be at the prop. Begin also sweeps
    // the gap to forbid taking it through a different collider.
    if(palmDistance<=.125f*scale&&Contact(item,sample.requested)<=.06f*scale)
        return .085f*scale;
    return FLT_MAX;
}

static Candidate Select(BYTE* player,BYTE* otherHeld,const Sample& hand,float scale,
    const WeaponAim& aim,Candidate& aimed,float& aimDistance,Candidate& loose){
    Candidate best,blocked,offeredKit;
    const bool allowLoose=ImmersiveWorldItems()&&!hand.wornGearContact;
    float looseDistance=FLT_MAX;
    float bestDistance=SupplyGripReach*scale,blockedDistance=bestDistance;
    const bool aimGuns=aim.valid,aimSupplies=aim.valid&&!hand.aim.valid;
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
            if(!ReadCandidate(entity,player,otherHeld,item)){
                if(allowLoose&&nearHand&&entity!=otherHeld&&ReadLooseProp(entity,item)){
                    const float distance=LooseGripDistance(item,hand,scale);
                    if(distance<looseDistance&&LooseProp::CanSelect(entity)){
                        loose=item;
                        looseDistance=distance;
                    }
                }
                continue;
            }
            const auto* box=CoveringSupplyBox(item);
            if(box&&!OpenSupplyBox(box))continue;
            if(nearAim&&(item.kind==Supply::Weapon?aimGuns:
                aimSupplies&&item.kind!=Supply::Magazine)){
                const float distance=AimDistance(item,aim,aimDistance,.02f*scale);
                if(distance<aimDistance){aimed=item;aimDistance=distance;}
            }
            if(!nearHand)continue;
            const float direct=Contact(item,palm);
            if(direct<bestDistance){bestDistance=direct;best=item;}
            // Fallback only for the trader's actual offer. Existing palm and
            // collision-retry targets win, even if encountered later.
            else if(!best.entity&&!blocked.entity&&direct<ExhibitionKitReach*scale
                &&OfferedTrainingKit(item,player))offeredKit=item;
            const float raw=Contact(item,hand.requested);
            if(raw<blockedDistance){blockedDistance=raw;blocked=item;}
        }
    } __finally {InterlockedExchange(lock,0);}
    if(best.entity){
        // The trolley can deflect the tracked palm sideways onto an adjacent
        // ammo stack. Prefer the contacted cargo at the requested palm only
        // when the two positions were separated by collision.
        if(blocked.entity!=best.entity&&blocked.entity
            &&Length(Sub(Position(hand.hand),hand.requested))>.04f*scale
            &&blockedDistance<Contact(best,hand.requested)&&OpenAmmoTrolley(blocked,player)){
            blocked.blocker=BlockingBody(blocked);
            return blocked;
        }
        return best;
    }
    if(!blocked.entity&&offeredKit.entity)return offeredKit;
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
    unsigned hand=0;
    bool bodyApproach=false;
    bool wasInTorsoContact=false;
    bool scriptedStowReady=false;
    bool scriptedStowPending=false;
    bool ammoUsePending=false;
    DWORD ammoUseTick=0;
    unsigned ammoCountAtUse=0;
    bool lockerTakeRequested=false;
#if defined(METRO_WEAPON_HOLSTER)
    WeaponHolster::DroppedWeaponApproach shoulder;
    unsigned worldMagazine=~0u;
    float worldAngle=0.f,worldPolar=0.f;
    unsigned worldLive=0,worldLoose=0;
    Vec magazineAnchor;
#endif
};
struct Hand {
    Hold hold;
    void* target=nullptr;
    void* blocker=nullptr;
    void* clickTarget=nullptr;
    void* containerTap=nullptr;
    DWORD clickStart=0;
    DWORD containerStart=0;
    Vec corpseTapPalm;
    unsigned device=GripInteract::NoDevice;
    unsigned remaining=0;
    bool armed=false,claimed=false,focusedCorpseTap=false;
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
static bool SendSupplyUse(const Hold& hold,BYTE* entity,BYTE* player,bool release){
    void* actor=nullptr;
    api.assign(&actor,player);
    if(!actor)return false;
    __try {UsePhysicalPickup(entity,release?hold.reference:nullptr,&actor);}
    __finally {api.assign(&actor,nullptr);}
    return true;
}
static bool StowScriptedPickup(const Hold& hold,BYTE* entity,BYTE* player){
    if(!ScriptedPickupAvailable(entity))return true;
    SendSupplyUse(hold,entity,player,true);
    const auto* live=Resolve(hold.reference);
    return !live||!ScriptedPickupAvailable(live);
}
static Hand hands[2];
static unsigned long long epoch=0;
static unsigned generation=0,recenter=0;

static bool Sweep(BYTE* player,Vec from,Vec to,float radius,const void* ignore,const void* other,
    WorldCollisionQuery::Hit& hit,bool& blocked,const BYTE* supplyTrolley=nullptr,const void** hitReference=nullptr){
    WorldCollisionNative::Context native;
    if(!WorldCollisionNative::Read(native,api.image,api.physics)||native.player!=player)return false;
    native.filter.ignoredBody=ignore;native.filter.secondIgnoredBody=other;
    if(supplyTrolley){
        // Cargo can sit within both collision shapes of the player's trolley.
        // Ignore that trolley for the cargo reach check. The crate lid and
        // surrounding scene still participate in the sweep.
        native.filter.containerExclusions=const_cast<BYTE*>(supplyTrolley);
        native.filter.ignoreRigContainer=[](void* trolley,const void* reference){
            return TrolleyHull(static_cast<const BYTE*>(trolley),reference);
        };
    }
    const auto travel=Sub(to,from);
    const float distance=Length(travel);
    if(distance<=.001f){blocked=false;return true;}
    WorldCollisionQuery::Transform pose;pose.p=from;
    WorldCollisionQuery::Capsule capsule;capsule.radius=radius;
    auto query=[&](){
        const bool valid=bool(WorldCollisionQuery::Query(native.scene,native.filter,capsule,
            pose,Mul(travel,1.f/distance),distance,0.f,hit,blocked));
        if(valid&&hitReference&&blocked&&hit.shape)
            *hitReference=WorldCollisionNative::BodyReference(Pointer(static_cast<const BYTE*>(hit.shape)+16),native.filter.bodyVtable);
        return valid;
    };
    return WorldCollisionNative::Locked(native,query);
}
#include "CorpseLootNative.inl"
#include "CorpseGrabNative.inl"
#include "LoosePropNative.inl"

static const BYTE* ChairVisual(const BYTE* seat){
    if(!seat||Pointer(seat)!=api.image+0xa102c0)return nullptr;
    const auto* visual=Pointer(seat+0x100);
    return visual&&Pointer(visual)==api.image+0xc0c310
        &&WorldCollisionNative::ModelPrefix(Pointer(visual+0x70),"dynamic\\objects\\stul\\")
        ?visual:nullptr;
}
static bool PickupSupportCovers(void* reference,const Candidate& item){
    if(!reference)return false;
    const auto* support=Resolve(reference);
    if(item.kind==Supply::Filter&&!item.parent){
        const auto* seat=ChairVisual(support);
        if(seat)return VisualCoversPickup(item,support,seat);
    }
    // The open wooden weapons crate has solid collision across its mouth.
    // Its contents can be attached to a separate placement dummy in the level.
    if((item.kind!=Supply::Ammo&&item.kind!=Supply::Bolt)||!support||
        Pointer(support)!=api.image+0xa102c0)return false;
    const auto* visual=Pointer(support+0x100);
    return visual&&Pointer(visual)==api.image+0xc0c310
        &&NativeEntityNameEquals(Pointer(visual+0x70),"dynamic\\objects\\box\\wpn_box_01")
        &&VisualCoversPickup(item,support,visual);
}
static void* PickupSupportBlocker(BYTE* player,const Candidate& item,const Sample& sample,float scale){
    if((item.kind!=Supply::Filter&&item.kind!=Supply::Ammo&&item.kind!=Supply::Bolt)
        ||Contact(item,sample.requested)>=.09f*scale)return nullptr;
    const auto palm=Position(sample.hand);
    Vec target;
    Contact(item,palm,&target);
    WorldCollisionQuery::Hit hit;
    bool blocked=false;
    const void* support=nullptr;
    if(!Sweep(player,palm,target,.006f*scale,Pointer(item.entity+0xa0),nullptr,hit,blocked,nullptr,&support)
        ||!blocked)return nullptr;
    auto* reference=const_cast<void*>(support);
    return PickupSupportCovers(reference,item)?reference:nullptr;
}

static bool Reachable(BYTE* player,const Candidate& item,const Sample& hand,float scale,const void* ignore){
    Vec closest;
    const auto palm=Position(hand.hand);
    // With the exact box excluded, the closed hand's floor clearance can
    // leave its palm just above the small supply. The sightline is still
    // swept against every other solid between the palm and the item.
    const float distance=Contact(item,palm,&closest);
    const float ordinaryReach=(ignore?.10f:SupplyGripReach)*scale;
    const float reach=distance>ordinaryReach&&OfferedTrainingKit(item,player)
        ?ExhibitionKitReach*scale:ordinaryReach;
    const bool corpseAmmo=(item.kind==Supply::Ammo||item.kind==Supply::Bolt)&&CorpseLoot::IsBody(item.parent)
        &&Contact(item,hand.requested)<.09f*scale;
    if(distance>(corpseAmmo?.17f*scale:reach))return false;
    WorldCollisionQuery::Hit hit;
    bool blocked=false;
    const void* support=nullptr;
    if(!Sweep(player,palm,closest,.006f*scale,Pointer(item.entity+0xa0),ignore,hit,blocked,
        SharedSupplyTrolley(item,player),corpseAmmo?&support:nullptr))return false;
    if(!blocked)return distance<=reach;
    // Some corpse rounds straddle the static floor. Allow a grip on their
    // exposed upper surface while the floor still stops the actual fingers.
    return corpseAmmo&&!support&&hit.normal.y>.85f&&palm.y>hit.position.y
        &&closest.y<=hit.position.y+.006f*scale&&Length(Sub(closest,hit.position))<=.065f*scale;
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

#if defined(METRO_WEAPON_HOLSTER)
static Hold armoryTake;
static DWORD armoryTakeTick=0;
static bool maskUseHeld=false;

static bool QueueNativeTake(Hold& hold,BYTE* entity,BYTE* player,bool holdMaskUse=false){
    const bool weapon=hold.kind==Supply::Weapon;
    const bool mask=hold.kind==Supply::GasMask;
    if(armoryTake.reference||(weapon&&!queueArmoryWeaponTake)||(mask&&!pressArmoryMaskUse)
        ||(!weapon&&!mask&&!api.pressUse))return false;
    void* actor=nullptr;
    api.assign(&actor,player);
    if(!actor)return false;
    // These offers progress on Metro's authored take requests. A direct
    // attachment can fill the inventory without completing the NPC's offer.
    Return(entity,hold);
    armoryTake=hold;
    hold={};
    armoryTakeTick=GetTickCount();
    __try {
        if(weapon)queueArmoryWeaponTake(entity,&actor);
        else if(mask){
            pressArmoryMaskUse(entity,&actor);
            maskUseHeld=holdMaskUse;
            if(!maskUseHeld){
                if(auto* live=Resolve(armoryTake.reference))releaseArmoryMaskUse(live,&actor);
            }
        }else UsePhysicalPickup(entity,nullptr,&actor);
    }
    __finally {api.assign(&actor,nullptr);}
    return true;
}

static void AdvanceNativeTake(BYTE* player){
    if(!armoryTake.reference)return;
    if(maskUseHeld){
        if(player&&player==armoryTake.player){
            auto* live=Resolve(armoryTake.reference);
            if(live&&Resolve(Pointer(live+0x118))!=player&&GetTickCount()-armoryTakeTick<900)return;
            if(live){
                void* actor=nullptr;
                api.assign(&actor,player);
                __try { if(actor)releaseArmoryMaskUse(live,&actor); }
                __finally { api.assign(&actor,nullptr); }
            }
        }
        maskUseHeld=false;
    }
    if(player&&player==armoryTake.player){
        const auto* entity=Resolve(armoryTake.reference);
        if(!entity||Resolve(Pointer(entity+0x118))==player)
            QueueInteractionHaptic(armoryTake.hand,GameplayHaptics::Interaction::Collect);
        else if(GetTickCount()-armoryTakeTick<1500)return;
    }
    ReleaseReferences(armoryTake);
}
#endif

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
static bool QueueMaskSwap(Hold& hold,BYTE* entity,BYTE* player,float scale){
    // Both deposit and quick Grip already have their own qualified target.
    // An active native Use can still own the player's equipment transaction.
    if(maskSwap.incoming.reference||player[0x10b0])return false;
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
    unsigned slot=WeaponHolster::NoWeapon, priorDrawn=WeaponHolster::NoWeapon;
    DWORD start=0;
    bool holstered=false,requestedDraw=false,committed=false;
};
static WeaponSwap swap;
static bool RequestSwapSelection(LONG request,BYTE* player,unsigned expected){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return false;
    __try {
        if(InterlockedCompareExchange(&sWeaponHolsterPending,request,0))return false;
        DispatchWeaponHolsterLocked();
        WeaponNativeSnapshot result={};
        return ReadWeaponNative(player,&result)&&result.pendingKind==expected
            &&result.pendingState==(expected==WeaponHolster::NoWeapon?0xff:1);
    }__finally {InterlockedExchange(&sWeaponHolsterBusy,0);}
}
static bool QueueWeaponSwap(Hold& hold,BYTE* entity,BYTE* player,float scale,WeaponHolster::Mount mount){
    if(swap.incoming.reference)return false;
    WeaponNativeSnapshot native={};
    if(!sWeaponEquipmentCommit||!ReadWeaponNative(player,&native)||!native.quiet)return false;
    const bool holstered=WeaponHolsterSuppressFire()&&WeaponHolster::EmptyPrimary(native.kind,native.state);
    const unsigned slot=holstered?unsigned(InterlockedCompareExchange(&sWeaponHolsterSavedKind,0,0)):native.kind;
    if(!WeaponHolster::ToggleAllowed(holstered,slot,
        native.kind,native.state,native.pendingKind,native.pendingState))return false;
    // Both shoulders are valid release locations. The outgoing weapon is the
    // drawn primary or the primary saved by the player's most recent stow.
    auto* old=ReadPrimaryWeapon(native,slot);
    if(!old||Type(old)!=Supply::Weapon||Resolve(Pointer(old+0x118))!=player)return false;
    // Stock drops the old gun at the incoming gun's pose. Use the old gun's
    // bounds there. A shoulder release uses the reachable spot where the new
    // gun was picked up, since the shoulder can put its drop behind scenery.
    Hold placement;
    placement.pose=WeaponHolster::IsShoulderMount(mount)?hold.original:hold.pose;
    placement.low=hold.low;placement.high=hold.high;
    const auto* oldVisual=Pointer(old+0x100);
    if(oldVisual&&Pointer(oldVisual)==api.image+0xc0c310){
        placement.low=*reinterpret_cast<const Vec*>(oldVisual+0x30);
        placement.high=*reinterpret_cast<const Vec*>(oldVisual+0x40);
    }
    if(!Place(entity,placement,scale,player)&&!Move(entity,hold.original))return false;
    api.assign(&swap.displaced,old);
    swap.incoming=hold;hold={};
    swap.slot=slot;swap.priorDrawn=holstered?WeaponHolster::NoWeapon:native.kind;
    swap.start=GetTickCount();swap.holstered=holstered;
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
    auto* selected=ReadPrimaryWeapon(native,swap.slot);
    if(swap.committed){
        // Stock pickup commits asynchronously. Wait for the actual slot and
        // ownership change before using the existing holster request again.
        if(selected!=incoming||Resolve(Pointer(incoming+0x118))!=player
            ||(old&&Resolve(Pointer(old+0x118))))return;
        const bool restoreDrawn=WeaponHolster::PrimaryWeapon(swap.priorDrawn)&&swap.priorDrawn!=swap.slot;
        if(swap.holstered||restoreDrawn){
            // Native replacement can publish the new slot before its draw
            // finishes. The outgoing selection may only change once it settles.
            if(native.kind!=swap.slot||!WeaponHolster::ToggleAllowed(false,swap.slot,
                native.kind,native.state,native.pendingKind,native.pendingState))return;
            const LONG request=swap.holstered?kToggleSavedWeapon:kFirstWeaponSelection+LONG(swap.priorDrawn);
            if(!RequestSwapSelection(request,player,swap.priorDrawn))return;
        }
        QueueInteractionHaptic(swap.incoming.hand,GameplayHaptics::Interaction::Swap);
        CompleteWeaponSwap();
        return;
    }
    if(selected!=old||!old||Resolve(Pointer(incoming+0x118))){CompleteWeaponSwap();return;}
    if(native.kind!=swap.slot){
        if(!swap.requestedDraw)
            swap.requestedDraw=RequestSwapSelection(kFirstWeaponSelection+LONG(swap.slot),player,swap.slot);
        return;
    }
    if(native.kind!=swap.slot||!WeaponHolster::ToggleAllowed(false,swap.slot,
        native.kind,native.state,native.pendingKind,native.pendingState))return;
    if(!PortableWeaponSlot(incoming)){CompleteWeaponSwap();return;}
    // The stock attach reads the destination pool from the incoming item.
    // Give it the chosen weapon's pool so the native replacement stays in
    // that slot. The weapon class, ammo, animations and stock drop are native.
    const BYTE originalPool=incoming[0x4da];
    incoming[0x4da]=kPrimaryWeaponPools[swap.slot];
    swap.committed=true;
    swap.start=GetTickCount();
    Parent(incoming,player,0);
    if(auto* live=Resolve(swap.incoming.reference)){
        if(!Resolve(Pointer(live+0x118))){
            live[0x4da]=originalPool;
            CompleteWeaponSwap();
        }
    }
}
#endif

#if defined(METRO_WEAPON_HOLSTER)
#include "WorldWeaponAmmoNative.inl"
#include "WorldManualUnloadNative.inl"
#endif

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
static bool LockerAmmoUsesStockTransfer(const Hold& hold,const BYTE* ammo){
    return hold.kind==Supply::Ammo&&api.pressUse&&SupplyBoxVisual(Resolve(hold.source))
        &&Pointer(Pointer(ammo)+0x290)==reinterpret_cast<const BYTE*>(api.pressUse);
}

static bool LockerAmmoHasRoom(BYTE* ammo,BYTE* player){
    auto* equipment=Pointer(player+0xb70);
    if(!api.ammoRoom||!equipment||Pointer(Pointer(equipment)+0x118)!=api.image+0x272510)
        return true; // Let stock Use decide when the inventory type is unknown.
    unsigned room[2]={};
    api.ammoRoom(equipment,room,ammo+0x430,1,0,0,nullptr);
    return room[0]!=0;
}

#if defined(METRO_WEAPON_HOLSTER)
// The Exhibition armory's ammo boxes are display props. The trader's script
// advances to the charger only on Use of its "take_ammo_0000" object, which
// flat play reaches by pressing Use at the table. Grip mode's head-aimed tap
// does that; a physical pickup must too, or the handout stops after the ammo.
static BYTE* ExhibitionTakeAmmo(){
    auto* registry=api.image?Pointer(api.image+0xd022d0):nullptr;
    if(!registry)return nullptr;
    auto* lock=reinterpret_cast<volatile LONG*>(registry+8);
    if(InterlockedCompareExchange(lock,-1,0))return nullptr;
    BYTE* found=nullptr;
    __try {
        struct Entry { unsigned short id; BYTE* entity; };
        static_assert(sizeof(Entry)==16,"native registry entry");
        const auto* entries=*reinterpret_cast<const Entry* const*>(registry+0x10);
        const auto count=*reinterpret_cast<const unsigned short*>(registry+0x1a);
        for(unsigned i=0;entries&&i<count&&!found;++i){
            auto* entity=entries[i].entity;
            if(entity&&entries[i].id==*reinterpret_cast<const unsigned short*>(entity+0x108)
                &&NativeEntityNameEquals(Pointer(entity+0x1b0),"take_ammo_0000"))found=entity;
        }
    }__finally {InterlockedExchange(lock,0);}
    return found;
}
static bool UseExhibitionArmoryAmmo(Hold& hold,BYTE* entity,BYTE* player){
    WeaponNativeSnapshot native={};
    if(hold.kind!=Supply::Ammo||!ExhibitionArmory(player,native)||!ExhibitionBastard(ReadPrimaryWeapon(native,1))
        ||!api.pressUse)return false;
    BYTE* take=nullptr;
    __try {take=ExhibitionTakeAmmo();}__except(EXCEPTION_EXECUTE_HANDLER){take=nullptr;}
    if(!take)return false;
    void* actor=nullptr;
    api.assign(&actor,player);
    if(!actor)return false;
    // Put the prop back; the authored Take hands over the ammo. The caller
    // still owns and releases the hold's references.
    Return(entity,hold);
    __try {UsePhysicalPickup(take,nullptr,&actor);}
    __finally {api.assign(&actor,nullptr);}
    QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
    static LONG logged=0;
    if(!InterlockedExchange(&logged,1))CompatibilityLog("armory=take-ammo-use\n");
    return true;
}
#endif
static bool CollectSupply(Hold& hold,BYTE* entity,BYTE* player,float scale,bool click,
    bool* lockerFull=nullptr){
#if defined(METRO_WEAPON_HOLSTER)
    if(UseExhibitionArmoryAmmo(hold,entity,player))return true;
#endif
    if(hold.kind==Supply::Weapon){
#if defined(METRO_WEAPON_HOLSTER)
        return click&&IsExhibitionBastardHandoff(entity,player)&&QueueNativeTake(hold,entity,player);
#else
        return false;
#endif
    }
    unsigned medkits=0;
    if((hold.kind==Supply::Medkit&&(!ReadHealingInventory(player,&medkits)||medkits==31))
        ||(hold.kind==Supply::Throwable&&!ThrowableFits(entity,player)))return false;
#if defined(METRO_WEAPON_HOLSTER)
    if((hold.kind==Supply::GasMask||hold.kind==Supply::Medkit)&&IsExhibitionArmorySupply(entity,hold.kind,player))
        return QueueNativeTake(hold,entity,player);
    if(hold.kind==Supply::GasMask){
        auto* equipment=PlayerEquipment(player);
        if(equipment&&Pointer(equipment+0x58)){
            int refusal=0;
            if(player[0x10b0]||api.maskEligible(entity,player,1,&refusal,1,0)!=1||refusal)return false;
            // Native held Use exchanges the worn mask and starts its filter timer.
            return QueueNativeTake(hold,entity,player,true);
        }
    }
#endif
    if(hold.kind==Supply::GasMask)return QueueMaskSwap(hold,entity,player,scale);
    if(ScriptedPickup(hold.kind)){
        if(!StowScriptedPickup(hold,entity,player))return false;
    }else if(LockerAmmoUsesStockTransfer(hold,entity)){
        // Stock locker ammo Use scales its count and queues the transfer for
        // the native update. A full reserve leaves the held stack available.
        if(!LockerAmmoHasRoom(entity,player)){
            if(lockerFull)*lockerFull=true;
            return false;
        }
        if(!click)hold.ammoCountAtUse=*reinterpret_cast<const unsigned*>(entity+0x4f4);
        if(!SendSupplyUse(hold,entity,player,false))return false;
        if(!click){
            hold.ammoUseTick=GetTickCount();
            hold.ammoUsePending=true;
            return true;
        }
    }else{
        auto* live=Resolve(hold.reference);
        if(live&&Resolve(Pointer(live+0x118))!=player){
            Parent(live,player,0);
            live=Resolve(hold.reference);
            if(live&&Resolve(Pointer(live+0x118))!=player)return false;
        }
    }
    QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
    return true;
}
static bool IsBodySupply(Supply kind){
    switch(kind){
    case Supply::Medkit: case Supply::Filter: case Supply::Ammo: case Supply::Bolt:
    case Supply::Throwable: case Supply::Diary: case Supply::GasMask: case Supply::SafeKey:
        return true;
    default:
        return false;
    }
}

// A detached locker stack can receive Use, yet its level script never delivers
// the corresponding Take. Native Take applies the difficulty multiplier, queues
// the ordinary inventory transfer and produces Metro's own pickup notification.
static bool CompleteLockerAmmoUse(Hold& hold,BYTE* ammo,BYTE* player){
    if(hold.lockerTakeRequested||!hold.ammoCountAtUse||!api.ammoRoom
        ||Pointer(ammo)!=api.image+0xa0d4e0||Pointer(Pointer(ammo)+0x230)!=api.image+0x2b2470
        ||Resolve(Pointer(ammo+0x118))||!SupplyBoxVisual(Resolve(hold.source))
        ||*reinterpret_cast<const unsigned*>(ammo+0x4f4)!=hold.ammoCountAtUse)return false;
    auto* equipment=Pointer(player+0xb70);
    if(!equipment||Pointer(Pointer(equipment)+0x118)!=api.image+0x272510
        ||!LockerAmmoHasRoom(ammo,player))return false;
    hold.lockerTakeRequested=true;
    hold.ammoUseTick=GetTickCount();
    using Take=void(*)(void*,void*);
    reinterpret_cast<Take>(api.image+0x2b2470)(ammo,player);
    return true;
}

struct QuickPickup {
    void* reference=nullptr;
    float score=FLT_MAX;
};
static QuickPickup quickPickups[2];
static struct NearbySupplies {
    BYTE* player=nullptr;
    const BYTE* registry=nullptr;
    const Entry* table=nullptr;
    unsigned size=0,count=0,containerCount=0,tutorialCount=0;
    DWORD scanTick=0;
    Vec center{};
    void* refs[128]={};
    void* containers[48]={};
    void* tutorialRefs[24]={};
} nearbySupplies;
// Reuse both buffers across registry refreshes, including dense prop areas.
static std::vector<void*> nearbyLooseProps,loosePropScratch;
static std::atomic<bool> loosePropsInReach{false};
static DWORD lastQuickPick=0;

static void ClearNearbySupplies(){
    for(unsigned i=0;i<nearbySupplies.count;++i)
        api.assign(&nearbySupplies.refs[i],nullptr);
    for(unsigned i=0;i<nearbySupplies.containerCount;++i)
        api.assign(&nearbySupplies.containers[i],nullptr);
    for(unsigned i=0;i<nearbySupplies.tutorialCount;++i)
        api.assign(&nearbySupplies.tutorialRefs[i],nullptr);
    for(auto& reference:nearbyLooseProps)api.assign(&reference,nullptr);
    nearbyLooseProps.clear();
    loosePropsInReach.store(false,std::memory_order_relaxed);
    nearbySupplies={};
    for(auto& target:quickPickups)target={};
}

static bool UpdateNearbySupplies(BYTE* player,Vec center,float scale,DWORD tick){
    auto* registry=Pointer(api.image+0xd022d0);
    if(!registry)return false;
    const auto* table=*reinterpret_cast<const Entry* const*>(registry+0x10);
    const unsigned size=*reinterpret_cast<const unsigned short*>(registry+0x1a);
    const auto movement=Sub(center,nearbySupplies.center);
    const float moved=Dot(movement,movement);
    if(nearbySupplies.player==player&&nearbySupplies.registry==registry){
        const bool unchanged=nearbySupplies.table==table&&nearbySupplies.size==size;
        if(unchanged&&moved<.25f*scale*scale)return true;
        // Registry activity includes transient actors such as projectiles.
        // Keep the retained local references through short bursts of churn.
        if(tick-nearbySupplies.scanTick<250&&moved<scale*scale)return true;
    }
    auto* lock=reinterpret_cast<volatile LONG*>(registry+8);
    if(InterlockedCompareExchange(lock,-1,0)!=0)return false;
    NearbySupplies next;
    next.player=player;next.registry=registry;next.center=center;next.scanTick=tick;
    const bool findLoose=LooseProp::Allowed();
    const bool findCorpses=!TutorialRequested(VRTutorials::Tip::CorpseAmmo);
#if defined(METRO_WEAPON_HOLSTER)
    const bool findGuns=!TutorialRequested(VRTutorials::Tip::WeaponAmmo);
#endif
    __try {
        next.table=*reinterpret_cast<const Entry* const*>(registry+0x10);
        next.size=*reinterpret_cast<const unsigned short*>(registry+0x1a);
        const float radius=4.f*scale;
        for(unsigned i=0;next.table&&i<next.size;++i){
            const auto& entry=next.table[i];
            auto* entity=entry.entity;
            if(!entity||entry.id!=*reinterpret_cast<const unsigned short*>(entity+0x108))continue;
            const auto delta=Sub(*reinterpret_cast<const Vec*>(entity+0xf0),center);
            if(Dot(delta,delta)>radius*radius)continue;
            if(IsDryGuard(entity))dryGuardSlot.store(i,std::memory_order_relaxed);
            const auto kind=Type(entity);
            bool supply=IsBodySupply(kind);
            bool tutorialTarget=findCorpses&&kind==Supply::None&&CorpseLoot::IsBody(entity)
                &&CorpseLoot::HasAttachments(entity);
#if defined(METRO_WEAPON_HOLSTER)
            supply=supply||(kind==Supply::Weapon&&ExhibitionBastard(entity));
            tutorialTarget=tutorialTarget||(findGuns&&kind==Supply::Weapon);
#endif
            if(findLoose&&kind==Supply::None&&Dot(delta,delta)<9.f*scale*scale){
                Candidate prop;
                if(ReadLooseProp(entity,prop)){
                    loosePropScratch.push_back(nullptr);
                    api.assign(&loosePropScratch.back(),entity);
                    if(!loosePropScratch.back())loosePropScratch.pop_back();
                }
            }
            if(tutorialTarget&&next.tutorialCount<ARRAYSIZE(next.tutorialRefs)){
                api.assign(&next.tutorialRefs[next.tutorialCount],entity);
                if(next.tutorialRefs[next.tutorialCount])++next.tutorialCount;
            }
            if(next.count<ARRAYSIZE(next.refs)&&supply){
                api.assign(&next.refs[next.count],entity);
                if(next.refs[next.count])++next.count;
            }else if(next.containerCount<ARRAYSIZE(next.containers)&&InteractivePanelVisual(entity)){
                api.assign(&next.containers[next.containerCount],entity);
                if(next.containers[next.containerCount])++next.containerCount;
            }
        }
    } __finally {InterlockedExchange(lock,0);}
    ClearNearbySupplies();
    nearbySupplies=next;
    nearbyLooseProps.swap(loosePropScratch);
    loosePropsInReach.store(!nearbyLooseProps.empty(),std::memory_order_relaxed);
    return true;
}
#include "ContainerHingeNative.inl"

static bool ReadQuickSupply(void* reference,BYTE* player,BYTE* otherHeld,Candidate& item){
    if(!reference||!ReadCandidate(Resolve(reference),player,otherHeld,item))return false;
#if defined(METRO_WEAPON_HOLSTER)
    if(item.kind==Supply::Weapon)return IsExhibitionBastardHandoff(item.entity,player);
#endif
    if(!IsBodySupply(item.kind))return false;
    const auto* box=CoveringSupplyBox(item);
    return !box||OpenSupplyBox(box);
}

static QuickPickup FindQuickSupply(BYTE* player,const WeaponAim& aim,float scale,float maxScore,
    BYTE* held0,BYTE* held1){
    struct Match { QuickPickup target; Candidate item; Vec point{}; const void* box=nullptr; };
    Match best[2];
    for(unsigned i=0;i<nearbySupplies.count;++i){
        const auto reference=nearbySupplies.refs[i];
        auto* entity=Resolve(reference);
        if(!entity||entity==held0||entity==held1)continue;
        const auto offset=Sub(*reinterpret_cast<const Vec*>(entity+0xf0),aim.origin);
        if(Dot(offset,offset)>6.25f*scale*scale)continue;
        Candidate item;
        if(!ReadQuickSupply(reference,player,nullptr,item))continue;
        const auto center=Point(item.pose,Mul(Add(item.low,item.high),.5f));
        const float depth=Dot(Sub(center,aim.origin),aim.forward);
        if(depth<=0.f||depth>WorldPickupAim::Range*scale)continue;
        Vec point;
        if(Contact(item,Add(aim.origin,Mul(aim.forward,depth)),&point)==FLT_MAX)continue;
        const float score=WorldPickupAim::Score(Sub(point,aim.origin),aim.forward,scale);
        if(score>=maxScore||score>=best[1].target.score)continue;
        const Match match={{reference,score},item,point,
            CoveringSupplyBox(item)?Pointer(item.parent+0xa0):nullptr};
        if(score<best[0].target.score){best[1]=best[0];best[0]=match;}
        else best[1]=match;
    }
    for(const auto& match:best){
        WorldCollisionQuery::Hit hit;
        bool blocked=false;
        if(match.target.reference&&Sweep(player,aim.origin,match.point,.006f*scale,
            Pointer(match.item.entity+0xa0),match.box,hit,blocked,SharedSupplyTrolley(match.item,player))
            &&!blocked)return match.target;
    }
    return {};
}

static void OfferAimedLootTutorials(const Input& state,BYTE* player){
    using VRTutorials::Tip;
    const auto& aim=state.aim;
    if(!aim.valid)return;
    const bool corpseTip=!TutorialRequested(Tip::CorpseAmmo);
#if defined(METRO_WEAPON_HOLSTER)
    const bool ammoTip=!TutorialRequested(Tip::WeaponAmmo);
    Candidate gun;
    Vec gunPoint{};
    float gunScore=WorldPickupAim::GazeScoreLimit;
#else
    const bool ammoTip=false;
#endif
    if(!corpseTip&&!ammoTip)return;
    static DWORD lastCheck=0;
    if(state.tick-lastCheck<150)return;
    lastCheck=state.tick;
    const auto* held0=Resolve(hands[0].hold.reference);
    const auto* held1=Resolve(hands[1].hold.reference);
    bool corpseInView=false;
    for(unsigned i=0;i<nearbySupplies.tutorialCount;++i){
        auto* actor=Resolve(nearbySupplies.tutorialRefs[i]);
        if(!actor||actor==held0||actor==held1)continue;
        const Vec origin=*reinterpret_cast<const Vec*>(actor+0xf0);
        const auto kind=Type(actor);
        if(corpseTip&&!corpseInView&&kind==Supply::None&&CorpseLoot::IsBody(actor)
            &&CorpseLoot::HasAttachments(actor)){
            corpseInView=WorldPickupAim::Score(Sub(Add(origin,{0,.18f*state.scale,0}),aim.origin),
                aim.forward,state.scale)<1.f;
        }
#if defined(METRO_WEAPON_HOLSTER)
        if(!ammoTip||kind!=Supply::Weapon||IsCampaignWeaponGrant(actor,player))continue;
        const auto offset=Sub(origin,aim.origin);
        if(Dot(offset,offset)>6.25f*state.scale*state.scale)continue;
        Candidate item;
        if(!ReadCandidate(actor,player,nullptr,item))continue;
        const auto center=Point(item.pose,Mul(Add(item.low,item.high),.5f));
        const float depth=Dot(Sub(center,aim.origin),aim.forward);
        if(depth<=0.f||depth>WorldPickupAim::Range*state.scale)continue;
        Vec point;
        if(Contact(item,Add(aim.origin,Mul(aim.forward,depth)),&point)==FLT_MAX)continue;
        const float score=WorldPickupAim::Score(Sub(point,aim.origin),aim.forward,state.scale);
        WorldWeaponAmmo::Load loaded;
        if(score<gunScore&&WorldWeaponAmmo::ReadLoad(actor,loaded)){
            gun=item;gunPoint=point;gunScore=score;
        }
#endif
    }
    // Only probe a nearby target in view, and only until its card is queued.
    if(corpseInView&&CorpseLoot::AimedTarget(player,aim,state.scale))QueueTutorial(Tip::CorpseAmmo);
#if defined(METRO_WEAPON_HOLSTER)
    WorldCollisionQuery::Hit hit;
    bool blocked=false;
    if(gun.entity&&Sweep(player,aim.origin,gunPoint,.006f*state.scale,
        Pointer(gun.entity+0xa0),nullptr,hit,blocked)&&!blocked)QueueTutorial(Tip::WeaponAmmo);
#endif
}

static void UpdateQuickPickups(const Input& state,BYTE* player,bool newScene){
    if(!player||newScene)ClearNearbySupplies();
    bool eligible[2]={},pressed=false;
    for(unsigned i=0;i<2;++i){
        const auto& button=state.buttons[i];
        eligible[i]=player&&!player[0x10b0]&&button.empty&&state.hands[i].valid
            &&!hands[i].hold.reference&&(!button.down||hands[i].armed);
        if(!eligible[i])quickPickups[i]={};
        pressed=pressed||(eligible[i]&&button.down);
    }
    if(!eligible[0]&&!eligible[1])return;
    if(!pressed&&!newScene&&state.tick-lastQuickPick<50)return;
    lastQuickPick=state.tick;
    ContainerHinge::OfferTutorial(player);
    if(!TutorialRequested(VRTutorials::Tip::CorpseAmmo)&&!NativeScriptedHandAssemblyActive()){
        auto* body=Resolve(Pointer(player+0x10a8));
        if(CorpseLoot::IsFocusedTutorialBody(body)&&CorpseLoot::HasAttachments(body))
            QueueTutorial(VRTutorials::Tip::CorpseAmmo);
    }
#if defined(METRO_WEAPON_HOLSTER)
    if(!TutorialRequested(VRTutorials::Tip::WeaponAmmo)){
        Candidate weapon;
        auto* focus=Resolve(Pointer(player+0x10a8));
        WorldWeaponAmmo::Load loaded;
        if(ReadCandidate(focus,player,nullptr,weapon)&&weapon.kind==Supply::Weapon
            &&!IsCampaignWeaponGrant(focus,player)&&WorldWeaponAmmo::ReadLoad(focus,loaded))
            QueueTutorial(VRTutorials::Tip::WeaponAmmo);
    }
#endif
    if(!UpdateNearbySupplies(player,state.aim.origin,state.scale,state.tick)){
        for(auto& target:quickPickups)target={};
        return;
    }
    OfferAimedLootTutorials(state,player);
    auto* held0=Resolve(hands[0].hold.reference);
    auto* held1=Resolve(hands[1].hold.reference);
    // Looking at a supply provides an obvious aim reference. Share that
    // selection between both hands, then check each controller if gaze misses.
    const auto gaze=state.aim.valid
        ?FindQuickSupply(player,state.aim,state.scale,WorldPickupAim::GazeScoreLimit,held0,held1):QuickPickup{};
    for(unsigned i=0;i<2;++i){
        if(!eligible[i])continue;
        const auto& aim=state.hands[i].aim;
        quickPickups[i]=gaze.reference||!aim.valid?gaze:
            FindQuickSupply(player,aim,state.scale,FLT_MAX,held0,held1);
    }
}

static SRWLOCK pickupHintLock=SRWLOCK_INIT;
static void* pickupHint=nullptr;
static BYTE* pickupHintPlayer=nullptr;
static DWORD pickupHintTick=0;
static void PublishQuickPickupHint(const Input& state,BYTE* player){
    QuickPickup best;
    unsigned role=0;
    for(unsigned i=0;player&&i<2;++i){
        if(!state.buttons[i].down&&quickPickups[i].score<best.score){
            best=quickPickups[i];
            role=i;
        }
    }
    const auto tip=VRTutorials::Tip::DistancePickup;
    const auto loose=VRTutorials::Tip::LoosePickup;
    if(best.reference&&!hands[role].hold.reference&&state.tick==lastQuickPick
        &&(!TutorialSeen(tip)||!TutorialRequested(loose))){
        Candidate item;
        if(ReadQuickSupply(best.reference,player,nullptr,item)){
            if(ImmersiveWorldItems()&&IsBodySupply(item.kind))QueueTutorial(loose);
            if(Contact(item,Position(state.hands[role].hand))>=SupplyGripReach*state.scale){
                sDistancePickupTutorialAt.store(GetTickCount64(),std::memory_order_relaxed);
                QueueTutorial(tip);
            }
        }
    }
    AcquireSRWLockExclusive(&pickupHintLock);
    __try {
        if(pickupHint!=best.reference)api.assign(&pickupHint,Resolve(best.reference));
        pickupHintPlayer=player;
        pickupHintTick=state.tick;
    } __finally {ReleaseSRWLockExclusive(&pickupHintLock);}
}

struct ContainerCollisionExclusions {
    struct Check { const void* reference=nullptr; bool excluded=false; };
    Check checked[8];
    unsigned count=0;
    bool handRig=false;

    static bool IsExcluded(const void* reference,bool handRig){
        __try {
            const auto* entity=Resolve(reference);
            return SupplyBoxVisual(entity)||(handRig&&ChairVisual(entity));
        }__except(EXCEPTION_EXECUTE_HANDLER){}
        return false;
    }

    static bool Ignores(void* context,const void* reference){
        auto& cache=*static_cast<ContainerCollisionExclusions*>(context);
        for(unsigned i=0;i<cache.count;++i)
            if(cache.checked[i].reference==reference)return cache.checked[i].excluded;
        // A chair's broad native hull can cover an item resting on the seat.
        // Exclude that hull for the tracked palm, keeping body and gun collision.
        const bool excluded=IsExcluded(reference,cache.handRig);
        if(cache.count<ARRAYSIZE(cache.checked))cache.checked[cache.count++]={reference,excluded};
        return excluded;
    }
};
static bool TouchesSupplyTorso(const EquipmentBody::Frame& body,Vec position,float forward=.38f){
    const auto p=body.ToLocal({position.x,position.y,position.z});
    // Tracking metres measured from the head. Include the front of the torso
    // from upper chest to belt, with room for the palm to sit beside an item.
    return WorldPickupAim::AtTorso({p.x,p.y,p.z},forward);
}
static bool SupplyAtBody(const Hold& hold,const Sample& sample,const EquipmentBody::Frame& body,float forward=.38f){
    if(!body.valid)return false;
    if(TouchesSupplyTorso(body,Position(sample.trackingFromHand),forward))return true;
    const auto localCenter=Mul(Add(hold.low,hold.high),.5f);
    const auto trackingCenter=Point(sample.trackingFromHand,Point(hold.fromHand,localCenter));
    return TouchesSupplyTorso(body,trackingCenter,forward);
}
#if defined(METRO_WEAPON_HOLSTER)
static bool CarriedGunAtBody(const Hold& hold,const Sample& sample,const EquipmentBody::Frame& body){
    // A long gun may reach the torso while its pickup grip is still in front.
    return !sample.shoulder&&SupplyAtBody(hold,sample,body,.49f);
}
#endif
static bool StowSupplyAtBody(Hold& hold,const Input& state,BYTE* entity,BYTE* player,bool atBody){
    if(!atBody){
        hold.bodyApproach=true;
        hold.scriptedStowReady=false;
        hold.scriptedStowPending=false;
        return false;
    }
    if(!hold.bodyApproach||(ScriptedPickup(hold.kind)&&!hold.scriptedStowReady))return false;
    hold.bodyApproach=false;
    hold.scriptedStowReady=false;
    if(!ImmersiveWorldItems())return false;
    if(!CollectSupply(hold,entity,player,state.scale,false)){
        hold.scriptedStowPending=ScriptedPickup(hold.kind);
        return false;
    }
    if(!hold.ammoUsePending)ReleaseReferences(hold);
    return true;
}
static void ClickSupply(unsigned role,const Candidate& item,BYTE* player,float scale){
    Hold hold;
    api.assign(&hold.reference,item.entity);
    if(!hold.reference)return;
    if(item.parent)api.assign(&hold.source,item.parent);
    hold.kind=item.kind;hold.player=player;hold.hand=role;
    hold.pose=hold.original=item.pose;
    hold.low=item.low;hold.high=item.high;
    CollectSupply(hold,item.entity,player,scale,true);
    ReleaseReferences(hold);
}
static void Finish(Hold& hold,BYTE* player,bool release,bool stow,float scale,
    WeaponHolster::Mount shoulder=WeaponHolster::Mount::Count){
    if(!hold.reference)return;
    if(hold.ammoUsePending){
        ReleaseReferences(hold);
        return;
    }
    if(hold.kind==Supply::CorpseGrab){
        CorpseGrab::Release(hold.hand);
        ReleaseReferences(hold);
        return;
    }
    if(hold.kind==Supply::LooseProp){
        LooseProp::Release(hold,release,GetTickCount());
        ReleaseReferences(hold);
        return;
    }
    auto* entity=Resolve(hold.reference);
#if defined(METRO_WEAPON_HOLSTER)
    if(hold.kind==Supply::WeaponMechanism){ReleaseReferences(hold);return;}
    if(hold.kind==Supply::Magazine){
        if(hold.worldMagazine!=~0u)
            WorldManualUnload::FinishMagazine(hold,entity,hold.player,release&&stow&&hold.player==player&&ImmersiveWeaponAmmo(),scale);
        ReleaseReferences(hold);
        return;
    }
#endif
    if(entity&&Type(entity)==hold.kind&&hold.player==player&&!Resolve(Pointer(entity+0x118))){
        if(ScriptedPickup(hold.kind)){
            if(!ScriptedPickupAvailable(entity)){
                if(hold.scriptedStowPending)
                    QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
                ReleaseReferences(hold);
                return;
            }
            if(release&&stow&&hold.scriptedStowPending){
                ReleaseReferences(hold);
                return;
            }
        }
#if defined(METRO_WEAPON_HOLSTER)
        if(hold.kind==Supply::Weapon){
            const bool equip=release&&hold.shoulder.CanStow(WeaponHolster::IsShoulderMount(shoulder));
            // The NPC is granting this rifle into its empty slot. Let go to
            // accept the handoff anywhere, through the same authored take.
            if(release&&IsExhibitionBastardHandoff(entity,player)){
                if(!QueueNativeTake(hold,entity,player))Return(entity,hold);
                ReleaseReferences(hold);
                return;
            }
            if(release&&(stow||equip)&&IsHunterStartingRevolver(entity,player)){
                Parent(entity,player,0);
                if(!Resolve(hold.reference)||Resolve(Pointer(entity+0x118))==player){
                    QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
                }else if(auto* live=Resolve(hold.reference))Return(live,hold);
                ReleaseReferences(hold);
                return;
            }
            if(equip){
                // Re-seat a loose magazine before changing its parent gun.
                for(auto& hand:hands){
                    auto& part=hand.hold;
                    if(part.kind==Supply::Magazine&&Resolve(part.source)==entity)
                        Finish(part,player,false,false,scale);
                }
                if(QueueWeaponSwap(hold,entity,player,scale,shoulder))return;
            }
            if(!release||!Place(entity,hold,scale,player))Return(entity,hold);
            ReleaseReferences(hold);
            return;
        }
#endif
        bool lockerFull=false;
        const bool collected=release&&stow&&ImmersiveWorldItems()
            &&CollectSupply(hold,entity,player,scale,false,&lockerFull);
        if(hold.ammoUsePending)return;
        if(!collected){
            auto* live=Resolve(hold.reference);
            if(live&&(lockerFull||!release||!Place(live,hold,scale,player)))Return(live,hold);
        }
    }
    ReleaseReferences(hold);
}
static bool Grab(unsigned role,Hand& hand,const Candidate& item,const Input& state,BYTE* player,bool fromBlocker,
    bool ejectMagazine=false){
    const auto& sample=state.hands[role];
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(sample.hand.m,inverse.m))return false;
    for(const auto& h:hands)if(Resolve(h.hold.reference)==item.entity)return false;
    if(Resolve(maskSwap.incoming.reference)==item.entity||Resolve(maskSwap.previous)==item.entity)return false;
#if defined(METRO_WEAPON_HOLSTER)
    if(Resolve(swap.incoming.reference)==item.entity||Resolve(swap.displaced)==item.entity
        ||Resolve(armoryTake.reference)==item.entity)return false;
#endif
    Hold next;
#if defined(METRO_WEAPON_HOLSTER)
    if(item.kind==Supply::Magazine&&!item.parent){
        next.worldMagazine=WorldManualUnload::FindMagazine(item.entity,player);
        if(next.worldMagazine==~0u)return false;
    }
#endif
    api.assign(&next.reference,item.entity);
    if(item.parent)api.assign(&next.source,item.parent);
    if(fromBlocker&&PickupSupportCovers(item.blocker,item))api.assign(&next.approach,Resolve(item.blocker));
    else if(fromBlocker&&item.parent)api.assign(&next.approach,item.parent);
    next.player=player;next.kind=item.kind;next.hand=role;
    next.low=item.low;next.high=item.high;
    next.original=next.pose=item.pose;
    next.fromHand=Product(inverse,item.pose);
    next.wasInTorsoContact=sample.body;
#if defined(METRO_WEAPON_HOLSTER)
    if(item.kind==Supply::Weapon){
        const auto loose=WorldManualUnload::LooseKind(item.entity);
        if(loose!=WorldManualUnload::Loose::None
            &&(loose!=WorldManualUnload::Loose::Duplet||WorldManualUnload::StandardDuplet(item.entity))){
            next.worldLoose=unsigned(loose);
            next.worldLive=WorldManualUnload::LiveRounds(item.entity,loose);
        }
    }
#endif
    next.bone=*reinterpret_cast<const unsigned short*>(item.entity+0x120);
    memcpy(next.attachment,item.entity+0x160,sizeof(next.attachment));
#if defined(METRO_WEAPON_HOLSTER)
    if(item.kind==Supply::Magazine&&item.parent){
        Affine gunFromWorld;
        if(!NativeVisualReplay::MountInverse(Transform(item.parent).m,gunFromWorld.m)){
            ReleaseReferences(next);
            return false;
        }
        next.magazineAnchor=Point(gunFromWorld,Position(sample.hand));
        if(ejectMagazine&&!WorldManualUnload::SeparateMagazine(item.entity,item.parent,player,next)){
            ReleaseReferences(next);
            return false;
        }
        hand.hold=next;
        QueueInteractionHaptic(role,GameplayHaptics::Interaction::Grip);
        return true;
    }
#endif
    if(item.parent)Parent(item.entity,nullptr,2); // Suppress the detached body's automatic spawn.
    api.suspendBody(item.entity);
    if(Pointer(item.entity+0x318)||Resolve(Pointer(item.entity+0x118))){
        Finish(next,player,false,false,1.f);return false;
    }
    hand.hold=next;
    QueueInteractionHaptic(role,GameplayHaptics::Interaction::Grip);
#if defined(METRO_WEAPON_HOLSTER)
    if(item.kind==Supply::Weapon&&ImmersiveWeaponAmmo()
        &&!IsCampaignWeaponGrant(item.entity,player)&&WorldWeaponAmmo::TakeAll(item.entity,player)){
        if(next.worldLoose)
            hand.hold.worldLive=WorldManualUnload::LiveRounds(item.entity,
                static_cast<WorldManualUnload::Loose>(next.worldLoose));
        QueueInteractionHaptic(role,GameplayHaptics::Interaction::Collect);
    }
#endif
    return true;
}
#if defined(METRO_WEAPON_HOLSTER)
static void ReleaseWorldWeaponPart(const Input& state,BYTE* player){
    const auto* requested=WorldManualUnload::releaseRequest.exchange(nullptr,std::memory_order_acq_rel);
    if(!requested||!player||!ImmersiveWeaponAmmo())return;
    for(unsigned i=0;i<2;++i){
        auto& hold=hands[i].hold;
        if(hold.kind!=Supply::Weapon||hold.reference!=requested||!state.buttons[i].down||!state.hands[i].valid)continue;
        auto* gun=Resolve(hold.reference);
        if(!gun||IsCampaignWeaponGrant(gun,player))return;
        const auto loose=static_cast<WorldManualUnload::Loose>(hold.worldLoose);
        if(loose!=WorldManualUnload::Loose::None){
            const auto& other=hands[1-i].hold;
            if(other.reference==hold.reference)return;
            hold.worldAngle=hold.worldAngle>0.f?0.f:ManualReloadLoose::OpenAngle(loose==WorldManualUnload::Loose::Revolver);
            QueueInteractionHaptic(i,GameplayHaptics::Interaction::Grip);
        }else{
            const auto magazine=WorldManualUnload::AttachedMagazine(gun,player);
            if(!magazine.entity)return;
            Hand released;
            if(Grab(i,released,magazine,state,player,false,true))Finish(released.hold,player,true,false,state.scale);
        }
        return;
    }
}
static bool RouteWorldWeaponRelease(bool down,bool enabled){
    return WorldManualUnload::RouteRelease(down,enabled&&ImmersiveWeaponAmmo()&&Allowed());
}
#endif
static void ClearTarget(Hand& hand){
    if(hand.target)api.assign(&hand.target,nullptr);
    if(hand.blocker)api.assign(&hand.blocker,nullptr);
}
static void ClearClickTarget(Hand& hand){
    if(hand.clickTarget)api.assign(&hand.clickTarget,nullptr);
    if(hand.containerTap)api.assign(&hand.containerTap,nullptr);
    hand.focusedCorpseTap=false;
}
static void RememberCorpseTap(Hand& hand,BYTE* corpse,const Sample& sample,DWORD tick){
    api.assign(&hand.clickTarget,corpse);
    hand.clickStart=tick;
    hand.corpseTapPalm=sample.drivePalm;
    hand.focusedCorpseTap=true;
}
static void Step(unsigned index,const Input& state,BYTE* player){
    auto& hand=hands[index];
    const auto buttons=state.buttons[index];
    const auto& sample=state.hands[index];
    void* excluded=nullptr;
    struct CargoContact {
        unsigned hand;
        const void* reference=nullptr;
        ~CargoContact(){cargoContactException[hand].store(reference,std::memory_order_relaxed);}
        void Set(const BYTE* trolley){if(trolley)reference=Pointer(trolley+0xa0);}
    } cargo{index};
    if(hand.device!=buttons.device){
        Finish(hand.hold,player,false,false,state.scale);ClearTarget(hand);
        ClearClickTarget(hand);
        ContainerHinge::Release(index);
        hand={};hand.device=buttons.device;
    }
    if(ContainerHinge::Held(index)){
        if(buttons.down&&sample.valid&&!NativeScriptedHandAssemblyActive()
            &&ContainerHinge::Follow(index,sample,state.scale)){
            hand.claimed=true;
            return;
        }
        ContainerHinge::Release(index,!buttons.down&&sample.valid&&!NativeScriptedHandAssemblyActive());
        hand.remaining=0;
    }
    if(hand.hold.ammoUsePending){
        auto* ammo=Resolve(hand.hold.reference);
        if(!ammo||Resolve(Pointer(ammo+0x118))==player){
            QueueInteractionHaptic(index,GameplayHaptics::Interaction::Collect);
            ReleaseReferences(hand.hold);
        }else if(GetTickCount()-hand.hold.ammoUseTick<150||CompleteLockerAmmoUse(hand.hold,ammo,player)){
            return;
        }else{
            hand.hold.ammoUsePending=false;
            if(!buttons.down)Finish(hand.hold,player,sample.valid,false,state.scale);
        }
    }
    if(hand.hold.reference){
#if defined(METRO_WEAPON_HOLSTER)
        if(hand.hold.kind==Supply::Weapon&&buttons.down)
            hand.hold.shoulder.Track(sample.valid,sample.shoulder);
#endif
        if(hand.hold.kind==Supply::CorpseGrab){
            if(hand.focusedCorpseTap&&(!sample.valid||DWORD(state.tick-hand.clickStart)>250
                ||Length(Sub(sample.drivePalm,hand.corpseTapPalm))>.06f*state.scale))
                ClearClickTarget(hand);
            if(!buttons.down||!sample.valid||!CorpseGrab::Follow(index,sample.drivePalm))
                Finish(hand.hold,player,false,false,state.scale);
        }else if(hand.hold.kind==Supply::LooseProp){
            if(!buttons.down||!sample.valid||!LooseProp::Follow(hand.hold,sample,state.scale,state.tick))
                Finish(hand.hold,player,!buttons.down&&sample.valid,false,state.scale);
        }
#if defined(METRO_WEAPON_HOLSTER)
        else if(hand.hold.kind==Supply::WeaponMechanism){
            if(!buttons.down||!sample.valid||!WorldManualUnload::FollowMechanism(hand.hold,hands[1-index].hold,sample))
                Finish(hand.hold,player,false,false,state.scale);
        }
        else if(hand.hold.kind==Supply::Magazine&&hand.hold.worldMagazine==~0u){
            auto& hold=hand.hold;
            auto* magazine=Resolve(hold.reference);
            auto* gun=Resolve(hold.source);
            const auto& carried=hands[1-index].hold;
            if(!buttons.down||!sample.valid||!gun||!magazine||carried.kind!=Supply::Weapon
                ||Resolve(carried.reference)!=gun||Resolve(Pointer(magazine+0x118))!=gun){
                Finish(hold,player,false,false,state.scale);
            }else if(Length(Sub(Position(sample.hand),Point(Transform(gun),hold.magazineAnchor)))>=.055f*state.scale){
                if(WorldManualUnload::SeparateMagazine(magazine,gun,player,hold)){
                    hold.pose=Product(sample.hand,hold.fromHand);
                    Move(magazine,hold.pose);
                }else Finish(hold,player,false,false,state.scale);
            }
        }
#endif
        else if(sample.valid&&buttons.device!=GripInteract::NoDevice){
            auto* object=Resolve(hand.hold.reference);
            if(object&&Type(object)==hand.hold.kind&&!Resolve(Pointer(object+0x118))){
                if(ScriptedPickup(hand.hold.kind)&&!ScriptedPickupAvailable(object)){
                    // Authored collection can complete on a later native update.
                    // Stop driving its transform as soon as that script takes it.
                    Finish(hand.hold,player,false,false,state.scale);
                    contactException[index].store(nullptr,std::memory_order_relaxed);
                    return;
                }
                hand.hold.pose=Product(sample.hand,hand.hold.fromHand);
                const bool bodySupply=IsBodySupply(hand.hold.kind);
                bool atBody=bodySupply?SupplyAtBody(hand.hold,sample,state.body):sample.body;
#if defined(METRO_WEAPON_HOLSTER)
                if(hand.hold.kind==Supply::Magazine)atBody=SupplyAtBody(hand.hold,sample,state.body);
                if(hand.hold.kind==Supply::Weapon)atBody=CarriedGunAtBody(hand.hold,sample,state.body);
#endif
                if(bodySupply){
                    // A close pickup can start inside the outer deposit envelope.
                    // Entering the tighter torso contact still marks a deliberate
                    // deposit without requiring the player to back away first.
                    if(atBody&&sample.body&&!hand.hold.wasInTorsoContact)
                        hand.hold.bodyApproach=true;
                    hand.hold.wasInTorsoContact=sample.body;
                }
                if(buttons.down){
                    if(bodySupply&&StowSupplyAtBody(hand.hold,state,object,player,atBody)){
                        contactException[index].store(nullptr,std::memory_order_relaxed);
                        return;
                    }
                    // A scripted pickup must see the entity at the deposit
                    // pose. Let the native update observe the moved entity
                    // before sending its Use event on the next sample.
                    if(Move(object,hand.hold.pose)&&atBody&&hand.hold.bodyApproach
                        &&ScriptedPickup(hand.hold.kind))hand.hold.scriptedStowReady=true;
                    if(hand.hold.approach&&Length(Sub(sample.requested,Position(hand.hold.original)))<.24f*state.scale)
                        excluded=hand.hold.approach;
                    if(hand.hold.kind==Supply::Ammo&&hand.hold.source){
                        Candidate held={object,Resolve(hand.hold.source),nullptr,hand.hold.pose,
                            hand.hold.low,hand.hold.high,hand.hold.kind};
                        cargo.Set(OpenAmmoTrolley(held,player));
                    }
                }else Finish(hand.hold,player,true,atBody,state.scale
#if defined(METRO_WEAPON_HOLSTER)
                    ,sample.weaponShoulder
#endif
                );
            }else Finish(hand.hold,player,false,false,state.scale);
        }else if(!buttons.down)Finish(hand.hold,player,false,false,state.scale);
    }
    if(!buttons.down){
        if(hand.containerTap&&!hand.claimed&&!hand.hold.reference&&!hand.clickTarget&&buttons.empty&&sample.valid
            &&DWORD(state.tick-hand.containerStart)<=ContainerHinge::TapDuration)
            ContainerHinge::QueueTap(player,hand.containerTap);
        if(hand.clickTarget&&!hand.hold.reference
            &&DWORD(state.tick-hand.clickStart)<=250){
            auto* entity=Resolve(hand.clickTarget);
            if((ImmersiveWorldItems()||hand.focusedCorpseTap)&&CorpseLoot::IsBody(entity)){
                // Stock Interact also dispatches the body's authored focus
                // callbacks. Direct attached loot has no such focus route.
                if(hand.focusedCorpseTap)ContainerHinge::QueueCorpseTap(player,entity);
                else UseCorpseLoot(entity,player,hand.clickTarget,index);
            }
            else if(ImmersiveWorldItems()||Type(entity)==Supply::Weapon){
                Candidate item;
                if(ReadQuickSupply(hand.clickTarget,player,Resolve(hands[1-index].hold.reference),item))
                    ClickSupply(index,item,player,state.scale);
            }
        }
        ClearClickTarget(hand);
        ClearTarget(hand);hand.remaining=0;hand.armed=true;hand.claimed=false;
    }else if(!hand.hold.reference&&buttons.device!=GripInteract::NoDevice){
        if(hand.armed){
            hand.armed=false;
            hand.remaining=buttons.empty&&state.presses[index]?5:0;
            if(hand.remaining)if(auto* container=ContainerHinge::Focused(player)){
                api.assign(&hand.containerTap,container);
                hand.containerStart=state.tick;
            }
        }
        if(hand.remaining&&buttons.empty){
            const bool retry=hand.target!=nullptr;
            if(!retry)--hand.remaining;
            if(sample.valid){
                Candidate item,aimed,loose;
                float aimDistance=2.f*state.scale;
                auto* otherHeld=Resolve(hands[1-index].hold.reference);
                if(retry){
                    if(ReadCandidate(Resolve(hand.target),player,otherHeld,item)
                        &&(!hand.blocker||BlockingBody(item)==hand.blocker
                            ||PickupSupportCovers(hand.blocker,item)))item.blocker=hand.blocker;
                    else item={};
                }else item=Select(player,otherHeld,sample,state.scale,state.aim,aimed,aimDistance,loose);
                // A hand already on a supply inside the container must be
                // able to take that item even when the door is alongside it.
                if(!retry&&ContainerHinge::Grab(index,sample,state.scale,item)){
                    hand.claimed=true;
                    hand.remaining=0;
                    ClearTarget(hand);
                    ClearClickTarget(hand);
                    contactException[index].store(nullptr,std::memory_order_relaxed);
                    return;
                }
#if defined(METRO_WEAPON_HOLSTER)
                auto& carried=hands[1-index].hold;
                if(!retry&&ImmersiveWeaponAmmo()&&item.kind!=Supply::Magazine&&state.buttons[1-index].down
                    &&carried.kind==Supply::Weapon&&carried.worldLoose
                    &&WorldManualUnload::BeginMechanism(index,hand,carried,sample,player,state.scale)){
                    hand.claimed=true;
                    hand.remaining=0;
                    ClearTarget(hand);
                    contactException[index].store(nullptr,std::memory_order_relaxed);
                    return;
                }
#endif
                if(!retry&&!item.entity&&CorpseGrab::Grab(index,hand,sample,player,state.scale)){
                    hand.claimed=true;
                    hand.remaining=0;
                    ClearClickTarget(hand);
                    const auto reference=hand.hold.reference;
                    auto* body=Resolve(reference);
                    if(!ImmersiveWorldItems()||!UseCorpseLoot(body,player,reference,index)){
                        if(body&&ImmersiveWorldItems()&&CorpseLoot::Focused(player)==body)
                            RememberCorpseTap(hand,body,sample,state.tick);
                        QueueInteractionHaptic(index,GameplayHaptics::Interaction::Grip);
                    }
                    contactException[index].store(nullptr,std::memory_order_relaxed);
                    return;
                }
                Candidate pointed;
                const bool handTarget=!retry&&ReadQuickSupply(quickPickups[index].reference,player,otherHeld,pointed);
                if(handTarget)aimed=pointed;
                if(!retry&&!item.entity&&!aimed.entity&&ImmersiveWorldItems()){
                    // Corpse focus can persist while the hand is at a worn
                    // knife or holster. Keep physical corpse contact above
                    // and let the worn gear take priority over the focus tap.
                    if(!sample.wornGearContact){
                        if(auto* focused=CorpseLoot::Focused(player)){
                            RememberCorpseTap(hand,focused,sample,state.tick);
                            hand.remaining=0;
                            contactException[index].store(nullptr,std::memory_order_relaxed);
                            return;
                        }
                    }
                    if(auto* corpse=CorpseLoot::TouchTarget(player,sample,state.scale)){
                        if(UseCorpseLoot(Resolve(corpse),player,corpse,index)){
                            hand.claimed=true;
                            hand.remaining=0;
                            ClearClickTarget(hand);
                            contactException[index].store(nullptr,std::memory_order_relaxed);
                            return;
                        }
                    }
                }
                const bool quickFallback=(handTarget&&pointed.kind==Supply::Weapon)
                    ||(ImmersiveWorldItems()&&aimed.entity&&aimed.kind!=Supply::Weapon);
                if((!item.entity||quickFallback)&&aimed.entity){
                    WorldCollisionQuery::Hit hit;
                    bool blocked=false;
                    const auto target=Add(state.aim.origin,Mul(state.aim.forward,aimDistance));
                    const auto* visual=CoveringSupplyBox(aimed);
                    const auto* openBox=visual&&OpenSupplyBox(visual)?Pointer(aimed.parent+0xa0):nullptr;
                    if(handTarget||(Sweep(player,state.aim.origin,target,.006f*state.scale,
                        Pointer(aimed.entity+0xa0),openBox,hit,blocked,SharedSupplyTrolley(aimed,player))&&!blocked)){
#if defined(METRO_WEAPON_HOLSTER)
                        if(aimed.kind==Supply::Weapon&&!quickFallback){
                            if(!IsCampaignWeaponGrant(aimed.entity,player)&&WorldWeaponAmmo::TakeAll(aimed.entity,player))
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
                    if(!retry&&item.parent){
                        const auto* box=CoveringSupplyBox(item);
                        if(box&&CampaignSafeModel(Pointer(box+0x70))&&OpenSupplyBox(box)){
                            // The native reach sweep still runs with world collision off.
                            // Exclude the open safe that actually contains this item.
                            item.blocker=Pointer(item.parent+0xa0);
                            ignore=item.blocker;
                        }
                    }
                    if(Reachable(player,item,sample,state.scale,ignore)){
                        if(!ImmersiveWorldItems()&&item.kind!=Supply::Weapon&&item.kind!=Supply::Magazine){
                            ClickSupply(index,item,player,state.scale);
                            hand.claimed=true;
                        }else{
                            hand.claimed=Grab(index,hand,item,state,player,ignore!=nullptr);
                            excluded=hand.hold.approach;
                            if(hand.claimed)cargo.Set(OpenAmmoTrolley(item,player));
                        }
                        hand.remaining=0;
                    }else{
                        if(!retry&&VRMenu::WorldCollisionActive()){
                            if(void* support=PickupSupportBlocker(player,item,sample,state.scale))item.blocker=support;
                            if(!item.blocker)item.blocker=BlockingBody(item);
                        }
                        if(hand.remaining&&Contact(item,sample.requested)<.09f*state.scale){
                            if(!retry){
                                api.assign(&hand.target,item.entity);
                                if(item.blocker)api.assign(&hand.blocker,Resolve(item.blocker));
                            }
                            hand.remaining=1;
                            excluded=hand.blocker;
                            cargo.Set(OpenAmmoTrolley(item,player));
                        }else hand.remaining=0;
                    }
                }else hand.remaining=0;
                if(!retry&&!hand.claimed&&!hand.clickTarget&&ImmersiveWorldItems()){
                    // Metro can focus supplies resting on a prop even when
                    // that prop blocks the mod's conservative reach sweep.
                    // Preserve the native focus as a short-grip fallback.
                    // A successful physical grab still takes precedence.
                    Candidate focused;
                    if(ReadQuickSupply(Pointer(player+0x10a8),player,otherHeld,focused)
                        &&focused.kind!=Supply::Weapon){
                        api.assign(&hand.clickTarget,focused.entity);
                        hand.clickStart=state.tick;
                    }
                }
                if(!retry&&!hand.claimed&&!item.entity&&!hand.clickTarget&&!sample.wornGearContact&&ImmersiveWorldItems()){
                    auto* corpse=CorpseLoot::AimedTarget(player,sample.aim,state.scale);
                    if(!corpse)corpse=CorpseLoot::AimedTarget(player,state.aim,state.scale);
                    if(corpse){
                        api.assign(&hand.clickTarget,Resolve(corpse));
                        hand.clickStart=state.tick;
                    }
                }
                if(!hand.claimed&&!item.entity&&!hand.clickTarget&&!hand.containerTap&&loose.entity
                    &&LooseProp::Grab(index,hand,loose,sample,player,state.scale,state.tick)){
                    hand.claimed=true;hand.remaining=0;
                    QueueInteractionHaptic(index,GameplayHaptics::Interaction::Grip);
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
    if(!enabled&&!active&&!maskSwap.incoming.reference
#if defined(METRO_WEAPON_HOLSTER)
        &&!armoryTake.reference
#endif
        )return 0;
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
        if(epoch!=state.epoch||generation!=state.generation)ContainerHinge::Reset();
#if defined(METRO_WEAPON_HOLSTER)
        AdvanceNativeTake(player);
        AdvanceWeaponSwap(player,valid&&!changed);
#endif
        for(unsigned i=0;i<2;++i){
            auto& hand=hands[i];
            if(!valid||changed||(hand.hold.reference&&hand.hold.player!=player)){
                contactException[i].store(nullptr,std::memory_order_relaxed);
                cargoContactException[i].store(nullptr,std::memory_order_relaxed);
                Finish(hand.hold,player,false,false,state.scale);ClearTarget(hand);ClearClickTarget(hand);hand={};
                ContainerHinge::Release(i);
            }
        }
        if(epoch!=state.epoch||generation!=state.generation)LooseProp::Reset();
        UpdateQuickPickups(state,valid?player:nullptr,epoch!=state.epoch||recenter!=state.recenter);
#if defined(METRO_WEAPON_HOLSTER)
        if(player)WorldManualUnload::ResetMagazines(player);
        if(valid&&player&&!changed&&state.swapHeldWeapon&&hands[1].armed
            &&hands[1].device==state.buttons[1].device&&!hands[1].hold.reference
            &&hands[0].hold.kind==Supply::Weapon){
            auto& hold=hands[0].hold;
            auto* gun=Resolve(hold.reference);
            if(gun&&Type(gun)==Supply::Weapon&&!Resolve(Pointer(gun+0x118))
                &&!IsExhibitionBastardHandoff(gun,player)&&!IsHunterStartingRevolver(gun,player)
                &&QueueWeaponSwap(hold,gun,player,state.scale,WeaponHolster::Mount::Count)){
                hands[1].armed=false;
                hands[1].claimed=true;
                contactException[0].store(nullptr,std::memory_order_relaxed);
            }
        }
#endif
        if(valid&&player){
            LooseProp::Advance(player,state.scale,state.tick);
            for(unsigned i=0;i<2;++i)Step(i,state,player);
        }
#if defined(METRO_WEAPON_HOLSTER)
        if(valid&&player)ReleaseWorldWeaponPart(state,player);
        else WorldManualUnload::releaseRequest.store(nullptr,std::memory_order_release);
        WorldManualUnload::Publish(valid&&player);
        looseSupportWeapon.store(valid&&player&&hands[0].hold.kind==Supply::Weapon,
            std::memory_order_release);
#endif
        for(unsigned i=0;i<2;++i){
            ContainerHinge::Bump(i,state,valid&&player&&!changed);
            LooseProp::Bump(i,state,player,nearbyLooseProps.data(),unsigned(nearbyLooseProps.size()),valid&&player&&!changed);
        }
        PublishQuickPickupHint(state,valid?player:nullptr);
        for(unsigned i=0;valid&&i<2;++i)
            if(state.presses[i]&&!hands[i].claimed&&!hands[i].remaining&&!hands[i].clickTarget&&!hands[i].containerTap)
                passedPresses[i].store(state.presses[i],std::memory_order_release);
        epoch=state.epoch;generation=state.generation;recenter=state.recenter;
        occupied.store((hands[0].hold.reference?1:0)|(hands[1].hold.reference?2:0)|ContainerHinge::HeldMask(),
            std::memory_order_relaxed);
    }
    if(!valid)return 0;
    return ((hands[0].claimed||hands[0].remaining||hands[0].clickTarget||hands[0].containerTap)?1u:0u)
        |((hands[1].claimed||hands[1].remaining||hands[1].clickTarget||hands[1].containerTap)?2u:0u);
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
        if(!Resolve(Pointer(entity+0x118))&&IsMerchantDisplay(entity,kind))return true;
        if(prompt||!ImmersiveWorldItems())return false;
        if(kind==Supply::None&&CorpseLoot::IsBody(entity))
            return !NativeScriptedHandAssemblyActive();
        return WorldSupply(entity,player,kind);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

static bool BlockStockWorldItemUse(BYTE* entity,const void* actor){
    if(physicalPickupUse||!entity||!actor||!Allowed())return false;
    __try {
        auto* user=Resolve(Pointer(actor));
        void* player=nullptr;
        if(!user||!ResolveMetroPlayer(&player)||user!=player)return false;
        const auto kind=Type(entity);
        if(!Resolve(Pointer(entity+0x118))&&IsMerchantDisplay(entity,kind))return true;
        if(kind==Supply::None&&CorpseLoot::IsBody(entity)&&ContainerHinge::OwnsTap(entity))return false;
        return ImmersiveWorldItems()&&WorldSupply(entity,user,kind);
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
    if(!suppress&&player&&Allowed()&&TryAcquireSRWLockShared(&pickupHintLock)){
        void* target=nullptr;
        __try {
            __try {
                if(pickupHintPlayer==player&&pickupHint&&GetTickCount()-pickupHintTick<100){
                    Candidate item;
                    if(ReadQuickSupply(pickupHint,player,nullptr,item))
                        api.assign(&target,item.entity);
                }
            } __except(EXCEPTION_EXECUTE_HANDLER){}
        } __finally {ReleaseSRWLockShared(&pickupHintLock);}
        if(target){
            auto** nativeFocus=reinterpret_cast<void**>(player+0x10a8);
            auto* previous=*nativeFocus;
            // This routine only builds the HUD text. Swap its reference for
            // the duration of the call and leave native activation alone.
            *nativeFocus=target;
            __try {originalPickupPrompt(player,1,0);}
            __finally {
                *nativeFocus=previous;
                api.assign(&target,nullptr);
            }
            return;
        }
    }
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
    if(!ResolveMetroPlayer(&player)||!ImmersivePickup::Allowed())return false;
    auto* local=static_cast<BYTE*>(player);
    return ImmersivePickup::ContainerHinge::Focused(local)
        ||ImmersivePickup::FocusedWorldPickup(local,false);
}

static bool ContainerGripOwnsNativeUse(){
    return ImmersivePickup::ContainerHinge::FocusedUseDown();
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

bool IsWorldGripActive(bool left){
    return ImmersivePickup::ContainerHinge::Held(left?0u:1u)||IsCorpseGripActive(left);
}

void RecordCorpseGripReach(bool left,const float offset[3],float reach){
    ImmersivePickup::CorpseGrab::RecordArmReach(left?0u:1u,G->frame_no,{offset[0],offset[1],offset[2]},reach);
}

static const float* LimitCorpseDragVelocity(const float* velocity,float dt,float limited[3]){
    return ImmersivePickup::CorpseGrab::LimitPlayerVelocity(velocity,dt,limited);
}

bool PinWorldGripInEyeChart(bool left,float parent[12],const float reference[12],float outDelta[12]){
    using namespace WorldCollisionRig;
    const unsigned role=left?0:1;
    if(!IsWorldGripActive(left)||!G->vrCachedViewValid||!ImmersivePickup::Allowed())return false;
    Affine model,grip,worldFromEye,palm,attached,eyeFromWorld,inverse;
    memcpy(model.m,parent,48);
    memcpy(grip.m,reference,48);
    const auto mounted=Product(model,grip);
    const float scale=Length({mounted.m[0],mounted.m[4],mounted.m[8]});
    if(!Root(mounted,{},scale,palm,NativeVisualReplay::ReversesWinding(mounted.m))
        ||!NativeVisualReplay::MountInverse(G->vrCachedView3x4,worldFromEye.m))return false;
    const auto originalPalm=Product(worldFromEye,palm);
    if(!ImmersivePickup::ContainerHinge::Pin(role,G->frame_no,attached)
        &&!ImmersivePickup::CorpseGrab::Pin(role,G->frame_no,originalPalm,model,attached))return false;
    memcpy(eyeFromWorld.m,G->vrCachedView3x4,48);
    if(!NativeVisualReplay::MountInverse(palm.m,inverse.m))return false;
    const auto delta=Product(Product(eyeFromWorld,attached),inverse);
    const auto corrected=Product(delta,model);
    if(!HandFingerPose::Rigid(delta)||!HandFingerPose::Finite(corrected))return false;
    memcpy(outDelta,delta.m,48);
    memcpy(parent,corrected.m,48);
    return true;
}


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
    if(role>=2)return false;
    using namespace ImmersivePickup;
    if(reference==contactException[role].load(std::memory_order_relaxed))return true;
    // A safe's collision body also covers the cavity after the door opens.
    // Only the two hand sweeps get this exception.
    if(reference&&api.image){
        __try {
            const auto* safe=Resolve(reference);
            const auto* visual=safe&&Pointer(safe)==api.image+0xa102c0?Pointer(safe+0x100):nullptr;
            if(visual&&Pointer(visual)==api.image+0xc0c310
                &&CampaignSafeModel(Pointer(visual+0x70))
                &&OpenSupplyBox(visual))return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    const auto* cargo=cargoContactException[role].load(std::memory_order_relaxed);
    const auto* trolley=cargo?Resolve(cargo):nullptr;
    return trolley&&TrolleyHull(trolley,reference);
}
