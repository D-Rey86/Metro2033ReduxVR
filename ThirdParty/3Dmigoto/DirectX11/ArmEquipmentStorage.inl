#include "EquipmentAttachment.h"
// One bounded snapshot and one calibration owner for every equipment item.
// Native completed arm poses are published without extra rig solves/readbacks.
static volatile LONG sArmKnifeRevision=0,sEquipmentPlacementDestination=0;
static EquipmentLayout::Layout sEquipmentSavedLayout;
struct EquipmentMountState {
    EquipmentAttachment::Arm arms[2];
    EquipmentAttachment::Context request;
    EquipmentAttachment::Drag drag;
    EquipmentLayout::Layout pending;
    bool grips[2]={},tracked[2]={},usable=false,savePending=false;
    int hits[2]={-1,-1},event=0,eventOwner=-1;
    float controllers[2][12]={};unsigned processedFrame=~0u;
};
static EquipmentMountState sEquipmentMountState;
static bool ArmKnifeAttachmentEnabled(){
#if defined(METRO_IK_ARMS)
    return VRMenu::GetSettings().ikArms;
#else
    return false;
#endif
}
unsigned LeftArmEquipmentRevision(){return unsigned(InterlockedCompareExchange(&sArmKnifeRevision,0,0));}
unsigned EquipmentPlacementDestination(){return unsigned(InterlockedCompareExchange(&sEquipmentPlacementDestination,0,0));}
void CycleEquipmentPlacementDestination(int direction){
    const unsigned old=EquipmentPlacementDestination();
    constexpr unsigned choices=4;
    InterlockedExchange(&sEquipmentPlacementDestination,LONG((old+(direction>0?1:choices-1))%choices));
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);
    auto& s=sEquipmentMountState;s.drag.Cancel(s.grips);s.savePending=false;sEquipmentLayout=sEquipmentSavedLayout;
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);InterlockedIncrement(&sArmKnifeRevision);
}
static void CancelEquipmentPlacement(const bool grips[2]){
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);
    auto& s=sEquipmentMountState;const bool changed=s.drag.Owner()>=0||s.usable||s.savePending;
    s.drag.Cancel(grips);s.usable=s.savePending=false;if(changed)sEquipmentLayout=sEquipmentSavedLayout;
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);if(changed)InterlockedIncrement(&sArmKnifeRevision);
}
void ResetLeftArmEquipmentFrame(){
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);
    auto& s=sEquipmentMountState;for(auto& a:s.arms)a.valid=false;
    s.drag.Cancel(s.grips);s.usable=s.savePending=false;sEquipmentLayout=sEquipmentSavedLayout;
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);InterlockedIncrement(&sArmKnifeRevision);
}
static void ProcessEquipmentPlacementLocked(){
    auto& s=sEquipmentMountState;
    if(s.processedFrame==s.request.frame||s.savePending)return;
    auto context=s.request;
    for(unsigned side=0;side<2;++side)context.arms[side]=s.arms[side];
    const unsigned selected=EquipmentPlacementDestination();const int destination=selected?int(selected-1):-1;
    // Input precedes native IK. Wait for the required side(s) of this exact
    // render sample; never attach using the other arm or last frame's head.
    if(s.usable&&context.armsEnabled)for(unsigned side=0;side<2;++side)
        if(s.drag.NeedsArm(side,sEquipmentSavedLayout,destination,s.hits,s.grips,context.armsEnabled,true)
            &&context.tracked[side]&&!EquipmentAttachment::Ready(context,side+1,true))return;
    s.processedFrame=context.frame;
    const int oldOwner=s.drag.Owner();const float* const controllers[2]={s.controllers[0],s.controllers[1]};
    const auto event=s.drag.Update(s.grips,s.tracked,s.hits,s.usable,context,controllers,destination,sEquipmentSavedLayout,sEquipmentLayout,true);
    if(event!=EquipmentAttachment::Event::None){s.event=int(event);s.eventOwner=oldOwner>=0?oldOwner:s.drag.Owner();}
    if(event==EquipmentAttachment::Event::Placed){s.pending=sEquipmentLayout;s.savePending=true;}
    InterlockedIncrement(&sArmKnifeRevision);
}
static void StageEquipmentPlacement(const EquipmentSnapshot& snapshot,const bool grips[2],const bool tracked[2],const int hits[2],bool usable){
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);auto& s=sEquipmentMountState;
    for(unsigned side=0;side<2;++side){s.grips[side]=grips[side];s.tracked[side]=tracked[side];s.hits[side]=hits[side];
        memcpy(s.controllers[side],side?snapshot.right:snapshot.left,48);s.request.tracked[side]=tracked[side];}
    s.request.body=snapshot.body;s.request.frame=snapshot.frame;s.request.recenter=snapshot.recenter;
    s.request.devices[0]=sChargerInputLeftIndex;s.request.devices[1]=sHealingInputRightIndex;
    s.request.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    s.request.armsEnabled=ArmKnifeAttachmentEnabled();s.usable=usable;
    if(!usable){
        const bool owned=s.drag.Owner()>=0;s.drag.Cancel(grips);s.savePending=false;sEquipmentLayout=sEquipmentSavedLayout;
        if(owned){s.event=int(EquipmentAttachment::Event::Cancelled);InterlockedIncrement(&sArmKnifeRevision);}
    }else ProcessEquipmentPlacementLocked();
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
}
static bool EquipmentPlacementWantsPickup(unsigned hand,bool grip){
    AcquireSRWLockShared(&sEquipmentLayoutLock);const bool wanted=sEquipmentMountState.drag.WantsPickup(hand,grip);
    ReleaseSRWLockShared(&sEquipmentLayoutLock);return wanted;
}
static bool SaveEquipmentLayout(const EquipmentLayout::Layout& layout);
static int ConsumeEquipmentPlacement(){
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);auto& s=sEquipmentMountState;
    const int event=s.event,owner=s.eventOwner;s.event=0;
    const bool pending=s.savePending;const auto candidate=s.pending;s.savePending=false;
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
    if(event==int(EquipmentAttachment::Event::Acquired))InterlockedExchange(&sEquipmentCalibrationStatus,0);
    if(event==int(EquipmentAttachment::Event::Cancelled))InterlockedExchange(&sEquipmentCalibrationStatus,20);
    if(event==int(EquipmentAttachment::Event::Unavailable))
        InterlockedExchange(&sEquipmentCalibrationStatus,21);
    if(pending){
        const bool ok=SaveEquipmentLayout(candidate);
        AcquireSRWLockExclusive(&sEquipmentLayoutLock);
        if(ok)sEquipmentSavedLayout=candidate;sEquipmentLayout=sEquipmentSavedLayout;
        ReleaseSRWLockExclusive(&sEquipmentLayoutLock);InterlockedIncrement(&sArmKnifeRevision);
        InterlockedExchange(&sEquipmentCalibrationStatus,ok?1:2);
    }
    return event==int(EquipmentAttachment::Event::Acquired)||pending?owner:-1;
}
bool PublishArmEquipmentFrame(unsigned side,const ArmEquipment::Frame& arm){
    if(side>1||!ArmKnifeAttachmentEnabled()||!arm.reference||!arm.generation)return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||!(side?snapshot.rightValid:snapshot.leftValid)
        ||arm.frame!=snapshot.frame||arm.recenter!=snapshot.recenter||arm.epoch!=snapshot.body.epoch)return false;
    for(const auto& segment:arm.segments)if(!ArmEquipment::Valid(segment))return false;
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);auto& s=sEquipmentMountState;auto& a=s.arms[side];
    if(a.valid&&a.pose.frame==arm.frame&&a.pose.reference==arm.reference){ReleaseSRWLockExclusive(&sEquipmentLayoutLock);return true;}
    a.pose=arm;a.valid=true;memcpy(a.head,snapshot.head,48);memcpy(a.correction,G->vrViewCorrection3x4,48);
    memcpy(a.eye,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],sizeof(a.eye));a.units=TrackingWorldScale();
    if(s.request.frame==arm.frame&&s.usable)ProcessEquipmentPlacementLocked();
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);InterlockedIncrement(&sArmKnifeRevision);return true;
}

static bool HealingArmContact(const EquipmentSnapshot& snapshot,unsigned side,EquipmentBody::Point tip){
    if (!(side?snapshot.rightValid:snapshot.leftValid) || !ArmKnifeAttachmentEnabled()) return false;
    EquipmentAttachment::Arm arm;
    AcquireSRWLockShared(&sEquipmentLayoutLock);
    arm=sEquipmentMountState.arms[side];
    ReleaseSRWLockShared(&sEquipmentLayoutLock);
    const unsigned generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    if (!arm.valid || !arm.pose.reference || arm.pose.epoch!=snapshot.body.epoch
        || arm.pose.recenter!=snapshot.recenter || arm.pose.generation!=generation
        || snapshot.frame-arm.pose.frame>1 || !(arm.units>0.f)) return false;

    const auto toTracking=[&](const float point[3]){
        float headPoint[3];
        for(unsigned i=0;i<3;++i){
            const float* row=arm.correction+4*i;
            headPoint[i]=(row[0]*point[0]+row[1]*point[1]+row[2]*point[2]+row[3]+arm.eye[i])
                *(i==2?-1.f:1.f)/arm.units;
        }
        const float* h=arm.head;
        return EquipmentBody::Point{h[0]*headPoint[0]+h[1]*headPoint[1]+h[2]*headPoint[2]+h[3],
            h[4]*headPoint[0]+h[5]*headPoint[1]+h[6]*headPoint[2]+h[7],
            h[8]*headPoint[0]+h[9]*headPoint[1]+h[10]*headPoint[2]+h[11]};
    };
    const auto& upper=arm.pose.segments[ArmEquipment::Upper];
    const auto& forearm=arm.pose.segments[ArmEquipment::Forearm];
    const auto shoulder=toTracking(upper.start),elbow=toTracking(upper.end),wrist=toTracking(forearm.end);
    return HealingVisual::InCapsule(tip,shoulder,elbow,.095f)
        || HealingVisual::InCapsule(tip,elbow,wrist,.078f);
}

static bool MountedEquipmentPoseLocked(unsigned id,const EquipmentSnapshot& snapshot,EquipmentBody::Point original,float out[12],bool requireCurrent,bool* stockStowed){
    auto& s=sEquipmentMountState;float carried[12];
    if(s.drag.Carried(id,carried)){
        const auto anchor=EquipmentLayout::Anchor(id);
        const float child[12]={1,0,0,original.x-anchor.x,0,1,0,original.y-anchor.y,0,0,1,original.z-anchor.z};
        NativeVisualReplay::MountMultiply(carried,child,out);return true;
    }
    if(EquipmentLayout::GrenadeItem(id)&&IsEquipmentCalibrationActive())
        return EquipmentLayout::Pose(sEquipmentLayout,id,snapshot.body,original,out);
    EquipmentAttachment::Context context;context.body=snapshot.body;context.frame=snapshot.frame;context.recenter=snapshot.recenter;
    if(sEquipmentLayout.targets[id]==EquipmentLayout::Backpack){
        context.backpackAvailable=BackpackAvailable();
        context.backpackValid=context.backpackAvailable&&GetAccessibleBackpack(snapshot.body,context.backpack);
    }
    context.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    context.tracked[0]=snapshot.leftValid;context.tracked[1]=snapshot.rightValid;
    for(unsigned side=0;side<2;++side)context.arms[side]=s.arms[side];
    return EquipmentAttachment::Pose(sEquipmentLayout,id,context,original,ArmKnifeAttachmentEnabled(),out,requireCurrent,stockStowed);
}
