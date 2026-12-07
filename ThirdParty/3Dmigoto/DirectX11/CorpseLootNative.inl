// Native attached loot is collected from the corpse itself.
namespace CorpseLoot {
struct LootList {
    void* inlineItems[8]={};
    void** data=inlineItems;
    unsigned short capacity=8,count=0;
};
static_assert(offsetof(LootList,data)==0x40&&offsetof(LootList,count)==0x4a,"Metro attached loot list");

struct Native {
    void (*items)(BYTE*,const void*,LootList*,int,unsigned*,int)=nullptr;
    void (*release)(void**,void**)=nullptr;
    void* (*heap)()=nullptr;
    void (*free)(void*,void*,void*,void*,int)=nullptr;
};
static Native native;

static bool Qualified(){
    if(!api.pressUse)return false;
    static const BYTE items[]={0x44,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10};
    static const BYTE release[]={0x48,0x83,0xec,0x08,0x4c,0x8b,0xc2,0x4c,0x8b,0xd1,0x4c,0x2b,0xc1};
    static const BYTE heap[]={0x48,0x83,0xec,0x28,0x48,0x8b,0x05,0x25,0x54,0x6c,0};
    static const BYTE free[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
    const auto* base=api.image;
    if(memcmp(base+0x2355a0,items,sizeof(items))||memcmp(base+0xa530,release,sizeof(release))
        ||memcmp(base+0x63c7d0,heap,sizeof(heap))||memcmp(base+0x63c870,free,sizeof(free))
        ||!WorldCollisionNative::SupportsDeadHumans(base)
        ||Pointer(base+0xa102c0+0x290)!=base+0x235230||Pointer(base+0xa2a220+0x290)!=base+0x235230
        ||Pointer(base+0xa102c0+0x2a0)!=base+0x2353a0||Pointer(base+0xa2a220+0x2a0)!=base+0x2353a0)
        return false;
    native={reinterpret_cast<decltype(native.items)>(base+0x2355a0),
        reinterpret_cast<decltype(native.release)>(base+0xa530),
        reinterpret_cast<decltype(native.heap)>(base+0x63c7d0),
        reinterpret_cast<decltype(native.free)>(base+0x63c870)};
    return true;
}

static bool IsBody(const BYTE* entity){
    return entity&&!(entity[0x10d]&2)&&Pointer(entity+0x88)
        &&WorldCollisionNative::DeadHuman(Pointer(entity+0xa0),api.image+0xbfe8a0);
}
static bool IsFocusedTutorialBody(const BYTE* entity){
    if(IsBody(entity))return true;
    // Some authored corpses, including Front Line's dead stalkers, use an
    // ordinary soldier model. Metro's interaction focus identifies the object.
    if(!entity||(entity[0x10d]&2)||Pointer(entity)!=api.image+0xa102c0
        ||Resolve(Pointer(entity+0xa0))!=entity
        ||!WorldCollisionNative::ModelPrefix(Pointer(entity+0x1b0),"dead_"))return false;
    const auto* visual=Pointer(entity+0x100);
    return visual&&Pointer(visual)==api.image+0xc0c310
        &&WorldCollisionNative::ModelPrefix(Pointer(visual+0x70),"dynamic\\human\\");
}
static bool HasAttachments(const BYTE* entity){
    return *reinterpret_cast<const WORD*>(entity+0x15a)!=0&&Pointer(entity+0x150);
}

static BYTE* Focused(const BYTE* player){
    if(!api.pressUse||!player||NativeScriptedHandAssemblyActive())return nullptr;
    auto* entity=Resolve(Pointer(player+0x10a8));
    return IsBody(entity)?entity:nullptr;
}
static bool Inspect(BYTE* entity,const void* receiver,LootList& loot){
    unsigned flags=0;
    bool available=false;
    __try {
        native.items(entity,receiver,&loot,0,&flags,0);
        available=loot.count!=0;
    }__finally {
        native.release(loot.data,loot.data+loot.count);
        if(loot.data!=loot.inlineItems&&loot.data)native.free(native.heap(),loot.data,nullptr,nullptr,0);
    }
    return available;
}
static bool Available(BYTE* entity,BYTE* player){
    static const bool supported=Qualified();
    if(!supported||!player||!IsBody(entity)||!HasAttachments(entity))return false;
    const auto getter=reinterpret_cast<const void*(*)(const void*)>(Pointer(Pointer(player)+0x6d8));
    const auto* receiver=getter(player);
    if(!receiver)return false;
    LootList loot;
    // Match stock press/release's capacity-sensitive mode.
    return Inspect(entity,receiver,loot);
}

static void* Probe(BYTE* player,Vec origin,Vec direction,float radius,float range){
    WorldCollisionNative::Context native;
    if(!WorldCollisionNative::Read(native,api.image,api.physics)||native.player!=player)return nullptr;
    native.filter.deadHuman=nullptr;
    WorldCollisionQuery::Transform pose;
    pose.p=origin;
    WorldCollisionQuery::Capsule capsule;
    capsule.radius=radius;
    WorldCollisionQuery::Hit hit;
    bool blocked=false;
    void* result=nullptr;
    const auto query=[&](){
        if(!WorldCollisionQuery::Query(native.scene,native.filter,capsule,pose,direction,
                range,0,hit,blocked)||!blocked||!hit.shape)return false;
        const auto* owner=Pointer(static_cast<const BYTE*>(hit.shape)+0x10);
        const auto* reference=WorldCollisionNative::BodyReference(owner,native.filter.bodyVtable);
        if(!reference&&owner&&Pointer(owner)==native.filter.controllerVtable)
            reference=WorldCollisionNative::ControllerReference(owner);
        if(!IsBody(Resolve(reference)))return false;
        result=const_cast<void*>(reference);
        return true;
    };
    return WorldCollisionNative::Locked(native,query)&&Available(Resolve(result),player)?result:nullptr;
}
static void* AimedTarget(BYTE* player,const WeaponAim& aim,float scale){
    return aim.valid?Probe(player,aim.origin,aim.forward,.04f*scale,WorldPickupAim::Range*scale):nullptr;
}
static void* TouchTarget(BYTE* player,const Sample& sample,float scale){
    return Probe(player,Position(sample.hand),{0,-1,0},.10f*scale,.02f*scale);
}
}

static bool UseCorpseLoot(BYTE* entity,BYTE* player,void* corpse,unsigned hand){
    if(!CorpseLoot::Available(entity,player))return false;
    void* reference=nullptr;
    api.assign(&reference,player);
    if(!reference)return false;
    __try {
        UsePhysicalPickup(entity,corpse,&reference);
    }__finally {api.assign(&reference,nullptr);}
    QueueInteractionHaptic(hand,GameplayHaptics::Interaction::Collect);
    return true;
}
