#include "PhysicalThrowables.h"
#include "BodyThrowableGrab.h"
struct ThrowableHoldingState {
    int hand=-1,item=-1;
    unsigned frame=~0u,recenter=0;
    unsigned long long epoch=0;
    bool prepared=false;
};
static SRWLOCK sThrowableHoldingLock=SRWLOCK_INIT;
static ThrowableHoldingState sThrowableHolding;
static volatile LONG sThrowableHeldHand=-1;
static volatile LONG sThrowableProfilesReady[2]={};
static volatile LONG sThrowableNativePending=0;
static PhysicalThrowables::Interaction sHeadAimedThrowInteraction;
#if defined(METRO_IK_DIAGNOSTICS)
static volatile unsigned sThrowableCancelTrace[14]={};
#endif
static bool HeadAimedNativeReleaseEnabled(){return true;}
static bool ThrowableOwnsHand(unsigned hand){return InterlockedCompareExchange(&sThrowableHeldHand,0,0)==LONG(hand)||MeleeOwnsHand(hand);}
void SetThrowableHandProfilesReady(bool left,unsigned mask){InterlockedExchange(&sThrowableProfilesReady[left?0:1],LONG(mask&15));}
static ThrowableHoldingState ReadThrowableHolding(){
    AcquireSRWLockShared(&sThrowableHoldingLock);const auto state=sThrowableHolding;
    ReleaseSRWLockShared(&sThrowableHoldingLock);return state;
}
static int ThrowableReservedItem(){
    // Stock is native. A submitted release stops reserving after the native
    // consume acknowledgement, so the counter never subtracts the same item twice.
    if(InterlockedCompareExchange(&sThrowableNativePending,0,0)
        &&InterlockedCompareExchange(&sPhysicalNativeConsumed,0,0))return -1;
    const auto state=ReadThrowableHolding();return state.hand>=0?state.item:-1;
}
bool GetThrowableHoldingProfile(bool left,unsigned* item){
    if(item&&GetMeleeHoldingProfile(left)){*item=0;return true;}
    if(!item||InterlockedCompareExchange(&sThrowableNativePending,0,0))return false;const auto state=ReadThrowableHolding();
    if(state.hand!=(left?0:1)||state.item<0||G->frame_no-state.frame>1)return false;
    *item=unsigned(state.item);return true;
}
bool GetThrowableHeldPose(float submitted[12],unsigned* item,bool* prepared){
    if(prepared)*prepared=false;
    if(!submitted||!item||InterlockedCompareExchange(&sThrowableNativePending,0,0))return false;const auto state=ReadThrowableHolding();
    if(state.hand<0||state.item<0||G->frame_no-state.frame>1||VRMenu::IsOpen()
        ||IsPauseMenuExpected()||IsEquipmentCalibrationActive()||!IsGameplayModeActive())return false;
    PhysicalThrowables::HandFrame hand;
    if(!GetPhysicalThrowableHand(state.hand!=0,&hand)||hand.epoch!=state.epoch||hand.recenter!=state.recenter)return false;
    float native[16],physical[3];
    if(!hand.ItemFromReference(BodyThrowableHeldGeometry::ReferenceFromItem(unsigned(state.hand),unsigned(state.item)),submitted,native,physical))return false;
    *item=unsigned(state.item);if(prepared)*prepared=state.prepared;return true;
}
#include "NativeThrowableFuse.inl"
#include "LighterFuseIgnition.inl"
static int FindThrowablePickupUncached(const EquipmentSnapshot& snapshot,unsigned hand,const BodyThrowableDisplay::Stock& stock,float* distance){
    using namespace NativeVisualReplay;
    const float scale=TrackingWorldScale();if(!std::isfinite(scale)||scale<=0)return -1;
    float box[12],controller[12];EquipmentBody::Point half{};HandContactDescriptor left;
    if(hand){if(!SharedRightHandBox(snapshot,box,half))return -1;}
    else{
        AcquireSRWLockShared(&sRenderedContactLock);left=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
        if(!left.valid||left.prologue||snapshot.frame-left.frame>1||left.epoch!=snapshot.body.epoch
            ||left.recenter!=snapshot.recenter||left.device!=sChargerInputLeftIndex
            ||!TrackingItemToHead(snapshot.head,snapshot.left,scale,controller))return -1;
        half=ChargerHandleGrab::ContactHalfSize();
    }
    const unsigned ready=unsigned(InterlockedCompareExchange(&sThrowableProfilesReady[hand],0,0));
    int best=-1;float nearest=1e9f;
    for(unsigned i=0;i<4;++i){
        if(!(ready&(1u<<i))||!(stock.known&(1u<<i))||!stock.counts[i])continue;
        float item[12],relative[12];
        if(!EquipmentMount(EquipmentLayout::Knife+i,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::Knife+i),item))continue;
        if(hand){float inverse[12];if(!MountInverse(item,inverse))continue;
            MountMultiply(inverse,box,relative);for(float& value:relative)value*=scale;}
        else{float mount[12];if(!TrackingItemToHead(snapshot.head,item,scale,mount)
            ||!ChargerHandleGrab::ContactInHandle(controller,left.controllerFromModel,mount,G->vrEyeOffsetView[0],relative))continue;}
        if(!EquipmentGrabHit(EquipmentLayout::Knife+i,relative,half))continue;
        // Native grenade meshes have different authored origins. Rank actual
        // contacted bodies rather than unrelated mount translations.
        const float d=BodyThrowableGrab::CentreDistanceSquared(i,relative);
        if(d<nearest){nearest=d;best=int(i);}
    }
    if(distance)*distance=nearest;
    return best;
}
static int FindThrowablePickup(const EquipmentSnapshot& snapshot,unsigned hand,const BodyThrowableDisplay::Stock& stock,float* distance=nullptr){
    if(hand>1)return -1;
    // Syringe arbitration and acquisition reuse the same completed snapshot.
    // Input-thread-only cache; never perform the same item/contact SAT twice.
    struct ContactCache {unsigned frame=~0u,recenter=0,profiles=0;unsigned long long epoch=0;
        BodyThrowableDisplay::Stock stock;int item=-1;float distance=1e9f;};
    static ContactCache cached[2];auto& c=cached[hand];
    const unsigned profiles=unsigned(InterlockedCompareExchange(&sThrowableProfilesReady[hand],0,0));
    if(c.frame!=snapshot.frame||c.epoch!=snapshot.body.epoch||c.recenter!=snapshot.recenter
        ||c.profiles!=profiles||c.stock.known!=stock.known||memcmp(c.stock.counts,stock.counts,sizeof(stock.counts))){
        c.frame=snapshot.frame;c.epoch=snapshot.body.epoch;c.recenter=snapshot.recenter;c.profiles=profiles;c.stock=stock;
        c.distance=1e9f;c.item=FindThrowablePickupUncached(snapshot,hand,stock,&c.distance);
    }
    if(distance)*distance=c.distance;return c.item;
}
// Resolve only syringe/throwable ambiguity. Existing mask/filter/charger/lighter
// routing and retained presses keep their established ownership.
static int AvailableBodyThrowablePickup(const EquipmentSnapshot& snapshot,unsigned hand,float* distance){
    if(hand>1||IsEquipmentCalibrationActive()||VRMenu::IsOpen()
        ||IsPauseMenuExpected()||!IsGameplayModeActive()||IsJournalPresented()
        ||VRMenu::GetSettings().gamepadMode||VRMenu::GetSettings().leftHandedMode
        ||ScriptedHandPerformanceActive()||IsChargerVisualActive()
        ||!InterlockedCompareExchange(&sThrowableVisualReady,0,0)
        ||(hand&&!IsNativePrimaryEmptyForFreeHand()))return -1;
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    // Arbitration runs before UpdateGasMaskVisualInput publishes this input
    // frame. Accept its immediately preceding resolved body state here; stock
    // is still read/validated for the current snapshot and player. Acquisition
    // below runs after that publication and retains the exact-frame gate.
    if(!player||!sGasMaskVisualKnown||snapshot.frame-sGasMaskVisualFrame>1)return -1;
    PhysicalThrowables::HandFrame frame;
    if(!GetPhysicalThrowableHand(hand!=0,&frame)||!frame.referenceValid)return -1;
    const auto stock=ThrowableStockForFrame(snapshot.frame,player);
    float throwableDistance=1e9f,meleeDistance=1e9f;
    const int throwable=FindThrowablePickup(snapshot,hand,stock,&throwableDistance);
    const int melee=AvailableMeleePickup(snapshot,hand,&meleeDistance);
    if(melee>=0&&(throwable<0||meleeDistance<throwableDistance)){if(distance)*distance=meleeDistance;return 4;}
    if(distance)*distance=throwableDistance;return throwable;
}
static bool ThrowableWinsSyringeContact(const EquipmentSnapshot& snapshot,unsigned hand,int syringe){
    if(syringe<0)return false;
    float throwableDistance;
    if(AvailableBodyThrowablePickup(snapshot,hand,&throwableDistance)<0)return false;
    float item[12],relative[12];EquipmentBody::Point half;const float scale=TrackingWorldScale();
    if(!EquipmentMount(EquipmentLayout::Syringes,snapshot.body,HealingVisual::Anchor(unsigned(syringe)),item))return false;
    if(hand){float inverse[12],box[12];
        if(!SharedRightHandBox(snapshot,box,half)||!NativeVisualReplay::MountInverse(item,inverse))return false;
        NativeVisualReplay::MountMultiply(inverse,box,relative);for(float& v:relative)v*=scale;
    }else{HandContactDescriptor contact;
        AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
        float controller[12],mount[12];
        if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller)
            ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,mount)
            ||!ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,G->vrEyeOffsetView[0],relative,contact.prologue))return false;
    }
    const float syringeDistance=relative[3]*relative[3]+relative[7]*relative[7]+relative[11]*relative[11];
    return throwableDistance<syringeDistance;
}
static void UpdateThrowableBodyInput(bool leftGrip,bool rightGrip,bool leftBusy,bool rightBusy,bool haveLeft,bool haveRight,
    bool leftTrigger=false,bool rightTrigger=false){
    using namespace PhysicalThrowables;
    PhysicalNativeResult receipt;
    if(TakePhysicalNativeResult(&receipt))
        sHeadAimedThrowInteraction.Acknowledge(receipt.request,receipt.launched?Acknowledgement::Launched:Acknowledgement::Rejected);
    Context c;EquipmentSnapshot snapshot;
    const bool have=GetEquipmentSnapshot(snapshot);
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    c.enabled=have&&player&&sGasMaskVisualKnown&&sGasMaskVisualFrame==snapshot.frame
        &&InterlockedCompareExchange(&sThrowableVisualReady,0,0)&&IsGameplayModeActive()
        &&!VRMenu::GetSettings().gamepadMode&&!VRMenu::GetSettings().leftHandedMode
        &&!VRMenu::IsOpen()&&!IsPauseMenuExpected()&&!IsJournalPresented()
        &&!IsEquipmentCalibrationActive()&&!ScriptedHandPerformanceActive()&&!IsChargerVisualActive();
    c.player=(std::uint64_t)(uintptr_t)player;c.epoch=have?snapshot.body.epoch:0;
    c.recenter=have?snapshot.recenter:0;c.devices[0]=sChargerInputLeftIndex;c.devices[1]=sHealingInputRightIndex;
    c.hands[0].grip=leftGrip;c.hands[1].grip=rightGrip;
    c.hands[0].trigger=leftTrigger;c.hands[1].trigger=rightTrigger;
    const bool busy[2]={leftBusy,rightBusy};
    const bool haveInput[2]={haveLeft,haveRight};
    BodyThrowableDisplay::Stock stock;if(c.enabled)stock=ThrowableStockForFrame(snapshot.frame,player);
    c.known=stock.known;memcpy(c.counts,stock.counts,sizeof(c.counts));
    PhysicalNativeRequest releaseRequest;
    PhysicalThrowables::HandFrame fuseHand;bool haveFuseHand=false;
    for(unsigned h=0;h<2;++h){
        auto& hand=c.hands[h];PhysicalThrowables::HandFrame frame;
        hand.valid=c.enabled&&haveInput[h]&&GetPhysicalThrowableHand(h!=0,&frame)&&frame.referenceValid;
        if(hand.valid&&sHeadAimedThrowInteraction.Owner()==int(h)){fuseHand=frame;haveFuseHand=true;}
        hand.free=hand.valid&&!busy[h]&&(!h||IsNativePrimaryEmptyForFreeHand());
        if(hand.free&&!hand.grip&&sHeadAimedThrowInteraction.Owner()==int(h)
            &&InterlockedCompareExchange(&sPhysicalNativeReady,0,0)){
            // Freeze head rotation only at release, from the same completed
            // camera generation used to qualify this hand. No motion estimator,
            // strength tuning, extra pose/device query or physics query.
            hand.motionValid=HeadAimedThrowables::HeadFrame(frame.worldFromHeadRotation,releaseRequest.pose);
            if(hand.motionValid){
                for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col)hand.itemPose[r*4+col]=releaseRequest.pose[col*4+r];
                releaseRequest.frame={frame.frame,frame.recenter,frame.device,h,frame.epoch,frame.generation};
            }
        }
        // Reuse actual contact only for acquisition or returning a held item.
        // Idle hands perform no item transforms or SAT tests.
        if(hand.free&&(sHeadAimedThrowInteraction.WantsPickup(h,hand.grip)
            ||(sHeadAimedThrowInteraction.Owner()==int(h)&&!hand.grip)))hand.contact=FindThrowablePickup(snapshot,h,stock);
    }
    if(LighterTouchesHeldFuse(c,haveFuseHand?&fuseHand:nullptr,have?snapshot.frame:G->frame_no))
        c.hands[1].ignition=true;
    const auto event=sHeadAimedThrowInteraction.Update(c);
#if defined(METRO_IK_DIAGNOSTICS)
    if(event.action==Action::Cancel){
        const unsigned trace[14]={snapshot.frame,unsigned(event.action),unsigned(c.enabled),
            unsigned(c.hands[0].valid),unsigned(c.hands[0].free),unsigned(c.hands[0].grip),
            unsigned(c.hands[1].valid),unsigned(c.hands[1].free),unsigned(c.hands[1].grip),
            unsigned(c.epoch),unsigned(c.epoch>>32),sGasMaskVisualFrame,unsigned(sGasMaskVisualKnown),event.hand};
        for(unsigned i=0;i<14;++i)sThrowableCancelTrace[i]=trace[i];
    }
#endif
    if(event.action==Action::Release){
        Release release;
        if(sHeadAimedThrowInteraction.GetRelease(release)){
            releaseRequest.request=release.request;releaseRequest.player=player;releaseRequest.item=release.item;
            if(!QueueHeadAimedNativeRelease(&releaseRequest))
                sHeadAimedThrowInteraction.Acknowledge(release.request,Acknowledgement::Rejected);
        }
    }
    InterlockedExchange(&sThrowableNativePending,sHeadAimedThrowInteraction.Pending()?1:0);
    ThrowableHoldingState next;next.hand=sHeadAimedThrowInteraction.Owner();next.item=sHeadAimedThrowInteraction.HeldItem();
    next.frame=have?snapshot.frame:G->frame_no;next.epoch=c.epoch;next.recenter=c.recenter;
    next.prepared=next.item>0&&!sHeadAimedThrowInteraction.Pending()&&sHeadAimedThrowInteraction.Armed();
    AcquireSRWLockExclusive(&sThrowableHoldingLock);sThrowableHolding=next;ReleaseSRWLockExclusive(&sThrowableHoldingLock);
    InterlockedExchange(&sThrowableHeldHand,next.hand);
    NativeThrowableFuse::Tick(next,player,haveFuseHand?&fuseHand:nullptr);
    if((event.action==Action::Acquire||event.action==Action::Arm)&&sVRSystem&&event.hand<2&&c.devices[event.hand]<vr::k_unMaxTrackedDeviceCount)
        sVRSystem->TriggerHapticPulse(c.devices[event.hand],0,1000);
}
