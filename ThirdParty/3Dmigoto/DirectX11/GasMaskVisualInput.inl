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
static unsigned sGasMaskVisualFrame=~0u;
static volatile LONG sGasMaskPhysicalPresentation=0;

bool UsesPhysicalGasMaskPresentation()
{
    return InterlockedCompareExchange(&sGasMaskVisualReady,0,0)
        &&InterlockedCompareExchange(&sGasMaskPhysicalPresentation,0,0);
}

void SetGasMaskVisualReady(bool ready){InterlockedExchange(&sGasMaskVisualReady,ready?1:0);}
bool GetGasMaskVisualTransform(float out[12],bool* grabbed,bool* cracked)
{
    if(!out||!InterlockedCompareExchange(&sGasMaskVisualReady,0,0))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    NativeVisualReplay::ControllerAttachment attachment;
    AcquireSRWLockShared(&sGasMaskVisualLock);
    const bool visible=IsEquipmentCalibrationActive()||(sGasMaskVisualKnown&&!sGasMaskVisualWorn&&sGasMaskVisualFrame==G->frame_no);
    const bool held=sGasMaskVisualHeld;attachment=sGasMaskAttachment;
    if(cracked)*cracked=sGasMaskVisualCracked;
    ReleaseSRWLockShared(&sGasMaskVisualLock);
    if(!visible)return false;
    if(grabbed)*grabbed=held;
    float item[12];
    if(held){if(!snapshot.leftValid||!attachment.Pose(snapshot.left,snapshot.body.epoch,item))return false;}
    else if(!EquipmentMount(EquipmentLayout::Mask,snapshot.body,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item))return false;
    return NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),out);
}
static bool TouchesVisibleGasMask(const EquipmentSnapshot& snapshot)
{
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return false;
    float controller[12],item[12],mount[12],relative[12];
    if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,TrackingWorldScale(),controller)
        ||!EquipmentMount(EquipmentLayout::Mask,snapshot.body,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item)
        ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),mount))return false;
    // Exact selected body's half extents (packed native units * 3/8192),
    // plus 2.5 cm palm-contact tolerance. Same centre as the rendered model.
    return ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,G->vrEyeOffsetView[0],relative,contact.prologue)
        &&EquipmentGrabHit(EquipmentLayout::Mask,relative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
}
static bool UpdateGasMaskVisualInput(bool grip,bool blocked,ChestPickupContacts& chest)
{
    enum State{Idle,Held,Removing,PendingOn,PendingOff,Consumed};
    static State state=Idle;static bool previous=false;static unsigned requested=0;
    static unsigned long long epoch=0;static void* previousPlayer=nullptr;
    const bool pressed=grip&&!previous;previous=grip;
    EquipmentSnapshot snapshot;void* player=nullptr;bool worn=false;unsigned nativeState=0;
    const bool allowed=IsGameplayModeActive()&&!VRMenu::IsOpen()&&!VRMenu::GetSettings().gamepadMode
        &&InterlockedCompareExchange(&sGasMaskVisualReady,0,0)&&GetEquipmentSnapshot(snapshot)&&snapshot.leftValid;
    const bool known=allowed&&ResolveMetroPlayer(&player)&&player&&QueryNativeGasMaskWorn(player,&worn,&nativeState);
    const bool cracked=known&&ReadGasMaskCracked(player);
    // Keep presentation ownership through native transition states and grip
    // release. Native equip callbacks/protection still run normally.
    InterlockedExchange(&sGasMaskPhysicalPresentation,allowed&&player?1:0);
    InterlockedExchange(&sGasMaskWornStateKnown,known?1:0);
    if(known){InterlockedExchange(&sGasMaskAssumedWorn,worn?1:0);InterlockedExchangePointer(&sGasMaskStatePlayer,player);}
    AcquireSRWLockExclusive(&sGasMaskVisualLock);
    const bool pending=state==PendingOn||state==PendingOff;
    if(!allowed||!player||(!known&&!pending)||snapshot.body.epoch!=epoch||player!=previousPlayer||!grip||blocked){
        state=Idle;sGasMaskAttachment.Reset();
    }
    epoch=snapshot.body.epoch;previousPlayer=player;
    if(known&&grip&&!blocked){
        if(worn&&state==Held)state=Consumed;
        if(state==Idle&&pressed&&!IsLeftHandNearWeapon()){
            float item[12];
            if(!worn&&TouchesVisibleGasMask(snapshot)
                &&EquipmentMount(EquipmentLayout::Mask,snapshot.body,{kGasMaskAnchor[0],kGasMaskAnchor[1],kGasMaskAnchor[2]},item)
                &&sGasMaskAttachment.Begin(snapshot.left,item,epoch))state=Held;
            else if(worn&&IsLeftHandNearHead()&&!IsLeftHandNearChest()&&!IsLeftHandBesideHead()){
                // A calibrated chest item can overlap the controller-based head
                // sphere. Its measured contact owns this press before removal.
                ResolveChestPickupContacts(snapshot,player,chest);
                if(!chest.Any())state=Removing;
            }
        }
        if(state==Held&&IsLeftHandNearHead()){
            if(InvokeNativeGasMaskPlayerAction("visible mask at face")){state=PendingOn;requested=G->frame_no;}
            else state=Consumed;
        }else if(state==Removing&&IsLeftHandPulledAwayFromHead()){
            // The newly removed mask is centred on the grasp, retaining the
            // current controller orientation instead of an unrelated animation.
            if(NativeVisualReplay::BeginRemovedGasMask(sGasMaskAttachment,snapshot.left,epoch)
                &&InvokeNativeGasMaskPlayerAction("visible mask removed")){state=PendingOff;requested=G->frame_no;}
            else state=Consumed;
        }else if(state==PendingOn&&worn)state=Consumed;
        else if(state==PendingOff&&!worn)state=Held;
    }
    if((state==PendingOn||state==PendingOff)&&G->frame_no-requested>180)state=Consumed;
    sGasMaskVisualKnown=known;sGasMaskVisualWorn=worn;sGasMaskVisualFrame=G->frame_no;
    sGasMaskVisualCracked=cracked;
    sGasMaskVisualHeld=state==Held||state==PendingOn||state==PendingOff;
    const bool consumed=state!=Idle;
    ReleaseSRWLockExclusive(&sGasMaskVisualLock);
    return consumed;
}
