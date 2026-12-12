// Uses the shared current-frame body/controller snapshot. No device polling,
// hierarchy search, native-state guess, or per-frame diagnostic output.
#include "GasMaskDamageRead.inl"
#include "ChestPickupContacts.h"
static void ResolveChestPickupContacts(const EquipmentSnapshot&,void*,ChestPickupContacts&);
static const float kGasMaskAnchor[3]={-.35f,-.70f,0.f};
static volatile LONG sGasMaskVisualReady=0;
static SRWLOCK sGasMaskVisualLock=SRWLOCK_INIT;
static NativeVisualReplay::ControllerAttachment sGasMaskAttachment;
static bool sGasMaskVisualKnown=false,sGasMaskVisualWorn=false,sGasMaskVisualHeld=false;
static bool sGasMaskVisualCracked=false;
static bool sGasMaskHandRight=false;
static unsigned sGasMaskVisualFrame=~0u;
static volatile LONG sGasMaskPhysicalPresentation=0;

bool UsesPhysicalGasMaskPresentation()
{
    return InterlockedCompareExchange(&sGasMaskVisualReady,0,0)
        &&InterlockedCompareExchange(&sGasMaskPhysicalPresentation,0,0);
}

void SetGasMaskVisualReady(bool ready){InterlockedExchange(&sGasMaskVisualReady,ready?1:0);}
bool GetGasMaskVisualTransform(float out[12],bool* grabbed,bool* cracked,bool* selectedRight,bool* stockStowed)
{
    if(stockStowed)*stockStowed=false;
    if(!out||!InterlockedCompareExchange(&sGasMaskVisualReady,0,0))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    NativeVisualReplay::ControllerAttachment attachment;
    AcquireSRWLockShared(&sGasMaskVisualLock);
    const bool visible=IsEquipmentCalibrationActive()||(sGasMaskVisualKnown&&!sGasMaskVisualWorn&&sGasMaskVisualFrame==G->frame_no);
    const bool held=sGasMaskVisualHeld;const bool rightHand=sGasMaskHandRight;attachment=sGasMaskAttachment;
    if(cracked)*cracked=sGasMaskVisualCracked;
    ReleaseSRWLockShared(&sGasMaskVisualLock);
    if(!visible)return false;
    if(grabbed)*grabbed=held;
    if(selectedRight)*selectedRight=rightHand;
    float item[12];
    if(held){if(!(rightHand?snapshot.rightValid:snapshot.leftValid)
        ||!attachment.Pose(rightHand?snapshot.right:snapshot.left,snapshot.body.epoch,item))return false;}
    else if(!EquipmentMount(EquipmentLayout::Mask,snapshot.body,
        {kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item,false,stockStowed))return false;
    return NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),out);
}
static bool MaskWinsFilterContact(const EquipmentSnapshot& snapshot,bool rightHand,float maskDepth);
// A press touches the mask when the hand volume overlaps the mask's visible
// mesh. Both hands use the same volume test; depth reports how far the palm
// centre is inside that mesh box (negative) or outside it (positive).
static bool TouchesVisibleGasMask(const EquipmentSnapshot& snapshot,bool rightHand=false,float* depth=nullptr)
{
    if(depth)*depth=1e30f;
    AcquireSRWLockShared(&sEquipmentGrabLock);const auto settings=sEquipmentGrabSettings;ReleaseSRWLockShared(&sEquipmentGrabLock);
    const auto bounds=EquipmentGrab::ContactBounds(EquipmentLayout::Mask,TrackingWorldScale(),settings);
    const auto touches=[&](const float relative[12],EquipmentBody::Point half){
        if(!EquipmentGrab::VolumeHit(bounds,relative,half))return false;
        if(depth)*depth=EquipmentGrab::PalmDepth(bounds,relative);
        return true;
    };
#if defined(METRO_SHARED_BODY_GRAB)
    if(rightHand){
        float box[12],item[12],inverse[12],relative[12];
        EquipmentBody::Point half;
        if(!SharedRightHandBox(snapshot,box,half))
            return SharedRightBodyContactHit(snapshot,EquipmentLayout::Mask,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]});
        if(!EquipmentMount(EquipmentLayout::Mask,snapshot.body,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item)
            ||!NativeVisualReplay::MountInverse(item,inverse))return false;
        NativeVisualReplay::MountMultiply(inverse,box,relative);
        const float scale=TrackingWorldScale();
        for(float& value:relative)value*=scale;
        return touches(relative,half);
    }
#else
    if(rightHand)return false;
#endif
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return false;
    float controller[12],item[12],mount[12],relative[12];
    if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,TrackingWorldScale(),controller)
        ||!EquipmentMount(EquipmentLayout::Mask,snapshot.body,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item)
        ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),mount))return false;
    // The rendered hand volume against the mask's exact visible bounds, the
    // same test the filter on the backpack uses.
    return ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,contact.eyeOffset,relative,contact.prologue)
        &&touches(relative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
}
static bool UpdateGasMaskVisualInput(bool grip,bool blocked,ChestPickupContacts& chest,
    bool rightHand=false,GasMaskWipe::AvailableHands swipeAllowed={})
{
    enum State{Idle,Held,Removing,PendingOn,PendingOff,Consumed};
    static State state=Idle;static bool previous=false,previousRight=false;static unsigned requested=0;
    static unsigned long long epoch=0;static void* previousPlayer=nullptr;
    static unsigned previousDevice=~0u,previousRecenter=~0u;
    const bool handChanged=rightHand!=previousRight;
#if defined(METRO_SHARED_BODY_GRAB)
    const auto rightPickup=rightHand?SharedBodyRightPickup():SharedBodyGrab::Pickup::None;
    if(rightHand)chest.filter=rightPickup==SharedBodyGrab::Pickup::Filter?1:0;
#endif
    const bool pressed=grip&&(rightHand?(!previous||!previousRight):(!previous&&!previousRight));previous=grip;previousRight=rightHand;
    EquipmentSnapshot snapshot;void* player=nullptr;bool worn=false;unsigned nativeState=0;
    const bool context=IsGameplayModeActive()&&!VRMenu::IsOpen()&&!VRMenu::GetSettings().gamepadMode
        &&InterlockedCompareExchange(&sGasMaskVisualReady,0,0)&&GetEquipmentSnapshot(snapshot);
    const bool allowed=context&&(rightHand?snapshot.rightValid:snapshot.leftValid);
#if defined(METRO_SHARED_BODY_GRAB)
    // Inventory/presentation belongs to the body, not the idle default hand.
    // Releasing a right grab must not erase native mask state when left tracking
    // is unavailable. Acquisition and retained attachment still require tracking.
    const bool stateAllowed=context;
#else
    const bool stateAllowed=allowed;
#endif
    const float* hand=rightHand?snapshot.right:snapshot.left;
    const unsigned device=rightHand?sHealingInputRightIndex:sChargerInputLeftIndex;
    const auto nearHead=[&](){
#if defined(METRO_SHARED_BODY_GRAB)
        if(rightHand)return BodyHandNearHead(snapshot,true,.32f);
#endif
        return IsLeftHandNearHead();
    };
    const auto pulledAway=[&](){
#if defined(METRO_SHARED_BODY_GRAB)
        if(rightHand)return BodyHandNearHead(snapshot,true,.52f);
#endif
        return IsLeftHandPulledAwayFromHead();
    };
    const auto faceAcquisition=[&](){
#if defined(METRO_SHARED_BODY_GRAB)
        if(rightHand)return nearHead()&&!BodyRightNearChest(snapshot);
#endif
        return nearHead()&&!IsLeftHandNearChest()&&!IsLeftHandBesideHead();
    };
    const bool known=stateAllowed&&ResolveMetroPlayer(&player)&&player&&QueryNativeGasMaskWorn(player,&worn,&nativeState);
    const bool cracked=known&&ReadGasMaskCracked(player);
    UpdateGasMaskWipe(snapshot,player,known&&worn?swipeAllowed:GasMaskWipe::AvailableHands{});
    // Keep presentation ownership through native transition states and grip
    // release. Native equip callbacks/protection still run normally.
    InterlockedExchange(&sGasMaskPhysicalPresentation,stateAllowed&&player?1:0);
    InterlockedExchange(&sGasMaskWornStateKnown,known?1:0);
    if(known){InterlockedExchange(&sGasMaskAssumedWorn,worn?1:0);InterlockedExchangePointer(&sGasMaskStatePlayer,player);}
    AcquireSRWLockExclusive(&sGasMaskVisualLock);
    const bool pending=state==PendingOn||state==PendingOff;
    if(!allowed||!player||(!known&&!pending)||snapshot.body.epoch!=epoch||player!=previousPlayer||!grip||blocked
        ||handChanged||(rightHand&&(device!=previousDevice||snapshot.recenter!=previousRecenter))){
        state=Idle;sGasMaskAttachment.Reset();
    }
    epoch=snapshot.body.epoch;previousPlayer=player;previousDevice=device;previousRecenter=snapshot.recenter;
    if(known&&allowed&&grip&&!blocked){
        if(worn&&state==Held)state=Consumed;
        if(state==Idle&&pressed&&(rightHand||!IsLeftHandNearWeapon())){
            float item[12],maskDepth=0.f;
            const bool maskContact=!worn&&(
#if defined(METRO_SHARED_BODY_GRAB)
                rightHand?rightPickup==SharedBodyGrab::Pickup::Mask:
#endif
                TouchesVisibleGasMask(snapshot,false,&maskDepth)&&MaskWinsFilterContact(snapshot,false,maskDepth));
            if(!worn&&maskContact
                &&EquipmentMount(EquipmentLayout::Mask,snapshot.body,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item)
                &&sGasMaskAttachment.Begin(hand,item,epoch))state=Held;
            else if(worn&&faceAcquisition()){
                // A calibrated chest item can overlap the controller-based head
                // sphere. Its measured contact owns this press before removal.
                if(!rightHand)ResolveChestPickupContacts(snapshot,player,chest);
                if(!chest.Any()
#if defined(METRO_SHARED_BODY_GRAB)
                    &&(!rightHand||rightPickup==SharedBodyGrab::Pickup::Face)
#endif
                    )state=Removing;
            }
        }
        if(state==Held&&nearHead()){
            if(InvokeNativeGasMaskPlayerAction("visible mask at face",true)){state=PendingOn;requested=G->frame_no;}
            else state=Consumed;
        }else if(state==Removing&&pulledAway()){
            // The newly removed mask is centred on the grasp, retaining the
            // current controller orientation instead of an unrelated animation.
            if(NativeVisualReplay::BeginRemovedGasMask(sGasMaskAttachment,hand,epoch)
                &&InvokeNativeGasMaskPlayerAction("visible mask removed")){state=PendingOff;requested=G->frame_no;}
            else state=Consumed;
        }else if(state==PendingOn&&worn)state=Consumed;
        else if(state==PendingOff&&!worn)state=Held;
    }
    if((state==PendingOn||state==PendingOff)&&G->frame_no-requested>180)state=Consumed;
    sGasMaskVisualKnown=known;sGasMaskVisualWorn=worn;sGasMaskVisualFrame=G->frame_no;
    sGasMaskVisualCracked=cracked;
    sGasMaskVisualHeld=state==Held||state==PendingOn||state==PendingOff;
    sGasMaskHandRight=rightHand;
    const bool consumed=state!=Idle;
    ReleaseSRWLockExclusive(&sGasMaskVisualLock);
    return consumed;
}
