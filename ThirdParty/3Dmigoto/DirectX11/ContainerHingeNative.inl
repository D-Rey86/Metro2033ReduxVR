namespace ContainerHinge {
// The first two matrices of bone zero are the joint and its skinning
// transform. The native evaluator packs three matrices per bone.
constexpr unsigned NoHand=2;
constexpr float HandleReach=.117f;
constexpr float PanelReach=.08f;
constexpr float MinGripRadius=.10f;
using Panel=SupplyPanel;
constexpr unsigned BoneStride=36*sizeof(float);
struct Door {
    void* reference=nullptr;
    const BYTE* skin=nullptr;
    Affine neutral{},native{},applied{};
    Affine childNative[2]{},childApplied[2]{};
    Panel panel{};
    BYTE* observer=nullptr;
    const BYTE* player=nullptr;
    Vec usePoint{};
    float angle=0,gripAngle=0,minimum=0;
    DWORD requested=0;
    DWORD openingSince=0;
    float openingFrom=0;
    unsigned hand=NoHand;
    bool active=false,waiting=false,wrote=false,wroteChildren=false,finishingOpen=false;
};
struct Grip {
    Door* door=nullptr;
    Affine boneFromPalm{};
    Vec pointInController{};
    Vec radial{};
    Affine pinned{};
    unsigned renderFrame=~0u;
};
static Door doors[96];
static std::atomic<const BYTE*> doorSkins[ARRAYSIZE(doors)]={};
static Grip grips[2];
static Vec lastPalm[2];
static bool lastPalmValid[2]={};
static SRWLOCK lock=SRWLOCK_INIT;
static std::atomic<unsigned> held{0},retained{0};
static int (*evaluate)(BYTE*)=nullptr;
static void (*nativeTarget)(BYTE*,void* const*)=nullptr;
static int (*nativeUseRay)(BYTE*,void*,float*,float*)=nullptr;
static bool (*nativeCompareFocus)(const BYTE*,void* const*)=nullptr;
static int (*nativeCanUse)(BYTE*,BYTE*,int,int*)=nullptr;
static int (*nativeLinkValid)(BYTE*,int)=nullptr;
static void (*nativeLinkEntity)(void**,BYTE*,int,int,int)=nullptr;
static bool caseTargeting=false;
static std::atomic<unsigned> caseGrips{0};
static void* tapTarget=nullptr;
static std::atomic<DWORD> tapTick{0};
constexpr DWORD TapDuration=250,TapPulse=100,PhysicalUseTimeout=800;
constexpr float OpenIntent=.045f;
constexpr DWORD LidFinishDuration=260;

static Panel Geometry(const BYTE* model){
    if(const auto* panel=MetalCasePanel(model))return *panel;
    if(D6CoverModel(model))
        // Main panel and handle, measured from the vertices weighted to
        // joint zero. The D6 cover travels along the rail in local Z.
        return {{-.127f,.865f,-.924f},{-.200f,-.002f,-1.055f},{.011f,1.613f,1.060f},
            D6CoverTravel,false,0.f,ContainerArc::SlideZ,2,0,D6CoverClosedZ,-.042f,-.220f};
    if(VdnhSlidingDoorModel(model))
        // The native door keeps its entity transform and translates its
        // single panel on Z, from 0.01694 to 0.98277 in the stock animation.
        return {{-.101f,1.12f,-.95f},{-.101f,0.f,-1.134f},{.015f,2.50f,.017f},
            .96583f,false,0.f,ContainerArc::SlideZ,1,0,.0169403f};
    if(NativeEntityNameEquals(model,"dynamic\\objects\\misc\\locker_01"))
        // The skin starts at zero even though the closed joint is at -90 degrees.
        return {{0.f,.248f,-.226f},{-.54f,.23f,-.238f},{.54f,.26f,.238f},2.3844f,true};
    if(WorldCollisionNative::ModelPrefix(model,"dynamic\\objects\\misc\\locker_02"))
        return {{-.19f,.303f,-.259f},{-.24f,0.f,-.262f},{.24f,.6f,-.24f},1.46973f,false};
    return {{-.174f,1.169f,-.296f},{-.24f,.056f,-.301f},{.24f,2.10f,-.276f},1.519f,false};
}
static const BYTE* ReadSkin(const BYTE* entity,Panel& panel){
    const auto* visual=InteractivePanelVisual(entity);
    const auto* skin=visual?Pointer(visual+0x100):nullptr;
    if(!skin||Pointer(skin)!=api.image+0xbfeeb0||!Pointer(skin+0x50))return nullptr;
    panel=Geometry(Pointer(visual+0x70));
    return skin[0x89]==panel.bones?skin:nullptr;
}
static float NativeAngle(const BYTE* skin,const Panel& panel){
    const auto* joint=reinterpret_cast<const float*>(Pointer(skin+0x50));
    if(panel.arc==ContainerArc::SlideZ)return joint[11]-panel.closedZ;
    const auto* m=joint+12;
    unsigned first,second;PanelAxes(panel,first,second);
    return std::atan2(m[second*4+first],m[first*4+first]);
}
static bool NativeOpen(const BYTE* entity,const Panel& panel,float travel){
    // The single-bone VDNKh panel has no cabinet open state.
    return panel.arc==ContainerArc::SlideZ&&panel.bones==1
        ?travel>.5f:OpenSupplyBox(Pointer(entity+0x100),.8660254f);
}
static Affine Turn(Affine bone,float radians,const Panel& panel){
    if(panel.arc==ContainerArc::SlideZ){
        const float fraction=radians/panel.limit;
        bone.m[3]+=panel.slideX*fraction;
        bone.m[11]+=radians;
        radians=panel.slideYaw*fraction;
    }
    const float c=std::cos(radians),s=std::sin(radians);
    unsigned a,b;PanelAxes(panel,a,b);a*=4;b*=4;
    for(unsigned i=0;i<3;++i){
        const float first=bone.m[a+i],last=bone.m[b+i];
        bone.m[a+i]=c*first-s*last;
        bone.m[b+i]=s*first+c*last;
    }
    return bone;
}
static bool SameRotation(const Affine& a,const Affine& b){
    for(unsigned i=0;i<12;++i)
        if(std::fabs(a.m[i]-b.m[i])>.0008f)return false;
    return true;
}
static void MoveLidChildren(Door& door,BYTE* palette){
    if(!door.panel.children)return;
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(door.native.m,inverse.m))return;
    const auto delta=Product(door.applied,inverse);
    for(unsigned i=0;i<ARRAYSIZE(door.childNative);++i){
        const unsigned bone=i+1;
        if(!(door.panel.children&(1u<<bone)))continue;
        auto* joint=palette+bone*BoneStride;
        Affine current;memcpy(current.m,joint,sizeof(current.m));
        // Keep independently authored latch rotation. Move its native pose
        // by the same difference between the authored and tracked lids.
        if(!door.wroteChildren||!SameRotation(current,door.childApplied[i]))door.childNative[i]=current;
        door.childApplied[i]=Product(delta,door.childNative[i]);
        memcpy(joint,door.childApplied[i].m,sizeof(current.m));
    }
    door.wroteChildren=true;
}
static unsigned HeldMask(){return held.load(std::memory_order_relaxed);}
static bool Held(unsigned index){return (HeldMask()&(1u<<index))!=0;}
static bool HandTargetCase(const Panel& panel){
    return panel.lid&&(panel.arc==ContainerArc::X||panel.arc==ContainerArc::NegativeZ);
}
static BYTE* FindTargetObserver(BYTE* player,const BYTE* entity){
    // Only inspect the local player's existing target listeners, once at grab.
    // The stock list stores the has_target listener's +0x88 interface.
    const auto count=*reinterpret_cast<const WORD*>(player+0x1502);
    const auto list=reinterpret_cast<BYTE* const*>(Pointer(player+0x14f8));
    if(!list||count>512)return nullptr;
    for(unsigned i=0;i<count;++i){
        auto* listener=list[i];
        if(!listener||Pointer(listener)!=api.image+0xb7df60)continue;
        auto* link=listener+8;
        if(!nativeLinkValid(link,0))continue;
        void* expected=nullptr;
        nativeLinkEntity(&expected,link,0,0,0);
        const bool matches=Resolve(expected)==entity;
        api.assign(&expected,nullptr);
        if(matches)return listener;
    }
    return nullptr;
}
// The same held case supplies both stock focus paths. No idle scan or raycast
// is added; the native action still decides whether the case is interactive.
// Lockers and wall boxes have no target listener, but they still need stock
// Use on the held door: a neighbour's open door can hold the player's focus
// (prologue lockers 0001 then 0000), so the use ray and the focus choice
// follow the held door too.
static const Door* PendingCase(){
    const auto cases=caseGrips.load(std::memory_order_relaxed);
    for(unsigned i=0;i<ARRAYSIZE(grips);++i){
        if(!(cases&(1u<<i)))continue;
        const auto* door=grips[i].door;
        if(door&&door->waiting&&door->angle-door->gripAngle>=OpenIntent
            &&(!door->requested||GetTickCount()-door->requested<PhysicalUseTimeout))return door;
    }
    return nullptr;
}
static bool CaseFocusAvailable(){
    return caseGrips.load(std::memory_order_relaxed)&&Allowed()&&!NativeScriptedHandAssemblyActive();
}
static void ObserveCaseTarget(BYTE* listener,void* const* candidate){
    void* heldReference=nullptr;
    if(_ReturnAddress()==api.image+0x287169&&CaseFocusAvailable()){
        AcquireSRWLockShared(&lock);
        const auto* door=PendingCase();
        if(door&&door->observer==listener){
            auto* entity=Resolve(door->reference);
            if(entity&&(entity[0x10c]&1)&&!(entity[0x10d]&2))api.assign(&heldReference,entity);
        }
        ReleaseSRWLockShared(&lock);
    }
    nativeTarget(listener,heldReference?&heldReference:candidate);
    if(heldReference)api.assign(&heldReference,nullptr);
}
static int ObserveCaseRay(BYTE* player,void* query,float* origin,float* direction){
    const auto caller=_ReturnAddress();
    const int ok=nativeUseRay(player,query,origin,direction);
    if(!ok||(caller!=api.image+0x3ae9c9&&caller!=api.image+0x3af115)||!CaseFocusAvailable())return ok;
    AcquireSRWLockShared(&lock);
    const auto* door=PendingCase();
    if(door&&door->player==player&&Resolve(door->reference)){
        const auto delta=Sub(door->usePoint,{origin[0],origin[1],origin[2]});
        const auto length=Length(delta);
        if(std::isfinite(length)&&length>.01f){
            direction[0]=delta.x/length;
            direction[1]=delta.y/length;
            direction[2]=delta.z/length;
        }
    }
    ReleaseSRWLockShared(&lock);
    return ok;
}
static bool CompareCaseFocus(BYTE* candidate,void* const* focus,BYTE* player,BYTE** selected){
    void* heldReference=nullptr;
    if(CaseFocusAvailable()){
        AcquireSRWLockShared(&lock);
        const auto* door=PendingCase();
        if(door&&door->player==player){
            auto* entity=Resolve(door->reference);
            if(entity&&(entity[0x10c]&1)&&!(entity[0x10d]&2)&&ScriptedPickupAvailable(entity))
                api.assign(&heldReference,entity);
        }
        ReleaseSRWLockShared(&lock);
    }
    if(auto* entity=Resolve(heldReference)){
        int useType=0;
        if(nativeCanUse(entity,player,1,&useType)) *selected=candidate=entity;
    }
    const auto changed=nativeCompareFocus(candidate,focus);
    if(heldReference)api.assign(&heldReference,nullptr);
    return changed;
}
static void ReleaseLocked(unsigned index,bool finishLid=false){
    if(auto* door=grips[index].door){
        door->hand=NoHand;
        const DWORD now=GetTickCount();
        const bool authorized=door->active||(door->waiting&&door->requested
            &&now-door->requested<PhysicalUseTimeout);
        // Hinged wall boxes and lockers finish like lids: a door released after
        // a real pull swings fully open instead of resting part way, where
        // it can still cover the shelf. Sliding covers keep their position.
        door->finishingOpen=finishLid&&(door->panel.lid||door->panel.arc!=ContainerArc::SlideZ)&&authorized
            &&door->angle<door->panel.limit&&door->angle-door->gripAngle>=OpenIntent;
        if(door->finishingOpen){
            door->openingSince=now;
            door->openingFrom=door->angle;
        }else door->waiting=false;
        grips[index]={};
    }
    caseGrips.fetch_and(~(1u<<index),std::memory_order_relaxed);
    held.fetch_and(~(1u<<index),std::memory_order_relaxed);
}
static void Release(unsigned index,bool finishLid=false){
    if(!Held(index))return;
    AcquireSRWLockExclusive(&lock);
    ReleaseLocked(index,finishLid);
    ReleaseSRWLockExclusive(&lock);
}
static void Reset(){
    lastPalmValid[0]=lastPalmValid[1]=false;
    AcquireSRWLockExclusive(&lock);
    if(tapTarget)api.assign(&tapTarget,nullptr);
    tapTick.store(0,std::memory_order_relaxed);
    retained.store(0,std::memory_order_release);
    for(unsigned i=0;i<2;++i)ReleaseLocked(i);
    for(unsigned i=0;i<ARRAYSIZE(doors);++i){
        auto& door=doors[i];
        if(!door.reference)break;
        doorSkins[i].store(nullptr,std::memory_order_relaxed);
        if(door.reference)api.assign(&door.reference,nullptr);
        door={};
    }
    ReleaseSRWLockExclusive(&lock);
}
static void Apply(BYTE* skin){
    const auto count=retained.load(std::memory_order_acquire);
    if(!count)return;
    unsigned index=0;
    while(index<count&&doorSkins[index].load(std::memory_order_relaxed)!=skin)++index;
    if(index==count)return;
    // A skipped update could expose the original animation for one eye/frame.
    // Only a previously touched skeleton waits for this short state copy.
    AcquireSRWLockExclusive(&lock);
    auto& door=doors[index];
    if(door.skin==skin&&Pointer(skin+0x48)==door.reference&&skin[0x89]==door.panel.bones){
        auto* joint=Pointer(skin+0x50);
        Affine current;
        if(!joint){ReleaseSRWLockExclusive(&lock);return;}
        memcpy(current.m,joint,sizeof(current.m));
        const bool rewritten=!door.wrote||!SameRotation(current,door.applied);
        const bool nativeChanged=rewritten&&!SameRotation(current,door.native);
        if(nativeChanged)door.native=current;
        if(door.waiting&&door.requested&&nativeChanged){
            door.waiting=false;
            door.active=true;
            if(door.hand!=NoHand)caseGrips.fetch_and(~(1u<<door.hand),std::memory_order_relaxed);
        }
        if(door.finishingOpen){
            const DWORD now=GetTickCount();
            if(door.active){
                const float t=(std::min)(1.f,float(now-door.openingSince)/LidFinishDuration);
                const float eased=t*t*(3.f-2.f*t);
                door.angle=door.openingFrom+(door.panel.limit-door.openingFrom)*eased;
                door.finishingOpen=t<1.f;
            }else if(now-door.requested>=PhysicalUseTimeout){
                door.waiting=false;
                door.finishingOpen=false;
            }
        }
        // A later authored animation may take the panel back after the grip
        // ends. Never pin an unrelated script or its attachments.
        if(nativeChanged&&!door.waiting&&door.hand==NoHand&&GetTickCount()-door.requested>1100)
            door.active=false;
        if(door.active){
            door.applied=Turn(door.neutral,door.angle,door.panel);
            MoveLidChildren(door,joint);
            memcpy(joint,door.applied.m,sizeof(door.applied.m));
            door.wrote=true;
        }
    }
    ReleaseSRWLockExclusive(&lock);
}
static int Observe(BYTE* skin){
    Apply(skin);
    const int ret=evaluate(skin);
#if defined(METRO_WEAPON_HOLSTER)
    WorldManualUnload::ApplySkin(skin);
#endif
    return ret;
}
static Vec Radial(const Panel& panel,const Affine& neutral,Vec position){
    auto radial=Sub(position,Position(neutral));
    if(panel.arc==ContainerArc::NegativeZ)radial.z=0;
    else if(panel.lid)radial.x=0;
    else radial.y=0;
    return radial;
}
static float Travel(const Panel& panel,Vec from,Vec to){
    if(panel.arc==ContainerArc::SlideZ)return to.z-from.z;
    const float tangent=panel.arc==ContainerArc::NegativeZ?from.y*to.x-from.x*to.y
        :panel.lid?from.y*to.z-from.z*to.y:from.x*to.z-from.z*to.x;
    return std::atan2(tangent,Dot(from,to));
}
static void Advance(Door& door,float radians){
    door.angle=(std::max)(door.minimum,(std::min)(door.panel.limit,door.angle+radians));
}
static bool Follow(unsigned index,const Sample& sample,float scale){
    AcquireSRWLockExclusive(&lock);
    auto& grip=grips[index];
    auto* door=grip.door;
    auto* entity=door?Resolve(door->reference):nullptr;
    bool valid=entity!=nullptr;
    if(valid&&sample.controllerValid){
        Affine local;
        if(NativeVisualReplay::MountInverse(Transform(entity).m,local.m)){
            const auto at=Point(sample.worldFromController,grip.pointInController);
            const auto radial=Radial(door->panel,door->neutral,Point(local,at));
            const float radius=Dot(radial,radial);
            const bool sliding=door->panel.arc==ContainerArc::SlideZ;
            const float reach=(sliding?3.1f:1.8f)*scale;
            valid=std::isfinite(radius)&&radius<reach*reach;
            if(valid&&(sliding||radius>.045f*.045f)){
                Advance(*door,Travel(door->panel,grip.radial,radial));
                grip.radial=radial;
                if(caseTargeting&&door->waiting){
                    const auto bit=1u<<index;
                    if(door->angle-door->gripAngle>=OpenIntent)caseGrips.fetch_or(bit,std::memory_order_relaxed);
                    else caseGrips.fetch_and(~bit,std::memory_order_relaxed);
                }
            }
        }else valid=false;
    }
    ReleaseSRWLockExclusive(&lock);
    return valid;
}
// Held with the dispatcher lock. References remain dense until the scene
// changes, so the native skeleton callback only checks touched doors.
static Door* FindDoor(BYTE* entity,const BYTE* skin){
    for(unsigned i=0;i<ARRAYSIZE(doors);++i){
        auto& door=doors[i];
        if(door.skin==skin&&Resolve(door.reference)==entity)return &door;
        if(!door.reference){
            api.assign(&door.reference,entity);
            if(!door.reference)return nullptr;
            door.skin=skin;
            doorSkins[i].store(skin,std::memory_order_relaxed);
            retained.store(i+1,std::memory_order_release);
            return &door;
        }
    }
    return nullptr;
}
static void StartDoor(Door& door,const Panel& panel,const Affine& joint,float angle,bool nativeOpen){
    door.panel=panel;
    door.neutral=Turn(joint,-angle,panel);
    door.native=joint;
    // Some instances begin a few degrees from the mesh's bind pose. Keep
    // the actual closed angle when the stock lid is still at rest.
    door.minimum=panel.arc!=ContainerArc::Legacy&&!nativeOpen&&std::fabs(angle-panel.nominalClosed)<.25f
        ?angle:panel.nominalClosed;
    door.angle=(std::max)(door.minimum,(std::min)(angle,panel.limit));
    door.gripAngle=door.angle;
    door.active=nativeOpen;
    door.waiting=!nativeOpen;
    door.wrote=false;
    door.wroteChildren=false;
    door.requested=nativeOpen?GetTickCount():0;
}
static bool Grab(unsigned index,const Sample& sample,float scale,const Candidate& item){
    if(!evaluate||!sample.controllerValid||NativeScriptedHandAssemblyActive())return false;
    const auto palm=Position(sample.hand);
    const float itemDistance=item.entity?Contact(item,palm):FLT_MAX;
    if(itemDistance<=.02f*scale)return false;
    float best=itemDistance;
    const BYTE* skin=nullptr;
    BYTE* target=nullptr;
    Panel spec{};
    Affine joint{},model{};
    Vec contact{},handle{};
    for(unsigned i=0;i<nearbySupplies.containerCount;++i){
        auto* entity=Resolve(nearbySupplies.containers[i]);
        Panel panel;
        const auto* candidate=ReadSkin(entity,panel);
        if(!candidate||!(entity[0x10c]&1)||(entity[0x10d]&2))continue;
        const auto world=Transform(entity);
        const auto* raw=Pointer(candidate+0x50);
        Affine moving,render;
        memcpy(moving.m,raw,sizeof(moving.m));
        memcpy(render.m,raw+48,sizeof(render.m));
        const auto worldFromPanel=Product(world,render);
        const auto anchor=Point(worldFromPanel,panel.handle);
        Vec point=anchor;
        float distance=Length(Sub(anchor,palm));
        const Candidate surface={entity,nullptr,nullptr,worldFromPanel,panel.low,panel.high};
        Vec closest;
        const float panelDistance=Contact(surface,palm,&closest);
        // The legacy sliding door's stock hand sweep stops about 10 cm
        // short of the panel. Keep the wider contact tied to this asset.
        const float panelReach=panel.arc==ContainerArc::SlideZ&&panel.bones==1?.13f:PanelReach;
        if(panelDistance<distance&&panelDistance<panelReach*scale){
            point=closest;
            distance=panelDistance;
        }else if(distance>=HandleReach*scale)continue;
        if(distance<best){
            best=distance;skin=candidate;target=entity;spec=panel;joint=moving;model=world;
            contact=point;handle=anchor;
        }
    }
    if(!target)return false;
    Affine panelFromWorld,local,controllerFromWorld;
    if(!NativeVisualReplay::MountInverse(Product(model,joint).m,panelFromWorld.m)
        ||!NativeVisualReplay::MountInverse(model.m,local.m)
        ||!NativeVisualReplay::MountInverse(sample.worldFromController.m,controllerFromWorld.m))return false;
    const float angle=NativeAngle(skin,spec);
    if(!std::isfinite(angle))return false;
    const bool nativeOpen=NativeOpen(target,spec,angle);
    void* player=nullptr;
    BYTE* observer=nullptr;
    if(caseTargeting&&!nativeOpen&&ResolveMetroPlayer(&player)&&HandTargetCase(spec))
        observer=FindTargetObserver(static_cast<BYTE*>(player),target);
    bool claimed=false;
    AcquireSRWLockExclusive(&lock);
    auto* slot=FindDoor(target,skin);
    if(slot&&slot->hand==NoHand){
        if(!slot->active)StartDoor(*slot,spec,joint,angle,nativeOpen);
        slot->finishingOpen=false;
        slot->gripAngle=slot->angle;
        slot->hand=index;
        slot->observer=observer;
        slot->player=static_cast<const BYTE*>(player);
        slot->usePoint=handle;
        auto palmOnPanel=sample.hand;
        palmOnPanel.m[3]=contact.x;palmOnPanel.m[7]=contact.y;palmOnPanel.m[11]=contact.z;
        // A grip right at the hinge still pins at contact. Use a short lever
        // toward the handle for motion, where the hinge-angle calculation is stable.
        auto drive=Point(local,contact);
        auto radial=Radial(spec,slot->neutral,drive);
        if(spec.arc!=ContainerArc::SlideZ&&Dot(radial,radial)<MinGripRadius*MinGripRadius){
            const auto handleRadial=Radial(spec,slot->neutral,Point(local,handle));
            const float length=Length(handleRadial);
            if(length>MinGripRadius){
                const auto leverage=Mul(handleRadial,MinGripRadius/length);
                drive=Add(drive,Sub(leverage,radial));
                radial=leverage;
            }
        }
        grips[index]={slot,Product(panelFromWorld,palmOnPanel),Point(controllerFromWorld,Point(model,drive)),radial};
        held.fetch_or(1u<<index,std::memory_order_relaxed);
        claimed=true;
    }
    ReleaseSRWLockExclusive(&lock);
    if(claimed)QueueTutorial(VRTutorials::Tip::Container);
    return claimed;
}
static BYTE* Focused(const BYTE* player){
    if(!evaluate||!player||NativeScriptedHandAssemblyActive())return nullptr;
    auto* entity=Resolve(Pointer(player+0x10a8));
    const auto* visual=InteractivePanelVisual(entity);
    return visual&&!CampaignSafeModel(Pointer(visual+0x70))?entity:nullptr;
}
static void OfferTutorial(const BYTE* player){
    const auto tip=VRTutorials::Tip::Container;
    if(TutorialRequested(tip))return;
    auto* entity=Focused(player);
    Panel panel;
    if(entity&&(entity[0x10c]&1)&&!(entity[0x10d]&2)&&ReadSkin(entity,panel))
        QueueTutorial(tip);
}
static void SetTapTarget(BYTE* target){
    api.assign(&tapTarget,target);
    tapTick.store(GetTickCount(),std::memory_order_relaxed);
}
static void QueueTap(BYTE* player,void* reference){
    auto* target=Resolve(reference);
    if(!target||Focused(player)!=target)return;
    AcquireSRWLockExclusive(&lock);
    for(unsigned i=0,count=retained.load(std::memory_order_relaxed);i<count;++i){
        auto& door=doors[i];
        if(door.reference!=reference)continue;
        if(door.hand!=NoHand){ReleaseSRWLockExclusive(&lock);return;}
        door.active=false;
        break;
    }
    SetTapTarget(target);
    ReleaseSRWLockExclusive(&lock);
}
static void QueueCorpseTap(BYTE* player,BYTE* target){
    if(!target||CorpseLoot::Focused(player)!=target)return;
    AcquireSRWLockExclusive(&lock);
    SetTapTarget(target);
    ReleaseSRWLockExclusive(&lock);
}
static bool OwnsTap(const BYTE* target){
    if(GetTickCount()-tapTick.load(std::memory_order_relaxed)>=TapPulse)return false;
    AcquireSRWLockShared(&lock);
    const bool same=Resolve(tapTarget)==target;
    ReleaseSRWLockShared(&lock);
    return same;
}
static bool FocusedUseDown(){
    const DWORD now=GetTickCount();
    if(!HeldMask()&&now-tapTick.load(std::memory_order_relaxed)>=TapPulse)return false;
    if(!Allowed()||NativeScriptedHandAssemblyActive())return false;
    void* player=nullptr;
    if(!ResolveMetroPlayer(&player))return false;
    const auto focus=Pointer(static_cast<BYTE*>(player)+0x10a8);
    bool down=false;
    AcquireSRWLockExclusive(&lock);
    for(const auto& grip:grips){
        auto* door=grip.door;
        if(!door||!door->waiting||door->reference!=focus)continue;
        const auto* entity=Resolve(door->reference);
        if(!entity||!(entity[0x10c]&1)||(entity[0x10d]&2)||!ScriptedPickupAvailable(entity))continue;
        // Stock Use authorizes the first opening, including story gates.
        // A held panel keeps its motion even while the game targets another object.
        if(!door->requested&&door->angle-door->gripAngle>=OpenIntent)door->requested=now;
        down=door->requested&&now-door->requested<PhysicalUseTimeout;
        break;
    }
    if(!down&&tapTarget&&focus==tapTarget&&now-tapTick.load(std::memory_order_relaxed)<TapPulse)
        down=Resolve(tapTarget)!=nullptr;
    ReleaseSRWLockExclusive(&lock);
    return down;
}
static bool HitsPanel(const Panel& panel,Vec from,Vec to,float scale){
    const float radius=.04f*scale;
    const auto contact=Mul(Add(panel.low,panel.high),.5f);
    const bool sliding=panel.arc==ContainerArc::SlideZ;
    const float start=sliding?from.x-contact.x:panel.lid?from.y-contact.y:from.z-contact.z;
    const float end=sliding?to.x-contact.x:panel.lid?to.y-contact.y:to.z-contact.z;
    const float side=start<0?-1.f:1.f;
    if(side*start<=radius||side*end>radius)return false;
    const auto point=Add(from,Mul(Sub(to,from),(start-side*radius)/(start-end)));
    // Reaching for the handle should not push it out of grab range.
    const auto toHandle=Sub(point,panel.handle);
    const float handleReach=HandleReach*scale;
    if(Dot(toHandle,toHandle)<=handleReach*handleReach)return false;
    if(sliding)return point.y>=panel.low.y-radius&&point.y<=panel.high.y+radius
        &&point.z>=panel.low.z-radius&&point.z<=panel.high.z+radius;
    return point.x>=panel.low.x-radius&&point.x<=panel.high.x+radius
        &&(panel.lid?(point.z>=panel.low.z-radius&&point.z<=panel.high.z+radius)
                    :(point.y>=panel.low.y-radius&&point.y<=panel.high.y+radius));
}
static void Bump(unsigned index,const Input& state,bool valid){
    const auto& sample=state.hands[index];
    const auto& buttons=state.buttons[index];
    const bool ready=valid&&evaluate&&sample.valid&&buttons.empty&&!buttons.down
        &&!hands[index].hold.reference&&!Held(index);
    const bool previous=lastPalmValid[index];
    const auto from=lastPalm[index];
    lastPalm[index]=sample.requested;
    lastPalmValid[index]=ready;
    if(!ready||!previous)return;
    const auto motion=Sub(sample.requested,from);
    const float distance=Dot(motion,motion);
    if(distance<.005f*.005f||distance>.30f*.30f||NativeScriptedHandAssemblyActive())return;
    for(unsigned i=0;i<nearbySupplies.containerCount;++i){
        auto* entity=Resolve(nearbySupplies.containers[i]);
        if(!entity)continue;
        const auto world=Transform(entity);
        const auto relative=Sub(sample.requested,Position(world));
        if(Dot(relative,relative)>6.25f)continue;
        Panel panel;
        const auto* skin=ReadSkin(entity,panel);
        if(!skin||!(entity[0x10c]&1)||(entity[0x10d]&2))continue;
        const float angle=NativeAngle(skin,panel);
        if(!std::isfinite(angle)||angle<.25f)continue;
        const auto* raw=Pointer(skin+0x50);
        Affine joint,skinFromModel,panelFromWorld,modelFromWorld;
        memcpy(joint.m,raw,sizeof(joint.m));
        memcpy(skinFromModel.m,raw+48,sizeof(skinFromModel.m));
        if(!NativeVisualReplay::MountInverse(Product(world,skinFromModel).m,panelFromWorld.m)
            ||!HitsPanel(panel,Point(panelFromWorld,from),Point(panelFromWorld,sample.requested),state.scale)
            ||!NativeVisualReplay::MountInverse(world.m,modelFromWorld.m))continue;
        AcquireSRWLockExclusive(&lock);
        // A locked box can sit partly open while the script prepares it.
        // Only use a native opening or a panel already unlocked by a grip.
        Door* door=nullptr;
        for(auto& candidate:doors){
            if(!candidate.reference)break;
            if(candidate.skin==skin&&candidate.active){door=&candidate;break;}
        }
        if(!door&&NativeOpen(entity,panel,angle)){
            door=FindDoor(entity,skin);
            if(door&&door->hand==NoHand)StartDoor(*door,panel,joint,angle,true);
        }
        if(door&&door->hand==NoHand){
            const auto a=Radial(panel,joint,Point(modelFromWorld,from));
            const auto b=Radial(panel,joint,Point(modelFromWorld,sample.requested));
            if(Dot(a,a)>.01f&&Dot(b,b)>.01f)
                Advance(*door,Travel(panel,a,b));
        }
        ReleaseSRWLockExclusive(&lock);
        if(door)break;
    }
}
static bool Pin(unsigned index,unsigned frame,Affine& pinned){
    if(!Held(index))return false;
    AcquireSRWLockExclusive(&lock);
    auto& grip=grips[index];
    const auto* door=grip.door;
    bool valid=grip.renderFrame==frame;
    if(!valid&&door){
        const auto* entity=Resolve(door->reference);
        const auto* joint=entity&&(door->active||door->waiting)?Pointer(door->skin+0x50):nullptr;
        if(joint){
            Affine bone;
            memcpy(bone.m,joint,sizeof(bone.m));
            valid=HandFingerPose::RemoveSmallRotationDrift(
                Product(Product(Transform(entity),bone),grip.boneFromPalm),grip.pinned);
            if(valid)grip.renderFrame=frame;
        }
    }
    if(valid)pinned=grip.pinned;
    ReleaseSRWLockExclusive(&lock);
    return valid;
}

static void InstallCaseHandTargeting(BYTE* base){
    constexpr BYTE targetBytes[]={0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
    constexpr BYTE rayBytes[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
    constexpr BYTE rayFocus[]={0xe8,0x87,0x0a,0x00,0x00,0x85,0xc0};
    constexpr BYTE rayInteract[]={0xe8,0x3b,0x03,0x00,0x00,0x85,0xc0};
    constexpr BYTE canUseBytes[]={0x44,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x48,0x89,0x4c,0x24,0x08};
    constexpr BYTE validLinkBytes[]={0x40,0x56,0x41,0x54,0x41,0x55,0x48,0x83,0xec,0x30,0x0f,0xb7,0x41,0x1a};
    constexpr BYTE resolveLinkBytes[]={0x48,0x89,0x5c,0x24,0x18,0x44,0x89,0x4c,0x24,0x20,0x48,0x89,0x54,0x24,0x10};
    constexpr BYTE compareSite[]={0x48,0x8b,0x8d,0x40,0x02,0x00,0x00,0x49,0x8d,0x97,0xa8,0x10,0x00,0x00,
        0xe8,0xe1,0x0f,0xcd,0xff,0x84};
    constexpr BYTE observerSite[]={0xff,0x10,0x0f,0xb7,0x86,0x02,0x15,0x00,0x00};
    if(Pointer(base+0xb7df60)!=base+0x432f88||memcmp(base+0x432f88,targetBytes,sizeof(targetBytes))
        ||memcmp(base+0x3af450,rayBytes,sizeof(rayBytes))||memcmp(base+0x234070,canUseBytes,sizeof(canUseBytes))
        ||memcmp(base+0x705f30,validLinkBytes,sizeof(validLinkBytes))||memcmp(base+0x706030,resolveLinkBytes,sizeof(resolveLinkBytes))
        ||memcmp(base+0x3aee3c,compareSite,sizeof(compareSite))||memcmp(base+0x287167,observerSite,sizeof(observerSite))
        ||memcmp(base+0x3ae9c4,rayFocus,sizeof(rayFocus))||memcmp(base+0x3af110,rayInteract,sizeof(rayInteract)))return;

    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const auto module=reinterpret_cast<DWORD64>(base);
    auto* relay=AllocNearModule(module,module+nt->OptionalHeader.SizeOfImage);
    if(!relay)return;
    auto* site=base+0x3aee4a;
    const auto delta=reinterpret_cast<INT_PTR>(relay)-reinterpret_cast<INT_PTR>(site+5);
    if(delta!=static_cast<LONG>(delta)){VirtualFree(relay,0,MEM_RELEASE);return;}
    // Forward player and the same candidate slot the native code will commit.
    constexpr BYTE forward[]={0x4d,0x8b,0xc7,0x4c,0x8d,0x8d,0x40,0x02,0x00,0x00,0xff,0x25,0x00,0x00,0x00,0x00};
    const auto destination=reinterpret_cast<UINT_PTR>(&CompareCaseFocus);
    memcpy(relay,forward,sizeof(forward));
    memcpy(relay+sizeof(forward),&destination,sizeof(destination));
    DWORD previous=0,siteProtection=0;
    if(!VirtualProtect(relay,32,PAGE_EXECUTE_READ,&previous)
        ||!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&siteProtection)){
        VirtualFree(relay,0,MEM_RELEASE);
        return;
    }

    CNktHookLib::HOOK_INFO hooks[]={
        {0,base+0x432f88,reinterpret_cast<LPVOID>(ObserveCaseTarget),nullptr},
        {0,base+0x3af450,reinterpret_cast<LPVOID>(ObserveCaseRay),nullptr}
    };
    if(cHookMgr.Hook(hooks,ARRAYSIZE(hooks),NKTHOOKLIB_DontEnableHooks)==ERROR_SUCCESS){
        nativeTarget=reinterpret_cast<decltype(nativeTarget)>(hooks[0].lpCallOriginal);
        nativeUseRay=reinterpret_cast<decltype(nativeUseRay)>(hooks[1].lpCallOriginal);
        if(cHookMgr.EnableHook(hooks,ARRAYSIZE(hooks),TRUE)==ERROR_SUCCESS){
            nativeCompareFocus=reinterpret_cast<decltype(nativeCompareFocus)>(base+0x7fe30);
            nativeCanUse=reinterpret_cast<decltype(nativeCanUse)>(base+0x234070);
            nativeLinkValid=reinterpret_cast<decltype(nativeLinkValid)>(base+0x705f30);
            nativeLinkEntity=reinterpret_cast<decltype(nativeLinkEntity)>(base+0x706030);
            FlushInstructionCache(GetCurrentProcess(),relay,32);
            const auto displacement=static_cast<LONG>(delta);
            memcpy(site+1,&displacement,sizeof(displacement));
            FlushInstructionCache(GetCurrentProcess(),site,5);
            caseTargeting=true;
        }else cHookMgr.Unhook(hooks,ARRAYSIZE(hooks));
    }
    VirtualProtect(site,5,siteProtection,&previous);
    if(!caseTargeting)VirtualFree(relay,0,MEM_RELEASE);
}
}

static void InstallContainerHinges(BYTE* base){
    static constexpr BYTE evaluateBytes[]={0x40,0x55,0x57,0x48,0x8d,0xac,0x24,0xc8,0xe4,0xff,0xff,0xb8};
    if(!api.pressUse||memcmp(base+0x7b2270,evaluateBytes,sizeof(evaluateBytes)))return;
    CNktHookLib::HOOK_INFO hook={0,base+0x7b2270,reinterpret_cast<LPVOID>(ContainerHinge::Observe),nullptr};
    if(cHookMgr.Hook(&hook,1,NKTHOOKLIB_DontEnableHooks)!=ERROR_SUCCESS)return;
    ContainerHinge::evaluate=reinterpret_cast<decltype(ContainerHinge::evaluate)>(hook.lpCallOriginal);
    if(cHookMgr.EnableHook(&hook,1,TRUE)!=ERROR_SUCCESS){
        ContainerHinge::evaluate=nullptr;
        cHookMgr.Unhook(&hook,1);
        return;
    }
    ContainerHinge::InstallCaseHandTargeting(base);
}
