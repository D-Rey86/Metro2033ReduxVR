#include "PneumaticPumpGeometry.h"
#if defined(METRO_MANUAL_RELOAD)
static bool ManualReloadPneumaticNativeHookInstalled();
static bool ManualReloadPneumaticBlocked();
static bool ManualReloadFlamePumpNativeHookInstalled();
static bool ManualReloadHellbreathChargeNativeHookInstalled();
static bool ReadFlamePumpBinding(const BYTE* weapon,float root[12],float nativeParent[12],const float* palette=nullptr,unsigned indices=0,unsigned count=0,float* tolerance=nullptr);
static bool ReadHellbreathChargeBinding(const BYTE* weapon,float root[12],float nativeParent[12],const float* palette=nullptr,unsigned indices=0,unsigned count=0,float* tolerance=nullptr);
static bool MatchHellbreathChargeAttachment(const BYTE* weapon,unsigned indices,const float component[12]);
#include "FlamePumpGeometry.h"
#include "HellbreathCharge.h"
#include "HellbreathChargeGeometry.h"
#endif
#include "HelsingPumpGeometry.h"
struct PumpNativeState {
    bool helsing=false,flame=false,hellbreath=false;
    void* player=nullptr;BYTE* weapon=nullptr;unsigned state=~0u,target=0,pending=0;float pressure=0,maximum=0;
};
static bool ReadPumpNative(PumpNativeState& out){
    const BYTE* base=sHealingNativeBase;
    void* player=nullptr;if(!base||!ResolveMetroPlayer(&player))return false;
    __try {
        const BYTE* equipment=*(const BYTE**)((const BYTE*)player+0xB70);
        if(!equipment||!*(const unsigned*)(equipment+0xE8)
            ||(*(const BYTE* const**)equipment)[0xC8/8]!=base+0x4F70D0)return false;
        const unsigned slot=*(const unsigned short*)(equipment+0x6A0);if(!slot||slot>3)return false;
        const unsigned kind=*(const unsigned short*)(equipment+(slot-1)*0x1E0+0x100);if(kind>3)return false;
        static const unsigned types[4]={1,2,16,6};
        BYTE* item=*(BYTE**)(equipment+0x38+8*types[kind]);
        if(!item||item[0xAA]!=types[kind])return false;
        BYTE* weapon=item-0x430;
        const BYTE* identity=*(const BYTE**)weapon;
        const bool flame=identity==base+0xA6F4B0;
        const bool hellbreath=identity==base+0xA81990;
        // Flame's override also admits its native 0x48 state.
        if((*(const BYTE* const**)item)[0x2B0/8]!=base+(flame?0x1CE894:0x1CE8C0))return false;
#if defined(METRO_MANUAL_RELOAD)
        if(flame&&(!VRMenu::ManualReloadActive()||!ManualReloadFlamePumpNativeHookInstalled()))return false;
        if(hellbreath&&(!VRMenu::ManualReloadActive()||!ManualReloadHellbreathChargeNativeHookInstalled()))return false;
#else
        if(flame||hellbreath)return false;
#endif
        if((identity!=base+0xA64450&&identity!=base+0xA67EC0&&!flame&&!hellbreath)
            ||(*(const BYTE* const**)(weapon+0x700))[0]!=base+(flame?0x2E3A70:hellbreath?0x304C50:0x2CB9B0))return false;
        out.flame=flame;
        out.hellbreath=hellbreath;
        out.helsing=identity==base+0xA67EC0;
        const BYTE* config=*(const BYTE**)(weapon+0x1B8);if(!config)return false;
        out.player=player;out.weapon=weapon;out.state=weapon[0x708];
        out.target=weapon[0x70A]&0x7F;out.pending=weapon[0x70B]&0x7F;
        out.pressure=*(const float*)(weapon+(hellbreath?0xC04:0xBF0));out.maximum=*(const float*)(config-0xA8+0x13BC);
        return std::isfinite(out.pressure)&&std::isfinite(out.maximum)&&out.maximum>0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static SRWLOCK sPumpLock=SRWLOCK_INIT;
struct PumpShared {
    PumpNativeState native;unsigned frame=~0u,renderFrame=~0u,recenter=0,device=~0u;
    unsigned long long epoch=0;bool rootValid=false,session=false,seenNative=false,ownsNative=false,visual=false,exitAfterStroke=false;
    bool triggerHeld=false;
    HandContactDescriptor strokeContact;
    unsigned flameQueued=0;
    ULONGLONG beginTick=0;float restRoot[12]={},controllerFromRoot[12]={},handleGrab[12]={};
    // Native idle poses, scoped to the active weapon/scene/recenter generation.
    static constexpr unsigned HandProfiles=7;
    unsigned bodyPaletteCount=0,handPaletteCount[HandProfiles]={};
    float bodyPalette[1024]={},handPalette[HandProfiles][1024]={};
    float controllerFromHand[HandProfiles][12]={};
    bool handParentValid[HandProfiles]={};
    unsigned rodPaletteCount=0;float rodPalette[1024]={};
    PneumaticPump::Stroke stroke;
#if defined(METRO_MANUAL_RELOAD)
    HellbreathCharge::Squeeze squeeze;
    HellbreathCharge::FingerSqueeze chargeFingers;
    bool pendingSqueeze=false;
#endif
    int request=0;BYTE* requestWeapon=nullptr;void* requestPlayer=nullptr;
#if defined(METRO_MANUAL_RELOAD)
    ManualReloadVisual::PackedWeaponDraw flameRigidDraw[2]{};
#endif
};
static PumpShared sPump;
// A native stroke can outlive the visual hand state during an animation change.
static struct PumpHapticCredit {
    GameplayHaptics::PumpCredit pressure;
    const void* player=nullptr;
    const BYTE* weapon=nullptr;
} sPumpHapticCredit;
static volatile LONG sPumpBusy=0;
#if defined(METRO_MANUAL_RELOAD)
static volatile LONG sHellbreathChargeHandsReady=0;
#endif
static void QueuePumpAction(int action,const PumpNativeState& native){
    sPump.request=action;sPump.requestWeapon=native.weapon;sPump.requestPlayer=native.player;
}
static void DispatchPendingPumpAction(){
    if(!IsGameplayModeActive()||VRMenu::IsOpen()||IsPauseMenuExpected())return;
    AcquireSRWLockShared(&sPumpLock);const int request=sPump.request;
    BYTE* weapon=sPump.requestWeapon;void* player=sPump.requestPlayer;
    const bool awaitingCredit=sPumpHapticCredit.pressure.Pending();ReleaseSRWLockShared(&sPumpLock);
    if(!request&&!awaitingCredit)return;PumpNativeState live;
    const bool haveNative=ReadPumpNative(live);
    if(awaitingCredit){
        // The pump state adds pressure on the native update after dispatch.
        const bool inFlight=live.state==0x45||live.target==0x45||live.pending==0x45;
        AcquireSRWLockExclusive(&sPumpLock);
        const bool sameWeapon=haveNative&&sPumpHapticCredit.weapon==live.weapon&&sPumpHapticCredit.player==live.player;
        const bool credited=sPumpHapticCredit.pressure.Observe(sameWeapon?live.pressure:-1.f,sameWeapon&&inFlight);
        ReleaseSRWLockExclusive(&sPumpLock);
        if(credited)QueueInteractionHaptic(0,GameplayHaptics::Interaction::PumpStroke);
    }
    if(!request)return;
    const bool valid=haveNative&&live.weapon==weapon&&live.player==player;
    // A completed hand stroke may precede the native entry animation finishing.
    if(valid&&request==3&&(live.state==0x43||live.state==0x45))return;
    // Releasing after a completed physical stroke must not truncate its native
    // pressure credit. Finish that one event, then close the native pump mode.
    if(valid&&request==2&&(live.state==0x45||live.target==0x45||live.pending==0x45))return;
    AcquireSRWLockExclusive(&sPumpLock);
    if(sPump.request!=request||sPump.requestWeapon!=weapon){ReleaseSRWLockExclusive(&sPumpLock);return;}
    sPump.request=0;ReleaseSRWLockExclusive(&sPumpLock);
    if(!valid)return;
    const BYTE* base=sHealingNativeBase;
    __try {
        BYTE* machine=weapon+0x700;const BYTE* event=(*(const BYTE* const**)machine)[0];
        static const BYTE signature[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10};
        if(event!=base+(live.flame?0x2E3A70:live.hellbreath?0x304C50:0x2CB9B0))return;
        // The reload adapter validates this exact function before installing
        // its hook. Retain the original signature guard when it is absent.
        if(live.flame||live.hellbreath){
#if defined(METRO_MANUAL_RELOAD)
            if(!VRMenu::ManualReloadActive()||!(live.hellbreath?ManualReloadHellbreathChargeNativeHookInstalled():ManualReloadFlamePumpNativeHookInstalled()))return;
#else
            return;
#endif
        }else if(memcmp(event,signature,sizeof(signature))
#if defined(METRO_MANUAL_RELOAD)
            &&!ManualReloadPneumaticNativeHookInstalled()
#endif
            )return;
        typedef bool(*Event)(void*,int,int,int);
        if(request==1){
            BYTE* item=weapon+0x430;const BYTE* can=(*(const BYTE* const**)item)[0x2B0/8];
            if(can==base+(live.flame?0x1CE894:0x1CE8C0)&&((bool(*)(void*))can)(item))((Event)event)(machine,0x20,1,0);
        }else if(request==2&&live.state>=0x43&&live.state<=0x45)((Event)event)(machine,0x1F,2,0);
        else if(request==3&&live.state==0x44&&live.pressure<live.maximum){
            const bool accepted=((Event)event)(machine,0x1D,1,0);
            AcquireSRWLockExclusive(&sPumpLock);
            if(accepted){
                sPumpHapticCredit.pressure.Start(live.pressure);
                sPumpHapticCredit.player=player;
                sPumpHapticCredit.weapon=weapon;
            }
            if(sPump.native.weapon==weapon&&sPump.exitAfterStroke&&!sPump.flameQueued){
                QueuePumpAction(2,live);sPump.exitAfterStroke=false;
            }
            ReleaseSRWLockExclusive(&sPumpLock);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool PumpContactInRoot(const EquipmentSnapshot& snapshot,const HandContactDescriptor& contact,
    const float controllerFromRoot[12],float relative[12],float* gripRelative){
    using namespace NativeVisualReplay;
    float right[12],left[12],root[12],inverse[12],model[12],box[12];
    const float scale=TrackingWorldScale();
    if(!MountFinite(controllerFromRoot,12)||!TrackingItemToHead(snapshot.head,snapshot.right,scale,right)
        ||!TrackingItemToHead(snapshot.head,snapshot.left,scale,left))return false;
    MountMultiply(right,controllerFromRoot,root);
    if(!MountInverse(root,inverse))return false;
    MountMultiply(left,contact.controllerFromModel,model);
    for(unsigned r=0;r<3;++r)model[r*4+3]+=contact.eyeOffset[r];
    MountMultiply(model,ChargerHandleGrab::ModelFromContactBox(contact.prologue),box);
    MountMultiply(inverse,box,relative);
    if(gripRelative){
        const float* grip=HealingVisual::ModelFromGrip();
#if defined(METRO_MANUAL_RELOAD)
        if(contact.prologue)grip=LeftEquipmentGrip(true);
#endif
        float reference[12];MountMultiply(model,grip,reference);MountMultiply(inverse,reference,gripRelative);
    }
    return true;
}

#if defined(METRO_MANUAL_RELOAD)
static bool ReloadPouchOverlapsPump(const EquipmentSnapshot& snapshot){
    using namespace NativeVisualReplay;
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!snapshot.rightValid||!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return false;
    PumpNativeState native;float root[12];
    AcquireSRWLockShared(&sPumpLock);
    const bool valid=sPump.rootValid&&sPump.native.weapon&&G->frame_no-sPump.renderFrame<=1
        &&sPump.epoch==snapshot.body.epoch&&sPump.recenter==snapshot.recenter&&sPump.device==sChargerInputLeftIndex;
    if(valid){native=sPump.native;memcpy(root,sPump.controllerFromRoot,48);}
    ReleaseSRWLockShared(&sPumpLock);
    float relative[12];
    if(!valid||!PumpContactInRoot(snapshot,contact,root,relative,nullptr))return false;
    const auto half=ChargerHandleGrab::ContactHalfSize(contact.prologue);
    if(native.hellbreath)return HellbreathChargeGeometry::Touches(relative,half);
    if(native.flame)return FlamePump::Touches(relative,half);
    if(native.helsing)return HelsingPump::Touches(relative,half);
    float inverse[12],handle[12];
    if(!MountInverse(PneumaticPump::ClosedHandle(),inverse))return false;
    MountMultiply(inverse,relative,handle);
    return PneumaticPump::Touches(handle,half);
}
#endif

static bool UpdatePneumaticPumpInput(bool blocked,float trigger=0,bool grip=false,bool dominantTrigger=false){
    using namespace NativeVisualReplay;
    EquipmentSnapshot snapshot{};PumpNativeState native;
    const bool haveNative=ReadPumpNative(native),haveSnapshot=GetEquipmentSnapshot(snapshot);
    const bool known=haveNative&&haveSnapshot&&IsGameplayModeActive()&&!VRMenu::IsOpen()&&!IsPauseMenuExpected()
        &&!VRMenu::GetSettings().gamepadMode;
    HandContactDescriptor contact;AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    AcquireSRWLockExclusive(&sPumpLock);
    const bool held=TempleTap::TriggerHeld(trigger,sPump.triggerHeld);
    const bool changed=sPump.native.weapon!=native.weapon||sPump.native.player!=native.player
        ||sPump.epoch!=snapshot.body.epoch||sPump.recenter!=snapshot.recenter||sPump.device!=sChargerInputLeftIndex;
    if(changed){const bool exit=sPump.native.weapon==native.weapon&&sPump.native.player==native.player
            &&(sPump.ownsNative||sPump.request==2);
        sPump=PumpShared{};sPump.stroke.Cancel(held);
#if defined(METRO_MANUAL_RELOAD)
        sPump.squeeze.Cancel(trigger,grip);
#endif
        if(exit)QueuePumpAction(2,native);}
    sPump.native=native;sPump.frame=G->frame_no;sPump.epoch=snapshot.body.epoch;sPump.recenter=snapshot.recenter;sPump.device=sChargerInputLeftIndex;
    sPump.triggerHeld=held;
    const bool handValid=contact.valid&&snapshot.frame-contact.frame<=1&&contact.epoch==snapshot.body.epoch
        &&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex;
    const bool renderedContact=handValid&&G->frame_no-sPump.renderFrame<=1;
    const bool retainedContact=sPump.session&&sPump.strokeContact.valid;
    const bool allowed=known&&!blocked
#if defined(METRO_MANUAL_RELOAD)
        &&!ManualReloadPneumaticBlocked()
#endif
        &&snapshot.rightValid&&snapshot.leftValid&&sPump.rootValid
        &&(renderedContact||retainedContact)&&!IsInventoryMenuHeld()&&!IsJournalPresented()
        &&!sGasMaskVisualHeld&&!sFilterVisualHeld&&sHealingHeld<0&&!sLighterVisualOut&&!sChargerAttachedSession;
    float relative[12],gripRelative[12];
    bool touching=false,positionValid=false;float measured=0;
    const bool tikhar=!native.helsing&&!native.flame&&!native.hellbreath;
    const auto& measurementContact=retainedContact?sPump.strokeContact:contact;
    if(allowed&&PumpContactInRoot(snapshot,measurementContact,sPump.controllerFromRoot,relative,
        !native.hellbreath?gripRelative:nullptr)){
        if(native.hellbreath){
#if defined(METRO_MANUAL_RELOAD)
            positionValid=MountFinite(relative,12);
            touching=HellbreathChargeGeometry::Touches(relative,ChargerHandleGrab::ContactHalfSize(measurementContact.prologue));
#endif
        }else if(native.flame){
#if defined(METRO_MANUAL_RELOAD)
            const auto h=FlamePump::Hinge();const float y=relative[7]-h[1],z=relative[11]-h[2];
            measured=atan2f(y,z);positionValid=std::isfinite(measured)&&hypotf(y,z)>.03f;
            touching=FlamePump::Touches(relative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
#endif
        }else if(native.helsing){
            measured=HelsingPump::Measure(relative[11]);positionValid=std::isfinite(measured);
            touching=HelsingPump::Touches(relative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
            if(sPump.stroke.held){const float angle=(std::max)(0.f,(std::min)(PneumaticPump::MaximumAngle,measured-sPump.stroke.initial));
                positionValid=positionValid&&HelsingPump::Touches(relative,ChargerHandleGrab::ContactHalfSize(contact.prologue),HelsingPump::Distance(angle));}
        }else{
            const auto h=PneumaticPump::Hinge();const float y=relative[7]-h[1],z=relative[11]-h[2];
            measured=atan2f(-y,z);positionValid=std::isfinite(measured)&&hypotf(y,z)>.03f;
            float handleInverse[12],handleRelative[12];
            if(MountInverse(PneumaticPump::ClosedHandle(),handleInverse)){
                MountMultiply(handleInverse,relative,handleRelative);
                touching=PneumaticPump::Touches(handleRelative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
            }
            if(sPump.stroke.held){
                float lever[12],handle[12];const float angle=(std::max)(0.f,(std::min)(PneumaticPump::MaximumAngle,measured-sPump.stroke.initial));
                PneumaticPump::Lever(angle,lever);MountMultiply(lever,PneumaticPump::ClosedHandle(),handle);
                if(MountInverse(handle,handleInverse)){
                    MountMultiply(handleInverse,relative,handleRelative);
                    positionValid=positionValid&&PneumaticPump::Touches(handleRelative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
                }else positionValid=false;
            }
        }
    }
    const bool nativePump=native.state>=0x43&&native.state<=0x47;
#if defined(METRO_MANUAL_RELOAD)
    if(native.hellbreath){
        const bool canHold=allowed&&!dominantTrigger&&positionValid&&(native.state<=1||nativePump)
            &&InterlockedCompareExchange(&sHellbreathChargeHandsReady,0,0)==3;
        const auto edge=sPump.squeeze.Update(trigger,grip,canHold,touching);
        sPump.session=sPump.squeeze.held;
        if(sPump.session)sPump.chargeFingers.Advance(GetTickCount64(),edge.cycle);
        else sPump.chargeFingers={};
        if(edge.acquired)sPump.strokeContact=contact;
        if(edge.cycle&&native.pressure<native.maximum)sPump.pendingSqueeze=true;
        if(sPump.pendingSqueeze&&native.pressure>=native.maximum)sPump.pendingSqueeze=false;
        if(sPump.pendingSqueeze&&!sPump.request&&!sPump.ownsNative&&native.state<=1){
            sPump.ownsNative=true;sPump.seenNative=false;sPump.beginTick=GetTickCount64();QueuePumpAction(1,native);
        }
        if(sPump.ownsNative&&nativePump)sPump.seenNative=true;
        if(edge.released){
            if(sPump.pendingSqueeze||sPump.request==3)sPump.exitAfterStroke=true;
            else if(sPump.ownsNative)QueuePumpAction(2,native);
        }
        if(sPump.pendingSqueeze&&!sPump.request&&native.state==0x44){
            QueuePumpAction(3,native);sPump.pendingSqueeze=false;
        }
        if(sPump.ownsNative&&!nativePump&&!sPump.request
            &&(sPump.seenNative||GetTickCount64()-sPump.beginTick>2000)){
            sPump.ownsNative=false;sPump.seenNative=false;
            sPump.pendingSqueeze=false;sPump.exitAfterStroke=false;
        }
        sPump.visual=sPump.rootValid&&(sPump.session||(sPump.ownsNative&&nativePump));
        const bool owns=sPump.session;InterlockedExchange(&sPumpBusy,(owns||sPump.ownsNative||sPump.pendingSqueeze||sPump.request)?1:0);
        ReleaseSRWLockExclusive(&sPumpLock);return owns;
    }
#endif
    if(sPump.session&&nativePump)sPump.seenNative=true;
    if(sPump.session&&(!allowed||!held||!positionValid||(sPump.seenNative&&!nativePump)
        ||(!sPump.seenNative&&GetTickCount64()-sPump.beginTick>2000))){
        if(native.flame&&(!allowed||!positionValid||(sPump.seenNative&&!nativePump)))sPump.flameQueued=0;
        if(sPump.request==3||sPump.flameQueued)sPump.exitAfterStroke=true;else QueuePumpAction(2,native);
        sPump.session=false;sPump.stroke.Cancel(held);
    }
    if(!sPump.session&&allowed&&held&&!sPump.stroke.previous&&touching&&positionValid
        &&native.state<=1&&native.pressure<native.maximum){
        sPump.session=true;sPump.ownsNative=true;sPump.seenNative=false;sPump.beginTick=GetTickCount64();QueuePumpAction(1,native);
        // Keep the controller-to-palm calibration that made contact. The
        // rendered hand now follows the lever and no longer includes the
        // collision correction that may have been present at acquisition.
        sPump.strokeContact=contact;
        if(native.flame||native.helsing)memcpy(sPump.handleGrab,gripRelative,48);
        if(tikhar){
            float inverse[12];
            if(MountInverse(PneumaticPump::ClosedHandle(),inverse))
                MountMultiply(inverse,gripRelative,sPump.handleGrab);
        }
    }
    // Native entry/stroke events run only on Metro's existing input thread.
    // No direct pressure, inventory, animation-state or ammo writes.
    const float strokeMaximum=
#if defined(METRO_MANUAL_RELOAD)
        native.flame?FlamePump::MaximumAngle:
#endif
        PneumaticPump::MaximumAngle;
    if(sPump.stroke.Update(held,sPump.session&&allowed&&positionValid,touching,measured,strokeMaximum
#if defined(METRO_MANUAL_RELOAD)
        ,native.flame?FlamePump::StrokeOpenFraction:.9f,native.flame?FlamePump::StrokeReturnFraction:.1f
#endif
        )){
        if(native.pressure<native.maximum){
            if(native.flame)sPump.flameQueued=(std::min)(sPump.flameQueued+1,16u);
            else if(!sPump.request)QueuePumpAction(3,native);
        }
    }
    if(native.flame){
        if(native.pressure>=native.maximum)sPump.flameQueued=0;
        if(!sPump.request&&sPump.flameQueued&&native.state==0x44){
            --sPump.flameQueued;QueuePumpAction(3,native);
        }else if(!sPump.request&&!sPump.flameQueued&&sPump.exitAfterStroke){
            QueuePumpAction(2,native);sPump.exitAfterStroke=false;
        }
    }
    if(sPump.seenNative&&!nativePump&&!sPump.session)sPump.ownsNative=false;
    sPump.visual=sPump.ownsNative&&sPump.rootValid&&(sPump.session||nativePump);
    const bool owns=sPump.session||sPump.stroke.held;
    InterlockedExchange(&sPumpBusy,(owns||(sPump.ownsNative&&nativePump))?1:0);
    ReleaseSRWLockExclusive(&sPumpLock);return owns;
}
// The active pump animation changes the submitted draw parent. Express the
// pre-grab controller-relative root in that parent's chart before drawing.
static bool PinnedPumpLocalRoot(const EquipmentSnapshot& snapshot,const float headFromModel[12],float root[12]){
    using namespace NativeVisualReplay;
    float right[12],headFromRoot[12],modelFromHead[12];
    if(!TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)
        ||!MountInverse(headFromModel,modelFromHead))return false;
    MountMultiply(right,sPump.controllerFromRoot,headFromRoot);
    MountMultiply(modelFromHead,headFromRoot,root);
    return MountFinite(root,12);
}

bool PreparePneumaticPumpPalette(unsigned indices,float* palette,unsigned count,const float headFromModel[12]){
    using namespace NativeVisualReplay;
    if(!palette||count<316||!MountFinite(headFromModel,12))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    AcquireSRWLockExclusive(&sPumpLock);
    if(!sPump.native.weapon||sPump.frame!=G->frame_no){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    const bool helsing=sPump.native.helsing;
    if(sPump.native.flame||sPump.native.hellbreath){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    const bool body=indices==(helsing?10926u:21948u);
    const bool coloredStrip=helsing&&indices==18;
    const bool part=body||coloredStrip||indices==(helsing?2700u:69u);
    float inverseRoot[12];if(!part||!MountInverse(palette+4,inverseRoot)){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    if(body&&count<=1024&&sPump.native.state<=1&&!sPump.session){
        memcpy(sPump.restRoot,palette+4,sizeof(sPump.restRoot));sPump.rootValid=true;
        memcpy(sPump.bodyPalette,palette,count*sizeof(float));sPump.bodyPaletteCount=count;
    }
    if(helsing&&!body&&!coloredStrip&&count<=1024&&sPump.native.state<=1&&!sPump.session){
        memcpy(sPump.rodPalette,palette,count*sizeof(float));sPump.rodPaletteCount=count;
    }
    const bool patch=sPump.visual&&sPump.rootValid&&G->frame_no-sPump.renderFrame<=1;
    if(patch){
        float localRoot[12],inverseRest[12],parentCorrection[12];
        if(!PinnedPumpLocalRoot(snapshot,headFromModel,localRoot)||!MountInverse(sPump.restRoot,inverseRest)){
            ReleaseSRWLockExclusive(&sPumpLock);return false;
        }
        MountMultiply(localRoot,inverseRest,parentCorrection);
        if(helsing){
            const bool bodyPalette=body||coloredStrip;
            const unsigned cachedCount=bodyPalette?sPump.bodyPaletteCount:sPump.rodPaletteCount;
            if(cachedCount!=count){ReleaseSRWLockExclusive(&sPumpLock);return false;}
            memcpy(palette,bodyPalette?sPump.bodyPalette:sPump.rodPalette,count*sizeof(float));
            if(!coloredStrip)HelsingPump::Slide(sPump.restRoot,HelsingPump::Distance(sPump.stroke.angle),palette+((body?6:3)+1)*4);
        }else{
            if(sPump.bodyPaletteCount!=count){ReleaseSRWLockExclusive(&sPumpLock);return false;}
            // Keep auxiliary components at their measured idle pose. Update the
            // pressure needle and pump mechanisms before correcting the draw parent.
            float correction[12],gauge[12];
            MountMultiply(sPump.restRoot,inverseRoot,correction);
            MountMultiply(correction,palette+(15+1)*4,gauge);
            memcpy(palette,sPump.bodyPalette,count*sizeof(float));
            memcpy(palette+(15+1)*4,gauge,sizeof(gauge));
            float lever[12],handle[12],piston[12];
            PneumaticPump::Lever(sPump.stroke.angle,lever);
            MountMultiply(lever,PneumaticPump::ClosedHandle(),handle);
            PneumaticPump::Piston(sPump.stroke.angle,piston);
            MountMultiply(sPump.restRoot,lever,palette+(24+1)*4);
            MountMultiply(sPump.restRoot,handle,palette+(27+1)*4);
            MountMultiply(sPump.restRoot,piston,palette+(18+1)*4);
        }
        // The native palette starts with one metadata row, then 3x4 transforms.
        for(unsigned offset=4;offset+12<=count;offset+=12)
            MountMultiply(parentCorrection,palette+offset,palette+offset);
    }
    if(body&&sPump.rootValid){
        float right[12],inverse[12],root[12];
        if(TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)&&MountInverse(right,inverse)){
            if(!sPump.ownsNative){
                MountMultiply(headFromModel,palette+4,root);
                MountMultiply(inverse,root,sPump.controllerFromRoot);
            }
            sPump.renderFrame=G->frame_no;
        }
    }
    ReleaseSRWLockExclusive(&sPumpLock);return patch;
}
bool IsPneumaticPumpActive(){return InterlockedCompareExchange(&sPumpBusy,0,0)!=0;}

// Qualify cached renderer state against this frame's exact native weapon.
bool IsPneumaticRenderWeapon(bool tikharOnly){
    AcquireSRWLockShared(&sPumpLock);
    const bool ready=sPump.native.weapon&&!sPump.native.flame&&!sPump.native.hellbreath&&(!tikharOnly||!sPump.native.helsing)
        &&sPump.frame==G->frame_no&&sPump.rootValid&&G->frame_no-sPump.renderFrame<=1;
    ReleaseSRWLockShared(&sPumpLock);return ready;
}

bool PreparePneumaticPumpRigidInstance(const float bodyParent[12],const float liveRoot[12],const float component[12],
    const float headFromModel[12],float out[12]){
    EquipmentSnapshot snapshot;
    const bool haveSnapshot=GetEquipmentSnapshot(snapshot)&&snapshot.rightValid;
    AcquireSRWLockShared(&sPumpLock);
    const bool ready=sPump.native.weapon&&sPump.frame==G->frame_no&&sPump.visual
        &&sPump.rootValid&&G->frame_no-sPump.renderFrame<=1;
    float localRoot[12];
    const bool pinned=ready&&haveSnapshot&&headFromModel
        &&PinnedPumpLocalRoot(snapshot,headFromModel,localRoot);
    const bool patched=ready&&PneumaticAttachmentSpace::Pin(bodyParent,liveRoot,pinned?localRoot:sPump.restRoot,component,out);
    ReleaseSRWLockShared(&sPumpLock);return patched;
}

static unsigned PumpHandProfile(unsigned indices){
    return indices==12132?0u:indices==21762?1u:indices==17784?2u:
        indices==16734?3u:indices==21252?4u:indices==14517?5u:indices==7161?6u:PumpShared::HandProfiles;
}

void UpdateTikharPumpHandParent(unsigned indices,float submitted[12]){
    using namespace NativeVisualReplay;
    const unsigned profile=PumpHandProfile(indices);
    if(profile>=PumpShared::HandProfiles||!G->vrCachedViewValid)return;
    EquipmentSnapshot snapshot;
    if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return;
    AcquireSRWLockExclusive(&sPumpLock);
    if(sPump.native.weapon&&sPump.frame==G->frame_no){
        float controller[12],inverse[12],headFromHand[12];
        if(TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),controller)){
            if(sPump.native.state<=1&&!sPump.ownsNative&&MountInverse(controller,inverse)){
                MountMultiply(G->vrViewCorrection3x4,submitted,headFromHand);
                MountMultiply(inverse,headFromHand,sPump.controllerFromHand[profile]);
                sPump.handParentValid[profile]=MountFinite(sPump.controllerFromHand[profile],12);
            }else if(sPump.visual&&sPump.rootValid&&G->frame_no-sPump.renderFrame<=1
                &&sPump.handParentValid[profile]&&sPump.handPaletteCount[profile]
                &&MountInverse(G->vrViewCorrection3x4,inverse)){
                // The frozen bones alone still inherit the mount built from
                // the animated native palm. Move the submitted hand and IK
                // together in the same controller chart as the pinned rifle.
                MountMultiply(controller,sPump.controllerFromHand[profile],headFromHand);
                MountMultiply(inverse,headFromHand,submitted);
            }
        }
    }
    ReleaseSRWLockExclusive(&sPumpLock);
}

bool PreparePneumaticPumpHandPalette(unsigned indices,float* palette,unsigned count){
    const unsigned profile=PumpHandProfile(indices);
    if(!palette||count<316||count>1024||profile>=PumpShared::HandProfiles)return false;
    AcquireSRWLockExclusive(&sPumpLock);
    if(!sPump.native.weapon||sPump.frame!=G->frame_no){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    if(sPump.native.state<=1&&!sPump.session){
        memcpy(sPump.handPalette[profile],palette,count*sizeof(float));sPump.handPaletteCount[profile]=count;
    }
    const bool patch=sPump.visual&&sPump.rootValid&&sPump.handPaletteCount[profile]==count
        &&G->frame_no-sPump.renderFrame<=1;
    if(patch)memcpy(palette,sPump.handPalette[profile],count*sizeof(float));
    ReleaseSRWLockExclusive(&sPumpLock);return patch;
}
#if defined(METRO_MANUAL_RELOAD)
bool IsHellbreathChargeRenderWeapon(){
    AcquireSRWLockShared(&sPumpLock);const bool ready=sPump.native.hellbreath&&sPump.native.weapon&&sPump.frame==G->frame_no;
    ReleaseSRWLockShared(&sPumpLock);return ready&&VRMenu::ManualReloadActive();
}
void SetHellbreathChargeHandProfilesReady(unsigned mask){InterlockedExchange(&sHellbreathChargeHandsReady,LONG(mask&3));}
bool GetHellbreathChargeHoldingCurls(float out[5]){
    if(!out)return false;
    AcquireSRWLockShared(&sPumpLock);const bool held=sPump.native.hellbreath&&sPump.session&&sPump.squeeze.held&&sPump.frame==G->frame_no;
    if(held)sPump.chargeFingers.Curls(out);
    ReleaseSRWLockShared(&sPumpLock);
    if(!held||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()||IsNativeMainMenuCached()
        ||VRMenu::IsOpen()||IsPauseMenuExpected()||ScriptedHandPerformanceActive()||VRMenu::GetSettings().gamepadMode)return false;
    return true;
}
bool GetPneumaticPumpHoldingCurls(float out[5]){
    if(!out||!IsPneumaticPumpActive())return false;
    AcquireSRWLockShared(&sPumpLock);
    const bool held=sPump.native.weapon&&!sPump.native.hellbreath&&sPump.session
        &&sPump.stroke.held&&sPump.frame==G->frame_no&&sPump.rootValid;
    ReleaseSRWLockShared(&sPumpLock);
    if(!held)return false;
    for(unsigned i=0;i<5;++i)out[i]=1.f;
    return true;
}
bool PrepareHellbreathChargePalette(unsigned indices,float* palette,unsigned count,const float headFromModel[12]){
    using namespace NativeVisualReplay;
    if(!palette||(indices!=15222&&indices!=4647)||!MountFinite(headFromModel,12)||!IsHellbreathChargeRenderWeapon())return false;
    BYTE* weapon;AcquireSRWLockShared(&sPumpLock);weapon=sPump.native.weapon;ReleaseSRWLockShared(&sPumpLock);
    float liveRoot[12],parent[12];if(!ReadHellbreathChargeBinding(weapon,liveRoot,parent,palette,indices,count))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    const bool body=indices==15222;AcquireSRWLockExclusive(&sPumpLock);
    if(sPump.native.weapon!=weapon||sPump.frame!=G->frame_no){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    if(body){
        if(sPump.native.state<=1&&!sPump.session&&!sPump.ownsNative){
            float right[12],inverse[12],root[12];
            if(TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)&&MountInverse(right,inverse)){
                MountMultiply(headFromModel,liveRoot,root);MountMultiply(inverse,root,sPump.controllerFromRoot);
                sPump.rootValid=MountFinite(sPump.controllerFromRoot,12);
            }
        }
        if(sPump.rootValid)sPump.renderFrame=G->frame_no;
    }
    float localRoot[12];
    const bool patch=sPump.visual&&sPump.rootValid&&PinnedPumpLocalRoot(snapshot,headFromModel,localRoot)
        &&HellbreathCharge::Pin(indices,palette,count,liveRoot,localRoot);
    ReleaseSRWLockExclusive(&sPumpLock);return patch;
}
bool PrepareHellbreathChargeRigid(unsigned indices,const float component[12],const float headFromComponent[12],float out[12]){
    using namespace NativeVisualReplay;
    if(!IsHellbreathChargeRenderWeapon()||!MountFinite(component,12)||!MountFinite(headFromComponent,12))return false;
    AcquireSRWLockShared(&sPumpLock);
    auto* weapon=sPump.visual&&sPump.rootValid?sPump.native.weapon:nullptr;
    ReleaseSRWLockShared(&sPumpLock);
    if(!weapon)return false;
    float live[12],parent[12],expected[12],tolerance[3],inverseComponent[12],headFromNative[12],headFromModel[12],localRoot[12];
    if(!ReadHellbreathChargeBinding(weapon,live,parent,nullptr,0,0,tolerance)||!MountInverse(component,inverseComponent))return false;
    MountMultiply(parent,live,expected);
    if((HellbreathCharge::Bones(indices)!=1||!ManualReloadVisual::RigidParentNear(expected,component,tolerance))
        &&!MatchHellbreathChargeAttachment(weapon,indices,component))return false;
    // Undo this draw's own parent, including the attachment's local offset,
    // to recover the same receiver chart used by the body palette.
    MountMultiply(headFromComponent,inverseComponent,headFromNative);
    MountMultiply(headFromNative,parent,headFromModel);
    EquipmentSnapshot snapshot;
    if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    AcquireSRWLockShared(&sPumpLock);
    const bool pinned=sPump.native.weapon==weapon&&sPump.visual&&sPump.rootValid
        &&PinnedPumpLocalRoot(snapshot,headFromModel,localRoot);
    ReleaseSRWLockShared(&sPumpLock);
    return pinned&&PneumaticAttachmentSpace::Pin(parent,live,localRoot,component,out);
}
static bool ConstrainHellbreathChargeHand(float hand[12],float watch[12],bool opening){
    using namespace NativeVisualReplay;float controller[12];bool active=false;
    AcquireSRWLockShared(&sPumpLock);active=sPump.native.hellbreath&&sPump.session&&sPump.squeeze.held&&sPump.frame==G->frame_no&&sPump.rootValid;
    memcpy(controller,sPump.controllerFromRoot,48);ReleaseSRWLockShared(&sPumpLock);
    if(!active||!VRMenu::ManualReloadActive())return false;EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    float right[12],root[12],reference[12],inverseGrip[12],inverseHand[12],desired[12],delta[12],movedWatch[12];
    if(!TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)
        ||!MountInverse(LeftEquipmentGrip(opening),inverseGrip)||!MountInverse(hand,inverseHand))return false;
    MountMultiply(right,controller,root);MountMultiply(root,HellbreathChargeGeometry::RootFromGrip(),reference);
    for(unsigned r=0;r<3;++r)reference[r*4+3]-=G->vrEyeOffsetView[PrimaryRenderEye()][r];
    MountMultiply(reference,inverseGrip,desired);MountMultiply(desired,inverseHand,delta);MountMultiply(delta,watch,movedWatch);
    memcpy(hand,desired,48);memcpy(watch,movedWatch,48);return true;
}
bool IsFlamePumpRenderWeapon(){
    AcquireSRWLockShared(&sPumpLock);const bool ready=sPump.native.flame&&sPump.native.weapon&&sPump.frame==G->frame_no;
    ReleaseSRWLockShared(&sPumpLock);return ready&&VRMenu::ManualReloadActive();
}
bool PrepareFlamePumpPalette(unsigned indices,float* palette,unsigned count,const float headFromModel[12]){
    using namespace NativeVisualReplay;
    if(!palette||!MountFinite(headFromModel,12)||!IsFlamePumpRenderWeapon()||(indices!=40740&&indices!=2472))return false;
    BYTE* weapon;AcquireSRWLockShared(&sPumpLock);weapon=sPump.native.weapon;ReleaseSRWLockShared(&sPumpLock);
    float liveRoot[12],nativeParent[12];if(!ReadFlamePumpBinding(weapon,liveRoot,nativeParent,palette,indices,count))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    const bool body=indices==40740;const unsigned bones=body?9:25;if(count<4+bones*12)return false;
    // The body is last in native draw order. Root ownership comes from its
    // cached HUD resource, never from a preceding draw or a previous ring slot.
    AcquireSRWLockExclusive(&sPumpLock);
    if(sPump.native.weapon!=weapon||sPump.frame!=G->frame_no){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    auto* idlePalette=body?sPump.bodyPalette:sPump.rodPalette;
    auto& idleCount=body?sPump.bodyPaletteCount:sPump.rodPaletteCount;
    if(sPump.native.state<=1&&!sPump.ownsNative&&count<=1024){
        if(body){memcpy(sPump.restRoot,liveRoot,48);sPump.rootValid=true;}
        memcpy(idlePalette,palette,count*sizeof(float));idleCount=count;
    }
    float localRoot[12];
    bool patch=false;
    if(sPump.visual&&sPump.rootValid&&idleCount==count&&PinnedPumpLocalRoot(snapshot,headFromModel,localRoot)){
        // The native fuel-pressure needle is skeleton bone 32, slot 7 of
        // the compact body palette. Keep its live rotation
        // in the pinned gun's chart while the other parts retain their idle poses.
        constexpr unsigned gaugeOffset=4+7*12;
        float gauge[12],inverseLive[12],correction[12];
        const bool gaugeLive=body&&MountInverse(liveRoot,inverseLive);
        if(gaugeLive){
            MountMultiply(localRoot,inverseLive,correction);
            MountMultiply(correction,palette+gaugeOffset,gauge);
        }
        memcpy(palette,idlePalette,count*sizeof(float));
        patch=FlamePump::Patch(indices,palette,count,sPump.restRoot,localRoot,sPump.stroke.angle);
        if(patch&&gaugeLive)memcpy(palette+gaugeOffset,gauge,sizeof(gauge));
    }
    if(body&&sPump.rootValid){float right[12],inverse[12],root[12];if(TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)&&MountInverse(right,inverse)){
        if(!sPump.ownsNative){MountMultiply(headFromModel,liveRoot,root);MountMultiply(inverse,root,sPump.controllerFromRoot);}
        sPump.renderFrame=G->frame_no;}}
    ReleaseSRWLockExclusive(&sPumpLock);return patch;
}
bool PrepareFlamePumpRigid(const ManualReloadVisual::PackedWeaponDraw& draw,
    const float component[12],const float* headFromComponent,float out[12]){
    using namespace NativeVisualReplay;
    if(!draw.Valid()||(draw.indexCount!=1236&&draw.indexCount!=7806)
        ||!IsFlamePumpRenderWeapon()||!MountFinite(component,12))return false;
    const unsigned slot=draw.indexCount==7806?0:1;
    BYTE* weapon;bool known,patch;
    AcquireSRWLockShared(&sPumpLock);
    weapon=sPump.native.weapon;
    known=draw==sPump.flameRigidDraw[slot];
    patch=sPump.visual&&sPump.rootValid;
    ReleaseSRWLockShared(&sPumpLock);
    if(known&&!patch)return false;
    float live[12],parent[12],expected[12],tolerance[3],inverseLive[12],headFromModel[12],localRoot[12];
    if(!ReadFlamePumpBinding(weapon,live,parent,nullptr,0,0,known?nullptr:tolerance))return false;
    if(!known){
        MountMultiply(parent,live,expected);
        if(!ManualReloadVisual::RigidParentNear(expected,component,tolerance))return false;
        // The rigid receiver detail can draw before the hands publish the
        // current native parent. Its already verified packed draw still owns
        // the same weapon even while that parent describes the preceding frame.
        AcquireSRWLockExclusive(&sPumpLock);
        if(sPump.native.weapon==weapon)sPump.flameRigidDraw[slot]=draw;
        ReleaseSRWLockExclusive(&sPumpLock);
    }
    if(!patch||!headFromComponent||!MountFinite(headFromComponent,12)||!MountInverse(live,inverseLive))return false;
    MountMultiply(headFromComponent,inverseLive,headFromModel);
    EquipmentSnapshot snapshot;
    if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    AcquireSRWLockShared(&sPumpLock);
    const bool pinned=sPump.native.weapon==weapon&&sPump.visual&&sPump.rootValid&&draw==sPump.flameRigidDraw[slot]
        &&PinnedPumpLocalRoot(snapshot,headFromModel,localRoot);
    ReleaseSRWLockShared(&sPumpLock);
    return pinned&&FlamePump::PinRigid(component,live,localRoot,out);
}
static bool ConstrainPneumaticPumpHandleHand(float hand[12],float watch[12],bool opening){
    using namespace NativeVisualReplay;float controller[12],grab[12],angle=0;bool active=false;
    AcquireSRWLockShared(&sPumpLock);
    const bool flame=sPump.native.flame,helsing=sPump.native.helsing;
    active=sPump.native.weapon&&!sPump.native.hellbreath&&sPump.session
        &&sPump.stroke.held&&sPump.frame==G->frame_no&&sPump.rootValid;
    memcpy(controller,sPump.controllerFromRoot,48);memcpy(grab,sPump.handleGrab,48);angle=sPump.stroke.angle;ReleaseSRWLockShared(&sPumpLock);
    if(!active||(flame&&!VRMenu::ManualReloadActive()))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    float right[12],root[12],lever[12],target[12],reference[12],inverseGrip[12],inverseHand[12],desired[12],delta[12],movedWatch[12];
    if(!TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)||!MountInverse(LeftEquipmentGrip(opening),inverseGrip)||!MountInverse(hand,inverseHand))return false;
    MountMultiply(right,controller,root);
    if(flame)FlamePump::Lever(angle,lever);
    else if(helsing){
        const float slide[]={1,0,0,0,0,1,0,0,0,0,1,HelsingPump::Distance(angle)};
        memcpy(lever,slide,sizeof(slide));
    }
    else{
        float rotation[12];PneumaticPump::Lever(angle,rotation);
        MountMultiply(rotation,PneumaticPump::ClosedHandle(),lever);
    }
    MountMultiply(root,lever,target);MountMultiply(target,grab,reference);
    for(unsigned r=0;r<3;++r)reference[r*4+3]-=G->vrEyeOffsetView[PrimaryRenderEye()][r];
    MountMultiply(reference,inverseGrip,desired);MountMultiply(desired,inverseHand,delta);MountMultiply(delta,watch,movedWatch);
    memcpy(hand,desired,48);memcpy(watch,movedWatch,48);return true;
}
#endif
