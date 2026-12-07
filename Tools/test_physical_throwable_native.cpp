#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <intrin.h>
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowables.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableHandFrame.h"
namespace VRMenu { bool IsOpen(){return false;} }
static bool IsPauseMenuExpected(){return false;}
static bool IsNativeMainMenuActive(){return false;}
static bool IsJournalPresented(){return false;}
struct WeaponNativeSnapshot {void* equipment=nullptr;bool quiet=false;};
namespace BodyThrowableDisplay {struct Stock {unsigned known=0,counts[4]={};};}
static bool ResolveMetroPlayer(void**){return false;}
static bool ReadWeaponNative(void*,WeaponNativeSnapshot*){return false;}
static bool ReadThrowableStock(void*,BodyThrowableDisplay::Stock*){return false;}
struct HookManager {template<class T> DWORD Hook(SIZE_T*,LPVOID*,void*,T){return ERROR_NOT_SUPPORTED;}void Unhook(SIZE_T){} };
static HookManager cHookMgr;
struct FrameGlobal {unsigned frame_no=10;};
static FrameGlobal globalFrame;static FrameGlobal* G=&globalFrame;
static PhysicalThrowables::HandFrame currentHand;
static bool trackingAvailable=true;
static bool GetPhysicalThrowableHand(bool right,PhysicalThrowables::HandFrame* out){
    if(!trackingAvailable||!right)return false;*out=currentHand;return true;
}
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableNative.inl"
static unsigned checks=0,originalLaunches=0,velocityCalls=0,originalConsumes=0;
static int launchResult=1;
static bool expectedLaunchScope=false,raiseLaunch=false;
static bool raiseAngular=false,applyAngular=true;
static unsigned angularCalls=0,bodyAngularCalls=0;
static float lastVelocity[3]={},lastAngular[3]={};
static void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"native boundary check %u failed\n",checks);std::exit(1);}}
static void OriginalBodyAngular(void*,const float* v){
    ++bodyAngularCalls;std::memcpy(lastAngular,v,sizeof(lastAngular));
    if(raiseAngular)RaiseException(0xE0000002,0,0,nullptr);
}
static void OriginalAngular(void* physics,const float* v){
    ++angularCalls;
    PhysicalNativeBodyAngularCall(physics,v,sPhysicalNativeBase+0x7531E3);
}
static int OriginalLaunch(void* component,int,float,const float*){
    ++originalLaunches;
    check((sPhysicalNativeSweepScope!=nullptr)==expectedLaunchScope);
    if(expectedLaunchScope){
        check(sPhysicalNativeSweepScope->object==(BYTE*)component-0xA50);
        check(sPhysicalNativeSweepScope->player==sPhysicalNativeRequest.player);
    }
    if(raiseLaunch)RaiseException(0xE0000001,0,0,nullptr);
    if(expectedLaunchScope&&applyAngular&&launchResult){
        const float original[3]={0,0,7};
        PhysicalNativeAngularCall(*(void**)((BYTE*)component-0xA50+0x318),original,true);
    }
    return launchResult;
}
static bool CatchLaunchFault(void* component){
    __try {HookedPhysicalNativeLaunch(component,1,1,nullptr);}
    __except(EXCEPTION_EXECUTE_HANDLER){return true;}
    return false;
}
static DWORD WINAPI CheckOtherThread(void*){return !sPhysicalNativeSweepScope&&!sPhysicalNativeAngularScope?0:1;}
static bool CatchAngularFault(void* physics,bool selected=true){
    const float original[3]={0,0,7};
    __try {PhysicalNativeAngularCall(physics,original,selected);}
    __except(EXCEPTION_EXECUTE_HANDLER){return true;}
    return false;
}
static ULONG_PTR OriginalConsume(void* component,void*,float,int skip){++originalConsumes;if(!skip)--*(unsigned*)((BYTE*)component+0xCC);return 17;}
static void Velocity(void*,const float* v){++velocityCalls;std::memcpy(lastVelocity,v,sizeof(lastVelocity));}
static void OtherVelocity(void*,const float*){}
static unsigned aimCalls=0;
static void* localHelsingPlayer=nullptr;
static bool ApplyHelsingReleaseAim(void* arrow,void* player,float* position,float* direction,float* right){
    if(!arrow||player!=localHelsingPlayer)return false;
    position[0]=11;direction[1]=-1;right[2]=0;
    return true;
}
static void OriginalAim(void*,float* position,float* direction,float* right){
    ++aimCalls;
    const float p[4]={7,8,9,10},d[4]={1,2,3,4},r[4]={5,6,7,8};
    memcpy(position,p,sizeof(p));memcpy(direction,d,sizeof(d));memcpy(right,r,sizeof(r));
}
static unsigned deferredCalls=0,deferredScenario=0;
static void OriginalDeferred(void* component,const float* spin,float strength,int launch,int returnStock,int lifetime){
    ++deferredCalls;check(strength==.25f&&returnStock==1&&lifetime==3000);
    check(launch==0||launch==1);
    if(deferredScenario==5)RaiseException(0xE0000003,0,0,nullptr);
    if(*((BYTE*)component+0xC9)){
        if(launch)HookedPhysicalNativeLaunch(component,lifetime,strength,spin);
        *((BYTE*)component+0xC9)=0;
    }
    if(deferredScenario==4){
        // A render acknowledgement/new queue may occur before the old native
        // helper returns. Even reusing the same actor cannot finish that request.
        PhysicalNativeRequest next=sPhysicalNativeRequest;next.request++;
        CompletePhysicalNative(true);PhysicalNativeResult old;
        check(TakePhysicalNativeResult(&old));check(QueuePhysicalNativeRelease(&next));
        sPhysicalNativePhase=3;
    }
}
static bool CatchDeferredFault(void* component){
    __try {HookedPhysicalNativeDeferred(component,nullptr,.25f,0,1,3000);}
    __except(EXCEPTION_EXECUTE_HANDLER){return true;}
    return false;
}
static void* predicatePlayer=nullptr;
static void* predicateChild=nullptr;
static unsigned predicateCalls=0;
static void* predicateArgument=nullptr;
static bool NativePredicate(void* opaque,void* argument,void* candidate){
    ++predicateCalls;check(argument==predicateArgument);
    if(candidate==predicateChild)candidate=predicatePlayer;
    return candidate&&candidate!=*(void**)opaque;
}
static unsigned poseCalls=0,originalSweep=0;
static void OriginalPose(void*,float* pose,unsigned* sweep,const float*){
    ++poseCalls;std::memset(pose,0,64);if(sweep)*sweep=originalSweep;
}
int main(){
    const auto dispatch=&DispatchPhysicalNative;check(dispatch!=nullptr);
    check(!InstallPhysicalNative()); // Test executable must fail the Metro byte guards.
    static_assert(sizeof(PhysicalNativeRequest)==144,"Private release request ABI");
    static_assert(sizeof(PhysicalNativeResult)==16,"Native receipt ABI");
    alignas(16) BYTE object[0xB60]={},player[0x100]={},unrelated[0xB60]={};
    void* owner=(BYTE*)player+0xA0;void** ownerReference=&owner;
    void* physicsTable[12]={};void** physics=physicsTable;
    *(void***)(object+0x118)=ownerReference;object[0x4DA]=3;
    *(void**)(object+0xA50+0xA8)=object;*(void**)(object+0x318)=&physics;
    sPhysicalNativeBase=(BYTE*)(reinterpret_cast<ULONG_PTR>(&Velocity)-0x753350);
    sPhysicalNativeLaunch=OriginalLaunch;sPhysicalNativeConsume=OriginalConsume;sPhysicalNativeReady=1;
    sPhysicalNativeAngular=OriginalAngular;sPhysicalNativeBodyAngular=OriginalBodyAngular;
    currentHand.valid=true;currentHand.frame=10;currentHand.recenter=3;currentHand.device=2;currentHand.epoch=7;currentHand.generation=11;
    PhysicalNativeRequest request;request.request=1;request.player=player;request.item=PhysicalThrowables::Item::Grenade;
    request.pose[0]=request.pose[5]=request.pose[10]=request.pose[15]=1;
    request.velocity[0]=2;request.velocity[1]=-3;request.velocity[2]=4;request.frame={10,3,2,1,7,11};
    request.angularVelocity[0]=1;request.angularVelocity[1]=2;request.angularVelocity[2]=3;
    check(QueuePhysicalNativeRelease(&request));check(!QueuePhysicalNativeRelease(&request));
    PhysicalNativeResult receipt;check(!TakePhysicalNativeResult(&receipt));
    CompletePhysicalNative(true);check(TakePhysicalNativeResult(&receipt));check(receipt.request==1&&receipt.rejected&&!receipt.consumed&&!receipt.launched);check(!TakePhysicalNativeResult(&receipt));
    request.request=2;trackingAvailable=false;check(!QueuePhysicalNativeRelease(&request));trackingAvailable=true;
    currentHand.recenter++;check(!QueuePhysicalNativeRelease(&request));currentHand.recenter--;
    currentHand.epoch++;check(!QueuePhysicalNativeRelease(&request));currentHand.epoch--;
    currentHand.generation++;check(!QueuePhysicalNativeRelease(&request));currentHand.generation--;
    currentHand.device++;check(!QueuePhysicalNativeRelease(&request));currentHand.device--;
    G->frame_no=12;currentHand.frame=12;check(!QueuePhysicalNativeRelease(&request));G->frame_no=10;currentHand.frame=10;
    check(!QueuePhysicalNativeRelease(nullptr));
    request.angularVelocity[0]=NAN;check(!QueuePhysicalNativeRelease(&request));request.angularVelocity[0]=1;
    // Native success, native rejection, and successful native launch with an
    // unsupported velocity setter must each yield a terminal, truthful receipt.
    for(unsigned scenario=0;scenario<3;++scenario){
        request.request=2+scenario;check(QueuePhysicalNativeRelease(&request));
        sPhysicalNativePhase=scenario==1?3:2;sPhysicalNativeObject=object;
        originalLaunches=velocityCalls=originalConsumes=0;launchResult=scenario==1?0:1;
        physicsTable[8]=scenario==2?(void*)OtherVelocity:(void*)Velocity;
        *(unsigned*)(object+0xA50+0xCC)=2;
        check(HookedPhysicalNativeConsume(object+0xA50,player,1,0)==17);
        check(originalConsumes==1&&sPhysicalNativeConsumed==1&&*(unsigned*)(object+0xA50+0xCC)==1);
        expectedLaunchScope=true;
        const float spin[4]={};check(HookedPhysicalNativeLaunch(object+0xA50,1,1,spin)==launchResult);
        check(!sPhysicalNativeSweepScope);expectedLaunchScope=false;
        check(originalLaunches==1&&sPhysicalNativeLaunchAttempted==1);
        check(velocityCalls==(scenario==0?1u:0u));
        if(scenario==0)for(unsigned i=0;i<3;++i)check(lastVelocity[i]==request.velocity[i]);
        if(scenario!=1)for(unsigned i=0;i<3;++i)check(lastAngular[i]==request.angularVelocity[i]);
        check(!sPhysicalNativeAngularScope);
        CompletePhysicalNative(false);check(TakePhysicalNativeResult(&receipt));
        check(receipt.consumed&&receipt.launched==(scenario!=1)&&receipt.rejected==(scenario!=0));
        check(!QueuePhysicalNativeRelease(&request));
    }
    // A different component still reaches the original functions, with no
    // override, native ownership receipt, or duplicate consumption.
    request.request=5;check(QueuePhysicalNativeRelease(&request));sPhysicalNativePhase=2;sPhysicalNativeObject=object;
    originalLaunches=velocityCalls=originalConsumes=0;launchResult=1;physicsTable[8]=(void*)Velocity;
    *(unsigned*)(unrelated+0xA50+0xCC)=2;
    check(HookedPhysicalNativeConsume(unrelated+0xA50,player,1,0)==17);
    check(HookedPhysicalNativeLaunch(unrelated+0xA50,1,1,nullptr)==1);
    check(originalConsumes==1&&originalLaunches==1&&velocityCalls==0);
    check(!sPhysicalNativeConsumed&&!sPhysicalNativeLaunchAttempted&&!sPhysicalNativeLaunched);
    CompletePhysicalNative(true);check(TakePhysicalNativeResult(&receipt));
    // The scoped callback retains the native ignore predicate and normalizes
    // player-owned children through the same original predicate. It never
    // changes a different actor, caller, callback, or thread's query.
    void* ignored=object;void* child=unrelated;void* other=&receipt;
    predicatePlayer=player;predicateChild=child;predicateArgument=&request;
    sPhysicalNativePredicate=NativePredicate;
    PhysicalNativeFilter original={&ignored,NativePredicate};
    PhysicalNativeSweepScope scope={object,player};
    const void* caller=sPhysicalNativeBase+0x7289BD;
    check(!PhysicalNativeSelectSweep(&original,caller));
    sPhysicalNativeSweepScope=&scope;
    HANDLE otherThread=CreateThread(nullptr,0,CheckOtherThread,nullptr,0,nullptr);
    check(otherThread!=nullptr);check(WaitForSingleObject(otherThread,5000)==WAIT_OBJECT_0);
    DWORD threadResult=1;check(GetExitCodeThread(otherThread,&threadResult)&&threadResult==0);CloseHandle(otherThread);
    check(PhysicalNativeSelectSweep(&original,caller));
    check(!PhysicalNativeSelectSweep(&original,sPhysicalNativeBase+0x7289BC));
    check(!PhysicalNativeSelectSweep(nullptr,caller));
    ignored=other;check(!PhysicalNativeSelectSweep(&original,caller));ignored=object;
    PhysicalNativeFilter otherPredicate={&ignored,nullptr};
    check(!PhysicalNativeSelectSweep(&otherPredicate,caller));
    // Exact original facade/caller ownership and thread-local scope are both
    // necessary. An unrelated actor or a different call retains native spin.
    const float nativeSpin[3]={0,0,7},outerSpin[3]={4,5,6};
    check(PhysicalNativeSelectAngular(&physics,sPhysicalNativeBase+0x263FDF));
    check(!PhysicalNativeSelectAngular(unrelated,sPhysicalNativeBase+0x263FDF));
    check(!PhysicalNativeSelectAngular(&physics,sPhysicalNativeBase+0x263FDE));
    check(PhysicalNativeSelectBodyAngular(nativeSpin,sPhysicalNativeBase+0x7531E3)==nativeSpin);
    sPhysicalNativeAngularScope=outerSpin;
    check(PhysicalNativeSelectBodyAngular(nativeSpin,sPhysicalNativeBase+0x7531E3)==outerSpin);
    check(PhysicalNativeSelectBodyAngular(nativeSpin,sPhysicalNativeBase+0x7531E2)==nativeSpin);
    PhysicalNativeAngularCall(&physics,nativeSpin,true);
    check(sPhysicalNativeAngularScope==outerSpin);
    for(unsigned i=0;i<3;++i)check(lastAngular[i]==sPhysicalNativeRequest.angularVelocity[i]);
    sPhysicalNativeAngularScope=nullptr;sPhysicalNativeAngularApplied=0;
    PhysicalNativeAngularCall(&physics,nativeSpin,false);
    for(unsigned i=0;i<3;++i)check(lastAngular[i]==nativeSpin[i]);
    check(!sPhysicalNativeAngularApplied);
    sPhysicalNativeAngularScope=outerSpin;
    PhysicalNativeAngularCall(unrelated,nativeSpin,false);
    check(sPhysicalNativeAngularScope==outerSpin);
    for(unsigned i=0;i<3;++i)check(lastAngular[i]==nativeSpin[i]);
    check(!sPhysicalNativeAngularApplied);
    raiseAngular=true;check(CatchAngularFault(unrelated,false));
    check(sPhysicalNativeAngularScope==outerSpin);raiseAngular=false;
    sPhysicalNativeAngularScope=nullptr;
    // Native launch without an owned child angular call cannot claim that the
    // physical release was fully applied.
    sPhysicalNativeLaunchAttempted=sPhysicalNativeLaunched=sPhysicalNativeVelocityApplied=1;
    CompletePhysicalNative(false);check(sPhysicalNativeResult.rejected);
    sPhysicalNativePhase=2;
    sPhysicalNativeAngularScope=outerSpin;raiseAngular=true;
    otherThread=CreateThread(nullptr,0,CheckOtherThread,nullptr,0,nullptr);
    check(otherThread&&WaitForSingleObject(otherThread,5000)==WAIT_OBJECT_0);
    check(GetExitCodeThread(otherThread,&threadResult)&&threadResult==0);CloseHandle(otherThread);
    check(CatchAngularFault(&physics));check(sPhysicalNativeAngularScope==outerSpin);
    raiseAngular=false;sPhysicalNativeAngularScope=nullptr;
    PhysicalNativeSweepFilter selected={&original,player};
    predicateCalls=0;check(!PhysicalNativeSweepCandidate(&selected,predicateArgument,object));check(predicateCalls==1);
    predicateCalls=0;check(!PhysicalNativeSweepCandidate(&selected,predicateArgument,player));check(predicateCalls==2);
    predicateCalls=0;check(!PhysicalNativeSweepCandidate(&selected,predicateArgument,child));check(predicateCalls==2);
    predicateCalls=0;check(PhysicalNativeSweepCandidate(&selected,predicateArgument,other));check(predicateCalls==2);
    predicateCalls=0;check(!PhysicalNativeSweepCandidate(&selected,predicateArgument,nullptr));check(predicateCalls==1);
    // Native exceptions cannot leave the callback scope installed on this thread.
    sPhysicalNativePhase=2;sPhysicalNativeObject=object;
    expectedLaunchScope=raiseLaunch=true;
    check(CatchLaunchFault(object+0xA50));
    check(sPhysicalNativeSweepScope==&scope);
    expectedLaunchScope=raiseLaunch=false;
    sPhysicalNativeSweepScope=nullptr;
    // The real knife is native type0 with the same A50 component as grenades.
    // Its existing sweep flag stays authoritative; unrelated knives are untouched.
    sPhysicalNativeSlot=0;sPhysicalNativeRequest.item=PhysicalThrowables::Item::Knife;
    object[0x4DA]=0;originalSweep=1;
    sPhysicalKnifePose=OriginalPose;sPhysicalGrenadePose=OriginalPose;
    float produced[16]={};unsigned sweep=7;poseCalls=0;
    HookedPhysicalKnifePose(object+0xA50,produced,&sweep,nullptr);
    check(poseCalls==1&&sweep==1);
    check(!std::memcmp(produced,sPhysicalNativeRequest.pose,sizeof(produced)));
    sweep=7;HookedPhysicalKnifePose(unrelated+0xA50,produced,&sweep,nullptr);
    check(poseCalls==2&&sweep==1);check(produced[0]==0&&produced[15]==0);
    sPhysicalNativeSlot=1;sPhysicalNativeRequest.item=PhysicalThrowables::Item::Grenade;object[0x4DA]=3;
    originalSweep=0;
    HookedPhysicalGrenadePose(object+0xA50,produced,&sweep,nullptr);
    check(poseCalls==3&&sweep==0);
    check(!std::memcmp(produced,sPhysicalNativeRequest.pose,sizeof(produced)));
    check(PhysicalNativeType(PhysicalThrowables::Item::Knife)==0);
    check(PhysicalNativeType(PhysicalThrowables::Item::Grenade)==3);
    check(PhysicalNativeType(PhysicalThrowables::Item::Sticky)==9);
    check(PhysicalNativeType(PhysicalThrowables::Item::Incendiary)==13);
    sPhysicalNativeDeferred=OriginalDeferred;sPhysicalNativeReady=1;
    sPhysicalNativeSweepScope=nullptr;expectedLaunchScope=false;
    // A native no-launch return is terminal, without inventory mutation/refund.
    for(unsigned scenario=0;scenario<6;++scenario){
        deferredScenario=scenario;sPhysicalNativePhase=0;request.request=100+scenario*2;
        request.item=PhysicalThrowables::Item::Grenade;object[0x4DA]=3;
        check(QueuePhysicalNativeRelease(&request));sPhysicalNativePhase=3;sPhysicalNativeObject=object;
        object[0xA50+0xC9]=scenario==2?0:1;unrelated[0xA50+0xC9]=1;
        sPhysicalNativeConsumed=1;deferredCalls=0;
        const unsigned stockBefore=*(unsigned*)(object+0xA50+0xCC);
        if(scenario==5){check(CatchDeferredFault(object+0xA50));check(!sPhysicalNativeDeferredFinished);}
        else{
            if(scenario==1)expectedLaunchScope=true;
            HookedPhysicalNativeDeferred((scenario==3?unrelated:object)+0xA50,nullptr,.25f,scenario==1?1:0,1,3000);
            expectedLaunchScope=false;
            check(sPhysicalNativeDeferredFinished==(scenario<2?1:0));
            if(scenario==0){
                DispatchPhysicalNative();check(TakePhysicalNativeResult(&receipt));
                check(receipt.request==request.request&&receipt.consumed&&!receipt.launched&&receipt.rejected);
            }
            if(scenario==1){
                DispatchPhysicalNative();check(TakePhysicalNativeResult(&receipt));
                check(receipt.consumed&&receipt.launched&&!receipt.rejected);
            }
        }
        check(deferredCalls==1);check(*(unsigned*)(object+0xA50+0xCC)==stockBefore);
        if(sPhysicalNativePhase!=0){CompletePhysicalNative(true);check(TakePhysicalNativeResult(&receipt));}
    }
    // Head aiming changes only this owned launch's forward/right outputs.
    // Original provider position, fourth lanes, unrelated callers and physical
    // mode all remain unchanged. Native strength/velocity/spin stay native.
    sPhysicalNativeAim=OriginalAim;sPhysicalNativeHeadOnly=true;
    sPhysicalNativeAimCaller=sPhysicalNativeBase+0x263CB7;
    const PhysicalNativeSweepScope aimScope={object,request.player};
    float p[4],d[4],r[4];sPhysicalNativeRequest.pose[0]=1;sPhysicalNativeRequest.pose[1]=0;sPhysicalNativeRequest.pose[2]=0;
    sPhysicalNativeRequest.pose[8]=0;sPhysicalNativeRequest.pose[9]=0;sPhysicalNativeRequest.pose[10]=1;
    for(unsigned scenario=0;scenario<5;++scenario){
        sPhysicalNativeSweepScope=scenario==1?nullptr:&aimScope;
        sPhysicalNativeHeadOnly=scenario!=3;
        PhysicalNativeAimCall(scenario==2?unrelated:request.player,p,d,r,
            sPhysicalNativeBase+(scenario==4?0x263CB8:0x263CB7));
        check(p[0]==7&&p[1]==8&&p[2]==9&&p[3]==10);
        check(d[3]==4&&r[3]==8);
        check(scenario?d[0]==1&&d[1]==2&&d[2]==3:d[0]==0&&d[1]==0&&d[2]==1);
        check(scenario?r[0]==5&&r[1]==6&&r[2]==7:r[0]==1&&r[1]==0&&r[2]==0);
    }
    check(aimCalls==5);sPhysicalNativeSweepScope=nullptr;sPhysicalNativeHeadOnly=true;
    localHelsingPlayer=player;sReleasingHelsingArrow=object;
    PhysicalNativeAimCall(player,p,d,r,sPhysicalNativeAimCaller);
    check(p[0]==11&&d[1]==-1&&r[2]==0&&p[3]==10&&d[3]==4&&r[3]==8);
    PhysicalNativeAimCall(player,p,d,r,sPhysicalNativeAimCaller+1);
    check(p[0]==7&&d[1]==2&&r[2]==7);
    PhysicalNativeAimCall(unrelated,p,d,r,sPhysicalNativeAimCaller);
    check(p[0]==7&&d[1]==2&&r[2]==7);
    sReleasingHelsingArrow=nullptr;localHelsingPlayer=nullptr;
    sPhysicalNativePhase=0;request.request=200;
    check(!QueuePhysicalNativeRelease(&request));check(QueueHeadAimedNativeRelease(&request));
    sPhysicalNativeObject=object;sPhysicalNativePhase=2;expectedLaunchScope=true;applyAngular=false;
    const unsigned priorVelocity=velocityCalls,priorAngular=angularCalls;
    check(HookedPhysicalNativeLaunch(object+0xA50,3000,.25f,nullptr)==1);
    check(velocityCalls==priorVelocity&&angularCalls==priorAngular);
    check(!sPhysicalNativeVelocityApplied&&!sPhysicalNativeAngularApplied);
    sPhysicalNativeConsumed=1;CompletePhysicalNative(false);check(TakePhysicalNativeResult(&receipt));
    check(receipt.request==200&&receipt.consumed&&receipt.launched&&!receipt.rejected);
    sPhysicalNativeHeadOnly=false;expectedLaunchScope=false;
    std::printf("Physical/native head-aim boundary: %u checks passed\n",checks);return 0;
}
