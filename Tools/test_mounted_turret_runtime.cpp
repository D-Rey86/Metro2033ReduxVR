// Execute the production adapter against native-layout value fixtures. This
// tests lifecycle/collision/lease integration, not GPU or headset acceptance.
#define NOMINMAX
#include <windows.h>
#pragma comment(lib,"user32.lib")
#include <intrin.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <atomic>
#include "../ThirdParty/3Dmigoto/DirectX11/MetroCrashDump.h"
#include "../ThirdParty/3Dmigoto/DirectX11/MountedTurretNative.h"
#include "../ThirdParty/3Dmigoto/DirectX11/WorldCollisionRig.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentBodyFrame.h"
#include "../ThirdParty/3Dmigoto/DirectX11/GameplayHaptics.h"
#define require(x) do{if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
struct TestSystem {
    bool available=true;
    bool IsInputAvailable()const{return available;}
} fixtureSystem;
static TestSystem* sVRSystem=&fixtureSystem;
struct TestGlobals {
    HWND hWnd=nullptr;
    unsigned frame_no=0;bool vrCachedViewValid=true,vrStereoParamsValid=true;
    float vrCachedView3x4[12]={},vrCachedViewEyeOffset[3]={};
} globals;
static TestGlobals* G=&globals;
namespace StereoTwin {static LONG gViewGeneration=1;}
namespace VRMenu {struct Settings {bool gamepadMode=false,leftHandedMode=false,trolleyBodyTurn=true;int trolleyTurnPercent=100,trolleyStickPercent=100;};
static Settings settings;static const Settings& GetSettings(){return settings;}
static bool LeftHandedActive(){return settings.leftHandedMode;}}
struct EquipmentSnapshot {EquipmentBody::Frame body;float head[12]={},left[12]={},right[12]={};bool leftValid=true,rightValid=true;};
static unsigned sChargerInputLeftIndex=1,sHealingInputRightIndex=2;
static std::vector<BYTE> game(0xd10000),fixturePlayer(0x1600),gun(0x900),visual(0x110),resource(0x100),fixtureUsable(0x190),skin(19*144),name(64);
static void *gunRef=nullptr,*fixturePlayerRef=nullptr,*usableRef=nullptr;
static bool tracking[2]={true,true},holstered=true,handLatch=false,fixtureAllowed=true;
static bool gameplay=true;static unsigned gameplayConfirmations=0;
static void** fixturePlatformCell=nullptr;
static float fixtureTurn=0,lastPlatformSpeed=0;
static unsigned platformPositive=0,platformNegative=0,platformStops=0;
static MountedTurret::Point points[2];
template<class T> static void put(std::vector<BYTE>& b,size_t off,T value){std::memcpy(b.data()+off,&value,sizeof(value));}
static bool ResolveMetroPlayer(void** out){*out=fixturePlayer.data();return true;}
static bool GetEquipmentSnapshot(EquipmentSnapshot& out,unsigned){out={};out.body.valid=true;out.body.epoch=1;
    out.leftValid=tracking[0];out.rightValid=tracking[1];return true;}
static unsigned GetControllerRecenterGeneration(){return 1;}
static float GetTrackingWorldScale(){return 1;}
static bool GetControllerHandModelPoseHeadRelative(bool left,float out[12]){
    const unsigned side=left?0:1;if(!tracking[side])return false;
    auto p=HandFingerPose::Identity();p.m[3]=points[side].x;p.m[7]=points[side].y;p.m[11]=-points[side].z;
    std::memcpy(out,p.m,48);return true;
}
static bool WeaponHolsterSuppressFire(){return holstered;}
static bool IsNativePrimaryEmptyForFreeHand(){return holstered;}
static bool IsGameplayModeActive(){return gameplay;}
static void NotifyGameplayHUDConfirmed(){gameplay=true;++gameplayConfirmations;}
static bool MetroNativeLookInputAllowed(BYTE*){return fixtureAllowed;}
static bool ScriptedHandPerformanceActive(){return handLatch;}
static void LogInfo(const char*,...){}
static const BYTE* HapticEntity(const void* reference){
    const auto cell=reference?*static_cast<const BYTE*const*>(reference):nullptr;
    return cell?*reinterpret_cast<const BYTE*const*>(cell)-0xa0:nullptr;
}
static unsigned recoilCount=0;
static GameplayHaptics::Pattern recoil{};
static void QueueGameplayHaptics(GameplayHaptics::EventKind event,GameplayHaptics::Pattern pattern){
    require(event==GameplayHaptics::EventKind::WeaponFire);++recoilCount;recoil=pattern;
}
static MountedTurretNative::AngularBounds::Evaluate trampoline_NativeAngularUpdate=nullptr;
struct HookFixture {
    template<class F> DWORD Hook(SIZE_T*,LPVOID*,LPVOID,F){return ERROR_NOT_SUPPORTED;}
    void Unhook(SIZE_T){}
} cHookMgr;
static unsigned pairFirst=~0u;
static bool GetAlternateEyeActorPairFrame(unsigned* first){
    *first=pairFirst;return pairFirst!=~0u;
}
static float ReadVestHealth(const void*){return 1.f;}
#include "../ThirdParty/3Dmigoto/DirectX11/NativeMountedTurretRuntime.inl"
static unsigned presses=0,releases=0,shots=0;
static unsigned aims=0,publishes=0,aimsAtPublish=0;
static float lastAim[3]={};
static void Neutral(void*,float* pitch,float* yaw){*pitch=0;*yaw=0;}
static void RecordAim(void*,const float* angles){++aims;memcpy(lastAim,angles,sizeof(lastAim));}
static void RecordPublish(void*){++publishes;aimsAtPublish=aims;}
static void Evaluate(void*,float* angle,float* pending,float reference,float factor,bool bounded,
    const float* hard,bool,const float*,float multiplier){
    *angle+=*pending*factor*multiplier;
    if(bounded)*angle=(std::max)(reference+hard[0],(std::min)(reference+hard[1],*angle));
    *pending=0;
}
static void* Assign(void** destination,void* entity){
    *destination=entity?(fixturePlatformCell&&entity==static_cast<BYTE*>(*fixturePlatformCell)-0xa0
        ?fixturePlatformCell:&gunRef):nullptr;return *destination;
}
static void RotatePositive(void*,float speed,unsigned duration){require(duration==0);lastPlatformSpeed=speed;++platformPositive;}
static void RotateNegative(void*,float speed,unsigned duration){require(duration==0);lastPlatformSpeed=speed;++platformNegative;}
static void RotateButtons(void*,bool left,bool right){require(!left&&!right);++platformStops;}
static void Press(void*,const void*){++presses;}
static void Release(void*,const void*){++releases;}
static bool RecordAction(void*,int action,int flags,int){if(action==29&&flags==1)++shots;return true;}
struct ShotCall {
    void* weapon=nullptr;const float *origin=nullptr,*direction=nullptr,*basis=nullptr;
    float spread=0;void *args[4]={};int flags[3]={};
} shotCall;
static uintptr_t RecordShot(void* weapon,const float* origin,const float* direction,const float* basis,float spread,
    void* a6,void* a7,void* a8,void* a9,int a10,int a11,int a12){
    shotCall={weapon,origin,direction,basis,spread,{a6,a7,a8,a9},{a10,a11,a12}};
    return uintptr_t(0x123456789abcdef0ull);
}
static void NativeState(unsigned flags,bool usingGun){
    put(gun,0x4a0,flags);put(gun,0x4b3,BYTE(usingGun));
    if(usingGun){put(gun,0x4c0,&fixturePlayerRef);put(fixturePlayer,0xf78,&gunRef);put(fixturePlayer,0xf90,WORD(0xffff));}
}
static unsigned trolleyHands=0;
static bool stationaryFocus=false;
static unsigned Tick(bool left,bool right,unsigned dt=16){
    ++G->frame_no;unsigned time=0;std::memcpy(&time,game.data()+0xd076a4,4);put(game,0xd076a4,time+dt);
    const auto mask=UpdateMountedTurretInput(tracking[0],tracking[1],left,right,0,false,fixtureTurn,&trolleyHands,&stationaryFocus);
    DispatchMountedTurretInput();return mask;
}
int main(){
    // A fixture must never arm the unhandled-exception filter. Check that
    // event wrap preserves the newest entry and never waits on a producer.
    require(!MetroCrashDump::Install());
    for(unsigned i=0;i<513;++i)MetroCrashDump::Record("mount",i,3);
    require(MetroCrashDump::used==512&&MetroCrashDump::history[0].frame==512);
    AcquireSRWLockShared(&MetroCrashDump::historyLock);
    MetroCrashDump::Record("busy",514,0);
    ReleaseSRWLockShared(&MetroCrashDump::historyLock);
    require(MetroCrashDump::cursor==1);
    using namespace MountedTurretRuntime;
    const auto identity=HandFingerPose::Identity();std::memcpy(G->vrCachedView3x4,identity.m,48);
    gunRef=gun.data()+0xa0;fixturePlayerRef=fixturePlayer.data()+0xa0;usableRef=fixtureUsable.data()+0x88;
    put(gun,0,game.data()+0xa1cfa0);put(gun,0xa0,&gunRef);put(gun,0x100,visual.data());put(gun,0x4b8,&usableRef);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)put(gun,0xc0+(c*4+r)*4,identity.m[r*4+c]);
    put(fixturePlayer,0xa0,&fixturePlayerRef);put(fixturePlayer,0x308,1.f);
    put(visual,0,game.data()+0xc0c310);put(visual,0x70,name.data());put(visual,0x100,resource.data());
    std::memcpy(name.data()+0x14,"dynamic\\wpn\\wpn_dshk",sizeof("dynamic\\wpn\\wpn_dshk"));
    put(resource,0x50,skin.data());put(resource,0x89,BYTE(19));
    std::memcpy(skin.data()+16*144,identity.m,48);std::memcpy(skin.data()+16*144+48,identity.m,48);
    put(fixtureUsable,0,game.data()+0xb4d390);put(fixtureUsable,0x88,&usableRef);put(fixtureUsable,0x180,&gunRef);
    put(fixtureUsable,0x168,-.6f);put(fixtureUsable,0x16c,.6f);put(fixtureUsable,0x170,-.9f);put(fixtureUsable,0x174,.25f);
    api.base=game.data();api.assign=Assign;api.press=Press;api.release=Release;
    void* shooter=&fixturePlayerRef;
    void* otherShooter=&gunRef;
    NoteMountedRecoil(api.base+0x37670c,&otherShooter,3);
    NoteMountedRecoil(api.base+0x37670b,&shooter,3);
    require(recoilCount==0);
    NoteMountedRecoil(api.base+0x37670c,&shooter,0);
    require(recoilCount==1&&recoil.weaponUs>0&&recoil.supportUs==0);
    NoteMountedRecoil(api.base+0x37670c,&shooter,3);
    require(recoilCount==2&&recoil.supportUs>0);
    ready=1;attempted=true;originalAction=RecordAction;pose.valid=true;
    ObserveMountedTurretAngular(nullptr,nullptr,0,1,false,nullptr,false,nullptr,1);
    require(!bounds[0].valid&&!bounds[1].valid);
    for(auto& p:pose.grips)p=identity;
    for(auto& p:pose.skin)p=identity;

    // Input may run before the next alternate eye's camera is written.
    // Both cached eye views must produce the same world-space hand point.
    points[0]=points[1]={.12f,.08f,.15f};
    for(float offset:{-.0315f,.0315f}){
        G->vrCachedViewEyeOffset[0]=offset;
        G->vrCachedView3x4[3]=-offset;
        Tick(false,false);
        for(const auto& point:input.point)
            require(std::fabs(point.x-.12f)<1e-6f&&std::fabs(point.y-.08f)<1e-6f&&std::fabs(point.z-.15f)<1e-6f);
    }
    G->vrCachedViewEyeOffset[0]=G->vrCachedView3x4[3]=0;

    // The recorded .09-.22m approach must clear this gun before acquisition.
    points[0]=points[1]={0,0,.15f};Tick(false,false);
    require(MountedTurretCollision(&gunRef,0));require(MountedTurretCollision(&gunRef,1));
    Tick(false,false);Tick(true,true);require(!grips.Mask()); // no enlarged grab radius
    require(!MountedTurretCollision(&gunRef,2)); // personal gun collision unchanged
    void* wrongRef=fixturePlayer.data()+0xa0;require(!MountedTurretCollision(&wrongRef,0));
    Tick(false,false);points[0]=points[1]={0,0,.02f};Tick(false,false);
    Tick(true,true);require(grips.Mask()==3&&presses==1&&MountedTurretKeepsHolster());
    require(MountedTurretControllerHandsActive());require(MountedTurretHandHeld(true));
    float parent[12];require(ApplyMountedTurretHandPose(0,true,nullptr,0,parent));
    require(std::memcmp(parent,identity.m,48)==0);require(!shots);

    // Native mount phases 129/130 retain rigid hands; firing is not admitted.
    NativeState(129,true);Tick(true,true,160);require(releases==1&&grips.Mask()==3);
    require(MountedTurretControllerHandsActive()&&MountedTurretHandHeld(false));
    require(!MountedTurretIdleLookTarget(fixturePlayer.data()));
    // Entry aiming uses the same live native bounds and reaches the angle
    // writer BEFORE the native animation publisher, without advancing Use.
    std::vector<BYTE> camera(0x80),controller(8);
    put(fixturePlayer,0x640,camera.data());put(camera,0x68,unsigned(4));
    put(camera,0x58,controller.data());put(controller,0,game.data()+0xb44e90);
    api.neutral=Neutral;originalAim=RecordAim;originalPublishPose=RecordPublish;
    trampoline_NativeAngularUpdate=Evaluate;
    HookPublishPose(gun.data());require(!aims&&publishes==1); // no invented/stale bounds
    float limits[2]={-.6f,.6f};
    for(int axis=0;axis<2;++axis){
        ObserveMountedTurretAngular(controller.data(),reinterpret_cast<float*>(fixturePlayer.data()+0xf48+axis*4),
            0,.1f,true,limits,false,nullptr,1);
    }
    HookPublishPose(gun.data());require(aims==1&&aimsAtPublish==1&&anchorMask==3);
    input.point[0].x+=.005f;input.point[1].x+=.005f;
    HookPublishPose(gun.data());require(aims==2&&aimsAtPublish==2&&std::fabs(lastAim[1])>.1f);
    require(!wasMounted&&!fireSent&&!shots); // aiming does not unlock firing
    require(*reinterpret_cast<const unsigned*>(gun.data()+0x4a0)==129);
    const auto previousAims=aims;wantsUnmount=true;HookPublishPose(gun.data());
    require(aims==previousAims);wantsUnmount=false;
    NativeState(3,true);HookPublishPose(gun.data());require(aims==previousAims);
    NativeState(129,true);put(gun,0x4c0,&usableRef);HookPublishPose(gun.data());
    require(aims==previousAims);put(gun,0x4c0,&fixturePlayerRef);
    boundsFrame[0]-=2;HookPublishPose(gun.data());require(aims==previousAims);
    boundsFrame[0]=G->frame_no;
    NativeState(130,true);Tick(true,true,700);require(grips.Mask()==3&&MountedTurretHandHeld(true));
    for(unsigned i=0;i<2;++i)boundsFrame[i]=G->frame_no;
    HookPublishPose(gun.data());require(aims==previousAims+1);
    NativeState(81,true);Tick(true,true,700);require(wasMounted&&grips.Mask()==3&&trolleyHands==0);
    const auto mountedAims=aims;HookPublishPose(gun.data());require(aims==mountedAims); // no double integration
    for(unsigned i=0;i<2;++i)boundsFrame[i]=G->frame_no;
    const unsigned storedAnchor=anchorMask;float cameraAngles[3]={0,0,.125f};
    HookAim(gun.data(),cameraAngles);require(aims==mountedAims+1&&anchorMask==storedAnchor);
    HookPublishPose(gun.data());require(aims==mountedAims+1&&aimsAtPublish==aims);

    // Video119: native authored target captures shots inside a15-degree cone.
    // Physical firing restores the exact existing muzzle ray BEFORE native
    // dispersion, without changing the target reference or other shot inputs.
    float muzzle[16]={1,0,0,0,0,1,0,0,0,0,1,0,10,20,30,1};
    memcpy(gun.data()+0x750,muzzle,sizeof(muzzle));
    void* retainedTarget=visual.data();put(gun,0x7d0,retainedTarget);
    const float* basis=reinterpret_cast<const float*>(gun.data()+0x750);
    const void* caller=game.data()+0x37670c;void* weapon=gun.data()+0x5f0;
    float physical[4]={};
    unsigned heldGrips=0;
    require(PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));
    require(heldGrips==grips.Mask());
    require(memcmp(physical,muzzle+8,16)==0);
    require(MountedTurretNative::Pointer(gun.data()+0x7d0)==retainedTarget);
    require(!PhysicalShotDirection(game.data()+0x37670d,weapon,basis,physical,heldGrips));
    require(!PhysicalShotDirection(caller,visual.data(),basis,physical,heldGrips));
    require(!PhysicalShotDirection(caller,weapon,muzzle,physical,heldGrips));
    contextActive=0;require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));contextActive=1;
    const auto savedInput=input;input.allowed=false;
    require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));input=savedInput;
    input.frame-=2;require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));input=savedInput;
    ownsMount=false;require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));ownsMount=true;
    NativeState(130,true);require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));NativeState(81,true);
    put(gun,0x4c0,&usableRef);require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));put(gun,0x4c0,&fixturePlayerRef);
    put(gun,0x770,2.f);require(!PhysicalShotDirection(caller,weapon,basis,physical,heldGrips));put(gun,0x770,0.f);
    // A different native caller is byte/pointer-preserving, including every
    // stack argument and the native return value, regardless of held grips.
    originalDisperseShot=RecordShot;float originalDirection[4]={.1f,0,.995f,0};
    require(HookDisperseShot(weapon,muzzle+12,originalDirection,basis,.37f,
        gun.data(),visual.data(),resource.data(),skin.data(),3,5,7)==uintptr_t(0x123456789abcdef0ull));
    require(shotCall.weapon==weapon&&shotCall.origin==muzzle+12&&shotCall.direction==originalDirection);
    require(shotCall.basis==basis&&shotCall.spread==.37f&&shotCall.args[0]==gun.data());
    require(shotCall.args[1]==visual.data()&&shotCall.args[2]==resource.data()&&shotCall.args[3]==skin.data());
    require(shotCall.flags[0]==3&&shotCall.flags[1]==5&&shotCall.flags[2]==7);

    // The trolley owns its native mounting. A qualified bashnya parent admits
    // automatic hands, never demands grip buttons and never sends Use on loss.
    std::vector<BYTE> platform(0x900),platformVisual(0x110),platformName(64);
    void* platformRef=platform.data()+0xa0;
    fixturePlatformCell=&platformRef;
    api.rotatePositive=RotatePositive;api.rotateNegative=RotateNegative;api.rotateButtons=RotateButtons;
    put(platform,0,game.data()+0xa1e050);put(platform,0xa0,&platformRef);
    put(platform,0x100,platformVisual.data());put(platformVisual,0x70,platformName.data());
    memcpy(platformName.data()+0x14,"dynamic\\wpn\\bashnya",sizeof("dynamic\\wpn\\bashnya"));
    put(gun,0x118,&platformRef);
    // Actual trolley camera limits lock yaw at0; the platform owns yaw.
    put(fixtureUsable,0x168,0.f);put(fixtureUsable,0x16c,0.f);
    require(MountedTurretNative::TrolleyMounted(api,target));
    gameplay=false;put(game,0xd07664,BYTE(1));ConfirmMountedTrolleyGameplay();require(!gameplay);
    put(game,0xd07664,BYTE(0));fixtureAllowed=false;
    ConfirmMountedTrolleyGameplay();require(!gameplay);fixtureAllowed=true;
    put(platform,0,game.data()+0xa1e058);ConfirmMountedTrolleyGameplay();require(!gameplay);
    put(platform,0,game.data()+0xa1e050);put(gun,0x4c0,&usableRef);
    ConfirmMountedTrolleyGameplay();require(!gameplay);put(gun,0x4c0,&fixturePlayerRef);
    ConfirmMountedTrolleyGameplay();require(gameplay&&gameplayConfirmations==1);
    ConfirmMountedTrolleyGameplay();require(gameplayConfirmations==1);
    const auto usesBeforeTrolley=presses;
    Tick(false,false);require(trolley&&grips.Mask()==3&&MountedTurretTrolleyControlsActive()&&trolleyHands==3);
    require(!preserveHolster&&presses==usesBeforeTrolley&&!wantsUnmount);
    {
        TrolleyFocus f;
        require(!f.Update(false,true,true));
        require(f.Update(true,true,true));
        require(!f.Update(true,false,true));
        require(f.Update(true,true,true));
        require(!f.Update(true,true,true));
        require(!f.Update(true,false,false));
        require(!f.Update(true,true,false));
        require(f.Update(true,true,true));
        require(f.serial==4);
    }
    // Render publication can precede the next simulation transform. Both
    // hands must follow the published visual, including rotation, while
    // the controller point uses the draw that supplied its view.
    std::vector<BYTE> renderPacket(0x140);
    put(gun,0x88,renderPacket.data());put(renderPacket,0x138,unsigned(2));
    put(renderPacket,0x120,platformVisual.data());put(renderPacket,0x128,visual.data());
    const float rendered[12]={0,0,1,5, 0,1,0,2, -1,0,0,-3};
    memcpy(renderPacket.data()+96,rendered,48);
    Tick(false,false);
    require(ApplyMountedTurretHandPose(0,true,nullptr,0,parent));
    require(std::memcmp(parent,rendered,48)==0);
    put(gun,0xf0,10.f);Tick(false,false);
    require(ApplyMountedTurretHandPose(0,false,nullptr,0,parent));
    require(std::memcmp(parent,rendered,48)==0);
    require(target.world.m[3]==10.f);
    require(input.trolleyLocal);
    const auto relative=input.localHand;
    const auto midpoint=HeldPoint(3);
    require(MountedTurret::Near(MountedTurret::Transform(rendered,relative),midpoint,.0001f));
    put(gun,0xf0,10.25f);Tick(false,false);
    require(input.trolleyLocal&&MountedTurret::Near(input.localHand,relative,.0001f));
    require(ApplyMountedTurretHandPose(0,false,nullptr,0,parent));
    // Two AER eyes use the same camera center while the displayed
    // trolley advances. Camera-relative input must not alternate at speed.
    pairFirst=G->frame_no;
    put(renderPacket,96+12,5.125f);
    Tick(false,false);require(ApplyMountedTurretHandPose(0,false,nullptr,0,parent));
    require(parent[3]==5.125f&&draw.rendered[3]==5.f);
    pairFirst=~0u;
    Tick(false,false);require(input.trolleyLocal&&MountedTurret::Near(input.localHand,relative,.0001f));
    require(ApplyMountedTurretHandPose(0,false,nullptr,0,parent));
    require(draw.rendered[3]==5.125f);
    put(renderPacket,0x128,platformVisual.data());Tick(false,false);
    require(!ApplyMountedTurretHandPose(0,true,nullptr,0,parent));
    put(renderPacket,0x128,visual.data());put(renderPacket,0x138,unsigned(4));Tick(false,false);
    require(!input.trolleyLocal);
    require(!ApplyMountedTurretHandPose(0,true,nullptr,0,parent));
    put(renderPacket,0x138,unsigned(2));put(gun,0xf0,0.f);Tick(false,false);
    // Sweep sub-degree steps through the angle wrap, then combine a
    // physical turn with stick input. Only the hands affect compensation.
    auto pairAt=[](float degrees){
        EquipmentSnapshot frame{};
        const float a=degrees*EquipmentBody::Pi/180.f,c=cosf(a),s=sinf(a);
        for(int i=0;i<2;++i){
            float* h=i?frame.right:frame.left;
            const float x=i?.23f:-.23f;
            h[3]=x*c+.58f*s;h[11]=x*s-.58f*c;
        }
        return frame;
    };
    for(int percent:{10,50,100}){
        VRMenu::settings.trolleyTurnPercent=percent;
        SeatSteering fine;
        float angle=-179.f;
        const auto advance=[&](unsigned ms){
            const float speed=fine.Command(platform.data(),false,true,ms);
            const float before=angle;
            angle=SeatSteering::Wrap(angle-speed*(.001f*ms));
            fine.Complete(before,angle);
            return speed;
        };
        fine.Sample(pairAt(0),true,false);
        require(advance(11)==0);
        for(int i=1;i<=80;++i){
            fine.Sample(pairAt(.05f*i),true,false);
            require(advance(11)>0);
            if(percent==100)require(fabsf(fine.travel-.05f*i)<.002f);
        }
        for(int n=0;n<110;++n)advance(11);
        require(fabsf(fine.travel-4.f)<.002f&&fabsf(fine.viewYaw-4.f)<.002f);
        // Complete revolutions through both wrap points at varying game
        // update intervals. Smoothing must never change the final angle.
        for(int direction:{1,-1}){
            float total=0;
            for(int i=1;i<=90;++i){
                fine.Sample(pairAt(4+direction*i*4.f),true,false);
                float before=angle;
                advance(5+(i%23));
                total+=SeatSteering::Wrap(before-angle);
                if(percent==100)require(fabsf(total-direction*i*4.f)<.003f);
                if(i==1&&percent<100)require(fabsf(total)<4.f);
            }
            for(int n=0;n<120;++n){
                float before=angle;advance(11);total+=SeatSteering::Wrap(before-angle);
            }
            require(fabsf(total-direction*360.f)<.004f);
        }
        fine.Sample(pairAt(14),true,false);
        require(advance(0)==0);
        require(fine.Command(platform.data(),true,true,10)==0);
        require(advance(10)==0&&fabsf(fine.viewYaw-14.f)<.002f);
        fine.Sample(pairAt(0),true,false);
        require(advance(10)<0);
        for(int n=0;n<120;++n)advance(11);
        require(fabsf(fine.viewYaw)<.002f);
    }
    VRMenu::settings.trolleyTurnPercent=100;
    // SteamVR starts at a narrower, closer grip. Extending both hands
    // must neither steer nor suppress the following fine correction.
    for(float skew:{0.f,.02f}){
        SeatSteering reach;
        auto close=pairAt(0);
        close.left[3]=-.2f;close.right[3]=.2f;
        close.left[11]=close.right[11]=-.4f;
        reach.Sample(close,true,false);
        require(reach.Command(platform.data(),false,true,10)==0);
        reach.Sample(pairAt(skew),true,false);
        // An actual change in bearing during extension, however small,
        // must be applied immediately.
        require(fabsf(reach.Command(platform.data(),false,true,10)*.01f-skew)<.001f);
        reach.Sample(pairAt(.25f),true,false);
        require(reach.Command(platform.data(),false,true,10)>0);
        require(fabsf(reach.physical-.25f)<.001f);
    }
    // Sweep the common hand centre without rotating the line between
    // controllers. Include staggered wrists, nonzero head position and
    // head-only glances, then repeat with swapped physical hand roles.
    for(bool mirrored:{false,true}){
        SeatSteering parallel;
        auto sweep=[&](float degrees,float stagger){
            const float a=degrees*EquipmentBody::Pi/180.f;
            EquipmentSnapshot frame{};
            frame.head[3]=.23f;frame.head[11]=-.12f;
            for(int side=0;side<2;++side){
                auto hand=(bool(side)!=mirrored)?frame.right:frame.left;
                hand[3]=frame.head[3]+.58f*sinf(a)+(side?.19f:-.19f);
                hand[11]=frame.head[11]-.58f*cosf(a)+(side?stagger:-stagger);
            }
            return frame;
        };
        float angle=0.f;
        auto move=[&](const EquipmentSnapshot& frame){
            parallel.Sample(frame,true,mirrored);
            const float speed=parallel.Command(platform.data(),false,true,10);
            const float before=angle;
            angle=SeatSteering::Wrap(angle-speed*.01f);
            parallel.Complete(before,angle);
            return speed;
        };
        require(move(sweep(0,0))==0);
        for(float degrees:{.05f,20.f,-20.f,0.f,75.f,145.f,210.f,285.f,360.f}){
            move(sweep(degrees,degrees*.0001f));
            require(fabsf(SeatSteering::Wrap(angle+degrees))<.002f);
        }
        auto glance=sweep(0,0);
        glance.head[2]=.5f;glance.head[10]=.8660254f;
        require(move(glance)==0);
        glance.left[3]+=.15f;
        require(move(glance)==0);
        require(move(sweep(0,0))==0);
    }
    // SteamVR can publish the last two controller updates one sample
    // apart. Reproduce the native 31.56 -> 35.22 -> 36 degree trace.
    {
        SeatSteering moving;
        auto p=pairAt(31.56f);
        moving.Sample(p,true,false);
        require(!moving.Command(platform.data(),false,true,10));
        p=pairAt(36);
        auto partial=pairAt(34.44f);
        memcpy(partial.left,p.left,sizeof(p.left));
        moving.Sample(partial,true,false);
        const float first=moving.Command(platform.data(),false,true,10)*.01f;
        moving.Complete(0,-first);
        moving.Sample(p,true,false);
        const float last=moving.Command(platform.data(),false,true,10)*.01f;
        require(fabsf(first+last-4.44f)<.002f);
    }
    // A changed tracking origin can look exactly like a rapid hand
    // swing. Restore only the most recent measured platform motion.
    for(unsigned delay:{0u,1u,2u}){
        SeatSteering reset;
        reset.Sample(pairAt(60),true,false);
        require(!reset.Command(platform.data(),false,true,10,20));
        reset.Sample(pairAt(0),true,false);
        require(reset.Command(platform.data(),false,true,10,21)<0);
        reset.Complete(150,175,21);
        reset.Complete(175,-150,21);
        reset.Rebase(21+delay);
        reset.Sample(pairAt(0),true,false);
        auto stickReset=reset,otherReset=reset;
        require(!stickReset.Command(platform.data(),true,true,10,21+delay));
        require(!stickReset.Command(platform.data(),false,true,10,21+delay));
        require(!otherReset.Command(platformVisual.data(),false,true,10,21+delay));
        const float speed=reset.Command(platform.data(),false,true,10,21+delay);
        require(fabsf(speed*.01f-(delay<=1?60.f:0.f))<.001f);
        if(speed)reset.Complete(-150,150,21+delay);
        require(fabsf(reset.viewYaw)<.001f);
        require(!reset.Command(platform.data(),false,true,10,22+delay));
        reset.Sample(pairAt(20),true,false);
        require(fabsf(reset.Command(platform.data(),false,true,10,22+delay)*.01f-20.f)<.001f);
    }
    SeatSteering seatTest;
    EquipmentSnapshot sample{};
    // The OpenXR simulator delivers the two tracked poses separately
    // after resetting both to the floor. Neither transient may steer.
    sample.left[3]=-.007f;sample.right[3]=.007f;
    seatTest.Sample(sample,true,false);require(!seatTest.tracked);
    sample.left[3]=-.237f;sample.left[7]=1.246f;sample.left[11]=-.676f;
    sample.right[7]=-.034f;sample.right[11]=-.096f;
    seatTest.Sample(sample,true,false);require(!seatTest.tracked);
    sample={};sample.left[3]=-.2f;sample.right[3]=.2f;sample.left[11]=sample.right[11]=-.6f;
    seatTest.Sample(sample,true,false);
    require(seatTest.Command(platform.data(),false,true,10)==0);
    const auto neutral=sample;
    sample.right[11]=-.2f;
    seatTest.Sample(sample,true,false);
    require(seatTest.Command(platform.data(),false,true,10)==0);
    sample.left[3]=.2f;sample.right[3]=.6f;sample.left[11]=-.6f;
    seatTest.Sample(sample,true,false);
    require(seatTest.Command(platform.data(),false,true,10)>0);
    seatTest.Complete(-170,145);
    require(seatTest.Command(platform.data(),false,true,10)==0&&seatTest.travel==45);
    require(seatTest.Command(platform.data(),true,true,10)==0);
    require(seatTest.Command(platform.data(),false,true,10)==0&&seatTest.travel==45);
    sample=neutral;
    seatTest.Sample(sample,true,false);
    require(seatTest.Command(platform.data(),false,true,10)<0);
    seatTest.Complete(175,-140);
    require(seatTest.Command(platform.data(),false,true,10)==0&&seatTest.travel==0);
    seatTest.Sample(sample,false,false);require(seatTest.Command(platform.data(),false,true,10)==0);
    seatTest.Sample(sample,true,true);require(seatTest.Command(platform.data(),false,true,10)==0);
    require(seatTest.Command(platform.data(),false,false,10)==0);
    // Exercise the actual update adapter with a live script command,
    // a transferred mount, and a platform other than the local one.
    originalPlatformUpdate=[](void*,unsigned){};
    bodyPlatform.store(platform.data());
    seat.Sample(pairAt(0),true,false);
    HookPlatformUpdate(platform.data(),11);
    require(seat.anchored);
    put(platform,0x608,BYTE(1));
    seat.Sample(pairAt(20),true,false);
    HookPlatformUpdate(platform.data(),11);
    require(seat.physical>19.f&&seat.desired==seat.travel);
    put(platform,0x608,BYTE(0));
    seat.Sample(pairAt(35),true,false);
    put(gun,0x4c0,&usableRef);
    HookPlatformUpdate(platform.data(),11);
    put(gun,0x4c0,&fixturePlayerRef);
    HookPlatformUpdate(platformVisual.data(),11);
    require(!platformNegative&&!platformPositive&&!platformStops);
    HookPlatformUpdate(platform.data(),11);
    require(platformNegative==1&&fabsf(lastPlatformSpeed-15000.f/11.f)<.01f);
    ResetSeat();platformNegative=0;
    fixtureTurn=.8f;Tick(false,false);require(platformNegative==1&&platformTurning);
    require(fabsf(lastPlatformSpeed-150.f*(.8f-.35f)/.65f)<.001f);
    fixtureTurn=-.8f;Tick(false,false);require(platformPositive==1);
    fixtureTurn=0;Tick(false,false);require(platformStops==1&&!platformTurning&&!platformReference.cell);
    VRMenu::settings.trolleyStickPercent=200;
    fixtureTurn=.35f;Tick(false,false);require(!platformTurning);
    fixtureTurn=-1.f;Tick(false,false);require(platformPositive==2&&fabsf(lastPlatformSpeed-300.f)<.001f);
    VRMenu::settings.trolleyStickPercent=10;
    fixtureTurn=.675f;Tick(false,false);require(platformNegative==2&&fabsf(lastPlatformSpeed-7.5f)<.001f);
    VRMenu::settings.trolleyStickPercent=100;
    fixtureTurn=.9f;Tick(false,false);require(platformTurning);
    fixtureAllowed=false;Tick(false,false);require(platformStops==2&&!platformTurning);
    fixtureAllowed=true;fixtureTurn=0;Tick(false,false);require(grips.Mask()==3);
    // Hands remain rigid on the authored handles even when the unpressed
    // physical controllers start away from the ordinary grab volume.
    points[0]=points[1]={0,0,1};Tick(false,false);require(grips.Mask()==3);
    tracking[0]=tracking[1]=false;Tick(false,false);
    require(!grips.Mask()&&!wantsUnmount&&presses==usesBeforeTrolley&&trolleyHands==0);
    tracking[0]=tracking[1]=true;Tick(false,false);require(grips.Mask()==3);
    NativeState(3,true);Tick(false,false);require(!trolley&&!grips.Mask()&&!wantsUnmount);
    require(presses==usesBeforeTrolley);
    require(!TrolleyViewGeneration());
    // Returning to a normal stationary mount restores explicit grip behavior.
    put(gun,0x118,static_cast<void*>(nullptr));NativeState(81,true);
    put(fixtureUsable,0x168,-.6f);put(fixtureUsable,0x16c,.6f);
    gameplay=false;ConfirmMountedTrolleyGameplay();require(!gameplay);gameplay=true;
    points[0]=points[1]={0,0,.02f};Tick(false,false);require(!grips.Mask());
    Tick(true,true);require(grips.Mask()==3&&!MountedTurretTrolleyControlsActive()&&trolleyHands==0);

    // Intentional release sends one Use; exit must not discard the holster.
    Tick(false,false);require(presses==2&&!grips.Mask());
    NativeState(3,true);handLatch=true;Tick(false,false,160);
    require(MountedTurretKeepsHolster());require(preserveHolster);require(!MountedTurretControllerHandsActive());
    NativeState(0,false);Tick(false,false,400);
    // Metro keeps F78/F90 and even the gun's previous owner reference here.
    require(MountedTurretIdleLookTarget(fixturePlayer.data()));require(MountedTurretKeepsHolster());
    handLatch=false;require(!MountedTurretKeepsHolster());require(!preserveHolster);
    // Reacquisition after the completed exit stays possible.
    Tick(false,false);Tick(true,true);require(grips.Mask()==3&&presses==3);
    tracking[0]=tracking[1]=false;Tick(true,true);require(!grips.Mask());
    // An unrelated/NPC owner is never a free-hand or collision exception.
    void* npcPayload=visual.data();put(gun,0x4c0,&npcPayload);NativeState(0,false);
    require(!MountedTurretIdleLookTarget(fixturePlayer.data()));
    require(!MountedTurretNative::StillHandContext(api,target,true));
    put(gun,0,game.data()+0xa1cfa8);require(!MountedTurretIdleLookTarget(fixturePlayer.data()));
    std::puts("Mounted turret production adapter: approach, attach, exit holster lease, stale look target, regrab, physical shot direction and native passthrough, tracking/NPC guards passed.");
}
