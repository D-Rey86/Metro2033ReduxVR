#include "WorldCollisionMesh.inl"
namespace WorldCollisionRuntime {
using namespace WorldContact;
static SRWLOCK lock=SRWLOCK_INIT;
static WeaponCollisionGeometry::Catalogue catalogue;
static WorldCollisionNative::GunBinding gun;
static WorldCollisionNative::Context native;
static WorldStaticNative::Cache staticGeometry;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
static NextGenStaticNative::Cache nextGenStaticGeometry;
#endif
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


static bool Initialize(){
    if(attempted)return ready;attempted=true;
    game=reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
    physics=reinterpret_cast<const BYTE*>(GetModuleHandleA("PhysX3_x64.dll"));
    if(!game||!physics)return false;
    HMODULE module=nullptr;char path[MAX_PATH]={};
    if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&Initialize),&module))return false;
    const DWORD length=GetModuleFileNameA(module,path,sizeof(path));
    if(!length||length>=sizeof(path))return false;
    char* slash=strrchr(path,'\\');if(!slash)slash=strrchr(path,'/');if(!slash)return false;
    slash[1]=0;if(strcat_s(path,"weapon_collision_shapes.bin"))return false;
    FILE* file=nullptr;fopen_s(&file,path,"rb");if(!file)return false;
    if(fseek(file,0,SEEK_END)){fclose(file);return false;}
    const long size=ftell(file);if(size<24||size>4*1024*1024){fclose(file);return false;}
    rewind(file);std::vector<unsigned char> bytes(size);
    const bool read=fread(bytes.data(),1,bytes.size(),file)==bytes.size();fclose(file);
    ready=read&&catalogue.Decode(bytes.data(),bytes.size());
    if(ready){const char* families[]={"normal","armory","late","opening"};char name[80];
        for(unsigned family=0;family<4;++family)for(unsigned side=0;side<2;++side){
            sprintf_s(name,"collision/hand/%s/%u",families[family],side);handAssets[family][side]=catalogue.Find(name);
            if(!handAssets[family][side])ready=false;
        }
    }
    if(ready)ready=WorldCollisionMesh::Install();
    LogInfo("VRPose world contact: geometry ready=%u assets=%u\n",ready?1u:0u,catalogue.Count());return ready;
}
static bool Allowed(){
    return G->vrCachedViewValid&&G->vrStereoParamsValid&&IsGameplayModeActive()
        &&!IsNativeMainMenuCached()&&!VRMenu::GetSettings().gamepadMode
        &&!VRMenu::GetSettings().leftHandedMode&&!ScriptedHandPerformanceActive()
        &&!IsChargerVisualActive()&&!IsJournalPresented();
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
static bool Solve(unsigned role,const WorldCollisionRig::Identity& key,const Affine& desired,
    const Proxy* proxies,unsigned count,const Affine& worldFromHead){
    auto& history=histories[role];
    if(history.valid&&history.frame==G->frame_no&&history.identity==key)return true;
    WorldContact::Limits limits;limits.skin=.002f*key.scale;limits.maximumRecovery=1.5f*key.scale;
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
    const bool haveStaticGeometry=
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        native.nextGen?nextGenStaticGeometry.GatherGuarded(native,G->frame_no,region,key.scale):
#endif
        staticGeometry.GatherGuarded(native,G->frame_no,region,key.scale);
    native.filter.knifeRig=role<2&&count==3;
    unsigned queries=0;
    auto oracle=[&](const WorldCollisionQuery::Transform& pose,const Proxy& proxy,Vec direction,float distance,float inflation,
        WorldCollisionQuery::Hit& hit,bool& blocked){
        native.filter.blade=proxy.blade;
        if(queries==limits.queries)return WorldCollisionQuery::Answer(false,false,0,true);
        const auto sceneAnswer=
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
            native.nextGen?WorldCollisionMesh::QueryNextGen(native.scene,native.filter,proxy.geometry,pose,direction,distance,inflation,hit,blocked,limits.queries-queries):
#endif
            WorldCollisionQuery::Query(native.scene,native.filter,proxy.geometry,pose,direction,distance,inflation,hit,blocked,limits.queries-queries);
        queries+=sceneAnswer.cost;
        if(!sceneAnswer||!haveStaticGeometry)return sceneAnswer;
        auto answer=
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
            native.nextGen?nextGenStaticGeometry.Query(pose,proxy.geometry,direction,distance,inflation,hit,blocked,queries,limits.queries):
#endif
            staticGeometry.Query(pose,proxy.geometry,direction,distance,inflation,hit,blocked,queries,limits.queries);
        answer.cost+=sceneAnswer.cost;return answer;
    };
    auto run=[&](){return history.Solve(G->frame_no,key,desired,proxies,count,oracle,limits);};
    WorldCollisionMesh::Scope meshScope;
    if(!WorldCollisionNative::Locked(native,run)){history.Reset();return false;}
    if(history.changed&&!WorldCollisionRig::HeadCorrection(worldFromHead,history.correction,headCorrections[role])){
        history.Reset();return false;
    }
    return true;
}
static void Weapon(float affine[12],const float palm[12],unsigned long long generation,const float* handBounds){
    if(!Allowed())return;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return;
    AcquireSRWLockExclusive(&lock);
    if(Context()){
        const unsigned role=2;auto& history=histories[role];
        if(!history.valid||history.frame!=G->frame_no){
            Affine view,inverse,nativeView,head,root,worldFromHead;Vec minimum,maximum;
            memcpy(view.m,G->vrCachedView3x4,48);memcpy(head.m,affine,48);
            const Vec anchor={palm[3],palm[7],palm[11]};
            const auto* hud=static_cast<const BYTE*>(WeaponLocomotionNative::cache[1].hud);
            WorldCollisionRig::Identity key;Proxy proxy;
            if(generation&&NativeVisualReplay::MountInverse(G->vrViewCorrection3x4,inverse.m)
                &&WorldCollisionRig::WorldFromHeadChart(G->vrCachedView3x4,G->vrEyeOffsetView[0],worldFromHead)){
                nativeView=Product(inverse,view);
                const float units=GetTrackingWorldScale();
                bool geometry=WorldCollisionNative::GunBounds(native,catalogue,hud,nativeView,gun,minimum,maximum);
                if(geometry&&handBounds){
                    minimum={(std::min)(minimum.x,handBounds[0]),(std::min)(minimum.y,handBounds[1]),(std::min)(minimum.z,handBounds[2])};
                    maximum={(std::max)(maximum.x,handBounds[3]),(std::max)(maximum.y,handBounds[4]),(std::max)(maximum.z,handBounds[5])};
                }
                if(geometry&&Key(role,gun.identity,snapshot,key)
                    &&FromBounds(Mul(Sub(minimum,anchor),units*meshScale),Mul(Sub(maximum,anchor),units*meshScale),proxy)
                    &&WorldCollisionRig::Root(head,anchor,units,root))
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
bool IsWorldCollisionEnabled(){
    using namespace WorldCollisionRuntime;
    if(!Allowed())return false;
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
static void ConstrainWorldWeaponAffine(float affine[12],const float palm[12],unsigned long long generation,const float* bounds){
    WorldCollisionRuntime::Weapon(affine,palm,generation,bounds);
}
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
void ConstrainNextGenWorldWeapon(float affine[12],const float palm[12],uint64_t generation,const float bounds[6]){
    if(NativeGameBuild::ExperimentalNextGen()&&affine&&palm&&bounds)
        WorldCollisionRuntime::Weapon(affine,palm,generation,bounds);
}
bool GetNextGenWorldWeaponContact(unsigned frame,uint64_t cameraEpoch,float out[12],const void** weaponReference){
    using namespace WorldCollisionRuntime;
    if(!out||!weaponReference||!NativeGameBuild::ExperimentalNextGen()||frame!=G->frame_no
        ||!cameraEpoch||cameraEpoch!=uint64_t(CameraCreditAdapter::Epoch()))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    bool valid=false;AcquireSRWLockShared(&lock);
    const auto& history=histories[2];WorldCollisionRig::Identity key;
    if(contextFrame==frame&&contextValid&&native.nextGen&&gun.weaponReference
        &&history.valid&&history.changed&&history.frame==frame
        &&Key(2,gun.identity,snapshot,key)&&history.identity==key){
        memcpy(out,history.correction.m,48);*weaponReference=gun.weaponReference;valid=true;
    }
    ReleaseSRWLockShared(&lock);return valid;
}
bool GetNextGenWorldHandBounds(unsigned family,const float* rows,unsigned bones,const float parent[12],float out[6]){
    using namespace WorldCollisionRuntime;
    if(!NativeGameBuild::ExperimentalNextGen()||family>=4||!rows||!bones||bones>128||!parent||!out)return false;
    Affine transform;memcpy(transform.m,parent,48);if(!HandFingerPose::Finite(transform))return false;
    bool valid=false;AcquireSRWLockExclusive(&lock);
    __try {if(Allowed()&&Initialize()){
        const auto* asset=handAssets[family][1];Vec lo,hi;const std::uint32_t visible[]={~0u,~0u,~0u,~0u};
        if(asset&&WeaponCollisionGeometry::Bounds(*asset,rows,bones,12,visible,transform,lo,hi)){
            const float bounds[]={lo.x,lo.y,lo.z,hi.x,hi.y,hi.z};memcpy(out,bounds,sizeof(bounds));valid=true;
        }
    }}__finally {ReleaseSRWLockExclusive(&lock);}
    return valid;
}
#endif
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
    if(Context()&&Key(2,gun.identity,snapshot,key)&&histories[2].ContactPoint(G->frame_no,key,value)){
        point[0]=value.x;point[1]=value.y;point[2]=value.z;
    }
    ReleaseSRWLockExclusive(&lock);
}
bool GetWorldHandBounds(unsigned family,bool left,const float* palette,unsigned floats,float out[6]){
    if(family>=4||!palette||floats<16||!out)return false;
    using namespace WorldCollisionRuntime;bool valid=false;
    AcquireSRWLockExclusive(&lock);
    if(Allowed()&&Initialize()){
        const auto* asset=handAssets[family][left?0:1];Vec lo,hi;
        const std::uint32_t visible[]={~0u,~0u,~0u,~0u};
        if(asset&&WeaponCollisionGeometry::Bounds(*asset,palette+4,(floats-4)/12,12,visible,
            HandFingerPose::Identity(),lo,hi)){
            const float bounds[]={lo.x,lo.y,lo.z,hi.x,hi.y,hi.z};memcpy(out,bounds,sizeof(bounds));valid=true;
        }
    }
    ReleaseSRWLockExclusive(&lock);return valid;
}
bool ConstrainWorldHandInEyeChart(bool left,float parent[12],const float bounds[6],const float reference[12],unsigned family,float outDelta[12]){
    using namespace WorldCollisionRuntime;
    if(!parent||!bounds||!reference||!outDelta||family>=4||!Allowed()
        ||!NativeVisualReplay::MountFinite(bounds,6)||!NativeVisualReplay::MountFinite(reference,12))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    const unsigned role=left?0:1;bool valid=false;
    AcquireSRWLockExclusive(&lock);
    if(Context()){
        auto& history=histories[role];Affine eyeFromModel;memcpy(eyeFromModel.m,parent,48);
        const float scale=std::sqrt(parent[0]*parent[0]+parent[4]*parent[4]+parent[8]*parent[8]);
        const Vec anchor={reference[3],reference[7],reference[11]};
        Affine worldFromEye,root;WorldCollisionRig::Identity key;Proxy proxies[3];unsigned count=1;
        const bool knife=GetMeleeHoldingProfile(left);
        if(NativeVisualReplay::MountInverse(G->vrCachedView3x4,worldFromEye.m)
            &&WorldCollisionRig::Root(eyeFromModel,anchor,scale,root)
            &&Key(role,1+family+unsigned(knife)*4,snapshot,key)
            &&FromBounds(Mul(Sub({bounds[0],bounds[1],bounds[2]},anchor),scale),
                Mul(Sub({bounds[3],bounds[4],bounds[5]},anchor),scale),proxies[0])){
            bool geometry=true;
            if(knife){
                float grip[12];MeleeKnifeGeometry::ReferenceFromItem(role,grip);
                Affine item;NativeVisualReplay::MountMultiply(reference,grip,item.m);
                for(unsigned r=0;r<3;++r)item.m[r*4+3]=(item.m[r*4+3]-reference[r*4+3])*scale;
                for(unsigned part=0;part<2&&geometry;++part){const auto* b=MeleeKnifeGeometry::CollisionBounds(part!=0);
                    auto& p=proxies[1+part];geometry=FromBounds(Mul({b[0],b[1],b[2]},scale),Mul({b[3],b[4],b[5]},scale),p);
                    p.local=Product(item,p.local);p.blade=part!=0;
                }
                count=3;
            }
            if(!geometry){history.Reset();}
            else valid=Solve(role,key,Product(worldFromEye,root),proxies,count,worldFromEye);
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
