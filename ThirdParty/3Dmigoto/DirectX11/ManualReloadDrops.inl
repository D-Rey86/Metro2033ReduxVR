#include "ReloadDropQuery.h"
#include "ReloadDropWorld.h"
namespace ManualReloadDropsRuntime {
using namespace ReloadMagazineDrop;
namespace Api=ReloadPhysics331;namespace Solver=ReloadPhysicsSession;
static SRWLOCK lock=SRWLOCK_INIT;
struct Entry {Body body;Solver::Actor actor;ReloadMagazineAppearance::Snapshot appearance;};
static std::vector<Entry> drops;
static WorldStaticNative::Cache staticGeometry;
static ReloadDropWorld::Cache copiedWorld;
static Solver::Session solver;static bool worldActive=false;
static void* cosmeticMaterial=nullptr;
static const void* scene=nullptr;static const void* player=nullptr;
static unsigned updatedFrame=~0u;static std::uint64_t lastTime=0;static float remainder=0;
static WorldCollisionNative::Context dropContext;
static unsigned nativeFrame=~0u;static bool nativeValid=false;
static HMODULE originalCore=nullptr,privateCore=nullptr;
static bool libraryAttempted=false,libraryReady=false,shuttingDown=false;
static volatile LONG readyPublished=0;
static volatile LONG64 engineLifetime=1;
static volatile PVOID trackedScene=nullptr;
static SRWLOCK lifetimeLock=SRWLOCK_INIT;
static unsigned lifetimeFrame=~0u;static std::uintptr_t lifetimePlayer=0;static const void* lifetimeController=nullptr;
using ReleasePhysics=void(*)(void*);static ReleasePhysics originalRelease=nullptr;
static ReleasePhysics originalSceneRelease=nullptr;
static void Clear(){
    if(worldActive){solver.Close();worldActive=false;}
    if(!copiedWorld.bindings.empty()||!copiedWorld.materials.empty())copiedWorld.Reset();
    if(staticGeometry.scene)staticGeometry.Reset();
    cosmeticMaterial=nullptr;lastTime=0;remainder=0;
}
static std::uint64_t FrameMicroseconds(){
    // Reuse the once-per-input-frame QPC publication used by body equipment.
    static const LONGLONG frequency=[](){LARGE_INTEGER value={};QueryPerformanceFrequency(&value);return value.QuadPart;}();
    static unsigned frame=~0u;static std::uint64_t cached=0;
    if(frame!=G->frame_no){LONGLONG tick=0;AcquireSRWLockShared(&sEquipmentLock);tick=sEquipmentTick;ReleaseSRWLockShared(&sEquipmentLock);
        cached=frequency>0&&tick>0?std::uint64_t(double(tick)*1000000./double(frequency)):0;frame=G->frame_no;}
    return cached;
}
static void Shutdown(){AcquireSRWLockExclusive(&lock);shuttingDown=true;InterlockedExchange(&readyPublished,0);Clear();drops.clear();ReleaseSRWLockExclusive(&lock);}
static void HookSceneRelease(void* value){
    if(InterlockedCompareExchangePointer(&trackedScene,nullptr,value)==value)InterlockedIncrement64(&engineLifetime);
    originalSceneRelease(value);
}
static void HookRelease(void* physics){
    if(*reinterpret_cast<const unsigned*>(reinterpret_cast<const BYTE*>(originalCore)+0x2a3880)==1)Shutdown();
    originalRelease(physics);
}
static bool SameFile(const wchar_t* a,const wchar_t* b){
    HANDLE first=CreateFileW(a,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    HANDLE second=CreateFileW(b,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if(first==INVALID_HANDLE_VALUE||second==INVALID_HANDLE_VALUE){if(first!=INVALID_HANDLE_VALUE)CloseHandle(first);if(second!=INVALID_HANDLE_VALUE)CloseHandle(second);return false;}
    bool same=true;BYTE x[4096],y[4096];DWORD nx=0,ny=0;
    do {if(!ReadFile(first,x,sizeof(x),&nx,nullptr)||!ReadFile(second,y,sizeof(y),&ny,nullptr)||nx!=ny||memcmp(x,y,nx)){same=false;break;}}while(nx);
    CloseHandle(first);CloseHandle(second);return same;
}
static void WarmUnlocked(){
    if(libraryAttempted||shuttingDown)return;
    originalCore=GetModuleHandleW(L"PhysX3_x64.dll");if(!originalCore)return;
    using Get=void*(*)();const auto get=reinterpret_cast<Get>(GetProcAddress(originalCore,"PxGetPhysics"));
    const auto base=reinterpret_cast<const BYTE*>(originalCore);if(reinterpret_cast<const void*>(get)!=base+0x57b20)return;
    const auto physics=get();if(!physics)return;libraryAttempted=true;
    if(Api::V(physics)[1]!=base+0x58250||Api::V(physics)[2]!=base+0x58d90||Api::V(physics)[7]!=base+0x58d80)return;
    wchar_t source[MAX_PATH],target[MAX_PATH];
    if(!GetModuleFileNameW(originalCore,source,MAX_PATH)||!GetModuleFileNameW(nullptr,target,MAX_PATH))return;
    auto slash=wcsrchr(target,L'\\');if(!slash)return;*slash=0;
    if(wcscat_s(target,L"\\VisualGestures\\manual-reload\\MetroReloadPhysics_x64.dll"))return;
    if(GetFileAttributesW(target)==INVALID_FILE_ATTRIBUTES){
        auto file=wcsrchr(target,L'\\');if(!file)return;
        *file=0;const bool directory=CreateDirectoryW(target,nullptr)||GetLastError()==ERROR_ALREADY_EXISTS;*file=L'\\';
        if(!directory||!CopyFileW(source,target,TRUE))return;
    }
    if(!SameFile(source,target))return;
    privateCore=LoadLibraryExW(target,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);if(!privateCore)return;
    SIZE_T hooks[2]={};DWORD error=cHookMgr.Hook(hooks,reinterpret_cast<LPVOID*>(&originalRelease),const_cast<BYTE*>(base)+0x58250,HookRelease);
    if(!error)error=cHookMgr.Hook(hooks+1,reinterpret_cast<LPVOID*>(&originalSceneRelease),const_cast<BYTE*>(base)+0x66070,HookSceneRelease);
    if(error){for(auto hook:hooks)if(hook)cHookMgr.Unhook(hook);return;}
    libraryReady=true;InterlockedExchange(&readyPublished,1);
}
static void Warm(){AcquireSRWLockExclusive(&lock);WarmUnlocked();ReleaseSRWLockExclusive(&lock);}
static bool Available(){return InterlockedCompareExchange(&readyPublished,0,0)!=0;}
static bool Context(){
    if(nativeFrame==G->frame_no)return nativeValid;nativeFrame=G->frame_no;
    if(WorldCollisionRuntime::contextFrame==G->frame_no&&WorldCollisionRuntime::contextValid){dropContext=WorldCollisionRuntime::native;return nativeValid=true;}
    static const auto game=reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
    const auto physics=reinterpret_cast<const BYTE*>(originalCore);
    return nativeValid=WorldCollisionNative::Read(dropContext,game,physics);
}
struct Motion {
    ManualReload::Owner owner;
    PhysicalThrowables::MotionHistory history;
    unsigned frame=~0u,recenter=~0u,device=~0u,shape=~0u;std::uint64_t time=0,trackingEpoch=0;
    Affine tracking=HandFingerPose::Identity();float attachment[12]={};
    Vec velocity,angular;
};
static Motion motion;
static void SampleMotion(const PhysicalThrowables::HandFrame& hand,const ManualReload::Owner& owner,
    const float attachment[12],ManualReloadHandling::Sample& sample){
    AcquireSRWLockExclusive(&lock);const auto now=FrameMicroseconds();
    if(!now){ReleaseSRWLockExclusive(&lock);return;}
    const unsigned shape=sample.helsing?sample.helsingAmount+1:0;
    if(motion.shape!=shape||motion.owner!=owner||motion.recenter!=hand.recenter||motion.device!=hand.device||motion.trackingEpoch!=hand.epoch||memcmp(motion.attachment,attachment,48)){
        motion=Motion{};motion.shape=shape;motion.owner=owner;motion.recenter=hand.recenter;motion.device=hand.device;motion.trackingEpoch=hand.epoch;memcpy(motion.attachment,attachment,48);
    }
    if(motion.frame!=hand.frame){
        float model[12],tracking[12],inverse[12],world[12];
        NativeVisualReplay::MountMultiply(hand.modelFromReference,attachment,model);
        NativeVisualReplay::MountMultiply(hand.trackingFromModel,model,tracking);
        Affine current;std::memcpy(current.m,tracking,48);const auto* hc=sample.helsing?ManualReloadHelsing::CountCentre(sample.helsingAmount):nullptr;
        const Vec centre=Point(current,hc?Vec{hc[0],hc[1],hc[2]}:CentreFor(sample.strip,sample.shell,sample.bullet,sample.bullpup,sample.beltBox,sample.vsv,sample.shambler,sample.tikhar,sample.helsing,sample.hellbreath,sample.bigun,sample.flame,sample.extended));
        motion.history.Add(now,owner.epoch,{centre.x,centre.y,centre.z});
        PhysicalThrowables::Vector velocity;Vec angular;
        motion.history.Estimate(now,owner.epoch,80000,(std::numeric_limits<float>::max)()/4,velocity);
        if(motion.time&&now>motion.time&&now-motion.time<80000){
            Affine delta={};float a=0,b=0;for(unsigned r=0;r<3;++r){a+=current.m[r*4]*current.m[r*4];b+=motion.tracking.m[r*4]*motion.tracking.m[r*4];}
            const float divisor=std::sqrt(a*b);
            if(divisor>1.e-8f){for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)for(unsigned k=0;k<3;++k)
                delta.m[r*4+c]+=current.m[r*4+k]*motion.tracking.m[c*4+k]/divisor;
                auto q=HandFingerPose::Rotation(delta);if(HandFingerPose::Normalize(q)){
                    if(q.w<0)q={-q.x,-q.y,-q.z,-q.w};const float length=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z);
                    if(length>1.e-8f)angular=Mul({q.x,q.y,q.z},2*std::atan2(length,q.w)*1000000/float(now-motion.time)/length);
                }}
        }
        motion.velocity=motion.angular={};
        if(NativeVisualReplay::MountInverse(hand.trackingFromModel,inverse)){
            NativeVisualReplay::MountMultiply(hand.worldFromModel,inverse,world);Affine mapping;std::memcpy(mapping.m,world,48);
            const float units=Length({world[0],world[4],world[8]});
            if(std::isfinite(units)&&units>0){motion.velocity=Vector(mapping,{velocity.x,velocity.y,velocity.z});
                motion.angular=Mul(Vector(mapping,angular),-1/units);}
        }
        motion.time=now;motion.frame=hand.frame;motion.tracking=current;
    }
    const float velocity[]={motion.velocity.x,motion.velocity.y,motion.velocity.z},angular[]={motion.angular.x,motion.angular.y,motion.angular.z};
    std::memcpy(sample.releaseVelocity,velocity,12);std::memcpy(sample.releaseAngular,angular,12);
    ReleaseSRWLockExclusive(&lock);
}
static void Disable(){AcquireSRWLockExclusive(&lock);Clear();drops.clear();motion=Motion{};ReleaseSRWLockExclusive(&lock);}
static void Queue(const ManualReloadHandling::Handling& handler){
    const auto* v=handler.ReleaseVelocity();const auto* w=handler.ReleaseAngular();Entry entry;
    if(!entry.body.Begin(handler.ReleaseWorld(),{v[0],v[1],v[2]},{w[0],w[1],w[2]},handler.ReleasedAt(),handler.IsStrip(),false,false,handler.IsBullpup(),handler.IsBeltBox(),handler.IsVSV(),false,handler.IsTikhar(),handler.IsHelsing(),handler.IsHellbreath(),false,handler.IsFlame(),handler.IsExtended()))return;
    if(!GetReloadContentsSnapshot(true,&entry.appearance))return;
    if(entry.body.helsing&&!entry.body.SetHelsingCount(entry.appearance.helsingAmount))return;
    AcquireSRWLockExclusive(&lock);AcquireSRWLockExclusive(&WorldCollisionRuntime::lock);
    if(Context()){const auto& native=dropContext;if(scene!=native.scene.object||player!=native.player){Clear();drops.clear();scene=native.scene.object;player=native.player;}
        try{drops.push_back(entry);}catch(const std::bad_alloc&){} }
    ReleaseSRWLockExclusive(&WorldCollisionRuntime::lock);ReleaseSRWLockExclusive(&lock);
}
static void QueueShell(const float world[12],const float linear[3],const float angular[3],const ReloadMagazineAppearance::Snapshot& appearance,unsigned dupletSlot=0){
    if(!appearance.shell||appearance.mask!=ReloadMagazineAppearance::RequiredMask(appearance))return;
    Entry entry;
    if(!entry.body.Begin(world,{linear[0],linear[1],linear[2]},{angular[0],angular[1],angular[2]},GetTickCount64(),false,true,appearance.bullet,false,false,false,appearance.shambler,false,false,false,appearance.bigun))return;
    if(dupletSlot&&!entry.body.SetDupletSlot(dupletSlot))return;
    entry.appearance=appearance;
    AcquireSRWLockExclusive(&lock);AcquireSRWLockExclusive(&WorldCollisionRuntime::lock);
    if(Context()){const auto& native=dropContext;
        if(scene!=native.scene.object||player!=native.player){Clear();drops.clear();scene=native.scene.object;player=native.player;}
        try{drops.push_back(entry);}catch(const std::bad_alloc&){}
    }
    ReleaseSRWLockExclusive(&WorldCollisionRuntime::lock);ReleaseSRWLockExclusive(&lock);
}
static bool Start(const WorldCollisionNative::Context& native){
    if(solver.Ready())return true;
    Vec gravity;if(!ReloadDropQuery::Gravity(native,gravity))return false;
    using Get=void*(*)();auto original=reinterpret_cast<Get>(GetProcAddress(originalCore,"PxGetPhysics"))();
    if(!solver.Initialize(original,originalCore,privateCore,{gravity.x,gravity.y,gravity.z},ReloadDropWorld::Filter))return false;
    worldActive=true;cosmeticMaterial=solver.CreateMaterial(.6f,.6f,0);return cosmeticMaterial!=nullptr;
}
static bool Spawn(Entry& entry){
    float magazine[12];entry.body.Magazine(magazine,true);Affine affine;memcpy(affine.m,magazine,48);
    const float scale=entry.body.scale;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)affine.m[r*4+c]/=scale;
    const auto q=HandFingerPose::Rotation(affine);Solver::Motion motion;
    motion.pose.p={affine.m[3],affine.m[7],affine.m[11]};motion.pose.q[0]=q.x;motion.pose.q[1]=q.y;motion.pose.q[2]=q.z;motion.pose.q[3]=q.w;
    const auto centre=entry.body.MassCentre();motion.mass=1;motion.centreOfMass.p={centre.x*scale,centre.y*scale,centre.z*scale};
    Affine axes={};Vec inertia;const float* columns=nullptr;if(entry.body.helsing){const auto* v=ManualReloadHelsing::CountInertia(entry.body.helsingAmount);inertia={v[0],v[1],v[2]};columns=ManualReloadHelsing::CountAxes(entry.body.helsingAmount);}
    else if(entry.body.dupletSlot){const auto* v=ManualReloadDupletQuad::Inertia(entry.body.dupletSlot);inertia={v[0],v[1],v[2]};columns=ManualReloadDupletQuad::Axes(entry.body.dupletSlot);}
    else MassProperties(entry.body.strip,inertia,columns,entry.body.shell,entry.body.bullet,entry.body.bullpup,entry.body.beltBox,entry.body.vsv,entry.body.shambler,entry.body.tikhar,entry.body.helsing,entry.body.hellbreath,entry.body.bigun,entry.body.flame,entry.body.extended);
    for(unsigned c=0;c<3;++c)for(unsigned r=0;r<3;++r)axes.m[r*4+c]=columns[c*3+r];
    if(entry.body.reflected){
        NativeVisualReplay::ReflectLocalX(axes.m);
        for(unsigned c=0;c<3;++c)axes.m[c]=-axes.m[c];
    }
    const auto mass=HandFingerPose::Rotation(axes);
    motion.centreOfMass.q[0]=mass.x;motion.centreOfMass.q[1]=mass.y;motion.centreOfMass.q[2]=mass.z;motion.centreOfMass.q[3]=mass.w;
    motion.inertia={inertia.x*scale*scale,inertia.y*scale*scale,inertia.z*scale*scale};
    motion.linear={entry.body.velocity.x,entry.body.velocity.y,entry.body.velocity.z};motion.angular={entry.body.angular.x,entry.body.angular.y,entry.body.angular.z};
    float bounds[12];entry.body.Bounds(bounds);Api::Box boxes[2];Solver::Shape shapes[2];
    for(unsigned i=0;i<2;++i){const auto b=bounds+i*6;boxes[i].half={(b[3]-b[0])*.5f*scale,(b[4]-b[1])*.5f*scale,(b[5]-b[2])*.5f*scale};
        shapes[i].geometry=boxes+i;shapes[i].local.p={(b[3]+b[0])*.5f*scale,(b[4]+b[1])*.5f*scale,(b[5]+b[2])*.5f*scale};
        shapes[i].material=cosmeticMaterial;shapes[i].contactOffset=.001f*scale;shapes[i].filter.words[0]=1;}
    entry.actor=solver.CreateDynamic(motion,shapes,2);return entry.actor.generation!=0;
}
static bool Save(Entry& entry){
    Api::Pose pose;bool asleep=false;if(!solver.Read(entry.actor,pose)||!solver.Sleeping(entry.actor,asleep))return false;
    const float xyz[]={pose.p.x,pose.p.y,pose.p.z};entry.body.pose=HandFingerPose::Transform({pose.q[0],pose.q[1],pose.q[2],pose.q[3]},xyz);
    Translate(entry.body.pose,Vector(entry.body.pose,Mul(entry.body.MassCentre(),entry.body.scale)));
    Api::Vec v,w;if(!solver.Velocity(entry.actor,v,w))return false;entry.body.velocity={v.x,v.y,v.z};entry.body.angular={w.x,w.y,w.z};
    if(asleep){entry.body.sleeping=true;solver.Remove(entry.actor);entry.actor={};}return true;
}
static bool UpdateUnlocked(std::uint64_t now){
    if(updatedFrame==G->frame_no)return true;updatedFrame=G->frame_no;
    WarmUnlocked();if(!libraryReady||shuttingDown)return drops.empty();
    for(size_t i=0;i<drops.size();)if(drops[i].body.Expired(now)){if(drops[i].actor.generation)solver.Remove(drops[i].actor);drops[i]=drops.back();drops.pop_back();}else ++i;
    if(drops.empty()){Clear();return true;}
    if(!Context()){Clear();drops.clear();return true;}
    const auto& native=dropContext;
    if(scene!=native.scene.object||player!=native.player){Clear();drops.clear();scene=native.scene.object;player=native.player;return true;}
    bool moving=false;WorldStaticContact::Bounds region;
    for(const auto& entry:drops)if(!entry.body.sleeping){moving=true;const auto& body=entry.body;
        region.Include(Position(body.pose),body.GatherRadius()*body.scale);region.Include(Add(Position(body.pose),Mul(body.velocity,.05f)),((body.helsing||body.flame)?body.GatherRadius()+.04f:.24f)*body.scale);}
    if(!moving){lastTime=FrameMicroseconds();return true;}
    if(!Start(native))return false;
    auto* cache=&WorldCollisionRuntime::staticGeometry;
    if(cache->frame!=G->frame_no||cache->scene!=native.scene.object||cache->failed||!cache->coverage.Contains(region)||!cache->sweep){
        cache=&staticGeometry;if(!cache->GatherGuarded(native,G->frame_no,region,GetTrackingWorldScale()))return false;}
    if(!copiedWorld.Sync(solver,native,*cache,region,G->frame_no,cosmeticMaterial))return false;
    for(auto& entry:drops)if(!entry.body.sleeping&&!entry.actor.generation)if(!Spawn(entry))return false;
    const auto clock=FrameMicroseconds();if(!clock)return false;if(!lastTime)lastTime=clock;const auto elapsed=clock>=lastTime?clock-lastTime:0;lastTime=clock;remainder+=(std::min)(float(elapsed)*.000001f,.05f);
    unsigned steps=0;while(remainder>=1.f/180&&steps++<9){if(!solver.Step(1.f/180))return false;remainder-=1.f/180;}
    for(auto& entry:drops)if(entry.actor.generation&&!Save(entry))return false;
    return true;
}
static void Update(std::uint64_t now){
    AcquireSRWLockExclusive(&lock);
    __try {AcquireSRWLockExclusive(&WorldCollisionRuntime::lock);__try {UpdateUnlocked(now);}__finally {ReleaseSRWLockExclusive(&WorldCollisionRuntime::lock);}}
    __finally {ReleaseSRWLockExclusive(&lock);}
}
}
static std::uint64_t CurrentManualReloadEngineLifetime(){return std::uint64_t(InterlockedCompareExchange64(&ManualReloadDropsRuntime::engineLifetime,0,0));}
static std::uint64_t ManualReloadEngineLifetime(std::uintptr_t player){
    using namespace ManualReloadDropsRuntime;
    AcquireSRWLockExclusive(&lifetimeLock);
    if(lifetimeFrame!=G->frame_no||lifetimePlayer!=player){
        WorldCollisionNative::Context native;bool valid=false;
        AcquireSRWLockShared(&WorldCollisionRuntime::lock);
        if(WorldCollisionRuntime::contextFrame==G->frame_no&&WorldCollisionRuntime::contextValid){native=WorldCollisionRuntime::native;valid=true;}
        ReleaseSRWLockShared(&WorldCollisionRuntime::lock);if(valid&&reinterpret_cast<std::uintptr_t>(native.player)!=player)valid=false;
        static const auto game=reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));static const BYTE* core=nullptr;if(!core)core=reinterpret_cast<const BYTE*>(GetModuleHandleW(L"PhysX3_x64.dll"));
        if(!valid)valid=WorldCollisionNative::Read(native,game,core);
        if(!valid||reinterpret_cast<std::uintptr_t>(native.player)!=player){ReleaseSRWLockExclusive(&lifetimeLock);return 0;}
        if((lifetimePlayer&&lifetimePlayer!=player)||(lifetimeController&&lifetimeController!=native.controller))InterlockedIncrement64(&engineLifetime);
        if(InterlockedExchangePointer(&trackedScene,const_cast<void*>(native.scene.object))!=native.scene.object)InterlockedIncrement64(&engineLifetime);
        lifetimeController=native.controller;
        lifetimeFrame=G->frame_no;lifetimePlayer=player;
    }
    const auto result=CurrentManualReloadEngineLifetime();ReleaseSRWLockExclusive(&lifetimeLock);return result;
}
unsigned GetDroppedReloadPoses(const float worldToSubmitted[12],float* poses,unsigned first,unsigned capacity,ReloadMagazineAppearance::Snapshot* appearance){
    using namespace ManualReloadDropsRuntime;
    if(!worldToSubmitted||!poses||!capacity||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()
        ||IsNativeMainMenuCached()||IsPauseMenuExpected()||VRMenu::IsOpen()||!G->vrCachedViewValid)return 0;
    if(!first)Update(GetTickCount64());
    AcquireSRWLockShared(&lock);unsigned count=0;
    for(size_t i=first;i<drops.size()&&count<capacity;++i){float world[12];drops[i].body.Magazine(world);NativeVisualReplay::MountMultiply(worldToSubmitted,world,poses+12*count);if(appearance)appearance[count]=drops[i].appearance;++count;}
    ReleaseSRWLockShared(&lock);return count;
}
