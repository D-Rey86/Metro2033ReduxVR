#include "PneumaticPumpGeometry.h"
#include "HelsingPumpGeometry.h"
struct PumpNativeState {
    bool helsing=false;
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
        if(!item||item[0xAA]!=types[kind]||(*(const BYTE* const**)item)[0x2B0/8]!=base+0x1CE8C0)return false;
        BYTE* weapon=item-0x430;
        const BYTE* identity=*(const BYTE**)weapon;
        if((identity!=base+0xA64450&&identity!=base+0xA67EC0)||(*(const BYTE* const**)(weapon+0x700))[0]!=base+0x2CB9B0)return false;
        out.helsing=identity==base+0xA67EC0;
        const BYTE* config=*(const BYTE**)(weapon+0x1B8);if(!config)return false;
        out.player=player;out.weapon=weapon;out.state=weapon[0x708];
        out.target=weapon[0x70A]&0x7F;out.pending=weapon[0x70B]&0x7F;
        out.pressure=*(const float*)(weapon+0xBF0);out.maximum=*(const float*)(config-0xA8+0x13BC);
        return std::isfinite(out.pressure)&&std::isfinite(out.maximum)&&out.maximum>0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static SRWLOCK sPumpLock=SRWLOCK_INIT;
struct PumpShared {
    PumpNativeState native;unsigned frame=~0u,renderFrame=~0u,recenter=0,device=~0u;
    unsigned long long epoch=0;bool rootValid=false,session=false,seenNative=false,ownsNative=false,visual=false,exitAfterStroke=false;
    ULONGLONG beginTick=0;float restRoot[12]={},controllerFromRoot[12]={};
    // Native idle poses, scoped to the active weapon/scene/recenter generation.
    unsigned bodyPaletteCount=0,handPaletteCount[3]={};
    float bodyPalette[1024]={},handPalette[3][1024]={};
    unsigned rodPaletteCount=0;float rodPalette[1024]={};
    PneumaticPump::Stroke stroke;
    int request=0;BYTE* requestWeapon=nullptr;void* requestPlayer=nullptr;
};
static PumpShared sPump;
static volatile LONG sPumpBusy=0;
static void QueuePumpAction(int action,const PumpNativeState& native){
    sPump.request=action;sPump.requestWeapon=native.weapon;sPump.requestPlayer=native.player;
}
static void DispatchPendingPumpAction(){
    if(!IsGameplayModeActive()||VRMenu::IsOpen()||IsPauseMenuExpected())return;
    AcquireSRWLockShared(&sPumpLock);const int request=sPump.request;
    BYTE* weapon=sPump.requestWeapon;void* player=sPump.requestPlayer;ReleaseSRWLockShared(&sPumpLock);
    if(!request)return;PumpNativeState live;
    const bool valid=ReadPumpNative(live)&&live.weapon==weapon&&live.player==player;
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
        if(event!=base+0x2CB9B0||memcmp(event,signature,sizeof(signature)))return;
        typedef bool(*Event)(void*,int,int,int);
        if(request==1){
            BYTE* item=weapon+0x430;const BYTE* can=(*(const BYTE* const**)item)[0x2B0/8];
            if(can==base+0x1CE8C0&&((bool(*)(void*))can)(item))((Event)event)(machine,0x20,1,0);
        }else if(request==2&&live.state>=0x43&&live.state<=0x45)((Event)event)(machine,0x1F,2,0);
        else if(request==3&&live.state==0x44&&live.pressure<live.maximum){
            ((Event)event)(machine,0x1D,1,0);
            AcquireSRWLockExclusive(&sPumpLock);
            if(sPump.native.weapon==weapon&&sPump.exitAfterStroke){QueuePumpAction(2,live);sPump.exitAfterStroke=false;}
            ReleaseSRWLockExclusive(&sPumpLock);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool UpdatePneumaticPumpInput(bool grip,bool blocked){
    using namespace NativeVisualReplay;
    EquipmentSnapshot snapshot{};PumpNativeState native;
    const bool haveNative=ReadPumpNative(native),haveSnapshot=GetEquipmentSnapshot(snapshot);
    const bool known=haveNative&&haveSnapshot&&IsGameplayModeActive()&&!VRMenu::IsOpen()&&!IsPauseMenuExpected()
        &&!VRMenu::GetSettings().gamepadMode;
    HandContactDescriptor contact;AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    AcquireSRWLockExclusive(&sPumpLock);
    const bool changed=sPump.native.weapon!=native.weapon||sPump.native.player!=native.player
        ||sPump.epoch!=snapshot.body.epoch||sPump.recenter!=snapshot.recenter||sPump.device!=sChargerInputLeftIndex;
    if(changed){const bool exit=sPump.native.weapon==native.weapon&&sPump.native.player==native.player
            &&(sPump.ownsNative||sPump.request==2);
        sPump=PumpShared{};sPump.stroke.Cancel(grip);if(exit)QueuePumpAction(2,native);}
    sPump.native=native;sPump.frame=G->frame_no;sPump.epoch=snapshot.body.epoch;sPump.recenter=snapshot.recenter;sPump.device=sChargerInputLeftIndex;
    const float roll=atan2f(-snapshot.right[4],snapshot.right[5]);
    const bool rolled=snapshot.rightValid&&hypotf(snapshot.right[4],snapshot.right[5])>.35f
        &&roll>(sPump.session?.61086524f:.95993109f)&&roll<2.61799388f;
    const bool handValid=contact.valid&&snapshot.frame-contact.frame<=1&&contact.epoch==snapshot.body.epoch
        &&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex;
    const bool allowed=known&&!blocked&&rolled&&snapshot.leftValid&&handValid&&sPump.rootValid
        &&G->frame_no-sPump.renderFrame<=1&&!IsInventoryMenuHeld()&&!IsJournalPresented()
        &&!sGasMaskVisualHeld&&!sFilterVisualHeld&&sHealingHeld<0&&!sLighterVisualOut&&!sChargerAttachedSession;
    float right[12],left[12],root[12],inverse[12],model[12],box[12],relative[12];
    bool touching=false,positionValid=false;float measured=0;
    if(allowed&&MountFinite(sPump.controllerFromRoot,12)
        &&TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)
        &&TrackingItemToHead(snapshot.head,snapshot.left,TrackingWorldScale(),left)){
        MountMultiply(right,sPump.controllerFromRoot,root);
        MountMultiply(left,contact.controllerFromModel,model);
        for(unsigned r=0;r<3;++r)model[r*4+3]+=G->vrEyeOffsetView[0][r];
        MountMultiply(model,ChargerHandleGrab::ModelFromContactBox(contact.prologue),box);
        if(MountInverse(root,inverse)){
            MountMultiply(inverse,box,relative);
            if(native.helsing){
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
    }
    const bool nativePump=native.state>=0x43&&native.state<=0x47;
    if(sPump.session&&nativePump)sPump.seenNative=true;
    if(sPump.session&&(!allowed||!grip||!positionValid||(sPump.seenNative&&!nativePump)
        ||(!sPump.seenNative&&GetTickCount64()-sPump.beginTick>2000))){
        if(sPump.request==3)sPump.exitAfterStroke=true;else QueuePumpAction(2,native);
        sPump.session=false;sPump.stroke.Cancel(grip);
    }
    if(!sPump.session&&allowed&&grip&&!sPump.stroke.previous&&touching&&positionValid
        &&native.state<=1&&native.pressure<native.maximum){
        sPump.session=true;sPump.ownsNative=true;sPump.seenNative=false;sPump.beginTick=GetTickCount64();QueuePumpAction(1,native);
    }
    // Native entry/stroke events run only on Metro's existing input thread.
    // No direct pressure, inventory, animation-state or ammo writes.
    if(sPump.stroke.Update(grip,sPump.session&&allowed&&positionValid,touching,measured)){
        if(!sPump.request&&native.pressure<native.maximum)QueuePumpAction(3,native);
    }
    if(sPump.seenNative&&!nativePump&&!sPump.session)sPump.ownsNative=false;
    sPump.visual=sPump.ownsNative&&sPump.rootValid&&(sPump.session||nativePump);
    const bool owns=sPump.session||sPump.stroke.held;
    InterlockedExchange(&sPumpBusy,(owns||(sPump.ownsNative&&nativePump))?1:0);
    ReleaseSRWLockExclusive(&sPumpLock);return owns;
}
bool PreparePneumaticPumpPalette(unsigned indices,float* palette,unsigned count,const float headFromModel[12]){
    using namespace NativeVisualReplay;
    if(!palette||count<316||!MountFinite(headFromModel,12))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!snapshot.rightValid)return false;
    AcquireSRWLockExclusive(&sPumpLock);
    if(!sPump.native.weapon||sPump.frame!=G->frame_no){ReleaseSRWLockExclusive(&sPumpLock);return false;}
    const bool helsing=sPump.native.helsing;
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
        if(helsing){
            const bool bodyPalette=body||coloredStrip;
            const unsigned cachedCount=bodyPalette?sPump.bodyPaletteCount:sPump.rodPaletteCount;
            if(cachedCount!=count){ReleaseSRWLockExclusive(&sPumpLock);return false;}
            memcpy(palette,bodyPalette?sPump.bodyPalette:sPump.rodPalette,count*sizeof(float));
            if(!coloredStrip)HelsingPump::Slide(sPump.restRoot,HelsingPump::Distance(sPump.stroke.angle),palette+((body?6:3)+1)*4);
        }else{
        // Keep every rigid/auxiliary component at its measured idle pose. Some
        // native pump bones follow the animated hand despite a stable gun root.
        // Only the pressure needle and physical pump mechanisms remain live.
        float correction[12],gauge[12];MountMultiply(sPump.restRoot,inverseRoot,correction);
        MountMultiply(correction,palette+(15+1)*4,gauge);
        if(sPump.bodyPaletteCount!=count){ReleaseSRWLockExclusive(&sPumpLock);return false;}
        memcpy(palette,sPump.bodyPalette,count*sizeof(float));
        memcpy(palette+(15+1)*4,gauge,sizeof(gauge));
        float lever[12],handle[12],piston[12];PneumaticPump::Lever(sPump.stroke.angle,lever);
        MountMultiply(lever,PneumaticPump::ClosedHandle(),handle);PneumaticPump::Piston(sPump.stroke.angle,piston);
        MountMultiply(sPump.restRoot,lever,palette+(24+1)*4);
        MountMultiply(sPump.restRoot,handle,palette+(27+1)*4);
        MountMultiply(sPump.restRoot,piston,palette+(18+1)*4);
        }
    }
    if(body&&sPump.rootValid){
        float right[12],inverse[12],root[12];
        if(TrackingItemToHead(snapshot.head,snapshot.right,TrackingWorldScale(),right)&&MountInverse(right,inverse)){
            MountMultiply(headFromModel,patch?sPump.restRoot:palette+4,root);
            MountMultiply(inverse,root,sPump.controllerFromRoot);sPump.renderFrame=G->frame_no;
        }
    }
    ReleaseSRWLockExclusive(&sPumpLock);return patch;
}
bool IsPneumaticPumpActive(){return InterlockedCompareExchange(&sPumpBusy,0,0)!=0;}

// Qualify cached renderer state against this frame's exact native weapon.
bool IsPneumaticRenderWeapon(bool tikharOnly){
    AcquireSRWLockShared(&sPumpLock);
    const bool ready=sPump.native.weapon&&(!tikharOnly||!sPump.native.helsing)
        &&sPump.frame==G->frame_no&&sPump.rootValid&&G->frame_no-sPump.renderFrame<=1;
    ReleaseSRWLockShared(&sPumpLock);return ready;
}

bool PreparePneumaticPumpRigidInstance(const float bodyParent[12],const float liveRoot[12],const float component[12],float out[12]){
    AcquireSRWLockShared(&sPumpLock);
    const bool ready=sPump.native.weapon&&sPump.frame==G->frame_no&&sPump.visual
        &&sPump.rootValid&&G->frame_no-sPump.renderFrame<=1;
    const bool patched=ready&&PneumaticAttachmentSpace::Pin(bodyParent,liveRoot,sPump.restRoot,component,out);
    ReleaseSRWLockShared(&sPumpLock);return patched;
}

bool PreparePneumaticPumpHandPalette(unsigned indices,float* palette,unsigned count){
    const unsigned profile=indices==12132?0u:(indices==21762?1u:(indices==17784?2u:3u));
    if(!palette||count<316||count>1024||profile>2)return false;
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
