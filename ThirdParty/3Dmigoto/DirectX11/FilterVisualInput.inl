// Included inside VRPose after the existing filter gesture. Uses the same
// shared pose/contact snapshot as charger and mask; no new device queries.
#include "FilterTimeRead.inl"
static const float kFilterAnchor[3]={-.15f,-.25f,.10f};
static volatile LONG sFilterVisualReady=0;
static SRWLOCK sFilterVisualLock=SRWLOCK_INIT;
static NativeVisualReplay::ControllerAttachment sFilterAttachment;
static bool sFilterVisualKnown=false,sFilterVisualHeld=false,sFilterVisualHidden=false;
static bool sFilterHandRight=false;
static unsigned sFilterVisualFrame=~0u;
static int sFilterInventorySeconds=-1;
int GetFilterInventorySeconds(){
    AcquireSRWLockShared(&sFilterVisualLock);
    const int seconds=sFilterVisualKnown&&sFilterVisualFrame==G->frame_no?sFilterInventorySeconds:-1;
    ReleaseSRWLockShared(&sFilterVisualLock);return seconds;
}
void SetFilterVisualReady(bool ready){InterlockedExchange(&sFilterVisualReady,ready?1:0);}
bool GetFilterVisualTransform(float out[12],bool* grabbed,bool* selectedRight)
{
    if(!out||!InterlockedCompareExchange(&sFilterVisualReady,0,0))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    AcquireSRWLockShared(&sFilterVisualLock);
    const bool visible=IsEquipmentCalibrationActive()||(sFilterVisualKnown&&!sFilterVisualHidden&&sFilterVisualFrame==G->frame_no);
    const bool held=sFilterVisualHeld;
    const bool rightHand=sFilterHandRight;
    const NativeVisualReplay::ControllerAttachment attachment=sFilterAttachment;
    ReleaseSRWLockShared(&sFilterVisualLock);
    if(!visible)return false;
    if(grabbed)*grabbed=held;
    if(selectedRight)*selectedRight=rightHand;
    float item[12];
    if(held){if(!(rightHand?snapshot.rightValid:snapshot.leftValid)
        ||!attachment.Pose(rightHand?snapshot.right:snapshot.left,snapshot.body.epoch,item))return false;}
    else if(!EquipmentMount(EquipmentLayout::Filter,snapshot.body,{kFilterAnchor[0],kFilterAnchor[1],kFilterAnchor[2]},item))return false;
    return NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),out);
}
static bool TouchesVisibleFilter(const EquipmentSnapshot& snapshot,bool rightHand=false)
{
#if defined(METRO_SHARED_BODY_GRAB)
    if(rightHand)return SharedRightBodyContactHit(snapshot,EquipmentLayout::Filter,{kFilterAnchor[0],kFilterAnchor[1],kFilterAnchor[2]});
#else
    if(rightHand)return false;
#endif
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    if(!contact.valid||snapshot.frame-contact.frame>1||contact.epoch!=snapshot.body.epoch
        ||contact.recenter!=snapshot.recenter||contact.device!=sChargerInputLeftIndex)return false;
    float controller[12],item[12],mount[12],relative[12];
    if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,TrackingWorldScale(),controller)
        ||!EquipmentMount(EquipmentLayout::Filter,snapshot.body,{kFilterAnchor[0],kFilterAnchor[1],kFilterAnchor[2]},item)
        ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),mount))return false;
    // Aggregate original submesh bounds * native VS scale 3/8192, plus palm tolerance.
    return ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,contact.eyeOffset,relative,contact.prologue)
        &&EquipmentGrabHit(EquipmentLayout::Filter,relative,ChargerHandleGrab::ContactHalfSize(contact.prologue));
}
static bool UpdateFilterVisualInput(bool grip,bool blocked,int pickup=-1,bool rightHand=false)
{
    enum State{Idle,Carrying,Twisting,Completed};
    static State state=Idle;static bool previous=false,previousRight=false,reachedMouth=false;
    static float startRotation[9]={},previousRotation[9]={},grabY=0;
    static unsigned long long epoch=0;static void* previousPlayer=nullptr;
    static unsigned recenter=0,device=~0u;
    const bool handChanged=rightHand!=previousRight;
    const bool pressed=grip&&(rightHand?(!previous||!previousRight):(!previous&&!previousRight));previous=grip;previousRight=rightHand;
    if(!InterlockedCompareExchange(&sFilterVisualReady,0,0))
        return blocked||rightHand?false:UpdateNativeFilterGesture(grip);
    EquipmentSnapshot snapshot;
    const bool context=IsGameplayModeActive()&&!VRMenu::IsOpen()&&!VRMenu::GetSettings().gamepadMode
        &&GetEquipmentSnapshot(snapshot);
    const bool allowed=context&&(rightHand?snapshot.rightValid:snapshot.leftValid);
#if defined(METRO_SHARED_BODY_GRAB)
    const bool stateAllowed=context;
#else
    const bool stateAllowed=allowed;
#endif
    const float* hand=rightHand?snapshot.right:snapshot.left;
    const unsigned handDevice=rightHand?sHealingInputRightIndex:sChargerInputLeftIndex;
    // Mask input already resolved the authoritative player/state this frame.
    const bool known=stateAllowed&&sGasMaskVisualFrame==G->frame_no&&sGasMaskVisualKnown;
    const bool worn=known&&sGasMaskVisualWorn;
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    AcquireSRWLockExclusive(&sFilterVisualLock);
    sFilterInventorySeconds=known?ReadFilterInventorySeconds(player):-1;
    if(!allowed||!known||!player||!grip||blocked||snapshot.body.epoch!=epoch||player!=previousPlayer
        ||snapshot.recenter!=recenter||handDevice!=device||handChanged){
        state=Idle;reachedMouth=false;sFilterAttachment.Reset();
    }
    epoch=snapshot.body.epoch;previousPlayer=player;recenter=snapshot.recenter;device=handDevice;
    // A visible spare can be picked up before putting the mask on. Wearing
    // the mask gates insertion/replacement, not the physical carrying state.
    if(allowed&&known&&player&&grip&&!blocked){
        if(state==Idle&&pressed&&(rightHand||!IsLeftHandNearWeapon())
            &&(pickup<0?TouchesVisibleFilter(snapshot,rightHand):pickup!=0)){
            float item[12];
            if(EquipmentMount(EquipmentLayout::Filter,snapshot.body,{kFilterAnchor[0],kFilterAnchor[1],kFilterAnchor[2]},item)
                &&sFilterAttachment.Begin(hand,item,epoch)){
                state=Carrying;grabY=item[7];reachedMouth=false;
                for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)previousRotation[r*3+c]=hand[r*4+c];
            }
        }
        if(state==Carrying||state==Twisting){
            float inverse[12],relative[12],item[12];
            const bool poseOK=sFilterAttachment.Pose(hand,epoch,item)
                &&NativeVisualReplay::MountInverse(snapshot.head,inverse);
            if(poseOK)NativeVisualReplay::MountMultiply(inverse,item,relative);
            // Test the held filter anchor, including the actual acquisition offset.
            const bool mouth=worn&&poseOK&&fabsf(relative[3])<=.22f&&relative[7]>=-.17f&&relative[7]<=.03f
                &&relative[11]>=-.42f&&relative[11]<=-.08f;
            // A 5cm approach/retention band allows one continuous insertion and
            // twist. Completion still requires reaching the inner mouth volume.
            const bool nearMouth=worn&&poseOK&&fabsf(relative[3])<=.27f&&relative[7]>=-.22f&&relative[7]<=.08f
                &&relative[11]>=-.47f&&relative[11]<=-.03f;
            float current[9];
            for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)current[r*3+c]=hand[r*4+c];
            if(!nearMouth){state=Carrying;reachedMouth=false;}
            else if(item[7]>=grabY+.06f){
                if(state==Carrying){
                    // Include the frame entering the approach band, so a fast
                    // insertion does not discard the simultaneous wrist turn.
                    memcpy(startRotation,previousRotation,sizeof(current));state=Twisting;
                }
                reachedMouth=reachedMouth||mouth;
                // Tracking-space rotation prevents head movement from either
                // cancelling a wrist turn or fabricating one. Either direction.
                float trace=0;for(unsigned i=0;i<9;++i)trace+=current[i]*startRotation[i];
                if(reachedMouth&&(trace-1.f)*.5f<=.939692621f){
                    InterlockedExchange(&sPendingNativeFilterAction,rightHand?2:1);state=Completed;
                }
            }
            memcpy(previousRotation,current,sizeof(current));
        }
    }
    sFilterVisualKnown=known;sFilterVisualHeld=state==Carrying||state==Twisting;
    sFilterVisualHidden=state==Completed;sFilterVisualFrame=G->frame_no;
    sFilterHandRight=rightHand;
    const bool consumed=state!=Idle;ReleaseSRWLockExclusive(&sFilterVisualLock);return consumed;
}
