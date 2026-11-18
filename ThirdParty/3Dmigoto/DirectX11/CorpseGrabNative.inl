namespace CorpseGrab {
using WorldCollisionQuery::Transform;
using Simulate=void(*)(void*,float,void*,void*,unsigned,bool);
using Pose=Transform*(*)(const void*,Transform*);
using Velocity=Vec*(*)(const void*,Vec*);
using Wrench=void(*)(void*,const Vec*,unsigned,bool);

constexpr unsigned MaxRagdollParts=32;
struct Part {
    void* actor=nullptr;
    const BYTE* shape=nullptr;
};

struct Contact {
    void* reference=nullptr;
    const BYTE* visual=nullptr;
    const void* scene=nullptr;
    void* actor=nullptr;
    const BYTE* shape=nullptr;
    const BYTE* owner=nullptr;
    Vec local,target;
    DWORD updated=0;
    float scale=1;
    Vec palmToContact;
    unsigned bone=~0u,renderFrame=~0u;
    Affine boneFromPalm,pinnedPalm;
    Vec drivePalm;
    Affine unpinnedEyeModel;
    Part parts[MaxRagdollParts];
    unsigned partCount=0;
    float gripMass=0;
    float liftSupport[MaxRagdollParts]={};
    float grabHeight=0;
    float massToGripRatio=0;
    Vec wristFromClavicle;
    float armReach=0;
    unsigned reachFrame=~0u;
    DWORD reachTick=0;
};
static Contact contacts[2];
static SRWLOCK contactLock=SRWLOCK_INIT;
static std::atomic<unsigned> active{0};
static Simulate simulate=nullptr;

static Vec Cross(Vec a,Vec b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static Vec Rotate(const Transform& pose,Vec v,bool inverse=false){
    Vec q={pose.q[0],pose.q[1],pose.q[2]};
    if(inverse)q=Mul(q,-1.f);
    const auto t=Mul(Cross(q,v),2.f);
    return Add(v,Add(Mul(t,pose.q[3]),Cross(q,t)));
}
static Vec Limited(Vec v,float maximum){
    const float length=Length(v);
    return length>maximum?Mul(v,maximum/length):v;
}
static bool ValidPose(const Transform& pose){
    float norm=0;
    for(float q:pose.q)norm+=q*q;
    return WorldCollisionQuery::Finite(pose.p)&&std::fabs(norm-1.f)<.01f;
}
static bool ActorInScene(const void* actor,const void* scene){
    const auto* table=actor?Pointer(actor):nullptr;
    return table==api.physics+0x25a8b0 && Pointer(table+0x30)==api.physics+0x5ff40
        && reinterpret_cast<const void*(*)(const void*)>(api.physics+0x5ff40)(actor)==scene;
}
static bool DynamicFlags(const void* actor){
    BYTE flags=0;
    return reinterpret_cast<BYTE*(*)(const void*,BYTE*)>(api.physics+0x5fe50)(actor,&flags)==&flags
        && !(flags&1);
}
static bool DynamicPart(const void* actor,const void* scene){
    if(!ActorInScene(actor,scene))return false;
    const auto* v=Pointer(actor);
    const auto* ph=api.physics;
    if(Pointer(v+0xa0)!=ph+0x5f320
        ||Pointer(v+0xf0)!=ph+0x5f0a0||Pointer(v+0x130)!=ph+0x5cb70
        ||Pointer(v+0x138)!=ph+0x5f080||Pointer(v+0x148)!=ph+0x5cd30
        ||Pointer(v+0x150)!=ph+0x5ce60||Pointer(v+0x188)!=ph+0x5fe50)return false;
    return DynamicFlags(actor);
}
static bool HumanRagdoll(BYTE* body,const void* reference){
    return body&&Pointer(body)==api.image+0xa2a220&&!(body[0x10d]&2)
        &&WorldCollisionNative::DeadHuman(reference,api.image+0xbfe8a0);
}
static const BYTE* PartOwner(const BYTE* shape,const void* actor){
    if(!shape||!actor)return nullptr;
    const auto* v=Pointer(shape);
    if(!v||Pointer(v+0x78)!=api.physics+0x7e910||Pointer(shape+0x28)!=actor)return nullptr;
    const auto* owner=Pointer(shape+0x10);
    return owner&&Pointer(owner)==api.image+0xbfe8a0&&Pointer(owner+0x18)==shape?owner:nullptr;
}

static bool OwnsPart(const Part& part,const Contact& contact){
    const auto* owner=PartOwner(part.shape,part.actor);
    return owner && Pointer(owner+0x20)==contact.reference;
}

// Walk the native constraint graph under the scene read lock on grab. Keep
// only rigid bodies belonging to this corpse, including bodies outside the
// palm query. The simulation callback uses the cached list under its write lock.
static bool CollectParts(Contact& contact){
    using Count=unsigned(*)(const void*);
    using GetEntries=unsigned(*)(const void*,void**,unsigned,unsigned);
    using GetActors=void(*)(const void*,void**,void**);
    const auto* ph=api.physics;
    const auto* table=Pointer(contact.actor);
    if(Pointer(table+0xc8)!=ph+0x5fda0||Pointer(table+0xd0)!=ph+0x5ff50
        ||Pointer(table+0xd8)!=ph+0x5fd90||Pointer(table+0xe0)!=ph+0x5f160
        ||Pointer(table+0x100)!=ph+0x5fb00||Pointer(ph+0x258970+0x30)!=ph+0x47c00)return false;

    contact.gripMass=reinterpret_cast<float(*)(const void*)>(ph+0x5fb00)(contact.actor);
    if(!std::isfinite(contact.gripMass)||contact.gripMass<=0)return false;
    float mass[MaxRagdollParts]={contact.gripMass};
    float supportedMass[MaxRagdollParts]={contact.gripMass};
    float totalMass=contact.gripMass;
    bool validMasses=true;
    contact.parts[0]={contact.actor,contact.shape};
    contact.partCount=1;
    for(unsigned i=0;i<contact.partCount;++i){
        const auto& part=contact.parts[i];
        void* constraints[MaxRagdollParts];
        const unsigned count=reinterpret_cast<Count>(ph+0x5fd90)(part.actor);
        if(count>MaxRagdollParts||reinterpret_cast<GetEntries>(ph+0x5f160)(
                part.actor,constraints,count,0)!=count)return false;
        for(unsigned j=0;j<count;++j){
            const auto* constraint=constraints[j];
            if(!constraint||Pointer(constraint)!=ph+0x258970)return false;
            void* first=nullptr;
            void* second=nullptr;
            reinterpret_cast<GetActors>(ph+0x47c00)(constraint,&first,&second);
            if(first!=part.actor&&second!=part.actor)return false;
            auto* neighbor=first==part.actor?second:first;
            if(!neighbor||std::any_of(contact.parts,contact.parts+contact.partCount,
                    [neighbor](const Part& p){return p.actor==neighbor;}))continue;
            if(!DynamicPart(neighbor,contact.scene))continue;

            void* shapes[MaxRagdollParts];
            const unsigned shapeCount=reinterpret_cast<Count>(ph+0x5fda0)(neighbor);
            if(shapeCount>MaxRagdollParts||reinterpret_cast<GetEntries>(ph+0x5ff50)(
                    neighbor,shapes,shapeCount,0)!=shapeCount)return false;
            for(unsigned k=0;k<shapeCount;++k){
                const Part candidate{neighbor,static_cast<const BYTE*>(shapes[k])};
                if(!OwnsPart(candidate,contact))continue;
                if(contact.partCount==MaxRagdollParts)return false;
                const float neighborMass=reinterpret_cast<float(*)(const void*)>(ph+0x5fb00)(neighbor);
                validMasses=validMasses&&std::isfinite(neighborMass)&&neighborMass>0.f;
                if(validMasses){
                    mass[contact.partCount]=neighborMass;
                    supportedMass[i]+=neighborMass;
                    totalMass+=neighborMass;
                }
                contact.parts[contact.partCount++]=candidate;
                break;
            }
        }
    }
    if(!validMasses)return contact.partCount>1;
    // Move each unheld body's upward support one joint toward the hand.
    // The original total support is preserved and the joints carry local weight.
    float maxShare=1.f;
    for(unsigned i=0;i<contact.partCount;++i){
        const float share=supportedMass[i]/mass[i];
        if(!std::isfinite(share))return contact.partCount>1;
        maxShare=(std::max)(maxShare,share);
    }
    // Bound the added load on lighter parts without changing the net force.
    const float transfer=maxShare>3.5f?2.5f/(maxShare-1.f):1.f;
    for(unsigned i=0;i<contact.partCount;++i)
        contact.liftSupport[i]=(supportedMass[i]/mass[i]-1.f)*transfer;
    const float massToGripRatio=totalMass/contact.gripMass;
    if(std::isfinite(massToGripRatio))contact.massToGripRatio=massToGripRatio;
    return contact.partCount>1;
}
static bool RenderBone(const Contact& c,Affine& out){
    __try {
        const auto* body=Resolve(c.reference);
        if(!body||Pointer(body+0x100)!=c.visual)return false;
        const auto* skin=Pointer(c.visual+0x100);
        if(!skin||Pointer(skin)!=api.image+0xbfeeb0||c.bone>=skin[0x89])return false;
        const auto* matrices=Pointer(skin+0x50);
        if(!matrices)return false;
        Affine bone;
        memcpy(bone.m,matrices+144*c.bone,sizeof(bone.m));
        // Native ragdoll palettes accumulate small rotation errors after the
        // body settles. Preserve the bone position for the grab and its pin.
        return HandFingerPose::RemoveSmallRotationDrift(Product(ImmersivePickup::Transform(body),bone),out);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool DrivePalm(unsigned index,unsigned frame,Vec& point){
    if(!(active.load(std::memory_order_relaxed)&(1u<<index)))return false;
    AcquireSRWLockShared(&contactLock);
    const auto& c=contacts[index];
    const bool valid=c.renderFrame==frame;
    if(valid)point=c.drivePalm;
    ReleaseSRWLockShared(&contactLock);
    return valid;
}
static bool Apply(const Contact& c,bool shared){
    __try {
        auto* body=Resolve(c.reference);
        if(!HumanRagdoll(body,c.reference)||Pointer(body+0x100)!=c.visual
            ||PartOwner(c.shape,c.actor)!=c.owner||Pointer(c.owner+0x20)!=c.reference
            ||!DynamicPart(c.actor,c.scene))return false;
        Transform pose,centre;
        Vec linear,angular;
        const auto* ph=api.physics;
        if(reinterpret_cast<Pose>(ph+0x5f320)(c.actor,&pose)!=&pose
            ||reinterpret_cast<Pose>(ph+0x5f0a0)(c.actor,&centre)!=&centre
            ||reinterpret_cast<Velocity>(ph+0x5fae0)(c.actor,&linear)!=&linear
            ||reinterpret_cast<Velocity>(ph+0x5f080)(c.actor,&angular)!=&angular
            ||!ValidPose(pose)||!ValidPose(centre)
            ||!WorldCollisionQuery::Finite(linear)||!WorldCollisionQuery::Finite(angular))return false;
        const auto offset=Rotate(pose,c.local);
        const auto arm=Sub(offset,Rotate(pose,centre.p));
        const auto anchor=Add(pose.p,offset);
        const auto error=Sub(c.target,anchor);
        const float reachError=Length(error)/c.scale;
        if(reachError>1.3f)return false;
        const auto velocity=Add(linear,Cross(angular,arm));
        for(unsigned i=0;i<c.partCount;++i){
            const auto& part=c.parts[i];
            if(!OwnsPart(part,c)||!ActorInScene(part.actor,c.scene)||!DynamicFlags(part.actor))return false;
        }

        // Preserve the whole-body drive along the floor or when the contact
        // falls behind. During a lift, each hand redistributes its share of
        // the upward support through the joints toward its own contact.
        constexpr unsigned forceMode=0,accelerationMode=3;
        constexpr float frequency=10.f;
        const auto drive=Limited(Sub(Mul(error,frequency*frequency),
            Mul(velocity,2.f*frequency)),25.f);
        const auto acceleration=Mul(drive,shared?.5f:1.f);
        const float rise=(anchor.y-c.grabHeight)/c.scale;
        const float lifted=(std::max)(0.f,(std::min)(1.f,(rise-.10f)/.40f));
        const float caughtUp=(std::max)(0.f,(std::min)(1.f,(.24f-reachError)/.12f));
        const float support=(std::max)(0.f,acceleration.y)*lifted*caughtUp;
        // With two contacts, half of the redistributed support goes directly
        // to the grips. The other half travels one joint at a time so the
        // limbs can hang without asking a single joint to carry all the load.
        const float directSupport=shared&&c.massToGripRatio>0.f?.5f*support:0.f;
        const float jointSupport=support-directSupport;
        auto distributed=acceleration;
        distributed.y-=directSupport;
        auto gripAcceleration=distributed;
        gripAcceleration.y+=jointSupport*c.liftSupport[0]+directSupport*c.massToGripRatio;
        const auto addForce=reinterpret_cast<Wrench>(ph+0x5cd30);
        addForce(c.actor,&gripAcceleration,accelerationMode,true);
        for(unsigned i=1;i<c.partCount;++i){
            auto partAcceleration=distributed;
            partAcceleration.y+=jointSupport*c.liftSupport[i];
            addForce(c.parts[i].actor,&partAcceleration,accelerationMode,true);
        }
        const auto torque=Limited(Cross(arm,Mul(gripAcceleration,c.gripMass)),450.f);
        reinterpret_cast<Wrench>(ph+0x5ce60)(c.actor,&torque,forceMode,true);
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void Drive(void* scene){
    AcquireSRWLockExclusive(&contactLock);
    __try {
        const unsigned enabled=active.load(std::memory_order_relaxed);
        if(!enabled)return;
        const auto lock=reinterpret_cast<WorldCollisionQuery::Lock>(api.physics+0x694a0);
        const auto unlock=reinterpret_cast<WorldCollisionQuery::Unlock>(api.physics+0x69580);
        const DWORD now=GetTickCount();
        unsigned keep=enabled;
        bool locked=false;
        __try {
            for(unsigned i=0;i<2;++i){
                if(!(enabled&(1u<<i)))continue;
                const auto& c=contacts[i];
                if(now-c.updated>=150){keep&=~(1u<<i);continue;}
                if(c.scene!=scene)continue;
                if(!locked){lock(scene,nullptr,0);locked=true;}
                const bool shared=(enabled&(1u<<(1-i)))&&contacts[1-i].reference==c.reference;
                if(!Apply(c,shared))keep&=~(1u<<i);
            }
        }__finally {if(locked)unlock(scene);}
        active.store(keep,std::memory_order_relaxed);
    }__finally {ReleaseSRWLockExclusive(&contactLock);}
}
static void SimulateHeldBodies(void* scene,float seconds,void* task,void* scratch,
    unsigned bytes,bool control){
    if(active.load(std::memory_order_relaxed)&&std::isfinite(seconds)&&seconds>0){
        __try {Drive(scene);}
        __except(EXCEPTION_EXECUTE_HANDLER){}
    }
    simulate(scene,seconds,task,scratch,bytes,control);
}

static bool Ready(const WorldCollisionNative::Context& native){
    const auto* ph=api.physics;
    const auto* table=Pointer(native.scene.object);
    if(!table||Pointer(table+54*8)!=ph+0x678e0||Pointer(table+99*8)!=ph+0x694a0
        ||Pointer(table+100*8)!=ph+0x69580)return false;
    static bool attempted=false;
    if(!attempted){
        attempted=true;
        static const BYTE signature[]={0x48,0x8b,0xc4,0xf3,0x0f,0x11,0x48,0x10,0x53,0x57,0x41,0x54,0x41,0x57};
        if(WorldCollisionNative::SupportsDeadHumans(api.image)&&!memcmp(ph+0x678e0,signature,sizeof(signature))){
            SIZE_T id=0;
            if(cHookMgr.Hook(&id,reinterpret_cast<LPVOID*>(&simulate),const_cast<BYTE*>(ph)+0x678e0,SimulateHeldBodies))
                simulate=nullptr;
        }
    }
    return simulate!=nullptr;
}

struct PickFilter : WorldCollisionQuery::Filter {
    const void* scene=nullptr;
    const void* other=nullptr;
    static int Pre(PickFilter* self,const void* data,const void* shape,const void* actor,std::uint16_t* flags){
        const int result=Filter::Pre(self,data,shape,actor,flags);
        // Find the ragdoll surface first. Floor or shelf contact is checked
        // along the short path from the palm to that particular surface.
        if(result||!shape||self->faulted)return 0;
        __try {
            const auto* part=PartOwner(static_cast<const BYTE*>(shape),actor);
            const auto* reference=part?Pointer(part+0x20):nullptr;
            if(!reference||actor==self->other||!HumanRagdoll(Resolve(reference),reference))return 0;
            BYTE shapeFlags=0;
            if(self->shapeFlags(shape,&shapeFlags)!=&shapeFlags||!(shapeFlags&1)||(shapeFlags&4))return 0;
            return DynamicPart(actor,self->scene)?2:0;
        }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    }
    PickFilter(const WorldCollisionNative::Context& native,const void* excluded)
        :Filter(native.filter),scene(native.scene.object),other(excluded){
        static const void* table[]={reinterpret_cast<const void*>(&Pre),
            reinterpret_cast<const void*>(&Post),reinterpret_cast<const void*>(&Destroy)};
        vtable=table;
    }
};
static bool Find(const WorldCollisionNative::Context& native,const void* other,const Affine& palmFrame,float scale,Contact& next){
    const auto palm=Position(palmFrame);
    PickFilter filter(native,other);
    Transform pose;
    pose.p=palm;
    WorldCollisionQuery::Capsule capsule;
    capsule.radius=.135f*scale;
    WorldCollisionQuery::Hit hit;
    bool blocked=false;
    if(!WorldCollisionQuery::Query(native.scene,filter,capsule,pose,{0,-1,0},.016f*scale,0,hit,blocked)||!blocked)
        return false;
    const auto* shape=static_cast<const BYTE*>(hit.shape);
    const auto* owner=PartOwner(shape,hit.actor);
    auto* ref=owner?Pointer(owner+0x20):nullptr;
    auto* body=Resolve(ref);
    if(hit.actor==other||!HumanRagdoll(body,ref)||!DynamicPart(hit.actor,native.scene.object))return false;
    const auto anchor=hit.position;
    const auto palmToContact=Sub(anchor,palm);
    const auto distance=Length(palmToContact);
    if(!(hit.flags&1)||!WorldCollisionQuery::Finite(anchor)||distance>.151f*scale)return false;
    if(distance>.006f*scale){
        auto solids=native.filter;
        solids.ignoredBody=ref;
        WorldCollisionQuery::Capsule probe;
        probe.radius=.006f*scale;
        WorldCollisionQuery::Hit obstacle;
        if(!WorldCollisionQuery::Query(native.scene,solids,probe,pose,Mul(palmToContact,1.f/distance),
            distance,0,obstacle,blocked)||blocked)return false;
    }
    if(reinterpret_cast<Pose>(api.physics+0x5f320)(hit.actor,&pose)!=&pose||!ValidPose(pose))return false;
    const auto local=Rotate(pose,Sub(anchor,pose.p),true);
    if(!WorldCollisionQuery::Finite(local))return false;
    next={ref,Pointer(body+0x100),native.scene.object,hit.actor,shape,owner,local,anchor,GetTickCount(),scale,palmToContact};
    next.grabHeight=anchor.y;
    next.bone=*reinterpret_cast<const unsigned short*>(owner+0x28);
    Affine bone,boneFromWorld;
    if(!RenderBone(next,bone)||!NativeVisualReplay::MountInverse(bone.m,boneFromWorld.m))return false;
    Affine grip=palmFrame;
    grip.m[3]=anchor.x;grip.m[7]=anchor.y;grip.m[11]=anchor.z;
    next.boneFromPalm=Product(boneFromWorld,grip);
    if(!HandFingerPose::Rigid(next.boneFromPalm))return false;
    return CollectParts(next);
}
static bool Grab(unsigned index,Hand& hand,const Sample& sample,BYTE* player,float scale){
    WorldCollisionNative::Context native;
    if(!WorldCollisionNative::Read(native,api.image,api.physics)||native.player!=player)return false;
    AcquireSRWLockShared(&contactLock);
    const auto* other=contacts[1-index].actor;
    ReleaseSRWLockShared(&contactLock);
    Contact next;
    Hold hold;
    const auto select=[&](){
        if(!Find(native,other,sample.hand,scale,next))return false;
        api.assign(&hold.reference,Resolve(next.reference));
        return hold.reference!=nullptr;
    };
    if(!WorldCollisionNative::Locked(native,select)||!Ready(native)){
        if(hold.reference)api.assign(&hold.reference,nullptr);
        return false;
    }
    hold.hand=index;
    hold.kind=Supply::CorpseGrab;
    hold.player=player;
    AcquireSRWLockExclusive(&contactLock);
    contacts[index]=next;
    active.fetch_or(1u<<index,std::memory_order_relaxed);
    ReleaseSRWLockExclusive(&contactLock);
    hand.hold=hold;
    return true;
}
static bool Follow(unsigned index,Vec target){
    if(!WorldCollisionQuery::Finite(target))return false;
    AcquireSRWLockExclusive(&contactLock);
    const bool enabled=(active.load(std::memory_order_relaxed)&(1u<<index))!=0;
    if(enabled){
        contacts[index].target=Add(target,contacts[index].palmToContact);
        contacts[index].updated=GetTickCount();
    }
    ReleaseSRWLockExclusive(&contactLock);
    return enabled;
}
static void RecordArmReach(unsigned index,unsigned frame,Vec offset,float reach){
    if(!WorldCollisionQuery::Finite(offset)||!std::isfinite(reach)||reach<=0)return;
    AcquireSRWLockExclusive(&contactLock);
    auto& c=contacts[index];
    if((active.load(std::memory_order_relaxed)&(1u<<index))&&c.renderFrame==frame&&c.reachFrame!=frame){
        c.wristFromClavicle=offset;
        c.armReach=reach;
        c.reachFrame=frame;
        c.reachTick=GetTickCount();
    }
    ReleaseSRWLockExclusive(&contactLock);
}
static const float* LimitPlayerVelocity(const float* velocity,float dt,float limited[3]){
    if(!active.load(std::memory_order_relaxed)||!velocity||!std::isfinite(dt)||dt<=0.f||dt>.1f)
        return velocity;
    const HandArmIK::Vector step={double(velocity[0])*dt,0,double(velocity[2])*dt};
    if(!HandArmIK::Finite(step)||(step.x==0&&step.z==0))return velocity;
    // The displayed shoulder and attachment can each move between pose
    // samples. Reserve space for the camera to settle after the native
    // controller stops, and slow outward movement before that point.
    constexpr double poseReserve=.06;
    constexpr double brakingSeconds=.08;
    const auto projectedStep=HandArmIK::Scale(step,(std::max)(1.,brakingSeconds/dt));
    const DWORD now=GetTickCount();
    AcquireSRWLockExclusive(&contactLock);
    const unsigned enabled=active.load(std::memory_order_relaxed);
    unsigned measured=0;
    double fraction=1;
    for(unsigned i=0;i<2;++i){
        const auto& c=contacts[i];
        if(!(enabled&(1u<<i))||c.armReach<=0||now-c.reachTick>100||now-c.updated>=150)continue;
        measured|=1u<<i;
        const auto offset=c.wristFromClavicle;
        fraction=(std::min)(fraction,HandArmReach::LimitTranslation({offset.x,offset.y,offset.z},projectedStep,c.armReach-poseReserve));
    }
    // Account for multiple character updates before the next rendered pose.
    // Native collision can reduce the step further, which the next pose sees.
    for(unsigned i=0;i<2;++i){
        if(!(measured&(1u<<i)))continue;
        contacts[i].wristFromClavicle.x-=float(step.x*fraction);
        contacts[i].wristFromClavicle.z-=float(step.z*fraction);
    }
    ReleaseSRWLockExclusive(&contactLock);
    if(fraction>=1)return velocity;
    limited[0]=float(velocity[0]*fraction);
    limited[1]=velocity[1];
    limited[2]=float(velocity[2]*fraction);
    return limited;
}
static void Release(unsigned index){
    AcquireSRWLockExclusive(&contactLock);
    contacts[index]={};
    active.fetch_and(~(1u<<index),std::memory_order_relaxed);
    ReleaseSRWLockExclusive(&contactLock);
}

static bool Pin(unsigned index,unsigned frame,const Affine& worldFromPalm,const Affine& eyeModel,Affine& pinned){
    if(!(active.load(std::memory_order_relaxed)&(1u<<index)))return false;
    AcquireSRWLockExclusive(&contactLock);
    auto& c=contacts[index];
    bool valid=false;
    if((active.load(std::memory_order_relaxed)&(1u<<index))&&GetTickCount()-c.updated<150){
        Affine bone;
        if(c.renderFrame==frame)valid=true;
        else if(RenderBone(c,bone)){
            c.pinnedPalm=Product(bone,c.boneFromPalm);
            valid=HandFingerPose::Rigid(c.pinnedPalm);
            if(valid){
                c.drivePalm=Position(worldFromPalm);
                c.unpinnedEyeModel=eyeModel;
                c.renderFrame=frame;
            }
        }
        if(valid)pinned=c.pinnedPalm;
    }
    ReleaseSRWLockExclusive(&contactLock);
    return valid;
}
}
