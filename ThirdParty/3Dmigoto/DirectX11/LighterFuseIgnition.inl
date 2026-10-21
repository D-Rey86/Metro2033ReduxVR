#include "LighterFuseIgnition.h"
#include "ThrowableFuseGeometry.h"
#include "LighterFlameGeometry.h"
struct RenderedLighterFlame {
    float quad[4][3]={};
    unsigned frame=~0u,recenter=0,device=~0u;
    unsigned long long epoch=0,generation=0,time=0;
    void* player=nullptr;
    bool valid=false;
};
static SRWLOCK sLighterIgnitionLock=SRWLOCK_INIT;
static RenderedLighterFlame sRenderedLighterFlame;
static LighterFuseIgnition::Contact sLighterFuseContact;
void PublishLighterIgnitionQuad(const float eyeQuad[4][3],unsigned variant){
    // Called only for the successfully rebuilt, sustained lighter core in eye
    // zero. Reuse its exact calibrated billboard; no GPU readback or query.
    if(variant>=4||(variant&1u)||!IsGameplayModeActive()||VRMenu::IsOpen()||IsPauseMenuExpected()
        ||IsEquipmentCalibrationActive()||IsJournalPresented())return;
    EquipmentSnapshot snapshot;
    if(!GetEquipmentSnapshot(snapshot)||!snapshot.leftValid)return;
    RenderedLighterFlame next;next.frame=snapshot.frame;next.recenter=snapshot.recenter;
    next.device=sChargerInputLeftIndex;next.epoch=snapshot.body.epoch;
    next.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    next.player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    AcquireSRWLockShared(&sLighterIgnitionLock);
    const bool duplicate=sRenderedLighterFlame.valid&&sRenderedLighterFlame.frame==next.frame
        &&sRenderedLighterFlame.epoch==next.epoch&&sRenderedLighterFlame.recenter==next.recenter
        &&sRenderedLighterFlame.device==next.device&&sRenderedLighterFlame.generation==next.generation
        &&sRenderedLighterFlame.player==next.player;
    ReleaseSRWLockShared(&sLighterIgnitionLock);
    if(duplicate)return;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    next.valid=next.player&&next.generation;
    for(unsigned n=0;n<4&&next.valid;++n)next.valid=LighterFuseIgnition::TrackingPoint(eyeQuad[n],snapshot.head,
        identity,G->vrEyeOffsetView[0],TrackingWorldScale(),next.quad[n]);
    next.time=GetTickCount64();
    AcquireSRWLockExclusive(&sLighterIgnitionLock);sRenderedLighterFlame=next;ReleaseSRWLockExclusive(&sLighterIgnitionLock);
}
static bool LighterTouchesHeldFuse(const PhysicalThrowables::Context& c,
    const PhysicalThrowables::HandFrame* hand,unsigned frame){
    const int owner=sHeadAimedThrowInteraction.Owner(),item=sHeadAimedThrowInteraction.HeldItem();
    // The existing native lighter is retained in the left hand. Do not invent
    // a right-hand lighter or light grenades still stored on the body.
    const bool enabled=c.enabled&&owner==1&&item>0&&item<4&&!sHeadAimedThrowInteraction.Armed()
        &&!sHeadAimedThrowInteraction.Pending()&&c.hands[1].valid&&c.hands[1].free&&c.hands[1].grip
        &&sLighterVisualKnown&&sLighterVisualOut&&sLighterVisualFrame==frame&&!MeleeOwnsHand(0)
        &&hand&&hand->referenceValid;
    if(!enabled){sLighterFuseContact.Reset();return false;}
    RenderedLighterFlame flame;
    AcquireSRWLockShared(&sLighterIgnitionLock);flame=sRenderedLighterFlame;ReleaseSRWLockShared(&sLighterIgnitionLock);
    const auto now=GetTickCount64();
    const bool current=flame.valid&&flame.player==(void*)(uintptr_t)c.player&&flame.epoch==c.epoch
        &&flame.recenter==c.recenter&&flame.generation==hand->generation&&flame.device==c.devices[0]
        &&frame-flame.frame<=1&&now>=flame.time&&now-flame.time<=LighterFuseIgnition::MaximumGap;
    const float* bounds=ThrowableFuseGeometry::WickBounds(unsigned(item));
    if(!current||!bounds){sLighterFuseContact.Reset();return false;}
    float modelFromItem[12],trackingFromItem[12];
    NativeVisualReplay::MountMultiply(hand->modelFromReference,
        BodyThrowableHeldGeometry::ReferenceFromItem(unsigned(owner),unsigned(item)),modelFromItem);
    NativeVisualReplay::MountMultiply(hand->trackingFromModel,modelFromItem,trackingFromItem);
    const bool touching=LighterFlameGeometry::TouchesWick(flame.quad,trackingFromItem,bounds,
        LighterFuseIgnition::ContactSlack*TrackingWorldScale());
    LighterFuseIgnition::Identity identity;
    identity.player=c.player;identity.epoch=c.epoch;identity.generation=hand->generation;identity.recenter=c.recenter;
    identity.lighterDevice=c.devices[0];identity.grenadeDevice=c.devices[1];identity.hand=unsigned(owner);identity.item=unsigned(item);
    return sLighterFuseContact.Update(touching,identity);
}
