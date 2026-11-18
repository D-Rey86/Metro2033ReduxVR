// Runs on the existing immersive-pickup input path. The pouch is a visual
// handle for Metro's attached loot and never owns inventory or a physics actor.
namespace CorpseLoot {
struct LootList {
    void* inlineItems[8]={};
    void** data=inlineItems;
    unsigned short capacity=8,count=0;
};
static_assert(offsetof(LootList,data)==0x40&&offsetof(LootList,count)==0x4a,"Metro attached loot list");

struct Native {
    bool ready=false;
    void (*items)(BYTE*,const void*,LootList*,int,unsigned*,int)=nullptr;
    void (*release)(void**,void**)=nullptr;
    void* (*heap)()=nullptr;
    void (*free)(void*,void*,void*,void*,int)=nullptr;
    bool (*query)(void*,void*,unsigned,unsigned,const Vec*,const Vec*)=nullptr;
};
static Native native;

static bool Qualified(){
    if(!api.pressUse)return false;
    static const BYTE items[]={0x44,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10};
    static const BYTE release[]={0x48,0x83,0xec,0x08,0x4c,0x8b,0xc2,0x4c,0x8b,0xd1,0x4c,0x2b,0xc1};
    static const BYTE heap[]={0x48,0x83,0xec,0x28,0x48,0x8b,0x05,0x25,0x54,0x6c,0};
    static const BYTE free[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
    static const BYTE query[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18,0x55};
    const auto* base=api.image;
    if(memcmp(base+0x2355a0,items,sizeof(items))||memcmp(base+0xa530,release,sizeof(release))
        ||memcmp(base+0x63c7d0,heap,sizeof(heap))||memcmp(base+0x63c870,free,sizeof(free))
        ||memcmp(base+0x8f4d90,query,sizeof(query))||!WorldCollisionNative::SupportsDeadHumans(base)
        ||Pointer(base+0xa102c0+0x290)!=base+0x235230||Pointer(base+0xa2a220+0x290)!=base+0x235230
        ||Pointer(base+0xa102c0+0x2a0)!=base+0x2353a0||Pointer(base+0xa2a220+0x2a0)!=base+0x2353a0)
        return false;
    native={true,reinterpret_cast<decltype(native.items)>(base+0x2355a0),
        reinterpret_cast<decltype(native.release)>(base+0xa530),
        reinterpret_cast<decltype(native.heap)>(base+0x63c7d0),
        reinterpret_cast<decltype(native.free)>(base+0x63c870),
        reinterpret_cast<decltype(native.query)>(base+0x8f4d90)};
    return true;
}

static bool IsBody(const BYTE* entity){
    return entity&&!(entity[0x10d]&2)&&Pointer(entity+0x88)
        &&WorldCollisionNative::DeadHuman(Pointer(entity+0xa0),api.image+0xbfe8a0);
}
static bool HasAttachments(const BYTE* entity){
    return *reinterpret_cast<const WORD*>(entity+0x15a)!=0&&Pointer(entity+0x150);
}
static bool Available(BYTE* entity,BYTE* player){
    if(!native.ready||!player||!IsBody(entity)||!HasAttachments(entity))return false;
    const auto getter=reinterpret_cast<const void*(*)(const void*)>(Pointer(Pointer(player)+0x6d8));
    const auto* receiver=getter(player);
    if(!receiver)return false;
    LootList loot;
    unsigned flags=0;
    bool available=false;
    __try {
        // Match stock press/release's capacity-sensitive mode.
        native.items(entity,receiver,&loot,0,&flags,0);
        available=loot.count!=0;
    }__finally {
        native.release(loot.data,loot.data+loot.count);
        if(loot.data!=loot.inlineItems&&loot.data)native.free(native.heap(),loot.data,nullptr,nullptr,0);
    }
    return available;
}

struct BoneSlot {
    const BYTE* definitions=nullptr;
    unsigned count=0,pelvis=~0u;
};
static BoneSlot rigs[8];
static unsigned nextRig=0;
static unsigned Pelvis(const BYTE* definitions,unsigned count){
    for(const auto& rig:rigs){
        if(rig.definitions!=definitions||rig.count!=count)continue;
        if(rig.pelvis==~0u||NativeEntityNameEquals(Pointer(definitions+160*rig.pelvis+0x20),"bip01_pelvis"))
            return rig.pelvis;
    }
    auto& rig=rigs[nextRig++%ARRAYSIZE(rigs)];
    rig={definitions,count,~0u};
    for(unsigned i=0;i<count;++i){
        if(NativeEntityNameEquals(Pointer(definitions+160*i+0x20),"bip01_pelvis")){
            rig.pelvis=i;
            break;
        }
    }
    return rig.pelvis;
}
static bool ReadPouch(BYTE* entity,Candidate& result){
    if(!IsBody(entity)||!HasAttachments(entity))return false;
    const auto* visual=Pointer(entity+0x100);
    const auto* skin=Pointer(visual+0x100);
    if(!skin||Pointer(skin)!=api.image+0xbfeeb0)return false;
    const unsigned count=skin[0x89];
    const auto* definitions=Pointer(skin+0x60);
    const auto* matrices=Pointer(skin+0x50);
    if(!count||!definitions||!matrices)return false;
    const unsigned pelvis=Pelvis(definitions,count);
    if(pelvis>=count)return false;
    Affine bone;
    memcpy(bone.m,matrices+144*pelvis,sizeof(bone.m));
    if(!HandFingerPose::Finite(bone))return false;
    const auto pose=Product(Transform(entity),bone);
    // The humanoid pelvis uses +X along the torso, +Y toward the left leg
    // and +Z outward from the belt. A prone body exposes the other side.
    const float side=pose.m[6]<-.30f?-1.f:1.f;
    const Affine mount={{0,1,0,.07f,-side,0,0,-.05f,0,0,side,.14f*side}};
    const auto world=Product(pose,mount);
    if(!HandFingerPose::Finite(world))return false;
    using namespace CorpseLootPouch;
    result={entity,nullptr,nullptr,world,{-Width*.5f,-Height*.5f,-Depth*.5f},
        {Width*.5f,Height*.5f,Depth*.5f},Supply::CorpseLoot};
    return true;
}

struct Preview {
    void* reference=nullptr;
    Candidate item;
    bool active=false;
};
static Preview previews[2];
static DWORD lastSearch=0;
static bool searching[2]={};

static bool Reserved(const BYTE* entity){
    for(const auto& hand:hands)
        if(hand.hold.kind==Supply::CorpseLoot&&Resolve(hand.hold.reference)==entity)return true;
    return false;
}
static void Clear(Preview& preview){
    if(preview.reference)api.assign(&preview.reference,nullptr);
    preview={};
}

struct Region {
    void* opaque;
    void (*visit)(void*,BYTE*);
};
struct Nearby {
    void* refs[16]={};
    unsigned count=0;
};
static void Visit(void* opaque,BYTE* spatial){
    if(!spatial)return;
    auto& nearby=*static_cast<Nearby*>(opaque);
    if(nearby.count==ARRAYSIZE(nearby.refs))return;
    // The callback runs with Metro's spatial lock held.
    __try {
        auto* entity=spatial-0x10;
        const auto* type=Pointer(entity);
        if((type!=api.image+0xa102c0&&type!=api.image+0xa2a220)||!HasAttachments(entity)||!IsBody(entity))return;
        auto* reference=Pointer(entity+0xa0);
        for(unsigned i=0;i<nearby.count;++i)if(nearby.refs[i]==reference)return;
        api.assign(&nearby.refs[nearby.count],entity);
        if(nearby.refs[nearby.count])++nearby.count;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void Search(const Input& state,BYTE* player,const bool enabled[2]){
    for(auto& preview:previews)Clear(preview);
    auto* grid=Pointer(player+0x18);
    if(!grid||Pointer(grid)!=api.image+0xc1a6d0)return;
    const auto a=Position(state.hands[enabled[0]?0:1].hand);
    const auto b=enabled[0]&&enabled[1]?Position(state.hands[1].hand):a;
    const auto c=Mul(Add(a,b),.5f);
    const auto d=Sub(a,c);
    const float padding=.55f*state.scale;
    const Vec half={std::fabs(d.x)+padding,std::fabs(d.y)+padding,std::fabs(d.z)+padding};
    Nearby nearby;
    Region region={&nearby,Visit};
    float best[2]={.20f*state.scale,.20f*state.scale};
    __try {
        native.query(grid,&region,0,0,&c,&half);
        for(unsigned i=0;i<nearby.count;++i){
            auto* entity=Resolve(nearby.refs[i]);
            Candidate item;
            if(!ReadPouch(entity,item)||Reserved(entity))continue;
            const float left=enabled[0]?Contact(item,Position(state.hands[0].hand)):FLT_MAX;
            const float right=enabled[1]?Contact(item,Position(state.hands[1].hand)):FLT_MAX;
            if((left>=best[0]&&right>=best[1])||!Available(entity,player))continue;
            const float distances[]={left,right};
            for(unsigned j=0;j<2;++j){
                if(distances[j]>=best[j])continue;
                best[j]=distances[j];
                api.assign(&previews[j].reference,entity);
                previews[j].item=item;
                previews[j].active=previews[j].reference!=nullptr;
            }
        }
    }__finally {
        for(unsigned i=0;i<nearby.count;++i)api.assign(&nearby.refs[i],nullptr);
    }
}
static void Update(const Input& state,BYTE* player,bool changed){
    static const bool supported=Qualified();
    if(!supported)return;
    if(!player||changed){
        for(auto& preview:previews)Clear(preview);
        for(auto& rig:rigs)rig={};
        searching[0]=searching[1]=false;
    }
    if(!player)return;
    bool enabled[2]={};
    bool started=false,pressed=false;
    for(unsigned i=0;i<2;++i){
        const auto& button=state.buttons[i];
        const auto& hand=hands[i];
        const bool press=hand.armed&&button.down;
        enabled[i]=state.hands[i].valid&&button.empty&&!hand.hold.reference&&(!button.down||press);
        started=started||(enabled[i]&&!searching[i]);
        pressed=pressed||(enabled[i]&&press);
        searching[i]=enabled[i];
        if(!enabled[i])Clear(previews[i]);
    }
    if((enabled[0]||enabled[1])&&(started||pressed||state.tick-lastSearch>=150)){
        lastSearch=state.tick;
        Search(state,player,enabled);
    }
    for(unsigned i=0;i<2;++i){
        auto& preview=previews[i];
        Candidate item;
        auto* entity=Resolve(preview.reference);
        preview.active=enabled[i]&&entity&&!Reserved(entity)&&ReadPouch(entity,item)
            &&Contact(item,Position(state.hands[i].hand))<.20f*state.scale;
        if(preview.active)preview.item=item;
    }
}
static Candidate Target(unsigned index,const Sample& hand,float scale){
    const auto& preview=previews[index];
    if(preview.active&&Contact(preview.item,Position(hand.hand))<.09f*scale)return preview.item;
    return {};
}

struct PouchVisuals {
    Affine poses[2]={};
    unsigned count=0,frame=~0u;
#if defined(METRO_WEAPON_HOLSTER)
    WorldAmmoVisual ammo;
#endif
};
static PouchVisuals visuals;
static void PublishVisuals(const Input& state,bool active){
    PouchVisuals next;
    next.frame=state.frame;
    for(unsigned i=0;active&&i<2;++i){
        const auto& hold=hands[i].hold;
        const auto& preview=previews[i];
#if defined(METRO_WEAPON_HOLSTER)
        if(hold.kind==Supply::WeaponAmmo&&hold.ammoPulledFree&&state.hands[i].valid){
            memcpy(next.ammo.pose,hold.pose.m,sizeof(next.ammo.pose));
            next.ammo.scale=state.scale;
            next.ammo.count=hold.rounds?hold.rounds:hold.chamber;
            next.ammo.shape=AmmoShape(hold.ammoId);
        }
#endif
        if(hold.kind==Supply::CorpseLoot)next.poses[next.count++]=hold.pose;
        else if(preview.active&&!Reserved(preview.item.entity)
            &&(i==0||!previews[0].active||preview.reference!=previews[0].reference))
            next.poses[next.count++]=preview.item.pose;
    }
    AcquireSRWLockExclusive(&inputLock);
    visuals=next;
    ReleaseSRWLockExclusive(&inputLock);
}
static unsigned GetVisuals(float poses[2][12]){
    if(!Allowed())return 0;
    AcquireSRWLockShared(&inputLock);
    const auto snapshot=visuals;
    ReleaseSRWLockShared(&inputLock);
    if(G->frame_no-snapshot.frame>1)return 0;
    for(unsigned i=0;i<snapshot.count;++i)memcpy(poses[i],snapshot.poses[i].m,sizeof(poses[i]));
    return snapshot.count;
}
}

static void UseCorpseLoot(BYTE* entity,BYTE* player,void* corpse){
    void* reference=nullptr;
    api.assign(&reference,player);
    if(!reference)return;
    __try {
        UsePhysicalPickup(entity,corpse,&reference);
    }__finally {api.assign(&reference,nullptr);}
}
