namespace LooseProp {
constexpr unsigned FreeHand=2;
constexpr float StepSeconds=1.f/60.f;
struct Motion {
    void* reference=nullptr;
    BYTE* actor=nullptr;
    BYTE* player=nullptr;
    const void* scene=nullptr;
    Affine pose,fromHand;
    WorldContact::Proxy proxy;
    float modelScale[3]={1.f,1.f,1.f};
    Vec velocity{},spin{};
    unsigned hand=FreeHand,quiet=0,age=0;
    DWORD tick=0;
    bool scaled=false;
};
static Motion motions[3];
static unsigned count=0;
static std::atomic<const void*> handActors[2]{{nullptr},{nullptr}};
// Released props retain their native scene collider in kinematic mode. Keep
// their references for regrabbing, without updating or casting against them.
static std::vector<void*> movedProps;
static SRWLOCK movedLock=SRWLOCK_INIT;
static DWORD flightTick=0;
static unsigned flightBudget=0;
struct PushContact {
    const void* actor=nullptr;
    Vec velocity{};
    unsigned frame=0;
};
static SRWLOCK pushLock=SRWLOCK_INIT;
static PushContact contacts[2];

static void ObservePush(unsigned hand,unsigned frame,const void* actor,Vec velocity){
    AcquireSRWLockExclusive(&pushLock);
    contacts[hand]={actor,velocity,frame};
    ReleaseSRWLockExclusive(&pushLock);
}

static bool Allowed(){
    return ImmersiveWorldItems()&&!NativeScriptedHandAssemblyActive()
        &&!NativeAuthoredCameraOwnerActive()&&!ScriptedPlayerCameraOwnerActive();
}

static void Remove(Motion& motion){
    if(!motion.reference)return;
    if(motion.hand<FreeHand)handActors[motion.hand].store(nullptr,std::memory_order_release);
    api.assign(&motion.reference,nullptr);
    motion={};
    --count;
}

static void Reset(){
    for(auto& motion:motions)Remove(motion);
    std::vector<void*> released;
    AcquireSRWLockExclusive(&movedLock);
    released.swap(movedProps);
    ReleaseSRWLockExclusive(&movedLock);
    for(auto& reference:released)api.assign(&reference,nullptr);
    flightTick=0;flightBudget=0;
    AcquireSRWLockExclusive(&pushLock);
    contacts[0]=contacts[1]={};
    ReleaseSRWLockExclusive(&pushLock);
}

static BYTE* Actor(BYTE* entity){
    if(!entity||Resolve(Pointer(entity+0xa0))!=entity||Pointer(entity)!=api.image+0xa102c0
        ||(entity[0x10d]&3)||Resolve(Pointer(entity+0x118))
        ||*reinterpret_cast<const WORD*>(entity+0x15a))return nullptr;
    const auto* body=Pointer(entity+0x318);
    if(!body||Pointer(body)!=api.image+0xbfeb60||*reinterpret_cast<const WORD*>(body+0x4a)!=1)return nullptr;
    const auto* parts=Pointer(body+0x40);
    const auto* part=parts?Pointer(parts):nullptr;
    if(!part||Pointer(part)!=api.image+0xbfd0c0||Pointer(part+0x28)!=body)return nullptr;
    return Pointer(part+0x40);
}

static bool Classify(const BYTE* actor,bool& kinematic){
    const auto* ph=api.physics;
    if(!actor||Pointer(actor)!=ph+0x25a8b0)return false;
    const auto* table=Pointer(actor);
    if(Pointer(table+0xc8)!=ph+0x5fda0||Pointer(table+0xd8)!=ph+0x5fd90
        ||Pointer(table+0x100)!=ph+0x5fb00||Pointer(table+0x188)!=ph+0x5fe50)return false;
    using Count=unsigned(*)(const void*);
    if(reinterpret_cast<Count>(ph+0x5fda0)(actor)!=1||reinterpret_cast<Count>(ph+0x5fd90)(actor)!=0)return false;
    const float mass=reinterpret_cast<float(*)(const void*)>(ph+0x5fb00)(actor);
    if(!std::isfinite(mass)||mass<=0)return false;
    const void* shape=nullptr;
    using Shapes=unsigned(*)(const void*,const void**,unsigned,unsigned);
    if(reinterpret_cast<Shapes>(ph+0x5ff50)(actor,&shape,1,0)!=1
        ||!shape||Pointer(shape)!=ph+0x25d580)return false;
    BYTE shapeFlags=0;
    if(reinterpret_cast<WorldCollisionQuery::ShapeFlags>(ph+0x7f8a0)(shape,&shapeFlags)!=&shapeFlags
        ||(shapeFlags&7)!=3)return false;
    BYTE flags=0;
    if(reinterpret_cast<BYTE* (*)(const void*,BYTE*)>(ph+0x5fe50)(actor,&flags)!=&flags)return false;
    kinematic=(flags&1)!=0;
    return true;
}

static Motion* Find(void* reference){
    for(auto& motion:motions)if(motion.reference==reference)return &motion;
    return nullptr;
}

static bool Moved(const void* reference){
    AcquireSRWLockShared(&movedLock);
    const bool found=std::find(movedProps.begin(),movedProps.end(),reference)!=movedProps.end();
    ReleaseSRWLockShared(&movedLock);
    return found;
}

// Narrow only an actual portable single-body prop reported by the scene's
// broad phase. The visible bounds follow the same entity pose used for pickup.
// Kinematic scenery and props held in the opposite hand keep the native hull.
static bool ContactBox(const void* reference,const void* actor,WorldCollisionQuery::Box& box,
    WorldCollisionQuery::Transform& pose){
    BYTE* entity=Resolve(reference);
    Candidate item;
    if(!entity||!ReadLooseProp(entity,item)||Actor(entity)!=actor)return false;
    for(auto& held:handActors)if(held.load(std::memory_order_acquire)==actor)return false;
    bool kinematic=false;
    if(!Classify(static_cast<const BYTE*>(actor),kinematic)||(kinematic&&!Moved(reference)))return false;
    float scale[3];
    if(!WorldStaticContact::MeshPose(reinterpret_cast<const float*>(entity+0xc0),pose,scale))return false;
    const auto half=Mul(Sub(item.high,item.low),.5f);
    box.half={half.x*scale[0],half.y*scale[1],half.z*scale[2]};
    pose.p=Point(item.pose,Mul(Add(item.high,item.low),.5f));
    return box.Valid()&&WorldCollisionQuery::Finite(pose.p);
}

static bool CanSelect(BYTE* entity){
    const auto reference=Pointer(entity+0xa0);
    if(auto* motion=Find(reference))return motion->hand==FreeHand;
    bool kinematic=false;
    return Classify(Actor(entity),kinematic)&&(!kinematic||Moved(reference));
}

static Motion* Begin(const Candidate& item,BYTE* player,const Sample& sample,float scale,bool verifiedContact=false){
    const auto reference=Pointer(item.entity+0xa0);
    if(!reference||Resolve(reference)!=item.entity||!Allowed()||sample.wornGearContact)return nullptr;
    if(auto* current=Find(reference))return current;
    if(count==ARRAYSIZE(motions))return nullptr;
    Motion next;
    next.actor=Actor(item.entity);
    next.player=player;next.pose=item.pose;
    WorldCollisionNative::Context native;
    if(!next.actor)return nullptr;
    auto low=item.low,high=item.high;
    if(!HandFingerPose::Rigid(next.pose)){
        WorldCollisionQuery::Transform rigid;
        const auto* matrix=reinterpret_cast<const float*>(item.entity+0xc0);
        if(!WorldStaticContact::MeshPose(matrix,rigid,next.modelScale))return nullptr;
        // Keep the stock scale on the entity. Collision sweeps require rigid
        // poses, so carry that same scale in the proxy offset and extents.
        for(unsigned row=0;row<3;++row)
            for(unsigned axis=0;axis<3;++axis)
                next.pose.m[4*row+axis]/=next.modelScale[axis];
        low={low.x*next.modelScale[0],low.y*next.modelScale[1],low.z*next.modelScale[2]};
        high={high.x*next.modelScale[0],high.y*next.modelScale[1],high.z*next.modelScale[2]};
        next.scaled=true;
    }
    if(!WorldCollisionRig::BoxBounds(low,high,{},1.f,false,next.proxy)
        ||!WorldCollisionNative::Read(native,api.image,api.physics)||native.player!=player)return nullptr;
    next.scene=native.scene.object;
    bool kinematic=false;
    auto validate=[&](){return CorpseGrab::ActorInScene(next.actor,next.scene)&&Classify(next.actor,kinematic);};
    if(!WorldCollisionNative::Locked(native,validate))return nullptr;
    const bool moved=Moved(reference);
    if(kinematic&&!moved)return nullptr;

    // Only the exact prop's collider is exempt from its own reach and motion
    // checks. The actor remains in the scene with its stock filter and shape.
    const auto palm=Position(sample.hand);
    Vec nearest;
    const float distance=Contact(item,palm,&nearest);
    if(!verifiedContact&&LooseGripDistance(item,sample,scale)==FLT_MAX)return nullptr;
    if(!verifiedContact&&distance>.006f*scale){
        native.filter.ignoredActor=next.actor;
        const auto travel=Mul(Sub(nearest,palm),1.f/distance);
        auto reachable=[&](){
            WorldCollisionQuery::Transform pose;pose.p=palm;
            WorldCollisionQuery::Capsule probe;probe.radius=.006f*scale;
            WorldCollisionQuery::Hit hit;bool blocked=false;
            return WorldCollisionQuery::Query(native.scene,native.filter,probe,pose,travel,distance,0,hit,blocked)&&!blocked;
        };
        if(!WorldCollisionNative::Locked(native,reachable))return nullptr;
    }
    api.assign(&next.reference,item.entity);
    if(!next.reference)return nullptr;
    if(!kinematic){
        // The persistent-body branch of Metro's suspension switches the
        // existing actor to kinematic without removing its collision shape.
        api.suspendBody(item.entity);
        if(Actor(item.entity)!=next.actor||!WorldCollisionNative::Locked(native,validate)||!kinematic){
            api.assign(&next.reference,nullptr);
            return nullptr;
        }
    }
    if(!moved){
        void* retained=nullptr;
        api.assign(&retained,item.entity);
        AcquireSRWLockExclusive(&movedLock);
        movedProps.push_back(retained);
        ReleaseSRWLockExclusive(&movedLock);
    }
    for(auto& motion:motions)if(!motion.reference){motion=next;++count;return &motion;}
    return nullptr;
}

static bool MoveSafely(Motion& motion,const Affine& desired,float scale,WorldContact::Result& result){
    auto* entity=Resolve(motion.reference);
    if(Actor(entity)!=motion.actor)return false;
    WorldCollisionNative::Context native;
    if(!WorldCollisionNative::Read(native,api.image,api.physics)||native.player!=motion.player
        ||native.scene.object!=motion.scene)return false;
    native.filter.ignoredActor=motion.actor;
    WorldContact::Limits limits;
    limits.queries=9;limits.recoverySteps=2;limits.subdivisions=3;
    limits.skin=.002f*scale;limits.maximumRecovery=.12f*scale;limits.freeHandSliding=true;
    auto oracle=[&](const WorldCollisionQuery::Transform& pose,const WorldContact::Proxy& proxy,
        Vec direction,float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked){
        return WorldCollisionQuery::Query(native.scene,native.filter,proxy.box,pose,direction,distance,inflation,hit,blocked);
    };
    auto solve=[&](){
        result=WorldContact::Resolve(motion.pose,desired,&motion.proxy,1,oracle,limits);
        return result.valid;
    };
    if(!WorldCollisionNative::Locked(native,solve))return false;
    if(!memcmp(motion.pose.m,result.pose.m,sizeof(motion.pose.m)))return true;
    auto entityPose=result.pose;
    if(motion.scaled)
        for(unsigned row=0;row<3;++row)
            for(unsigned axis=0;axis<3;++axis)
                entityPose.m[4*row+axis]*=motion.modelScale[axis];
    if(!Move(entity,entityPose))return false;
    motion.pose=result.pose;
    return true;
}

static Vec AngularTravel(const Affine& from,const Affine& to,float invSeconds){
    const auto a=HandFingerPose::Rotation(from),b=HandFingerPose::Rotation(to);
    // Vector part of b * conjugate(a) gives the world rotation axis.
    const Vec x={a.x,a.y,a.z},y={b.x,b.y,b.z};
    const auto vector=Sub(Sub(Mul(y,a.w),Mul(x,b.w)),CorpseGrab::Cross(y,x));
    const float d=a.w*b.w+Dot(x,y),length=Length(vector);
    return length>1.e-5f?Mul(vector,(d<0?-1.f:1.f)*2.f*std::atan2(length,std::fabs(d))*invSeconds/length):Vec{};
}

static bool Grab(unsigned index,Hand& hand,const Candidate& item,const Sample& sample,BYTE* player,float scale,DWORD now){
    const auto* focus=Resolve(Pointer(player+0x10a8));
    if(focus&&focus!=item.entity&&ScriptedPickupAvailable(focus))return false;
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(sample.hand.m,inverse.m))return false;
    auto* motion=Begin(item,player,sample,scale);
    if(!motion||motion->hand!=FreeHand)return false;
    api.assign(&hand.hold.reference,item.entity);
    if(!hand.hold.reference)return false;
    hand.hold.kind=Supply::LooseProp;hand.hold.hand=index;hand.hold.player=player;
    motion->hand=index;motion->fromHand=Product(inverse,motion->pose);
    motion->velocity=motion->spin={};motion->tick=now;motion->age=motion->quiet=0;
    handActors[index].store(motion->actor,std::memory_order_release);
    return true;
}

static bool Follow(Hold& hold,const Sample& sample,float scale,DWORD now){
    auto* motion=Find(hold.reference);
    if(!motion||!Allowed())return false;
    const DWORD elapsed=now-motion->tick;
    if(!elapsed)return true;
    const auto before=motion->pose;
    WorldContact::Result result;
    if(!MoveSafely(*motion,Product(sample.hand,motion->fromHand),scale,result))return false;
    if(elapsed<=80){
        const float inverseSeconds=1000.f/elapsed;
        const auto movement=Mul(Sub(Position(motion->pose),Position(before)),inverseSeconds);
        motion->velocity=CorpseGrab::Limited(Add(Mul(motion->velocity,.42f),Mul(movement,.58f)),7.f*scale);
        motion->spin=CorpseGrab::Limited(AngularTravel(before,motion->pose,inverseSeconds),13.f);
    }else motion->velocity=motion->spin={};
    motion->tick=now;
    return true;
}

static void Release(const Hold& hold,bool throwMotion,DWORD now){
    auto* motion=Find(hold.reference);
    if(!motion)return;
    handActors[hold.hand].store(nullptr,std::memory_order_release);
    motion->hand=FreeHand;
    if(!throwMotion||now-motion->tick>80)motion->velocity=motion->spin={};
    motion->age=motion->quiet=0;
    if(!flightTick)flightTick=now;
}

static Affine Turn(const Motion& motion,float seconds){
    const float speed=Length(motion.spin);
    if(speed<.05f)return motion.pose;
    const float half=.5f*speed*seconds;
    const auto axis=Mul(motion.spin,std::sin(half)/speed);
    const float origin[3]={};
    const auto turn=HandFingerPose::Transform({axis.x,axis.y,axis.z,std::cos(half)},origin);
    auto pose=Product(turn,motion.pose);
    WorldContact::Translate(pose,Sub(Point(motion.pose,WorldContact::Position(motion.proxy.local)),
        Point(pose,WorldContact::Position(motion.proxy.local))));
    return pose;
}

static bool Fly(Motion& motion,float scale){
    const auto before=motion.pose;
    motion.velocity.y-=9.81f*StepSeconds;
    auto desired=before;
    WorldContact::Translate(desired,Mul(motion.velocity,StepSeconds));
    WorldContact::Result result;
    if(!MoveSafely(motion,desired,scale,result))return false;
    const auto normal=result.impactNormal;
    const float incoming=Dot(motion.velocity,normal);
    if(incoming<0){
        const auto tangent=Sub(motion.velocity,Mul(normal,incoming));
        const float rebound=-incoming>.46f*scale?-.28f*incoming:0.f;
        const float friction=normal.y>.45f?.90f:.96f;
        motion.velocity=Add(Mul(tangent,friction),Mul(normal,rebound));
        if(normal.y>.45f){
            const auto slide=Mul(tangent,friction*StepSeconds);
            const auto progress=Sub(Position(motion.pose),Position(before));
            if(Length(slide)>.001f*scale&&Dot(progress,slide)<.25f*Dot(slide,slide)){
                // A diagonal cast can touch the support at zero distance.
                // Give the tangential part its own sweep with skin clearance.
                auto sliding=motion.pose;
                WorldContact::Translate(sliding,Add(slide,Mul(normal,.003f*scale)));
                WorldContact::Result supported;
                MoveSafely(motion,sliding,scale,supported);
            }
            const auto size=motion.proxy.box.half;
            const float radius=(std::max)(.025f,(std::min)({size.x,size.y,size.z}));
            const auto roll=Mul(CorpseGrab::Cross(normal,motion.velocity),1.f/radius);
            motion.spin=CorpseGrab::Limited(Add(Mul(motion.spin,.55f),Mul(roll,.45f)),13.f);
        }
    }else if(result.contact&&Length(Sub(Position(motion.pose),Position(desired)))>.002f*scale){
        motion.velocity=Mul(Sub(Position(motion.pose),Position(before)),1.f/StepSeconds);
    }
    if(Length(motion.spin)>.1f&&Length(motion.velocity)>.035f*scale){
        WorldContact::Result turn;
        if(MoveSafely(motion,Turn(motion,StepSeconds),scale,turn)&&turn.contact)
            motion.spin=Mul(motion.spin,.70f);
    }
    motion.spin=Mul(motion.spin,.97f);
    if((normal.y>.45f||result.contact)&&Length(motion.velocity)<.08f*scale
        &&Length(Sub(Position(motion.pose),Position(before)))<.004f*scale)++motion.quiet;
    else motion.quiet=0;
    return ++motion.age<240&&motion.quiet<6;
}

static void Advance(BYTE* player,float scale,DWORD now){
    if(!count||!flightTick)return;
    if(!Allowed()){flightTick=now;return;}
    const DWORD elapsed=now-flightTick;
    flightTick=now;
    if(elapsed>80){flightBudget=0;return;}
    flightBudget=(std::min)(2000u,flightBudget+unsigned(elapsed)*60u);
    while(flightBudget>=1000u){
        flightBudget-=1000u;
        bool flying=false;
        for(auto& motion:motions){
            if(!motion.reference||motion.hand!=FreeHand)continue;
            if(motion.player!=player||!Fly(motion,scale))Remove(motion);
            else flying=true;
        }
        if(!flying){flightTick=0;flightBudget=0;break;}
    }
}

static void Bump(unsigned index,const Input& state,BYTE* player,void* const* refs,unsigned nearbyCount,bool ready){
    const auto& sample=state.hands[index];
    const auto& buttons=state.buttons[index];
    if(!ready||!nearbyCount||!sample.valid||sample.wornGearContact||!buttons.empty||buttons.down
        ||hands[index].hold.reference||ContainerHinge::Held(index)||!Allowed())return;
    AcquireSRWLockExclusive(&pushLock);
    const auto contact=contacts[index];
    contacts[index]={};
    ReleaseSRWLockExclusive(&pushLock);
    if(!contact.actor||state.frame-contact.frame>2)return;
    for(unsigned i=0;i<nearbyCount;++i){
        auto* entity=Resolve(refs[i]);
        if(!entity||Actor(entity)!=contact.actor)continue;
        Candidate item;
        if(!ReadLooseProp(entity,item))return;
        auto* motion=Begin(item,player,sample,state.scale,true);
        if(!motion||motion->hand!=FreeHand)return;
        const auto push=CorpseGrab::Limited(Mul(contact.velocity,.42f),2.4f*state.scale);
        motion->velocity=Add(Mul(motion->velocity,.4f),push);
        motion->quiet=motion->age=0;
        if(!flightTick)flightTick=state.tick;
        return;
    }
}
}
