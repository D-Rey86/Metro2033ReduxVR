#include "LighterGeometry.h"
#include "LighterBodyInput.h"
#include "NativeEmptyLighter.inl"
static volatile LONG sLighterVisualReady=0;
static SRWLOCK sLighterVisualLock=SRWLOCK_INIT;
static bool sLighterVisualKnown=false,sLighterVisualOut=false;
static unsigned sLighterVisualFrame=~0u;
static volatile PVOID sLighterRequestedPlayer=nullptr;
static volatile LONG sLighterRequestedDirection=0;
void SetLighterVisualReady(bool ready){InterlockedExchange(&sLighterVisualReady,ready?1:0);}
// Equipment's native cached primary-item lookup (types 1,2,16,6); no list scan.
// action 0x42 -> +4FAE20 -> item event 0x13 -> +2AB820. That routine
// stores the requested auxiliary item at +504 and drives +2D8 through
// opening 0x25, active 5, closing 0x26. Journal uses a different item id.
static bool ReadLighterOut(void* player,bool* out,bool* itemAvailable=nullptr) {
    if(itemAvailable)*itemAvailable=false;
    const BYTE* base=sHealingNativeBase;if(!player||!out||!base)return false;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    const bool nextGen=NativeGameBuild::ExperimentalNextGen();
#else
    const bool nextGen=false;
#endif
    __try {
        const BYTE* equipment=*(const BYTE**)((const BYTE*)player+0xB70);
        if(!equipment||!*(const unsigned*)(equipment+0xE8)
            ||(*(const BYTE* const**)equipment)[0xC8/8]!=base+(nextGen?0x4E3B80:0x4F70D0))return false;
        const unsigned slot=*(const unsigned short*)(equipment+0x6A0);
        if(!slot||slot>3)return false;
        const BYTE* state=equipment+(slot-1)*0x1E0+0x100;
        const unsigned kind=*(const unsigned short*)state;
        static const unsigned types[4]={1,2,16,6};
        const BYTE* primary=kind<=3?*(const BYTE**)(equipment+0x38+8*types[kind]):nullptr;
        const unsigned animationOffset=nextGen?0x2E8:0x2D8,auxiliaryOffset=nextGen?0x514:0x504;
        const bool nativeOwner=primary&&primary[0xAA]==types[kind]&&primary[auxiliaryOffset]==0x13
            &&(primary[animationOffset]==5||primary[animationOffset]==0x25||primary[animationOffset]==0x26
                ||(nextGen&&primary[animationOffset]==0x27));
        if(nativeOwner)InterlockedCompareExchangePointer(&sStandaloneLighterEquipment,nullptr,(PVOID)equipment);
        // The engine may keep our independent lighter out while drawing a gun.
        // Keep its stow route until native animation/teardown returns it hidden.
        if(OwnsStandaloneLighter(equipment)){
            BYTE* lighter=NativeLighterItem(player,equipment);
            if(lighter&&LighterVisual::AuxiliaryPresented(lighter[0x228])){
                *out=true;if(itemAvailable)*itemAvailable=true;return true;
            }
            InterlockedCompareExchangePointer(&sStandaloneLighterEquipment,nullptr,(PVOID)equipment);
        }
        if(LighterVisual::EmptyPrimaryStowed(kind,state[2],
            *(const unsigned short*)(equipment+0x6B0),equipment[0x6B2])){
            // Resolve the separate native lighter without selecting a weapon.
            BYTE* lighter=EmptyPrimaryLighterItem(player,equipment);
            *out=lighter&&LighterVisual::AuxiliaryPresented(lighter[0x228]);
            if(itemAvailable)*itemAvailable=lighter!=nullptr;
            return true;
        }
        if(kind>3)return false;
        const BYTE* item=primary;
        if(!item||item[0xAA]!=types[kind])return false;
        const unsigned animation=item[animationOffset];
        *out=item[auxiliaryOffset]==0x13&&(animation==5||animation==0x25||animation==0x26
            ||(nextGen&&animation==0x27));
        if(itemAvailable)*itemAvailable=true;
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void DispatchPendingLighterAction(){
    void* requested=InterlockedExchangePointer(&sLighterRequestedPlayer,nullptr);
    if(!requested)return;
    void* player=nullptr;bool out=false,itemAvailable=false;
    if(!IsGameplayModeActive()||VRMenu::IsOpen()||IsPauseMenuExpected()
        ||!ResolveCameraPlayer(&player)||player!=requested||!ReadLighterOut(player,&out,&itemAvailable)||!itemAvailable
        ||out==(InterlockedCompareExchange(&sLighterRequestedDirection,0,0)!=0))return;
    const BYTE* base=sHealingNativeBase;
    __try {
        BYTE* equipment=*(BYTE**)((BYTE*)player+0xB70);
        if(OwnsStandaloneLighter(equipment)||EmptyPrimaryLighterItem(player,equipment)){
            if(DispatchStandaloneLighter(player,equipment,!out))NotifyLighterButton(G->frame_no);
            return;
        }
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(NativeGameBuild::ExperimentalNextGen()){
            // This native branch returns false even after accepting event19.
            // ReadLighterOut observes the resulting native animation state.
            NextGenNativeEquipment::DispatchAction(player,66);NotifyLighterButton(G->frame_no);return;
        }
#endif
        const BYTE* target=(*(const BYTE***)equipment)[0x48/8];
        static const BYTE expected[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xEC,0x40};
        if(target!=base+0x4F8D30||memcmp(target,expected,sizeof(expected)))return;
        // Run on the existing native input dispatch thread. Full native guards,
        // weapon animation, flame, audio and scripted restrictions remain intact.
        ((bool(*)(void*,int,int))target)(equipment,0x42,1);
        NotifyLighterButton(G->frame_no);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
bool GetLighterVisualTransform(float out[12]){
    if(!out||!InterlockedCompareExchange(&sLighterVisualReady,0,0))return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    AcquireSRWLockShared(&sLighterVisualLock);
    const bool visible=sLighterVisualKnown&&!sLighterVisualOut&&sLighterVisualFrame==G->frame_no;
    ReleaseSRWLockShared(&sLighterVisualLock);
    if(!IsEquipmentCalibrationActive()&&(!visible||IsLighterBodyRecentlyActive()))return false;
    float item[12];return EquipmentMount(EquipmentLayout::Lighter,snapshot.body,LighterVisual::Anchor(),item)
        &&NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),out);
}
static bool TouchesVisibleLighter(const EquipmentSnapshot& snapshot){
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    float controller[12],mount[12],item[12],relative[12];
    if(contact.valid&&snapshot.frame-contact.frame<=1&&contact.epoch==snapshot.body.epoch
        &&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex
        &&NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,TrackingWorldScale(),controller)
        &&EquipmentMount(EquipmentLayout::Lighter,snapshot.body,LighterVisual::Anchor(),item)
        &&NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),mount)
        &&METRO_CONTACT_IN_HANDLE(contact,controller,mount,G->vrEyeOffsetView[0],relative)){
        return EquipmentGrabHit(EquipmentLayout::Lighter,relative,METRO_CONTACT_HALF(contact));
    }
    return false;
}
static bool UpdateLighterVisualInput(bool grip,bool blocked=false){
    static LighterVisual::Input input;static unsigned long long epoch=0;
    static void* previousPlayer=nullptr;static unsigned recenter=0,device=~0u;
    EquipmentSnapshot snapshot{};void* player=nullptr;bool out=false,itemAvailable=false;
    const bool known=IsGameplayModeActive()&&!VRMenu::IsOpen()&&!IsPauseMenuExpected()
        &&!VRMenu::GetSettings().gamepadMode&&GetEquipmentSnapshot(snapshot)
        &&ResolveCameraPlayer(&player)&&ReadLighterOut(player,&out,&itemAvailable);
    const bool changed=epoch!=snapshot.body.epoch||player!=previousPlayer
        ||recenter!=snapshot.recenter||device!=sChargerInputLeftIndex;
    if(changed){input.previous=grip;input.owns=false;InterlockedExchangePointer(&sLighterRequestedPlayer,nullptr);}
    epoch=snapshot.body.epoch;previousPlayer=player;recenter=snapshot.recenter;device=sChargerInputLeftIndex;
    bool touching=false,body=false;
    const bool allowed=!blocked&&known&&itemAvailable&&snapshot.leftValid&&!IsInventoryMenuHeld()
        &&InterlockedCompareExchange(&sLighterVisualReady,0,0)!=0;
    if(allowed&&grip&&!input.previous){
        touching=TouchesVisibleLighter(snapshot);
        // The existing body-local controller point covers torso/waist/hips;
        // every side is valid for stowing, but the face and free space are not.
        float local[3],controllerPose[12],headPose[12];
        body=GetLeftHandBodyLocalMeters(local,controllerPose,headPose)
            &&fabsf(local[0])<=.40f&&local[1]<=-.12f&&local[1]>=-.90f
            &&local[2]>=-.30f&&local[2]<=.35f;
    }
    const bool journal=IsJournalPresented()||IsJournalLighterRecentlyActive();
    if(input.Update(grip,allowed,out,journal,touching,body)){
        InterlockedExchange(&sLighterRequestedDirection,out?0:1);
        InterlockedExchangePointer(&sLighterRequestedPlayer,player);
    }
    AcquireSRWLockExclusive(&sLighterVisualLock);
    sLighterVisualKnown=known;sLighterVisualOut=out;sLighterVisualFrame=G->frame_no;
    ReleaseSRWLockExclusive(&sLighterVisualLock);
    return input.owns;
}
