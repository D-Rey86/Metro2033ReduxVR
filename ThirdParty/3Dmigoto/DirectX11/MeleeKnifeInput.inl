#include "MeleeKnifeInteraction.h"
static volatile LONG sMeleeVisualReady=0,sMeleeHeldHand=-1;
static SRWLOCK sMeleeHoldingLock=SRWLOCK_INIT;
struct MeleeHoldingState {int hand=-1;unsigned frame=~0u;MeleeKnife::Identity identity;bool reverse=false;};
static MeleeHoldingState sMeleeHolding;
static MeleeKnife::Holding sMeleeInteraction;
static MeleeKnife::GripFlip sMeleeGripFlip;
static bool NativeMeleeAvailable(void* player);
static void CancelPhysicalMelee();
static bool SubmitPhysicalMelee(void* player,const PhysicalThrowables::HandFrame& hand,const EquipmentSnapshot& snapshot);
static bool MeleeOwnsHand(unsigned hand){return InterlockedCompareExchange(&sMeleeHeldHand,0,0)==LONG(hand);}
void SetMeleeKnifeVisualReady(bool ready){InterlockedExchange(&sMeleeVisualReady,ready?1:0);}
static MeleeHoldingState ReadMeleeHolding(){
    AcquireSRWLockShared(&sMeleeHoldingLock);const auto result=sMeleeHolding;
    ReleaseSRWLockShared(&sMeleeHoldingLock);return result;
}
bool GetMeleeHoldingProfile(bool left,bool* reverse){
    const auto state=ReadMeleeHolding();const bool held=state.hand==(left?0:1)&&G->frame_no-state.frame<=1;
    if(reverse)*reverse=held&&state.reverse;return held;
}
static bool MeleeHandPose(unsigned h,bool reverse,PhysicalThrowables::HandFrame& hand,float submitted[12],float native[16],float physical[3]){
    float grip[12];MeleeKnifeGeometry::ReferenceFromItem(h,grip,reverse);
    return GetPhysicalThrowableHand(h!=0,&hand)&&hand.referenceValid
        &&hand.ItemFromReference(grip,submitted,native,physical);
}
static int FindMeleePickupUncached(const EquipmentSnapshot& snapshot,unsigned h,float* distance){
    if(h>1||!InterlockedCompareExchange(&sMeleeVisualReady,0,0))return -1;
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    if(!NativeMeleeAvailable(player))return -1;
    const unsigned profiles=unsigned(InterlockedCompareExchange(&sThrowableProfilesReady[h],0,0));
    if(!(profiles&1u))return -1;
    const float scale=TrackingWorldScale();float item[12],relative[12];EquipmentBody::Point half;
    if(!std::isfinite(scale)||scale<=0||!EquipmentMount(EquipmentLayout::MeleeKnife,snapshot.body,
        EquipmentLayout::Anchor(EquipmentLayout::MeleeKnife),item))return -1;
    if(h){float box[12],inverse[12];if(!SharedRightHandBox(snapshot,box,half)||!NativeVisualReplay::MountInverse(item,inverse))return -1;
        NativeVisualReplay::MountMultiply(inverse,box,relative);for(float& v:relative)v*=scale;
    }else{HandContactDescriptor contact;AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
        float controller[12],mount[12];
        if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch||contact.recenter!=snapshot.recenter
            ||contact.device!=sChargerInputLeftIndex||!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller)
            ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,mount)
            ||!ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,G->vrEyeOffsetView[0],relative,contact.prologue))return -1;
        half=ChargerHandleGrab::ContactHalfSize(contact.prologue);
    }
    if(!EquipmentGrabHit(EquipmentLayout::MeleeKnife,relative,half))return -1;
    if(distance){const auto b=EquipmentGrab::Base(EquipmentLayout::MeleeKnife,scale);*distance=0;
        for(unsigned r=0;r<3;++r){const float d=relative[r*4+3]-(b.low[r]+b.high[r])*.5f;*distance+=d*d;}}
    return EquipmentLayout::MeleeKnife;
}
static int AvailableMeleePickup(const EquipmentSnapshot& snapshot,unsigned h,float* distance){
    if(h>1||InterlockedCompareExchange(&sMeleeHeldHand,0,0)>=0)return -1;
    struct Cached {unsigned frame=~0u,recenter=0,revision=~0u,profiles=0;unsigned long long epoch=0;int item=-1;float distance=1e9f;};
    static Cached cached[2];auto& c=cached[h];const unsigned revision=EquipmentMountRevision();
    const unsigned profiles=unsigned(InterlockedCompareExchange(&sThrowableProfilesReady[h],0,0));
    if(c.frame!=snapshot.frame||c.epoch!=snapshot.body.epoch||c.recenter!=snapshot.recenter||c.revision!=revision||c.profiles!=profiles){
        c.frame=snapshot.frame;c.epoch=snapshot.body.epoch;c.recenter=snapshot.recenter;c.revision=revision;c.profiles=profiles;
        c.distance=1e9f;c.item=FindMeleePickupUncached(snapshot,h,&c.distance);
    }
    if(distance)*distance=c.distance;return c.item;
}
static void UpdateMeleeBodyInput(const bool grip[2],const bool busy[2],const bool haveInput[2],float rightTrigger=0){
    EquipmentSnapshot snapshot{};const bool have=GetEquipmentSnapshot(snapshot);
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    const bool enabled=have&&player&&sGasMaskVisualKnown&&snapshot.frame==sGasMaskVisualFrame
        &&InterlockedCompareExchange(&sMeleeVisualReady,0,0)&&IsGameplayModeActive()
        &&!VRMenu::IsOpen()&&!IsPauseMenuExpected()&&!IsJournalPresented()&&!IsEquipmentCalibrationActive()
        &&!VRMenu::GetSettings().gamepadMode
        &&!ScriptedHandPerformanceActive()&&!IsChargerVisualActive();
    MeleeKnife::Identity identity;identity.player=(std::uint64_t)(uintptr_t)player;
    identity.epoch=have?snapshot.body.epoch:0;identity.recenter=have?snapshot.recenter:0;
    identity.devices[0]=sChargerInputLeftIndex;identity.devices[1]=sHealingInputRightIndex;
    identity.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    bool usable[2]={},contact[2]={};PhysicalThrowables::HandFrame frames[2];
    for(unsigned h=0;h<2;++h){
        const bool pickup=sMeleeInteraction.WantsPickup(h,grip[h]);
        usable[h]=enabled&&haveInput[h]&&!busy[h]&&(!h||IsNativePrimaryEmptyForFreeHand());
        if(usable[h]&&(pickup||sMeleeInteraction.Owner()==int(h)))
            usable[h]=GetPhysicalThrowableHand(h!=0,frames+h)&&frames[h].referenceValid;
        // Share the nearest-item decision with syringe/throwable arbitration.
        // A regular knife must not steal an overlapping grenade or knife pouch.
        if(usable[h]&&pickup)contact[h]=AvailableBodyThrowablePickup(snapshot,h,nullptr)==4;
    }
    const int old=sMeleeInteraction.Owner();sMeleeInteraction.Update(enabled,identity,grip,usable,contact);
    MeleeHoldingState state;state.hand=sMeleeInteraction.Owner();state.frame=have?snapshot.frame:G->frame_no;state.identity=identity;
    const bool flipped=sMeleeGripFlip.Update(state.hand,haveInput[1]&&enabled,rightTrigger);
    state.reverse=sMeleeGripFlip.Reverse();
    AcquireSRWLockExclusive(&sMeleeHoldingLock);sMeleeHolding=state;ReleaseSRWLockExclusive(&sMeleeHoldingLock);
    InterlockedExchange(&sMeleeHeldHand,state.hand);
    // The blade changes ends without a physical swing. Discard old contact,
    // pending impacts and gesture history before using the new blade pose.
    if(flipped)CancelPhysicalMelee();
    if(old<0&&state.hand>=0&&sVRSystem&&identity.devices[state.hand]<vr::k_unMaxTrackedDeviceCount)
        sVRSystem->TriggerHapticPulse(identity.devices[state.hand],0,1000);
    if(flipped&&sVRSystem&&identity.devices[state.hand]<vr::k_unMaxTrackedDeviceCount)
        sVRSystem->TriggerHapticPulse(identity.devices[state.hand],0,700);
    if(state.hand>=0)SubmitPhysicalMelee(player,frames[state.hand],snapshot);else if(old>=0)CancelPhysicalMelee();
}
bool GetMeleeKnifePoses(float stored[12],float held[12],bool* holding){
    if(!stored||!held||!holding||!InterlockedCompareExchange(&sMeleeVisualReady,0,0)||!IsGameplayModeActive()
        ||VRMenu::IsOpen()||IsPauseMenuExpected()||IsNativeMainMenuActive()||IsJournalPresented())return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!sGasMaskVisualKnown||snapshot.frame!=sGasMaskVisualFrame)return false;
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);if(!NativeMeleeAvailable(player))return false;
    const auto state=ReadMeleeHolding();*holding=state.hand>=0&&snapshot.frame-state.frame<=1;
    if(*holding){PhysicalThrowables::HandFrame hand;float native[16],physical[3];
        return state.identity.player==(std::uint64_t)(uintptr_t)player&&MeleeHandPose(unsigned(state.hand),state.reverse,hand,held,native,physical)
            &&hand.epoch==state.identity.epoch&&hand.recenter==state.identity.recenter;
    }
    float item[12];return EquipmentMount(EquipmentLayout::MeleeKnife,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::MeleeKnife),item,true)
        &&NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),stored);
}
