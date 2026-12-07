#include "HealingNativeRead.inl"
#if defined(METRO_HEALING_CRASH_TRACE)
#include "HealingCrashTrace.inl"
#else
#define HealingCrashMark(...) ((void)0)
#define HealingCrashBegin(...) ((void)0)
#endif
#include "HealingNativeAction.inl"
#include "HealingHandBounds.h"
#include "HealingTrace.inl"
#if defined(METRO_HEALING_TRACE)
#define HEAL_TRACE_EVENT(e,p) HealingTraceEvent(e,p)
#else
#define HEAL_TRACE_EVENT(e,p) ((void)0)
#endif
static volatile LONG sHealingVisualReady=0;
static SRWLOCK sHealingVisualLock=SRWLOCK_INIT;
static NativeVisualReplay::ControllerAttachment sHealingAttachment;
static unsigned sHealingCount=0,sHealingFrame=~0u;
static int sHealingHeld=-1;
static bool sHealingHandRight=false;
static bool sHealingKnown=false;
static volatile PVOID sHealingRequestedPlayer=nullptr;
static unsigned sHealingRequestedRole=2;
void SetHealingVisualReady(bool ready){InterlockedExchange(&sHealingVisualReady,ready?1:0);}

// Reuse the renderer's anatomical palm centre. Cache it relative to the tracked
// controller, so the next input frame follows controller motion, not old head motion.
static SRWLOCK sHealingRightLock=SRWLOCK_INIT;
static float sHealingRightBounds[6]={};
static unsigned sHealingRightFrame=~0u,sHealingRightRecenter=0,sHealingRightDevice=~0u;
static unsigned long long sHealingRightEpoch=0;
static bool sHealingRightKnown=false;
#if defined(METRO_HEALING_TRACE)
static unsigned sHealingRightCalls=0,sHealingRightReason=0,sHealingRightRoute=0,sHealingRightRouteFrame=~0u;
void RecordHealingRightRoute(unsigned route){sHealingRightRoute=route;sHealingRightRouteFrame=G->frame_no;}
#endif
void PublishHealingRightHand(const float parent[12],const float* palette,unsigned floats){
    EquipmentSnapshot snapshot{};float bounds[6]={};
    const bool haveSnapshot=GetEquipmentSnapshot(snapshot);
    bool valid=parent&&palette&&haveSnapshot&&snapshot.rightValid;
#if defined(METRO_HEALING_TRACE)
    ++sHealingRightCalls;sHealingRightReason=!haveSnapshot?1:(!snapshot.rightValid?2:3);
#endif
    if(valid){
        float inverse[12],headFromSubmitted[12],trackingFromSubmitted[12],controllerFromSubmitted[12],controllerFromModel[12];
        const float scale=TrackingWorldScale();
        valid=std::isfinite(scale)&&scale>0&&NativeVisualReplay::MountInverse(snapshot.right,inverse);
        if(valid){
            memcpy(headFromSubmitted,G->vrViewCorrection3x4,sizeof(headFromSubmitted));
            for(unsigned r=0;r<3;++r){
                headFromSubmitted[r*4+3]+=G->vrEyeOffsetView[PrimaryRenderEye()][r];
                for(unsigned c=0;c<4;++c)headFromSubmitted[r*4+c]*=(r==2?-1.f:1.f)/scale;
            }
            NativeVisualReplay::MountMultiply(snapshot.head,headFromSubmitted,trackingFromSubmitted);
            NativeVisualReplay::MountMultiply(inverse,trackingFromSubmitted,controllerFromSubmitted);
            NativeVisualReplay::MountMultiply(controllerFromSubmitted,parent,controllerFromModel);
            valid=HealingHand::Bounds(palette,floats,controllerFromModel,bounds);
        }
    }
#if defined(METRO_HEALING_TRACE)
    if(valid)sHealingRightReason=4;
#endif
    AcquireSRWLockExclusive(&sHealingRightLock);sHealingRightKnown=valid;
    if(valid){memcpy(sHealingRightBounds,bounds,sizeof(bounds));sHealingRightFrame=G->frame_no;sHealingRightEpoch=snapshot.body.epoch;sHealingRightRecenter=snapshot.recenter;sHealingRightDevice=sHealingInputRightIndex;}
    ReleaseSRWLockExclusive(&sHealingRightLock);
}
static bool HealingRightPalm(const EquipmentSnapshot& snapshot,EquipmentBody::Point& out,
    const EquipmentBody::Point* tip=nullptr,bool* contact=nullptr){
    AcquireSRWLockShared(&sHealingRightLock);
    float bounds[6];memcpy(bounds,sHealingRightBounds,sizeof(bounds));
    const bool valid=sHealingRightKnown&&snapshot.rightValid&&snapshot.frame-sHealingRightFrame<=1
        &&snapshot.body.epoch==sHealingRightEpoch&&snapshot.recenter==sHealingRightRecenter&&sHealingRightDevice==sHealingInputRightIndex;
    ReleaseSRWLockShared(&sHealingRightLock);
    if(contact)*contact=false;if(!valid)return false;
    const float p[3]={(bounds[0]+bounds[3])*.5f,(bounds[1]+bounds[4])*.5f,(bounds[2]+bounds[5])*.5f};
    const float* m=snapshot.right;
    out={m[0]*p[0]+m[1]*p[1]+m[2]*p[2]+m[3],m[4]*p[0]+m[5]*p[1]+m[6]*p[2]+m[7],m[8]*p[0]+m[9]*p[1]+m[10]*p[2]+m[11]};
    if(tip&&contact){
        float inverse[12];if(!NativeVisualReplay::MountInverse(m,inverse))return false;
        bool inside=true;
        for(unsigned r=0;r<3;++r){const float v=inverse[r*4]*tip->x+inverse[r*4+1]*tip->y+inverse[r*4+2]*tip->z+inverse[r*4+3];
            inside=inside&&v>=bounds[r]&&v<=bounds[r+3];}
        *contact=inside;
    }
    return EquipmentBody::Finite(out);
}

#if defined(METRO_HEALING_CRASH_TRACE)
// Private simulator entry: PID/player-bound one-shot request, same existing
// native input callback as the real gesture. Optional isolated damage fixture;
// never compiled into a release build and never used by the physical gesture.
static void PollHealingCrashRequest()
{
    static bool consumed=false;static ULONGLONG next=0,until=0;
    if(consumed)return;const ULONGLONG now=GetTickCount64();if(now<next)return;next=now+250;
    if(!IsGameplayModeActive()||IsNativeMainMenuActive()||IsStartupIntro()||VRMenu::IsOpen())return;
    if(!until)until=now+600000;if(now>until){consumed=true;return;}
    DWORD foreground=0;GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
    if(foreground!=GetCurrentProcessId())return;
    char path[MAX_PATH];sprintf_s(path,"VisualGestures/healing-crash-request-%lu.txt",GetCurrentProcessId());
    if(GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES)return;
    FILE* file=nullptr;if(fopen_s(&file,path,"r")||!file)return;
    unsigned long pid=0;unsigned long long identity=0;unsigned damageFixture=0;
    const int fields=fscanf_s(file,"%lu %llx %u",&pid,&identity,&damageFixture);fclose(file);
    void* player=nullptr;unsigned bits=0;
    if(fields<2||pid!=GetCurrentProcessId()||!ResolveMetroPlayer(&player)
        ||(unsigned long long)player!=identity||!ReadHealingInventory(player,&bits))return;
    consumed=true;
    if(fields==3&&damageFixture==1){
        HealingCrashBegin(player,bits);
        __try {
            float& health=*(float*)((BYTE*)player+0x308);
            unsigned before=0;memcpy(&before,&health,4);HealingCrashMark(4,before);
            if(health!=1.f)return; // Only the measured full-health fixture.
            health=.5f;
        } __except(EXCEPTION_EXECUTE_HANDLER){return;}
    }
    AcquireSRWLockExclusive(&sHealingVisualLock);
    sHealingRequestedRole=2;
    InterlockedExchangePointer(&sHealingRequestedPlayer,player);
    ReleaseSRWLockExclusive(&sHealingVisualLock);
}
#endif
static void DispatchPendingHealingAction()
{
#if defined(METRO_HEALING_CRASH_TRACE)
    PollHealingCrashRequest();
#endif
    static void* awaitingPlayer=nullptr;
    static unsigned beforeBits=0,usedBit=0,awaitingRole=2;
    void* requested=nullptr;
    unsigned requestedRole=2;
    if(InterlockedCompareExchangePointer(&sHealingRequestedPlayer,nullptr,nullptr)){
        AcquireSRWLockExclusive(&sHealingVisualLock);
        requested=InterlockedExchangePointer(&sHealingRequestedPlayer,nullptr);
        requestedRole=sHealingRequestedRole;
        ReleaseSRWLockExclusive(&sHealingVisualLock);
    }
    if(!requested&&!awaitingPlayer)return;
    void* player=nullptr;unsigned bits=0;
    if(!IsGameplayModeActive()||VRMenu::IsOpen()||VRMenu::GetSettings().gamepadMode
        ||!ResolveMetroPlayer(&player)||!ReadHealingInventory(player,&bits)){
        HealingCrashMark(40);awaitingPlayer=nullptr;return;
    }
    if(awaitingPlayer){
        if(player!=awaitingPlayer){HealingCrashMark(41);awaitingPlayer=nullptr;}
        else if(HealingInjection::Consumed(beforeBits,bits,usedBit)){
            HealingCrashMark(30,beforeBits,bits,usedBit);awaitingPlayer=nullptr;
            QueueInteractionHaptic(awaitingRole,GameplayHaptics::Interaction::Injection);
            const bool cue=HealingPlayNativeCue(player);HealingCrashMark(39,cue);(void)cue;
        }
        else if(bits!=beforeBits){HealingCrashMark(42,beforeBits,bits);awaitingPlayer=nullptr;}
    }
    if(!requested||awaitingPlayer||player!=requested||!bits)return;
    HealingCrashBegin(player,bits);
    usedBit=HealingInvokeWithoutAnimation(player,bits);HealingCrashMark(29,usedBit);
    if(usedBit){awaitingPlayer=player;beforeBits=bits;awaitingRole=requestedRole;}
}

bool GetHealingVisualTransforms(float out[5][12],unsigned* visible,int* held,bool* selectedRight)
{
    if(!out||!visible||!held||!InterlockedCompareExchange(&sHealingVisualReady,0,0))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    AcquireSRWLockShared(&sHealingVisualLock);
    const bool known=IsEquipmentCalibrationActive()||(sHealingKnown&&sHealingFrame==G->frame_no);
    const unsigned count=IsEquipmentCalibrationActive()?5:sHealingCount;const int grabbed=sHealingHeld;
    const bool rightHand=sHealingHandRight;
    const auto attachment=sHealingAttachment;
    ReleaseSRWLockShared(&sHealingVisualLock);
    *visible=0;*held=grabbed;if(selectedRight)*selectedRight=rightHand;if(!known)return false;
    for(unsigned i=0;i<count;++i){
        float item[12];
        if(int(i)==grabbed){if(!(rightHand?snapshot.rightValid:snapshot.leftValid)
            ||!attachment.Pose(rightHand?snapshot.right:snapshot.left,snapshot.body.epoch,item))continue;}
        else if(!EquipmentMount(EquipmentLayout::Syringes,snapshot.body,HealingVisual::Anchor(i),item))continue;
        if(NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),out[i]))*visible|=1u<<i;
    }
    return true;
}

static bool HealingFixedGrip(const EquipmentSnapshot& snapshot,float out[12]){
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return false;
    float controller[12],model[12],grip[12];const float scale=TrackingWorldScale();
    if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller))return false;
    NativeVisualReplay::MountMultiply(controller,contact.controllerFromModel,model);
    NativeVisualReplay::MountMultiply(model,HealingVisual::ModelFromGripForHand(contact.prologue),grip);
    // Inverse of TrackingItemToHead, including the shared first-eye offset.
    for(unsigned r=0;r<3;++r){
        grip[r*4+3]=(grip[r*4+3]+contact.eyeOffset[r])/scale;
        if(r==2)for(unsigned c=0;c<4;++c)grip[r*4+c]=-grip[r*4+c];
    }
    NativeVisualReplay::MountMultiply(snapshot.head,grip,out);
    return NativeVisualReplay::MountFinite(out,12);
}

// Controller grip and rendered palm can be on opposite sides of the narrow
// syringe when the wrist turns. Give the actual grip a fingertip-width contact
// against the same equipment box used for the animated hand.
static bool GripCentreInsideItem(unsigned id,const float relative[12],float scale){
    const auto bounds=EquipmentGrab::Base(id,scale);
    for(unsigned axis=0;axis<3;++axis){
        const float p=relative[4*axis+3];
        if(!(p>=bounds.low[axis]&&p<=bounds.high[axis]))return false;
    }
    return true;
}
static float HealingGripDistance(const float grip[12],const float inverse[12],float scale,bool* onBarrel=nullptr){
    float relative[12];
    NativeVisualReplay::MountMultiply(inverse,grip,relative);
    for(float& value:relative)value*=scale;
    constexpr float fingertip=.020f;
    if(onBarrel)*onBarrel=GripCentreInsideItem(EquipmentLayout::Syringes,relative,scale);
    if(!EquipmentGrabHit(EquipmentLayout::Syringes,relative,{fingertip,fingertip,fingertip}))return 1e9f;
    return relative[3]*relative[3]+relative[7]*relative[7]+relative[11]*relative[11];
}
static bool GripTouchesWornSyringe(const EquipmentSnapshot& snapshot,bool right,float scale){
    if(!(right?snapshot.rightValid:snapshot.leftValid)||!InterlockedCompareExchange(&sHealingVisualReady,0,0))
        return false;
    AcquireSRWLockShared(&sHealingVisualLock);
    const unsigned count=sHealingKnown&&sHealingHeld<0?sHealingCount:0;
    ReleaseSRWLockShared(&sHealingVisualLock);
    for(unsigned slot=0;slot<count&&slot<5;++slot){
        float item[12],inverse[12];
        if(EquipmentMount(EquipmentLayout::Syringes,snapshot.body,HealingVisual::Anchor(slot),item)
            &&NativeVisualReplay::MountInverse(item,inverse)
            &&HealingGripDistance(right?snapshot.right:snapshot.left,inverse,scale)<1e9f)
            return true;
    }
    return false;
}
static int FindHealingPickup(const EquipmentSnapshot& snapshot,unsigned count)
{
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return -1;
    float controller[12];
    if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,TrackingWorldScale(),controller))return -1;
    const float scale=TrackingWorldScale();
    int best=-1,gripSlot=-1;float distance=1e9f,gripDistance=1e9f;
    for(unsigned i=0;i<count;++i){
        float item[12],inverse[12],mount[12],relative[12];
        if(!EquipmentMount(EquipmentLayout::Syringes,snapshot.body,HealingVisual::Anchor(i),item)
            ||!NativeVisualReplay::MountInverse(item,inverse)
            ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,mount)
            ||!ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,contact.eyeOffset,relative,contact.prologue))continue;
        bool onBarrel=false;
        const float gripHit=HealingGripDistance(snapshot.left,inverse,scale,&onBarrel);
        if(onBarrel&&gripHit<1e9f)return int(i);
        if(gripHit<gripDistance){gripDistance=gripHit;gripSlot=int(i);}
        if(!EquipmentGrabHit(EquipmentLayout::Syringes,relative,ChargerHandleGrab::ContactHalfSize(contact.prologue)))continue;
        const float d=relative[3]*relative[3]+relative[7]*relative[7]+relative[11]*relative[11];
        if(d<distance){distance=d;best=int(i);}
    }
    return best>=0?best:gripSlot;
}

#if defined(METRO_SHARED_BODY_GRAB)
#include "HealingLeftHandBounds.h"
static SRWLOCK sHealingRightGripLock=SRWLOCK_INIT;
static SharedBodyGrab::Contact sHealingRightGripIdentity;
static float sHealingRightControllerGrip[12]={};
static bool StoreHealingRightGrip(const SharedBodyGrab::Contact& contact,const float controllerModel[12],const float modelGrip[12],float scale){
    auto identity=contact;float grip[12]={};
    identity.valid=contact.valid&&HealingVisual::RightControllerGrip(controllerModel,modelGrip,scale,grip);
    AcquireSRWLockExclusive(&sHealingRightGripLock);
    sHealingRightGripIdentity=identity;memcpy(sHealingRightControllerGrip,grip,sizeof(grip));
    ReleaseSRWLockExclusive(&sHealingRightGripLock);return identity.valid;
}
static bool HealingFixedRightGrip(const EquipmentSnapshot& snapshot,float out[12]){
    AcquireSRWLockShared(&sHealingRightGripLock);
    const auto identity=sHealingRightGripIdentity;float grip[12];memcpy(grip,sHealingRightControllerGrip,sizeof(grip));
    ReleaseSRWLockShared(&sHealingRightGripLock);
    if(!snapshot.rightValid||!identity.Matches(snapshot.frame,snapshot.recenter,sHealingInputRightIndex,snapshot.body.epoch))return false;
    NativeVisualReplay::MountMultiply(snapshot.right,grip,out);
    return NativeVisualReplay::MountFinite(out,12);
}
static SRWLOCK sHealingLeftBoundsLock=SRWLOCK_INIT;
static float sHealingLeftBounds[6]={};
static unsigned sHealingLeftBoundsFrame=~0u,sHealingLeftPublishFrame=~0u;
static unsigned sHealingLeftBoundsRecenter=0,sHealingLeftBoundsDevice=~0u;
static unsigned long long sHealingLeftBoundsEpoch=0;
static bool sHealingLeftBoundsKnown=false;
// Reuse the exact palette already being uploaded for the visible left hand and
// its existing contact parent. This target is separate from equipment pickup.
void PublishHealingLeftHand(const float* palette,unsigned floats,bool lateVisible){
    AcquireSRWLockShared(&sHealingLeftBoundsLock);
    const bool published=sHealingLeftPublishFrame==G->frame_no;
    ReleaseSRWLockShared(&sHealingLeftBoundsLock);
    if(published)return;
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    float bounds[6]={};
    const bool valid=contact.valid&&!contact.prologue&&G->frame_no-contact.frame<=1
        &&HealingLeftHand::Bounds(palette,floats,lateVisible,bounds);
    AcquireSRWLockExclusive(&sHealingLeftBoundsLock);
    sHealingLeftPublishFrame=G->frame_no;sHealingLeftBoundsKnown=valid;
    if(valid){
        memcpy(sHealingLeftBounds,bounds,sizeof(bounds));sHealingLeftBoundsFrame=contact.frame;
        sHealingLeftBoundsRecenter=contact.recenter;sHealingLeftBoundsDevice=contact.device;
        sHealingLeftBoundsEpoch=contact.epoch;
    }
    ReleaseSRWLockExclusive(&sHealingLeftBoundsLock);
}
static int FindSharedHealingPickup(const EquipmentSnapshot& snapshot,unsigned count){
    float box[12];EquipmentBody::Point half{};
    if(!SharedRightHandBox(snapshot,box,half))return -1;
    const float scale=TrackingWorldScale();
    if(!std::isfinite(scale)||scale<=0)return -1;
    int best=-1,gripSlot=-1;float distance=1e9f,gripDistance=1e9f;
    for(unsigned i=0;i<count&&i<5;++i){
        float item[12],inverse[12],relative[12];
        if(!EquipmentMount(EquipmentLayout::Syringes,snapshot.body,HealingVisual::Anchor(i),item)
            ||!NativeVisualReplay::MountInverse(item,inverse))continue;
        NativeVisualReplay::MountMultiply(inverse,box,relative);
        // Submitted hand geometry scales with the hand's existing instance.
        // Item bounds stay in native visual metres, as in the left SAT path.
        for(float& v:relative)v*=scale;
        bool onBarrel=false;
        const float gripHit=HealingGripDistance(snapshot.right,inverse,scale,&onBarrel);
        if(onBarrel&&gripHit<1e9f)return int(i);
        if(gripHit<gripDistance){gripDistance=gripHit;gripSlot=int(i);}
        if(!EquipmentGrabHit(EquipmentLayout::Syringes,relative,half))continue;
        const float d=relative[3]*relative[3]+relative[7]*relative[7]+relative[11]*relative[11];
        if(d<distance){distance=d;best=int(i);}
    }
    return best>=0?best:gripSlot;
}
static bool HealingLeftContact(const EquipmentSnapshot& snapshot,EquipmentBody::Point tip){
    if(!snapshot.leftValid)return false;
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return false;
    float modelBox[12];EquipmentBody::Point half{};
    if(contact.prologue){
        memcpy(modelBox,ChargerHandleGrab::ModelFromContactBox(true),sizeof(modelBox));
        half=ChargerHandleGrab::ContactHalfSize(true);
    }else{
        AcquireSRWLockShared(&sHealingLeftBoundsLock);
        float bounds[6];memcpy(bounds,sHealingLeftBounds,sizeof(bounds));
        const bool valid=sHealingLeftBoundsKnown&&snapshot.frame-sHealingLeftBoundsFrame<=1
            &&sHealingLeftBoundsEpoch==snapshot.body.epoch&&sHealingLeftBoundsRecenter==snapshot.recenter
            &&sHealingLeftBoundsDevice==sChargerInputLeftIndex;
        ReleaseSRWLockShared(&sHealingLeftBoundsLock);
        if(!valid)return false;
        const float box[12]={1,0,0,(bounds[0]+bounds[3])*.5f,0,1,0,(bounds[1]+bounds[4])*.5f,
            0,0,1,(bounds[2]+bounds[5])*.5f};
        memcpy(modelBox,box,sizeof(modelBox));
        half={(bounds[3]-bounds[0])*.5f,(bounds[4]-bounds[1])*.5f,(bounds[5]-bounds[2])*.5f};
    }
    float controller[12],model[12],box[12],tracking[12],inverse[12];
    const float scale=TrackingWorldScale();
    if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller))return false;
    NativeVisualReplay::MountMultiply(controller,contact.controllerFromModel,model);
    NativeVisualReplay::MountMultiply(model,modelBox,box);
    for(unsigned r=0;r<3;++r){
        box[r*4+3]+=contact.eyeOffset[r];
        // Bounds are native mesh units. Undo world scale for every model-space
        // direction as well as translation; otherwise fingers miss at non-1 scale.
        if(contact.prologue)box[r*4+3]/=scale;
        else for(unsigned c=0;c<4;++c)box[r*4+c]/=scale;
        if(r==2)for(unsigned c=0;c<4;++c)box[r*4+c]=-box[r*4+c];
    }
    NativeVisualReplay::MountMultiply(snapshot.head,box,tracking);
    if(!NativeVisualReplay::MountInverse(tracking,inverse))return false;
    const float size[3]={half.x,half.y,half.z};
    for(unsigned r=0;r<3;++r){
        const float v=inverse[r*4]*tip.x+inverse[r*4+1]*tip.y+inverse[r*4+2]*tip.z+inverse[r*4+3];
        if(!std::isfinite(v)||v < -size[r]||v > size[r])return false;
    }
    return true;
}
#endif

static bool UpdateHealingVisualInput(bool grip,bool blocked,bool trigger,int pickup=-2,bool rightHand=false)
{
    enum State{Idle,Carrying,Requested,Completed};
    static State state=Idle;static bool previous=false,armed=false,wasContact=false,triggerReady=false;
    static EquipmentBody::Point grabHand{},strokeHand{},strokeTip{},previousHand{};
    static unsigned countAtGrab=0;static unsigned long long epoch=0;static void* oldPlayer=nullptr;
    static bool previousRight=false;static unsigned oldDevice=~0u,oldRecenter=~0u;
#if !defined(METRO_SHARED_BODY_GRAB)
    rightHand=false;
#endif
    const bool handChanged=rightHand!=previousRight;
    const bool pressed=grip&&(rightHand?(!previous||!previousRight):(!previous&&!previousRight));
    previous=grip;previousRight=rightHand;
    EquipmentSnapshot snapshot{};
    const bool context=InterlockedCompareExchange(&sHealingVisualReady,0,0)&&IsGameplayModeActive()
        &&!VRMenu::IsOpen()&&!VRMenu::GetSettings().gamepadMode&&GetEquipmentSnapshot(snapshot);
    const bool allowed=context&&(rightHand?snapshot.rightValid:snapshot.leftValid);
#if defined(METRO_SHARED_BODY_GRAB)
    const bool stateAllowed=context;
#else
    const bool stateAllowed=allowed;
#endif
    const float* hand=rightHand?snapshot.right:snapshot.left;
    const unsigned device=rightHand?sHealingInputRightIndex:sChargerInputLeftIndex;
    void* player=stateAllowed?InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr):nullptr;
    unsigned bits=0;
    const bool known=stateAllowed&&sGasMaskVisualFrame==G->frame_no&&sGasMaskVisualKnown&&ReadHealingInventory(player,&bits);
    const unsigned count=known?HealingVisual::Count(bits):0;
    if(count&&allowed)QueueTutorial(VRTutorials::Tip::Syringe);
    AcquireSRWLockExclusive(&sHealingVisualLock);
    if(!allowed||!known||!grip||blocked||snapshot.body.epoch!=epoch||player!=oldPlayer||handChanged
        ||(rightHand&&(device!=oldDevice||snapshot.recenter!=oldRecenter))){
        #if defined(METRO_HEALING_TRACE)
        if(state!=Idle){HEAL_TRACE_EVENT(20u+(!known?1u:!grip?2u:blocked?3u:4u),player);HealingTraceEnd();}
#endif
        state=Idle;armed=false;sHealingHeld=-1;sHealingAttachment.Reset();
        InterlockedExchangePointer(&sHealingRequestedPlayer,nullptr);
    }
    epoch=snapshot.body.epoch;oldPlayer=player;oldDevice=device;oldRecenter=snapshot.recenter;
    sHealingHandRight=rightHand;
    if(known&&allowed&&grip&&!blocked){
        if(state==Idle&&pressed&&count&&(rightHand||!IsLeftHandNearWeapon())){
            int slot=pickup==-2?FindHealingPickup(snapshot,count):pickup;float item[12];
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_PHYSICAL_THROWABLES)
            // Outside the face area, the left hand reaches this fallback
            // without ResolveChestPickupContacts. Apply the same arbitration
            // once on acquisition; a retained syringe never changes ownership.
            if(pickup==-2&&!rightHand&&slot>=0&&ThrowableWinsSyringeContact(snapshot,0,slot))slot=-1;
#endif
            bool poseKnown=slot>=0&&unsigned(slot)<count;
#if defined(METRO_SHARED_BODY_GRAB)
            if(poseKnown&&rightHand)poseKnown=HealingFixedRightGrip(snapshot,item);
            else
#endif
            if(poseKnown)poseKnown=HealingFixedGrip(snapshot,item);
            if(poseKnown&&sHealingAttachment.Begin(hand,item,epoch)){
                #if defined(METRO_HEALING_TRACE)
                HealingTraceBegin();HEAL_TRACE_EVENT(1,player);
#endif
                state=Carrying;sHealingHeld=slot;countAtGrab=count;armed=false;wasContact=false;triggerReady=!trigger;
                grabHand={hand[3],hand[7],hand[11]};previousHand=grabHand;
            }
        }
        if((state==Carrying||state==Requested)&&count<countAtGrab){
            HEAL_TRACE_EVENT(16,player);state=Completed;sHealingHeld=-1;sHealingAttachment.Reset();
        }
        if(state==Carrying){
            if(!trigger)triggerReady=true;
            float pose[12];
            bool poseKnown=false;
#if defined(METRO_SHARED_BODY_GRAB)
            if(rightHand)poseKnown=HealingFixedRightGrip(snapshot,pose);
            else
#endif
            poseKnown=HealingFixedGrip(snapshot,pose);
            poseKnown=poseKnown&&sHealingAttachment.Begin(hand,pose,epoch);
            if(poseKnown){
                auto tip=HealingVisual::Tip(pose);
#if defined(METRO_SHARED_BODY_GRAB)
                if(rightHand)tip=HealingVisual::RightTrackingTip(pose,TrackingWorldScale());
#endif
                const auto local=snapshot.body.ToLocal(tip);
                EquipmentBody::Point rightPalm{};bool rightContact=false;
                const bool rightKnown=!rightHand&&HealingRightPalm(snapshot,rightPalm,&tip,&rightContact);
                bool oppositeContact=rightKnown&&rightContact;
#if defined(METRO_SHARED_BODY_GRAB)
                if(rightHand)oppositeContact=HealingLeftContact(snapshot,tip);
#endif
                const bool torso=HealingVisual::InTorso(local);
#if defined(METRO_SHARED_BODY_GRAB)
                if(!torso&&!oppositeContact&&(triggerReady&&trigger)){
                    // Other outfits may never submit the audited palm mesh.
                    // Use the tracked hand and the same completed arm segments
                    // that position worn equipment on the rendered sleeves.
                    const float* other=rightHand?snapshot.left:snapshot.right;
                    const bool otherValid=rightHand?snapshot.leftValid:snapshot.rightValid;
                    if(otherValid){
                        const EquipmentBody::Point gripPoint{other[3],other[7],other[11]};
                        oppositeContact=HealingVisual::DistanceSquared(tip,gripPoint)<=.105f*.105f
                            || HealingArmContact(snapshot,rightHand?0u:1u,tip);
                    }
                }
#endif
                const bool contact=torso||oppositeContact;
                const EquipmentBody::Point handPoint={hand[3],hand[7],hand[11]};
                if(!armed&&!contact&&HealingVisual::DistanceSquared(handPoint,grabHand)>=.12f*.12f){
                    armed=true;strokeHand=handPoint;strokeTip=tip;
                }
                // Explicit trigger confirmation for either target. A trigger held
                // before pickup must be released first; then it may be held during contact.
                if(triggerReady&&trigger&&contact){
                    sHealingRequestedRole=rightHand?1u:0u;
                    InterlockedExchangePointer(&sHealingRequestedPlayer,player);state=Requested;
                }
#if defined(METRO_HEALING_TRACE)
                const float forward=(tip.x-strokeTip.x)*pose[1]+(tip.y-strokeTip.y)*pose[5]+(tip.z-strokeTip.z)*pose[9];
                HealingTraceRow row={};row.event=2;row.state=unsigned(state);row.flags=(armed?1u:0u)|(contact?2u:0u)|(wasContact?4u:0u)|(rightKnown?8u:0u);
                row.count=count;row.slot=sHealingHeld;row.value[1]=forward;
                row.value[2]=sqrtf(HealingVisual::DistanceSquared(handPoint,grabHand));
                row.value[3]=sqrtf(HealingVisual::DistanceSquared(handPoint,previousHand));
                row.value[4]=local.x;row.value[5]=local.y;row.value[6]=local.z;
                const auto rightLocal=snapshot.body.ToLocal(rightPalm);
                row.value[7]=rightLocal.x;row.value[8]=rightLocal.y;row.value[9]=rightLocal.z;
                // Diagnostic 05: routing/provenance replaces the redundant needle-axis fields.
                row.flags|=(sHealingRightReason<<4)|(sHealingRightKnown?256u:0u)|(snapshot.rightValid?512u:0u);
                row.value[10]=float(sHealingRightCalls);row.value[11]=float(snapshot.frame-sHealingRightFrame);
                row.value[12]=snapshot.frame-sHealingRightRouteFrame<=1?float(sHealingRightRoute):-1.f;
                row.value[13]=tip.x;row.value[14]=tip.y;row.value[15]=tip.z;HealingTraceWrite(row,player);
#endif
                previousHand=handPoint;wasContact=contact;
                if(armed&&contact&&!oppositeContact&&state==Carrying){armed=false;}
            }
        }
    }
    sHealingKnown=known;sHealingCount=count;sHealingFrame=G->frame_no;
    const bool consumed=state!=Idle;ReleaseSRWLockExclusive(&sHealingVisualLock);return consumed;
}

#undef HEAL_TRACE_EVENT
