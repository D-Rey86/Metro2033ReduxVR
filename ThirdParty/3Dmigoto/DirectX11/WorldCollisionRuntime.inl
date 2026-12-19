#include "WorldCollisionMesh.inl"
namespace WorldCollisionRuntime {
using namespace WorldContact;
static SRWLOCK lock=SRWLOCK_INIT;
static WeaponCollisionGeometry::Catalogue catalogue;
static WorldCollisionNative::GunBinding gun;
static WorldCollisionNative::Context native;
static WorldStaticNative::Cache staticGeometry;
static WorldCollisionRig::History histories[3]; // free left, free right, gun rig
static WorldStaticContact::Bounds roleRegions[3];
static unsigned roleRegionFrames[3]={~0u,~0u,~0u};
static Affine headCorrections[3];
static Affine requestedEyeParents[2];static unsigned requestedFrames[2]={~0u,~0u};
static unsigned contextFrame=~0u;
static bool contextValid=false,attempted=false,ready=false;
static const BYTE* game=nullptr;static const BYTE* physics=nullptr;
static float meshScale=1;
static const WeaponCollisionGeometry::Asset* handAssets[4][2]={};


static bool LoadCatalogue(){
    static bool tried=false,loaded=false;
    if(tried)return loaded;
    tried=true;
    HMODULE module=nullptr;char path[MAX_PATH]={};
    if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&LoadCatalogue),&module))return false;
    const DWORD length=GetModuleFileNameA(module,path,sizeof(path));
    if(!length||length>=sizeof(path))return false;
    char* slash=strrchr(path,'\\');if(!slash)slash=strrchr(path,'/');if(!slash)return false;
    slash[1]=0;if(strcat_s(path,"weapon_collision_shapes.bin"))return false;
    FILE* file=nullptr;fopen_s(&file,path,"rb");if(!file)return false;
    if(fseek(file,0,SEEK_END)){fclose(file);return false;}
    const long size=ftell(file);if(size<24||size>4*1024*1024){fclose(file);return false;}
    rewind(file);std::vector<unsigned char> bytes(size);
    const bool read=fread(bytes.data(),1,bytes.size(),file)==bytes.size();fclose(file);
    loaded=read&&catalogue.Decode(bytes.data(),bytes.size());
    return loaded;
}
static bool Initialize(){
    if(attempted)return ready;attempted=true;
    game=reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
    physics=reinterpret_cast<const BYTE*>(GetModuleHandleA("PhysX3_x64.dll"));
    if(!game||!physics)return false;
    ready=LoadCatalogue();
    if(ready){const char* families[]={"normal","armory","late","opening"};char name[80];
        for(unsigned family=0;family<4;++family)for(unsigned side=0;side<2;++side){
            sprintf_s(name,"collision/hand/%s/%u",families[family],side);handAssets[family][side]=catalogue.Find(name);
            if(!handAssets[family][side])ready=false;
        }
    }
    if(ready)ready=WorldCollisionMesh::Install();
    LogInfo("VRPose world contact: geometry ready=%u assets=%u\n",ready?1u:0u,catalogue.Count());return ready;
}
static bool TrackedGameplayAllowed(){
    return G->vrCachedViewValid&&G->vrStereoParamsValid&&IsGameplayModeActive()
        &&!IsNativeMainMenuCached()&&!VRMenu::GetSettings().gamepadMode
        &&(!ScriptedHandPerformanceActive()||NativeUnarmedControllerHands()||MountedTurretControllerHandsActive())
        &&!IsChargerVisualActive()&&!IsJournalPresented();
}
static bool Allowed(){
    return VRMenu::WorldCollisionActive()&&TrackedGameplayAllowed();
}
static bool Context(){
    if(contextFrame==G->frame_no)return contextValid;
    contextFrame=G->frame_no;contextValid=false;
    if(Allowed()&&Initialize())contextValid=WorldCollisionNative::Read(native,game,physics);
    if(!contextValid)for(auto& history:histories)history.Reset();
    return contextValid;
}
static bool Key(unsigned role,std::uintptr_t geometry,const EquipmentSnapshot& snapshot,WorldCollisionRig::Identity& key){
    const unsigned device=role==0?sChargerInputLeftIndex:sHealingInputRightIndex;
    if(!(role==0?snapshot.leftValid:snapshot.rightValid)||device==~0u)return false;
    key.scene=reinterpret_cast<std::uintptr_t>(native.scene.object);key.controller=reinterpret_cast<std::uintptr_t>(native.controller);
    key.geometry=geometry;key.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    key.epoch=snapshot.body.epoch;key.recenter=snapshot.recenter;key.device=device;key.scale=GetTrackingWorldScale();
    return key.generation&&key.epoch&&std::isfinite(key.scale)&&key.scale>0;
}
#if defined(METRO_PHYSICAL_THROWABLES)
struct LooseHandContacts {
    struct Entry {
        const void* shape=nullptr;
        const void* actor=nullptr;
        WorldCollisionQuery::Box bounds;
        WorldCollisionQuery::Transform pose;
        bool loose=false;
    };
    Entry entries[8];
    unsigned count=0, touched=0, casts=0;
    static bool Collect(void* context,const void* reference,const void* shape,const void* actor){
        auto& cache=*static_cast<LooseHandContacts*>(context);
        unsigned i=0;
        for(;i<cache.count;++i)if(cache.entries[i].shape==shape)break;
        if(i==cache.count){
            if(i==ARRAYSIZE(cache.entries))return false;
            auto& entry=cache.entries[cache.count++];
            entry.shape=shape;entry.actor=actor;
            entry.loose=ImmersivePickup::LooseProp::ContactBox(reference,actor,entry.bounds,entry.pose);
        }
        if(cache.entries[i].loose&&!(cache.touched&(1u<<i))){cache.touched|=1u<<i;++cache.casts;}
        return cache.entries[i].loose;
    }
    bool Query(const WorldCollisionQuery::Transform& outer,const Affine& coreFromOuter,const Proxy& core,
        Vec direction,float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked){
        const float t[]={outer.p.x,outer.p.y,outer.p.z};
        const auto& q=outer.q;
        const auto pose=NativePose(Product(HandFingerPose::Transform({q[0],q[1],q[2],q[3]},t),coreFromOuter));
        const unsigned short flags=0x287;
        for(unsigned i=0;i<count;++i)if(touched&(1u<<i)){
            const auto& entry=entries[i];WorldCollisionQuery::Hit candidate;
            if(!staticGeometry.sweep(&direction,distance,&core.geometry,&pose,&entry.bounds,&entry.pose,
                &candidate,&flags,inflation))continue;
            // Return the original actor so grabbing, contact haptics and
            // pushing use the same physical object as before.
            candidate.actor=const_cast<void*>(entry.actor);
            candidate.shape=const_cast<void*>(entry.shape);
            if(candidate.distance>distance+.001f||!WorldStaticContact::Select(candidate,hit,blocked))return false;
        }
        return true;
    }
};
#endif
static bool Solve(unsigned role,const WorldCollisionRig::Identity& key,const Affine& desired,
    const Proxy* proxies,unsigned count,const Affine& worldFromHead,bool knifeRig=false,const Proxy* core=nullptr){
    auto& history=histories[role];
    if(history.valid&&history.frame==G->frame_no&&history.identity==key)return true;
    const bool continuous=history.valid&&G->frame_no-history.frame==1&&history.identity==key;
    WorldContact::Limits limits;limits.skin=.002f*key.scale;limits.maximumRecovery=1.5f*key.scale;
    limits.freeHandSliding=role<2&&count==1;
    WorldStaticContact::Bounds region;float reach=0;
    for(unsigned i=0;i<count;++i)reach=(std::max)(reach,proxies[i].Reach());
    region.Include(Position(desired),reach+limits.maximumRecovery);
    if(history.valid&&history.identity==key)region.Include(Position(history.pose),reach+limits.maximumRecovery);
    roleRegions[role]=region;roleRegionFrames[role]=G->frame_no;
    for(unsigned other=0;other<3;++other){const auto& h=histories[other];const auto& k=h.identity;
        if(other!=role&&h.valid&&G->frame_no-roleRegionFrames[other]<=1
            &&k.scene==key.scene&&k.controller==key.controller&&k.generation==key.generation
            &&k.epoch==key.epoch&&k.recenter==key.recenter&&k.scale==key.scale&&roleRegions[other].valid){
            region.Include(roleRegions[other].low);region.Include(roleRegions[other].high);
        }
    }
    // Spatial/resource locks must never nest inside the PhysX scene read lock.
    // A missing/overflowed supplementary cache must not disable the native
    // collision path that already protects walls, dynamic props and characters.
    // Depository also submits static surfaces through the supplementary scene
    // cache. Omitting only its baked PhysX mesh leaves the same gun-turn stall
    // in this second path. Movable props still use the native scene query.
    const bool skipStaticGeometry=role==2&&native.filter.ignoredGunLevelGeometry;
    const bool haveStaticGeometry=!skipStaticGeometry&&staticGeometry.GatherGuarded(native,G->frame_no,region,key.scale);
    native.filter.knifeRig=knifeRig;
    native.filter.gunRig=role==2;
#if defined(METRO_PHYSICAL_THROWABLES)
    native.filter.ignoredActor=role<2?ImmersivePickup::LooseProp::handActors[role].load(std::memory_order_acquire):nullptr;
#endif
#if defined(METRO_WEAPON_HOLSTER) || defined(METRO_PHYSICAL_THROWABLES)
    native.filter.manipulation=role<2?+[](const void* reference,unsigned hand){
#if defined(METRO_PHYSICAL_THROWABLES)
        if(ImmersivePickupCollision(reference,hand))return true;
#endif
#if defined(METRO_WEAPON_HOLSTER)
        return MountedTurretCollision(reference,hand);
#else
        return false;
#endif
    }:nullptr;
    native.filter.manipulationRole=role;
#endif
#if defined(METRO_PHYSICAL_THROWABLES)
    ImmersivePickup::ContainerCollisionExclusions containerExclusions;
    LooseHandContacts looseContacts;
    Affine coreFromOuter,outerInverse;
    if(core&&role<2&&count==1&&staticGeometry.sweep&&ImmersivePickup::loosePropsInReach.load(std::memory_order_relaxed)
        &&!native.filter.ignoredActor&&NativeVisualReplay::MountInverse(proxies[0].local.m,outerInverse.m)){
        coreFromOuter=Product(outerInverse,core->local);
        native.filter.propContacts=&looseContacts;
        native.filter.refineProp=LooseHandContacts::Collect;
    }
    if(ImmersivePickup::api.image){
        containerExclusions.handRig=role<2;
        native.filter.containerExclusions=&containerExclusions;
        native.filter.ignoreRigContainer=ImmersivePickup::ContainerCollisionExclusions::Ignores;
    }
#endif
    unsigned queries=0;
    auto oracle=[&](const WorldCollisionQuery::Transform& pose,const Proxy& proxy,Vec direction,float distance,float inflation,
        WorldCollisionQuery::Hit& hit,bool& blocked){
        native.filter.blade=proxy.blade;
        if(queries==limits.queries)return WorldCollisionQuery::Answer(false,false,0,true);
        const auto cast=[&](const auto& shape){
#if defined(METRO_PHYSICAL_THROWABLES)
            looseContacts.touched=looseContacts.casts=0;
#endif
            auto sceneAnswer=WorldCollisionQuery::Query(native.scene,native.filter,shape,pose,direction,
                distance,inflation,hit,blocked,limits.queries-queries);
            queries+=sceneAnswer.cost;
#if defined(METRO_PHYSICAL_THROWABLES)
            if(sceneAnswer&&looseContacts.touched){
                const unsigned effort=looseContacts.casts;
                if(effort>limits.queries-queries)return WorldCollisionQuery::Answer(false,false,sceneAnswer.cost,true);
                queries+=effort;
                sceneAnswer.cost+=effort;
                if(!looseContacts.Query(pose,coreFromOuter,*core,direction,distance,inflation,hit,blocked))
                    return WorldCollisionQuery::Answer(false,false,sceneAnswer.cost);
            }
#endif
            if(!sceneAnswer||!haveStaticGeometry)return sceneAnswer;
            auto answer=staticGeometry.Query(pose,shape,direction,distance,inflation,hit,blocked,queries,limits.queries);
            answer.cost+=sceneAnswer.cost;return answer;
        };
        return proxy.useBox?cast(proxy.box):cast(proxy.geometry);
    };
    auto run=[&](){return history.Solve(G->frame_no,key,desired,proxies,count,oracle,limits);};
    WorldCollisionMesh::Scope meshScope;
    const bool solved=WorldCollisionNative::Locked(native,run);
    native.filter.ignoredActor=nullptr;
    native.filter.containerExclusions=nullptr;
    native.filter.ignoreRigContainer=nullptr;
    native.filter.refineProp=nullptr;
    native.filter.propContacts=nullptr;
    if(!solved){history.Reset();return false;}
    if(history.changed&&!WorldCollisionRig::HeadCorrection(worldFromHead,history.correction,headCorrections[role])){
        history.Reset();return false;
    }
    const auto now=GetTickCount64();
    const auto requested=Position(desired);
    const auto elapsed=now-history.requestedAt;
    if(!continuous)history.contactCue={};
    const float speed=continuous&&elapsed>0&&elapsed<=80
        ?-Dot(Sub(requested,history.requestedPosition),history.impactNormal)*1000.f/(elapsed*key.scale):0.f;
    const unsigned hand=role==0?0u:1u;
    QueueHandHaptic(hand,history.contactCue.Observe(hand,now,history.contact,speed));
#if defined(METRO_PHYSICAL_THROWABLES)
    if(role<2&&history.impactActor&&speed>.12f&&speed<10.f){
        const auto inward=Mul(history.impactNormal,-speed*key.scale);
        const auto handVelocity=Mul(Sub(requested,history.requestedPosition),1000.f/elapsed);
        const auto tangent=Sub(handVelocity,inward);
        ImmersivePickup::LooseProp::ObservePush(role,G->frame_no,history.impactActor,Add(inward,Mul(tangent,.65f)));
    }
#endif
    history.requestedPosition=requested;
    history.requestedAt=now;
    return true;
}
static void Weapon(float affine[12],const float palm[12],unsigned long long generation,const float* handBounds,
    bool separateHandMirror){
    if(!VRMenu::WorldCollisionActive()){
#if defined(METRO_MANUAL_RELOAD)
        if(VRMenu::ManualReloadActive()&&TrackedGameplayAllowed()){
            // Keep the current HUD and its attachments available to reloads.
            // The cached weapon-affine update already limits this to live poses.
            AcquireSRWLockExclusive(&lock);
            WorldCollisionNative::Context weaponContext;
            static const auto* image=reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
            const auto* hud=static_cast<const BYTE*>(WeaponLocomotionNative::cache[1].hud);
            Vec unusedMinimum,unusedMaximum;
            if(!hud||!LoadCatalogue()||!WorldCollisionNative::ReadWeaponContext(weaponContext,image)
                ||!WorldCollisionNative::BindGun(weaponContext,catalogue,hud,nullptr,gun,unusedMinimum,unusedMaximum))
                gun.identity=0;
            ReleaseSRWLockExclusive(&lock);
        }
#endif
        return;
    }
    if(!Allowed())return;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return;
    AcquireSRWLockExclusive(&lock);
    if(Context()){
        const unsigned role=2;auto& history=histories[role];
        if(!history.valid||history.frame!=G->frame_no){
            Affine view,inverse,nativeView,head,root,worldFromHead;Vec minimum,maximum;
            memcpy(view.m,G->vrCachedView3x4,48);memcpy(head.m,affine,48);
            const bool reflected=VRMenu::LeftHandedActive()&&NativeVisualReplay::ReversesWinding(affine);
            const Vec anchor={palm[3],palm[7],palm[11]};
            const auto* hud=static_cast<const BYTE*>(WeaponLocomotionNative::cache[1].hud);
            WorldCollisionRig::Identity key;Proxy proxy;
            if(generation&&NativeVisualReplay::MountInverse(G->vrViewCorrection3x4,inverse.m)
                &&WorldCollisionRig::WorldFromHeadChart(G->vrCachedView3x4,G->vrCachedViewEyeOffset,worldFromHead)){
                nativeView=Product(inverse,view);
                const float units=GetTrackingWorldScale()*sNativeWeaponAffineGunScale;
                const void* excludedAttachment=nullptr;const std::uint32_t* excludedBones=nullptr;
                const float* overrideSkin=nullptr;unsigned overrideBones=0;
                WorldCollisionNative::AttachmentSkin attachmentSkins[ManualReloadDuplet::BarrelAttachmentSlots];unsigned attachmentCount=0;
#if defined(METRO_MANUAL_RELOAD)
                std::uint32_t manualExcludedBones[4]={};
                float dupletSkin[37*12];if(GetLooseCollisionSkin(hud,dupletSkin,&overrideBones)||GetReloadMechanismCollisionSkin(hud,dupletSkin,37,&overrideBones))overrideSkin=dupletSkin;
                if(GetManualReloadGunCollision(hud,&excludedAttachment,manualExcludedBones))excludedBones=manualExcludedBones;
                attachmentCount=GetDupletBarrelCollisionSkins(hud,attachmentSkins,ARRAYSIZE(attachmentSkins));
#endif
                bool geometry=WorldCollisionNative::BindGun(native,catalogue,hud,&nativeView,gun,minimum,maximum,excludedAttachment,excludedBones,overrideSkin,overrideBones,attachmentSkins,attachmentCount);
                if(geometry&&handBounds){
                    // BindGun returns gun-local bounds. Convert the hand to
                    // that same scale before taking the union at the grip.
                    const auto& size=VRMenu::GetSettings();
                    const float ratio=size.handScale/sNativeWeaponAffineGunScale;
                    const auto fit=[ratio](float v,float centre){
                        return ratio==1.f?v:centre+(v-centre)*ratio;
                    };
                    const float handMinX=separateHandMirror?2.f*anchor.x-handBounds[3]:handBounds[0];
                    const float handMaxX=separateHandMirror?2.f*anchor.x-handBounds[0]:handBounds[3];
                    minimum={(std::min)(minimum.x,fit(handMinX,anchor.x)),(std::min)(minimum.y,fit(handBounds[1],anchor.y)),(std::min)(minimum.z,fit(handBounds[2],anchor.z))};
                    maximum={(std::max)(maximum.x,fit(handMaxX,anchor.x)),(std::max)(maximum.y,fit(handBounds[4],anchor.y)),(std::max)(maximum.z,fit(handBounds[5],anchor.z))};
                }
                const auto identity=gun.identity^(excludedAttachment?std::uintptr_t(0x6d61674d616e7561ull):0)
                    ^(separateHandMirror?std::uintptr_t(0x6f72696767756e73ull):0);
                if(geometry&&Key(role,identity,snapshot,key)
                    &&WorldCollisionRig::BoxBounds(minimum,maximum,anchor,units*meshScale,reflected,proxy)
                    &&WorldCollisionRig::Root(head,anchor,units,root,reflected))
                    Solve(role,key,Product(worldFromHead,root),&proxy,1,worldFromHead);
            }
        }
        if(history.valid&&history.frame==G->frame_no&&history.changed){
            Affine original;memcpy(original.m,affine,48);const auto constrained=Product(headCorrections[role],original);
            memcpy(affine,constrained.m,48);
        }
    }
    ReleaseSRWLockExclusive(&lock);
}
}
bool UseTrackedViewmodelWorldDepth(){
    using namespace WorldCollisionRuntime;
    if(!TrackedGameplayAllowed())return false;
    // Unconstrained tracked hands still need to be occluded by the scene.
    // This path requires no native physics context or contact queries.
    if(!VRMenu::WorldCollisionActive())return true;
    AcquireSRWLockExclusive(&lock);const bool enabled=Context();ReleaseSRWLockExclusive(&lock);
    return enabled;
}
void SetWorldCollisionWeaponScale(float scale){
    if(!std::isfinite(scale)||scale<=0)return;
    bool changed=false;
    AcquireSRWLockExclusive(&WorldCollisionRuntime::lock);
    if(WorldCollisionRuntime::meshScale!=scale){WorldCollisionRuntime::meshScale=scale;changed=true;
        WorldCollisionRuntime::histories[2].Reset();}
    ReleaseSRWLockExclusive(&WorldCollisionRuntime::lock);
    // Pose readers acquire the affine lock before the contact lock. Drop the
    // contact lock before invalidating that cache to preserve the lock order.
    if(changed){AcquireSRWLockExclusive(&sNativeWeaponAffineLock);sNativeWeaponAffineFrame=~0u;
        ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);}
}
static void ConstrainWorldWeaponAffine(float affine[12],const float palm[12],unsigned long long generation,
    const float* bounds,bool separateHandMirror){
    WorldCollisionRuntime::Weapon(affine,palm,generation,bounds,separateHandMirror);
}
static void ConstrainWorldWeaponPoint(float point[3]){
    using namespace WorldCollisionRuntime;
    if(!point||!Allowed())return;
    // Refresh through the shared affine cache before taking the contact lock.
    // A firing callback cannot consume an earlier frame's correction, and a
    // second consumer in this frame does not issue duplicate scene queries.
    float affine[12];EquipmentSnapshot snapshot;
    if(!GetControllerWeaponAffine(affine,1.f)||!GetEquipmentSnapshot(snapshot))return;
    AcquireSRWLockExclusive(&lock);
    WorldCollisionRig::Identity key;Vec value={point[0],point[1],point[2]};
    const auto identity=gun.identity
#if defined(METRO_WEAPON_HOLSTER)
        ^(UsesOriginalLeftHandWeaponOrientation()?std::uintptr_t(0x6f72696767756e73ull):0)
#endif
        ;
    if(Context()&&Key(2,identity,snapshot,key)&&histories[2].ContactPoint(G->frame_no,key,value)){
        point[0]=value.x;point[1]=value.y;point[2]=value.z;
    }
    ReleaseSRWLockExclusive(&lock);
}
static bool ReadWorldHandGeometry(unsigned family,bool left,const float* palette,unsigned floats,
    WorldContact::Vec& lo,WorldContact::Vec& hi,const WorldContact::Affine& parent,
    WeaponCollisionGeometry::Corners* corners=nullptr){
    if(family>=4||!palette||floats<16)return false;
    using namespace WorldCollisionRuntime;bool valid=false;
    AcquireSRWLockExclusive(&lock);
    if(Allowed()&&Initialize()){
        const auto* asset=handAssets[family][left?0:1];
        const std::uint32_t visible[]={~0u,~0u,~0u,~0u};
        valid=asset&&WeaponCollisionGeometry::Bounds(*asset,palette+4,(floats-4)/12,12,visible,
            parent,lo,hi,nullptr,corners);
    }
    ReleaseSRWLockExclusive(&lock);return valid;
}
bool GetWorldHandBounds(unsigned family,bool left,const float* palette,unsigned floats,const float nativeParent[12],float out[6]){
    if(!nativeParent||!out)return false;
    WorldContact::Vec lo,hi;WorldContact::Affine parent;
    memcpy(parent.m,nativeParent,sizeof(parent.m));
    if(!ReadWorldHandGeometry(family,left,palette,floats,lo,hi,parent))return false;
    const float bounds[]={lo.x,lo.y,lo.z,hi.x,hi.y,hi.z};
    memcpy(out,bounds,sizeof(bounds));
    return true;
}
bool GetWorldHandCollider(unsigned family,bool left,const float* palette,unsigned floats,WorldContact::Proxy& out,
    WorldContact::Proxy& gripCore){
    WorldContact::Vec lo,hi;
    WeaponCollisionGeometry::Corners corners;
    if(!ReadWorldHandGeometry(family,left,palette,floats,lo,hi,HandFingerPose::Identity(),&corners)
        ||!WorldContact::FitCapsule(corners.points,corners.count,lo,hi,out))return false;
    // A portable object can nestle between fingers. Use the same posed palm
    // and finger segments to measure the inner grip, instead of the capsule
    // that surrounds every corner and prevents the glove going through walls.
#if defined(METRO_PHYSICAL_THROWABLES)
    if(!ImmersivePickup::loosePropsInReach.load(std::memory_order_relaxed))return true;
    if(!(ImmersivePickup::looseContactHands.load(std::memory_order_relaxed)&(left?1u:2u)))return true;
    WorldStaticContact::Bounds centers;
    const unsigned joints=corners.count/8;
    for(unsigned i=0;i<joints;++i){
        const auto center=WorldContact::Mul(WorldContact::Add(corners.points[8*i],corners.points[8*i+7]),.5f);
        centers.Include(center);
        corners.points[i]=center;
    }
    if(centers.valid)WorldContact::FitCapsule(corners.points,joints,centers.low,centers.high,gripCore);
#endif
    return true;
}
bool ConstrainWorldHandInEyeChart(bool left,float parent[12],const WorldContact::Proxy& hand,
    const float reference[12],unsigned family,float outDelta[12],const WorldContact::Proxy& gripCore){
    using namespace WorldCollisionRuntime;
    if(!parent||!reference||!outDelta||family>=4||!Allowed()
        ||!hand.Valid()||!NativeVisualReplay::MountFinite(reference,12))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    const unsigned role=left?0:1;bool valid=false;
    bool magazine=false;float magazineAttachment[12]={},magazineBounds[12]={};std::uintptr_t magazineIdentity=0;
#if defined(METRO_MANUAL_RELOAD)
    magazine=left&&GetManualReloadHandCollision(magazineAttachment,magazineBounds,&magazineIdentity);
#endif
    AcquireSRWLockExclusive(&lock);
    if(Context()){
        auto& history=histories[role];Affine eyeFromModel;memcpy(eyeFromModel.m,parent,48);
        const bool reflected=VRMenu::LeftHandedActive()&&NativeVisualReplay::ReversesWinding(parent);
        const float scale=std::sqrt(parent[0]*parent[0]+parent[4]*parent[4]+parent[8]*parent[8]);
        const Vec anchor={reference[3],reference[7],reference[11]};
        Affine worldFromEye,root;WorldCollisionRig::Identity key;Proxy proxies[3]={hand};unsigned count=1;
        auto& proxy=proxies[0];
        auto registerProxy=[&](Proxy& part){
            const auto center=Mul(Sub(Position(part.local),anchor),scale);
            part.local.m[3]=center.x;part.local.m[7]=center.y;part.local.m[11]=center.z;
            part.geometry.radius*=scale;part.geometry.halfHeight*=scale;
            if(reflected)WorldCollisionRig::ReflectProxy(part);
        };
        registerProxy(proxy);
        Proxy core=gripCore;
        registerProxy(core);
        bool reverse=false;const bool knife=GetMeleeHoldingProfile(left,&reverse);
        if(NativeVisualReplay::MountInverse(G->vrCachedView3x4,worldFromEye.m)
            &&WorldCollisionRig::Root(eyeFromModel,anchor,scale,root,reflected)
            &&Key(role,(magazine?magazineIdentity:1+family+unsigned(knife)*4+unsigned(reverse)*8)
                ^(reflected?std::uintptr_t(0x4d4952524f524544ull):0),snapshot,key)
            &&proxy.Valid()){
            bool geometry=true;
            if(knife){
                float grip[12];MeleeKnifeGeometry::ReferenceFromItem(role,grip,reverse);
                Affine item;NativeVisualReplay::MountMultiply(reference,grip,item.m);
                for(unsigned r=0;r<3;++r)item.m[r*4+3]=(item.m[r*4+3]-reference[r*4+3])*scale;
                for(unsigned part=0;part<2&&geometry;++part){const auto* b=MeleeKnifeGeometry::CollisionBounds(part!=0);
                    auto& p=proxies[1+part];geometry=FromBounds(Mul({b[0],b[1],b[2]},scale),Mul({b[3],b[4],b[5]},scale),p);
                    p.local=Product(item,p.local);p.blade=part!=0;
                    if(reflected)WorldCollisionRig::ReflectProxy(p);
                }
                count=3;
            }
            if(magazine){
                if(knife)geometry=false;
                Affine item;NativeVisualReplay::MountMultiply(reference,magazineAttachment,item.m);
                const float itemScale=std::sqrt(item.m[0]*item.m[0]+item.m[4]*item.m[4]+item.m[8]*item.m[8]);
                if(!std::isfinite(itemScale)||itemScale<.25f||itemScale>4)geometry=false;
                if(geometry)for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)item.m[r*4+c]/=itemScale;
                for(unsigned r=0;r<3;++r)item.m[r*4+3]=(item.m[r*4+3]-reference[r*4+3])*scale;
                for(unsigned part=0;part<2&&geometry;++part){const auto* b=magazineBounds+part*6;auto& p=proxies[1+part];
                    geometry=FromBounds(Mul({b[0],b[1],b[2]},scale*itemScale),Mul({b[3],b[4],b[5]},scale*itemScale),p);p.local=Product(item,p.local);
                    if(reflected)WorldCollisionRig::ReflectProxy(p);
                }count=3;
            }
            if(!geometry){history.Reset();}
            else valid=Solve(role,key,Product(worldFromEye,root),proxies,count,worldFromEye,knife,
                count==1&&core.Valid()?&core:nullptr);
            if(valid){
                if(requestedFrames[role]!=G->frame_no){requestedEyeParents[role]=eyeFromModel;requestedFrames[role]=G->frame_no;}
                const auto delta=history.changed?headCorrections[role]:HandFingerPose::Identity();
                memcpy(outDelta,delta.m,48);
                if(history.changed){const auto solved=Product(delta,eyeFromModel);memcpy(parent,solved.m,48);}
            }
        }
    }
    const bool moved=valid&&histories[role].changed;
    ReleaseSRWLockExclusive(&lock);return moved;
}
static bool WorldHandTrackingEyeParent(bool right,const EquipmentSnapshot& snapshot,float out[12]){
    if(!VRMenu::WorldCollisionActive())return false;
    using namespace WorldCollisionRuntime;const unsigned role=right?1:0;bool valid=false;
    AcquireSRWLockShared(&lock);const auto& history=histories[role];
    if(requestedFrames[role]==snapshot.frame&&history.valid&&history.changed&&history.frame==snapshot.frame
        &&history.identity.epoch==snapshot.body.epoch&&history.identity.recenter==snapshot.recenter
        &&history.identity.device==(right?sHealingInputRightIndex:sChargerInputLeftIndex)
        &&history.identity.generation==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0))){
        memcpy(out,requestedEyeParents[role].m,48);valid=true;
    }
    ReleaseSRWLockShared(&lock);return valid;
}

// Render-thread only. Both eyes share one query and the matching view.
// Movement sweeps have different origins and cannot supply reticle depth.
// A miss, stale pose or unsupported scene retains the directional fallback.
bool GetTrackedSurface(float head[3]) {
    using namespace WorldCollisionRuntime;
    static unsigned frame=~0u;
    static bool found=false;
    static float point[3];
    if(frame==G->frame_no) {
        if(found)memcpy(head,point,sizeof(point));
        return found;
    }
    frame=G->frame_no;
    found=false;
    if(!TrackedGameplayAllowed() || IsNativePrimaryEmptyForFreeHand()
        || MountedTurretControllerHandsActive())return false;
    HipReference ref;
    ref.sighted=IsAiming();
    float axis[3];
    if(!BuildVRWorldBarrelDirection(axis,&ref)||(!ref.sighted&&!ref.valid))return false;
    AcquireSRWLockShared(&sNativeWeaponAffineLock);
    const auto view=sTrackedView;
    ReleaseSRWLockShared(&sNativeWeaponAffineLock);
    float inverse[12];
    if(!view.Current(frame)||!NativeVisualReplay::MountInverse(view.matrix,inverse))return false;
    const float center[]={-view.eye[0],-view.eye[1],-view.eye[2]};
    float start[4]={};
    TrackedLaserOrigin::Point(inverse,center,start);
    if(ref.valid&&!TrackedLaserOrigin::AlignReference(ref,axis,start,true))return false;
    WorldCollisionNative::Context source{};
    AcquireSRWLockShared(&lock);
    const bool available=contextFrame==frame&&contextValid;
    if(available)source=native;
    ReleaseSRWLockShared(&lock);
    static const auto* image=reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
    static const auto* px=reinterpret_cast<const BYTE*>(GetModuleHandleA("PhysX3_x64.dll"));
    if(!px||(!available&&!WorldCollisionNative::Read(source,image,px)))return false;
    const auto cast=reinterpret_cast<WorldCollisionQuery::Raycast>(const_cast<BYTE*>(px)+0x76170);
    float depth=0;
    if(!WorldCollisionQuery::FirstSurface(source.scene,cast,source.filter,
        {start[0],start[1],start[2]}, {axis[0],axis[1],axis[2]},1000.f,depth))return false;
    for(unsigned i=0;i<3;++i)start[i]+=axis[i]*depth;
    TrackedLaserOrigin::Point(view.matrix,start,point);
    for(unsigned i=0;i<3;++i)point[i]+=view.eye[i];
    if(!NativeVisualReplay::MountFinite(point,3)||point[2]<0.001f)return false;
    memcpy(head,point,sizeof(point));
    found=true;
    return true;
}
