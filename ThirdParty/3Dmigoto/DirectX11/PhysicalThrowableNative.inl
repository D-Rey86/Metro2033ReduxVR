// Native release boundary. The caller supplies an immutable, validated game-world
// pose/velocity. Controller acquisition and coordinate conversion are separate.
// No inventory setters, animation scheduler, projectile factory or per-frame search.
struct PhysicalNativeRequest {
    unsigned long long request=0;
    void* player=nullptr;
    PhysicalThrowables::Item item=PhysicalThrowables::Item::Count;
    float pose[16]={},velocity[3]={};
    PhysicalThrowables::ReleaseFrame frame;
    float angularVelocity[3]={}; // Game-world radians/second, immutable at release.
};
struct PhysicalNativeResult {
    unsigned long long request=0;
    bool consumed=false,launched=false,rejected=false;
};
static volatile LONG sPhysicalNativePhase=0; // idle, queued, dispatching, waiting, complete
static volatile LONG sPhysicalNativeConsumed=0,sPhysicalNativeLaunched=0;
static volatile LONG sPhysicalNativeLaunchAttempted=0,sPhysicalNativeVelocityApplied=0;
static volatile LONG sPhysicalNativeAngularApplied=0;
static volatile LONG sPhysicalNativeDeferredFinished=0;
static volatile LONG sPhysicalNativeSlot=4;
static volatile PVOID sPhysicalNativeObject=nullptr;
static PhysicalNativeRequest sPhysicalNativeRequest;
static PhysicalNativeResult sPhysicalNativeResult;
static unsigned long long sPhysicalNativeSequence=0;
static SRWLOCK sPhysicalNativeLock=SRWLOCK_INIT;
static BYTE* sPhysicalNativeBase=nullptr;
typedef int(*tPhysicalNativeLaunch)(void*,int,float,const float*);
typedef void(*tPhysicalNativePose)(void*,float*,unsigned*,const float*);
typedef ULONG_PTR(*tPhysicalNativeConsume)(void*,void*,float,int);
typedef void(*tPhysicalNativeGrenade)(void*,void**,int,int,int,int,int,float,int);
typedef void(*tPhysicalNativeKnifeNotify)(void*,void*,void*);
typedef void(*tPhysicalNativeDeferred)(void*,const float*,float,int,int,int);
typedef bool(*tPhysicalNativePredicate)(void*,void*,void*);
struct PhysicalNativeFilter {void* context; tPhysicalNativePredicate predicate;};
typedef bool(*tPhysicalNativeRay)(void*,void*,const PhysicalNativeFilter*);
struct PhysicalNativeSweepScope {void* object; void* player;};
struct PhysicalNativeSweepFilter {const PhysicalNativeFilter* original; void* player;};
static __declspec(thread) const PhysicalNativeSweepScope* sPhysicalNativeSweepScope=nullptr;
static tPhysicalNativeRay sPhysicalNativeRay=nullptr;
static tPhysicalNativePredicate sPhysicalNativePredicate=nullptr;
static tPhysicalNativeLaunch sPhysicalNativeLaunch=nullptr;
static tPhysicalNativePose sPhysicalGrenadePose=nullptr,sPhysicalKnifePose=nullptr;
static tPhysicalNativeConsume sPhysicalNativeConsume=nullptr;
static tPhysicalNativeGrenade sPhysicalNativeGrenade=nullptr;
static tPhysicalNativeKnifeNotify sPhysicalNativeKnifeNotify=nullptr;
static tPhysicalNativeDeferred sPhysicalNativeDeferred=nullptr;
typedef void(*tPhysicalNativeAngular)(void*,const float*);
static tPhysicalNativeAngular sPhysicalNativeAngular=nullptr,sPhysicalNativeBodyAngular=nullptr;
static __declspec(thread) const float* sPhysicalNativeAngularScope=nullptr;
static volatile LONG sPhysicalNativeReady=0;
// Fixed when this adapter is installed. Native head aiming leaves placement,
// strength, inherited velocity, spin and the environment sweep to Metro.
static bool sPhysicalNativeHeadOnly=false;
typedef void(*tPhysicalNativeAim)(void*,float*,float*,float*);
static tPhysicalNativeAim sPhysicalNativeAim=nullptr;
static const BYTE* sPhysicalNativeAimCaller=nullptr;
static __declspec(thread) void* sReleasingHelsingArrow=nullptr;
static bool ApplyHelsingReleaseAim(void* arrow, void* player, float* position, float* direction, float* right);
static void PhysicalNativeAimCall(void* player,float* position,float* direction,float* right,const void* caller){
    sPhysicalNativeAim(player,position,direction,right);
    if(caller!=sPhysicalNativeAimCaller||!direction||!right)return;
    if(position&&sReleasingHelsingArrow
        &&ApplyHelsingReleaseAim(sReleasingHelsingArrow,player,position,direction,right))return;
    const auto* scope=sPhysicalNativeSweepScope;
    if(!sPhysicalNativeHeadOnly||!scope||scope->player!=player)return;
    // Exact native caller/output contract: float3 position, forward and right.
    // Preserve the original position and every output's fourth lane.
    for(unsigned axis=0;axis<3;++axis){
        direction[axis]=sPhysicalNativeRequest.pose[8+axis];
        right[axis]=sPhysicalNativeRequest.pose[axis];
    }
}
static void HookedPhysicalNativeAim(void* player,float* position,float* direction,float* right){
    PhysicalNativeAimCall(player,position,direction,right,_ReturnAddress());
}
static bool InstallPhysicalNativeAim(const BYTE* base){
    if(sPhysicalNativeAim)return true;
    static constexpr BYTE signature[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
    if(!base||memcmp(base+0x2774A0,signature,sizeof(signature)))return false;
    sPhysicalNativeAimCaller=base+0x263CB7;
    SIZE_T id=0;
    return !cHookMgr.Hook(&id,(LPVOID*)&sPhysicalNativeAim,(void*)(base+0x2774A0),HookedPhysicalNativeAim)
        &&sPhysicalNativeAim;
}

static bool PhysicalNativeSelectAngular(void* physics,const void* caller){
    const auto* scope=sPhysicalNativeSweepScope;
    if(!scope||caller!=sPhysicalNativeBase+0x263FDF)return false;
    __try {return *(void**)((BYTE*)scope->object+0x318)==physics;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static const float* PhysicalNativeSelectBodyAngular(const float* original,const void* caller){
    return sPhysicalNativeAngularScope&&caller==sPhysicalNativeBase+0x7531E3
        ?sPhysicalNativeAngularScope:original;
}
static void PhysicalNativeBodyAngularCall(void* body,const float* angular,const void* caller){
    const float* selected=PhysicalNativeSelectBodyAngular(angular,caller);
    sPhysicalNativeBodyAngular(body,selected);
    if(selected==sPhysicalNativeAngularScope&&selected)
        InterlockedExchange(&sPhysicalNativeAngularApplied,1);
}
static void HookedPhysicalNativeBodyAngular(void* body,const float* angular){
    PhysicalNativeBodyAngularCall(body,angular,_ReturnAddress());
}
static void PhysicalNativeAngularCall(void* physics,const float* angular,bool selected){
    if(!selected&&!sPhysicalNativeAngularScope){sPhysicalNativeAngular(physics,angular);return;}
    const float* previous=sPhysicalNativeAngularScope;
    sPhysicalNativeAngularScope=selected?sPhysicalNativeRequest.angularVelocity:nullptr;
    // Preserve the original facade's body iteration, orientation lookup and
    // locks. Its existing child call receives the world-space release vector.
    // A nested unrelated facade call suspends this override for its own bodies.
    __try {sPhysicalNativeAngular(physics,angular);}
    __finally {sPhysicalNativeAngularScope=previous;}
}
static void HookedPhysicalNativeAngular(void* physics,const float* angular){
    PhysicalNativeAngularCall(physics,angular,PhysicalNativeSelectAngular(physics,_ReturnAddress()));
}

static bool PhysicalNativeSweepCandidate(void* opaque,void* argument,void* candidate){
    const auto* filter=(const PhysicalNativeSweepFilter*)opaque;
    // Keep the native projectile/owner normalization, then apply that same
    // predicate to the throwing player. All other actors retain native behavior.
    return filter->original->predicate(filter->original->context,argument,candidate)
        &&sPhysicalNativePredicate((void*)&filter->player,argument,candidate);
}
static bool PhysicalNativeSelectSweep(const PhysicalNativeFilter* filter,const void* caller){
    const auto* scope=sPhysicalNativeSweepScope;
    if(!scope||caller!=sPhysicalNativeBase+0x7289BD||!filter
        ||filter->predicate!=sPhysicalNativePredicate)return false;
    __try {return filter->context&&*(void**)filter->context==scope->object;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool HookedPhysicalNativeRay(void* ray,void* triangle,const PhysicalNativeFilter* filter){
    if(!PhysicalNativeSelectSweep(filter,_ReturnAddress()))return sPhysicalNativeRay(ray,triangle,filter);
    PhysicalNativeSweepFilter context={filter,sPhysicalNativeSweepScope->player};
    PhysicalNativeFilter selected={&context,PhysicalNativeSweepCandidate};
    // The original synchronous query keeps its ray, flags, geometry and result.
    // Stack-local callback context adds no physics query or allocation.
    return sPhysicalNativeRay(ray,triangle,&selected);
}

static unsigned PhysicalNativeType(PhysicalThrowables::Item item){
    static const unsigned types[4]={0,3,9,13};
    return unsigned(item)<4?types[unsigned(item)]:~0u;
}
static bool PhysicalNativeFrameValid(const PhysicalNativeRequest& request){
    PhysicalThrowables::HandFrame current;
    return request.frame.hand<2&&GetPhysicalThrowableHand(request.frame.hand!=0,&current)
        &&request.frame.Matches(current,G->frame_no);
}
static bool PhysicalNativePoseValid(const PhysicalNativeRequest& request){
    if(!request.request||!request.player||unsigned(request.item)>=4
        ||!NativeVisualReplay::MountFinite(request.pose,16)
        ||!NativeVisualReplay::MountFinite(request.velocity,3)
        ||!NativeVisualReplay::MountFinite(request.angularVelocity,3))return false;
    return PhysicalThrowables::RigidNativePose(request.pose);
}
static bool PhysicalNativeOwns(void* component,unsigned offset){
    const LONG phase=InterlockedCompareExchange(&sPhysicalNativePhase,0,0);
    void* object=InterlockedCompareExchangePointer(&sPhysicalNativeObject,nullptr,nullptr);
    if((phase!=2&&phase!=3)||!object||(BYTE*)component!=(BYTE*)object+offset)return false;
    __try {
        return *((BYTE*)object+0x4DA)==PhysicalNativeType(sPhysicalNativeRequest.item)
            &&*(void**)((BYTE*)component+0xA8)==object;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void PhysicalNativeReplacePose(void* component,float* pose,unsigned* sweep,unsigned offset){
    if(!PhysicalNativeOwns(component,offset)||!pose)return;
    // Both real knife and grenade producers use the common native placement
    // sweep. Preserve its original flag and replace only the owned item pose.
    __try {
        memcpy(pose,sPhysicalNativeRequest.pose,sizeof(sPhysicalNativeRequest.pose));
    }
    __except(EXCEPTION_EXECUTE_HANDLER){}
    (void)sweep;
}
static void HookedPhysicalGrenadePose(void* component,float* pose,unsigned* sweep,const float* reference){
    sPhysicalGrenadePose(component,pose,sweep,reference);
    PhysicalNativeReplacePose(component,pose,sweep,0xA50);
}
static void HookedPhysicalKnifePose(void* component,float* pose,unsigned* sweep,const float* reference){
    sPhysicalKnifePose(component,pose,sweep,reference);
    PhysicalNativeReplacePose(component,pose,sweep,0xA50);
}
static ULONG_PTR HookedPhysicalNativeConsume(void* component,void* owner,float strength,int skip){
    const unsigned offset=0xA50;
    const bool ours=PhysicalNativeOwns(component,offset);
    unsigned before=0;
    if(ours){__try {before=*(unsigned*)((BYTE*)component+0xCC);}__except(EXCEPTION_EXECUTE_HANDLER){}}
    const ULONG_PTR result=sPhysicalNativeConsume(component,owner,strength,skip);
    if(ours&&!skip&&before){__try {
        if(*(unsigned*)((BYTE*)component+0xCC)+1==before)InterlockedExchange(&sPhysicalNativeConsumed,1);
    }__except(EXCEPTION_EXECUTE_HANDLER){}}
    return result;
}
static int HookedPhysicalNativeLaunch(void* component,int lifetime,float strength,const float* spin){
    const unsigned offset=0xA50;
    const bool ours=PhysicalNativeOwns(component,offset);
    bool ownedPlayer=false;
    if(ours){__try {
        const BYTE* object=(const BYTE*)InterlockedCompareExchangePointer(&sPhysicalNativeObject,nullptr,nullptr);
        void** reference=*(void***)(object+0x118);
        ownedPlayer=reference&&*reference==(BYTE*)sPhysicalNativeRequest.player+0xA0;
    }__except(EXCEPTION_EXECUTE_HANDLER){}}
    int result=0;
    if(ours&&ownedPlayer){
        PhysicalNativeSweepScope scope={InterlockedCompareExchangePointer(&sPhysicalNativeObject,nullptr,nullptr),sPhysicalNativeRequest.player};
        const auto* previous=sPhysicalNativeSweepScope;
        sPhysicalNativeSweepScope=&scope;
        __try {result=sPhysicalNativeLaunch(component,lifetime,strength,spin);}
        __finally {sPhysicalNativeSweepScope=previous;}
    }else result=sPhysicalNativeLaunch(component,lifetime,strength,spin);
    if(ours&&ownedPlayer&&result&&!sPhysicalNativeHeadOnly){__try {
        BYTE* object=(BYTE*)InterlockedCompareExchangePointer(&sPhysicalNativeObject,nullptr,nullptr);
        void* physics=*(void**)(object+0x318);
        void** vt=physics?*(void***)physics:nullptr;
        if(vt&&vt[0x40/8]==sPhysicalNativeBase+0x753350){
            ((void(*)(void*,const float*))vt[0x40/8])(physics,sPhysicalNativeRequest.velocity);
            InterlockedExchange(&sPhysicalNativeVelocityApplied,1);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}}
    if(ours&&ownedPlayer){
        // Original launch success and applying our velocity are separate facts.
        // Publish completion only after both have finished; an unsupported
        // velocity setter must not leave a consumed release waiting forever.
        InterlockedExchange(&sPhysicalNativeLaunched,result!=0);
        InterlockedExchange(&sPhysicalNativeLaunchAttempted,1);
    }
    return result;
}
static void HookedPhysicalNativeDeferred(void* component,const float* spin,float strength,
    int launch,int returnStock,int lifetime){
    unsigned long long request=0;void* object=nullptr;
    const LONG phase=InterlockedCompareExchange(&sPhysicalNativePhase,0,0);
    void* candidate=InterlockedCompareExchangePointer(&sPhysicalNativeObject,nullptr,nullptr);
    if((phase==2||phase==3)&&candidate&&(BYTE*)component==(BYTE*)candidate+0xA50){
        AcquireSRWLockShared(&sPhysicalNativeLock);
        if(PhysicalNativeOwns(component,0xA50)){
            __try {if(*((BYTE*)component+0xC9)){
                request=sPhysicalNativeRequest.request;object=candidate;
            }}__except(EXCEPTION_EXECUTE_HANDLER){}
        }
        ReleaseSRWLockShared(&sPhysicalNativeLock);
    }
    sPhysicalNativeDeferred(component,spin,strength,launch,returnStock,lifetime);
    // Native2639C0 clears pendingC9 on both its launch and no-launch paths.
    // Record its return without dereferencing the actor again. Cancellation
    // consumed stock is still Metro's result; it must never be refunded here.
    if(request){
        // No lock is held across native callbacks. A late return from an older
        // operation cannot mark a newly queued request as complete.
        AcquireSRWLockExclusive(&sPhysicalNativeLock);
        const LONG current=InterlockedCompareExchange(&sPhysicalNativePhase,0,0);
        if((current==2||current==3)&&sPhysicalNativeRequest.request==request
            &&InterlockedCompareExchangePointer(&sPhysicalNativeObject,nullptr,nullptr)==object)
            InterlockedExchange(&sPhysicalNativeDeferredFinished,1);
        ReleaseSRWLockExclusive(&sPhysicalNativeLock);
    }
}
static bool InstallPhysicalNative(bool headOnly=false){
    static bool attempted=false;
    if(attempted)return sPhysicalNativeHeadOnly==headOnly&&InterlockedCompareExchange(&sPhysicalNativeReady,0,0)!=0;
    attempted=true;BYTE* base=(BYTE*)GetModuleHandleA(nullptr);
    if(!base)return false;
    static const BYTE launch[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x18,0x48,0x89,0x70,0x20};
    static const BYTE grenade[]={0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x30};
    static const BYTE knife[]={0x40,0x53,0x48,0x83,0xEC,0x60,0x80,0xB9,0x70,0x01,0x00,0x00,0x00};
    static const BYTE clone[]={0x40,0x57,0x41,0x55,0x48,0x83,0xEC,0x38};
    static const BYTE callback[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x20,0x56,0x48,0x81,0xEC,0xB0,0x00,0x00,0x00};
    static const BYTE knifeNotify[]={0x40,0x56,0x48,0x83,0xEC,0x20,0x49,0x8B,0x00};
    static const BYTE consume[]={0x45,0x85,0xC9,0x75,0x1B};
    static const BYTE ray[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x57,0x48,0x81,0xEC,0x00,0x01,0x00,0x00};
    static const BYTE predicate[]={0x40,0x53,0x48,0x83,0xEC,0x20,0x49,0x8B,0xC0,0x48,0x8B,0xD9,0x4D,0x85,0xC0};
    static const BYTE angular[]={0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20,0x33,0xFF};
    static const BYTE bodyAngular[]={0x48,0x89,0x6C,0x24,0x20,0x56,0x48,0x83,0xEC,0x40,0x48,0x8B,0x01};
    static const BYTE deferred[]={0x40,0x53,0x48,0x83,0xEC,0x20,0x80,0xB9,0xC9,0x00,0x00,0x00,0x00};
    __try {
        if(memcmp(base+0x263BD0,launch,sizeof(launch))||memcmp(base+0x35FCA0,clone,sizeof(clone))
            ||memcmp(base+0x2910D0,knifeNotify,sizeof(knifeNotify))
            ||memcmp(base+0x2626E0,consume,sizeof(consume))
            ||memcmp(base+0x2639C0,deferred,sizeof(deferred)))return false;
        if(!headOnly&&(memcmp(base+0x360150,grenade,sizeof(grenade))||memcmp(base+0x2FE670,knife,sizeof(knife))
            ||memcmp(base+0x2FE3B0,callback,sizeof(callback))||memcmp(base+0x7289D0,ray,sizeof(ray))
            ||memcmp(base+0x66960,predicate,sizeof(predicate))||memcmp(base+0x753040,angular,sizeof(angular))
            ||memcmp(base+0x74BBB0,bodyAngular,sizeof(bodyAngular))))return false;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    if(headOnly&&!InstallPhysicalNativeAim(base))return false;
    SIZE_T ids[8]={};DWORD error=0;
    error=cHookMgr.Hook(&ids[0],(LPVOID*)&sPhysicalNativeLaunch,base+0x263BD0,HookedPhysicalNativeLaunch);
    if(!error&&!headOnly)error=cHookMgr.Hook(&ids[1],(LPVOID*)&sPhysicalGrenadePose,base+0x360150,HookedPhysicalGrenadePose);
    if(!error&&!headOnly)error=cHookMgr.Hook(&ids[2],(LPVOID*)&sPhysicalKnifePose,base+0x2FE670,HookedPhysicalKnifePose);
    if(!error)error=cHookMgr.Hook(&ids[3],(LPVOID*)&sPhysicalNativeConsume,base+0x2626E0,HookedPhysicalNativeConsume);
    if(!error&&!headOnly)error=cHookMgr.Hook(&ids[4],(LPVOID*)&sPhysicalNativeRay,base+0x7289D0,HookedPhysicalNativeRay);
    if(!error&&!headOnly)error=cHookMgr.Hook(&ids[5],(LPVOID*)&sPhysicalNativeAngular,base+0x753040,HookedPhysicalNativeAngular);
    if(!error&&!headOnly)error=cHookMgr.Hook(&ids[6],(LPVOID*)&sPhysicalNativeBodyAngular,base+0x74BBB0,HookedPhysicalNativeBodyAngular);
    if(!error)error=cHookMgr.Hook(&ids[7],(LPVOID*)&sPhysicalNativeDeferred,base+0x2639C0,HookedPhysicalNativeDeferred);
    if(error){for(unsigned i=0;i<8;++i)if(ids[i])cHookMgr.Unhook(ids[i]);return false;}
    sPhysicalNativeBase=base;
    sPhysicalNativeHeadOnly=headOnly;
    sPhysicalNativePredicate=(tPhysicalNativePredicate)(base+0x66960);
    sPhysicalNativeGrenade=(tPhysicalNativeGrenade)(base+0x35FCA0);
    sPhysicalNativeKnifeNotify=(tPhysicalNativeKnifeNotify)(base+0x2910D0);
    InterlockedExchange(&sPhysicalNativeReady,1);return true;
}
static bool QueueNativeRelease(const PhysicalNativeRequest* request,bool headOnly){
    if(!request||!PhysicalNativePoseValid(*request)||!InterlockedCompareExchange(&sPhysicalNativeReady,0,0)
        ||sPhysicalNativeHeadOnly!=headOnly||!PhysicalNativeFrameValid(*request))return false;
    if(!TryAcquireSRWLockExclusive(&sPhysicalNativeLock))return false;
    const bool available=InterlockedCompareExchange(&sPhysicalNativePhase,0,0)==0
        &&request->request>sPhysicalNativeSequence;
    if(available){
        sPhysicalNativeRequest=*request;sPhysicalNativeSequence=request->request;sPhysicalNativeResult={};
        InterlockedExchange(&sPhysicalNativeSlot,LONG(request->item));
        InterlockedExchange(&sPhysicalNativeConsumed,0);InterlockedExchange(&sPhysicalNativeLaunched,0);
        InterlockedExchange(&sPhysicalNativeLaunchAttempted,0);InterlockedExchange(&sPhysicalNativeVelocityApplied,0);
        InterlockedExchange(&sPhysicalNativeAngularApplied,0);
        InterlockedExchange(&sPhysicalNativeDeferredFinished,0);
        InterlockedExchangePointer(&sPhysicalNativeObject,nullptr);
        InterlockedExchange(&sPhysicalNativePhase,1);
    }
    ReleaseSRWLockExclusive(&sPhysicalNativeLock);return available;
}
bool QueuePhysicalNativeRelease(const PhysicalNativeRequest* request){return QueueNativeRelease(request,false);}
static bool QueueHeadAimedNativeRelease(const PhysicalNativeRequest* request){return QueueNativeRelease(request,true);}
bool TakePhysicalNativeResult(PhysicalNativeResult* result){
    if(!result||!TryAcquireSRWLockExclusive(&sPhysicalNativeLock))return false;
    const bool complete=InterlockedCompareExchange(&sPhysicalNativePhase,0,0)==4;
    if(complete){*result=sPhysicalNativeResult;InterlockedExchangePointer(&sPhysicalNativeObject,nullptr);
        InterlockedExchange(&sPhysicalNativePhase,0);}
    ReleaseSRWLockExclusive(&sPhysicalNativeLock);return complete;
}
static void CompletePhysicalNative(bool rejected){
    // Only native dispatch/launch owns completion; the render caller cannot refund
    // a release that has already consumed native stock.
    sPhysicalNativeResult.request=sPhysicalNativeRequest.request;
    sPhysicalNativeResult.consumed=InterlockedCompareExchange(&sPhysicalNativeConsumed,0,0)!=0;
    sPhysicalNativeResult.launched=InterlockedCompareExchange(&sPhysicalNativeLaunched,0,0)!=0;
    sPhysicalNativeResult.rejected=rejected||
        (InterlockedCompareExchange(&sPhysicalNativeLaunchAttempted,0,0)
            &&(!sPhysicalNativeResult.launched||(!sPhysicalNativeHeadOnly&&(!InterlockedCompareExchange(&sPhysicalNativeVelocityApplied,0,0)
                ||!InterlockedCompareExchange(&sPhysicalNativeAngularApplied,0,0)))));
    InterlockedExchange(&sPhysicalNativePhase,4);
}
static void DispatchPhysicalNative(bool headOnly=false){
    if(!InstallPhysicalNative(headOnly))return;
    if(InterlockedCompareExchange(&sPhysicalNativePhase,2,1)!=1){
        if(InterlockedCompareExchange(&sPhysicalNativePhase,0,0)==3
            &&(InterlockedCompareExchange(&sPhysicalNativeLaunchAttempted,0,0)
                ||InterlockedCompareExchange(&sPhysicalNativeDeferredFinished,0,0)))
            CompletePhysicalNative(!InterlockedCompareExchange(&sPhysicalNativeLaunchAttempted,0,0));
        return;
    }
    void* player=nullptr;WeaponNativeSnapshot native={};BodyThrowableDisplay::Stock stock;
    const unsigned slot=unsigned(sPhysicalNativeRequest.item),type=PhysicalNativeType(sPhysicalNativeRequest.item);
    if(!PhysicalNativeFrameValid(sPhysicalNativeRequest)
        ||VRMenu::IsOpen()||IsPauseMenuExpected()||IsNativeMainMenuActive()||IsJournalPresented()
        ||!ResolveMetroPlayer(&player)||player!=sPhysicalNativeRequest.player
        ||!ReadWeaponNative(player,&native)||!native.quiet||!ReadThrowableStock(player,&stock)
        ||!(stock.known&(1u<<slot))||!stock.counts[slot]){CompletePhysicalNative(true);return;}
    bool invoked=false;
    __try {
        if(headOnly&&(*(void***)player)[0x470/8]!=sPhysicalNativeBase+0x2774A0){CompletePhysicalNative(true);return;}
        BYTE* itemInterface=*(BYTE**)((BYTE*)native.equipment+0x38+type*8);
        BYTE* source=itemInterface?itemInterface-0x430:nullptr;
        void** reference=source?*(void***)(source+0x118):nullptr;
        if(!source||!reference||*reference!=(BYTE*)player+0xA0||source[0x4DA]!=type){CompletePhysicalNative(true);return;}
        const auto eligible=(int(*)(void*,void*,int,int))(*(void***)source)[0x2C0/8];
        const BYTE* expected=sPhysicalNativeBase+(slot?0x35FB20:0x2FE390);
        if((BYTE*)eligible!=expected||!eligible(source,source+0x118,0,0)){CompletePhysicalNative(true);return;}
        if(slot==0){
            void** self=*(void***)(source+0xA0);
            const auto playerEvent=(void(*)(void*,unsigned char,int,unsigned char,int))
                (*(void***)player)[0x10C8/8];
            if(!self||*self!=source+0xA0||(BYTE*)playerEvent!=sPhysicalNativeBase+0x1FE770){
                CompletePhysicalNative(true);return;
            }
            InterlockedExchangePointer(&sPhysicalNativeObject,source);invoked=true;
            // The animation callback dereferences a HUD object absent while
            // holstered (fault107). Its native gameplay helpers are independent:
            // consume also queues the normal deferred launch and retains owner
            // attribution (normal133, isolated holstered137). This is not a
            // manual inventory decrement or an alternate projectile factory.
            HookedPhysicalNativeConsume(source+0xA50,source+0x118,-1.f,0);
            sPhysicalNativeKnifeNotify(source+0x4F0,source+0xA0,source+0x118);
            // Preserve the normal callback's player event using its live native
            // identifier; skip only HUD/model animation work.
            playerEvent(player,0,*(int*)(sPhysicalNativeBase+0xD076A4),4,1);
        }else{
            BYTE* descriptor=*(BYTE**)(source+0x1B8);
            if(!descriptor){CompletePhysicalNative(true);return;}
            descriptor-=0xA8;
            const float strength=*(float*)(descriptor+(source[0x708]==0x47?0x12C4:0x12C0));
            if(!std::isfinite(strength)){CompletePhysicalNative(true);return;}
            void* prepared=nullptr;
            sPhysicalNativeGrenade(source,&prepared,1,0,1,0,0,-1.f,1);
            if(!prepared){CompletePhysicalNative(true);return;}
            InterlockedExchangePointer(&sPhysicalNativeObject,prepared);
            // Clone-disabled release REQUIRES this initialized output slot.
            void* released=prepared;
            invoked=true;sPhysicalNativeGrenade(source,&released,0,0,0,0,0,strength,0);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){CompletePhysicalNative(true);return;}
    if(!invoked||!InterlockedCompareExchange(&sPhysicalNativeConsumed,0,0)){CompletePhysicalNative(true);return;}
    if(InterlockedCompareExchange(&sPhysicalNativeLaunchAttempted,0,0))CompletePhysicalNative(false);
    else InterlockedExchange(&sPhysicalNativePhase,3);
}
