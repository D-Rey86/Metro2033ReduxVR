#include "SharedBodyGrab.h"
static SRWLOCK sSharedRightContactLock=SRWLOCK_INIT;
static SharedBodyGrab::Contact sSharedRightContact;
static SharedBodyGrab::Volume sSharedRightVolume;
static volatile LONG sSharedBodyRightOwns=0,sSharedBodyLeftBusy=0;
static volatile LONG sSharedBodyRightPickup=0;
static volatile LONG sSharedBodyRightSyringe=-1;
static SharedBodyGrab::Pickup SharedBodyRightPickup(){
    return static_cast<SharedBodyGrab::Pickup>(InterlockedCompareExchange(&sSharedBodyRightPickup,0,0));
}
static SharedBodyGrab::OtherHandRelease sSharedLeftRelease;
static bool StoreHealingRightGrip(const SharedBodyGrab::Contact& identity,const float controllerModel[12],const float modelGrip[12],float scale);
bool PublishSharedBodyRightPalm(const float parent[12],const float palm[3],const float* bounds,const float* modelGrip){
    // Authored unarmed scenes keep weapon selection locked while the visible
    // dominant hand is available for world interaction, including Hunter.
    if((!IsNativePrimaryEmptyForFreeHand()&&!NativeUnarmedControllerHands()&&!IsChargerHeldInDominantHand())
        ||!G->vrCachedViewValid||!G->vrStereoParamsValid)return false;
    AcquireSRWLockShared(&sSharedRightContactLock);
    const bool published=sSharedRightContact.valid&&sSharedRightContact.frame==G->frame_no;
    ReleaseSRWLockShared(&sSharedRightContactLock);
    if(published)return true;
    EquipmentSnapshot snapshot{};SharedBodyGrab::Contact contact;SharedBodyGrab::Volume volume;
    float controllerModel[12]={};const float scale=TrackingWorldScale();
    if(GetEquipmentSnapshot(snapshot)&&snapshot.rightValid&&SharedBodyGrab::ControllerPoint(
        snapshot.right,snapshot.head,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],scale,parent,palm,contact.point,controllerModel)){
        contact.valid=true;contact.frame=snapshot.frame;contact.epoch=snapshot.body.epoch;
        contact.recenter=snapshot.recenter;contact.device=sHealingInputRightIndex;
        if(bounds)volume.Store(controllerModel,bounds);
#if defined(METRO_PHYSICAL_THROWABLES)
        StorePhysicalThrowableHand(snapshot,true,parent,modelGrip);
#endif
    }
    StoreHealingRightGrip(contact,controllerModel,modelGrip,scale);
    AcquireSRWLockExclusive(&sSharedRightContactLock);sSharedRightContact=contact;sSharedRightVolume=volume;ReleaseSRWLockExclusive(&sSharedRightContactLock);
    return contact.valid;
}
static bool SharedRightHandBox(const EquipmentSnapshot& snapshot,float trackingBox[12],EquipmentBody::Point& half){
    if(!snapshot.rightValid)return false;
    AcquireSRWLockShared(&sSharedRightContactLock);
    const SharedBodyGrab::Contact contact=sSharedRightContact;
    const SharedBodyGrab::Volume volume=sSharedRightVolume;
    ReleaseSRWLockShared(&sSharedRightContactLock);
    if(!volume.valid||!contact.Matches(snapshot.frame,snapshot.recenter,sHealingInputRightIndex,snapshot.body.epoch))return false;
    NativeVisualReplay::MountMultiply(snapshot.right,volume.controllerFromBox,trackingBox);
    half={volume.half[0],volume.half[1],volume.half[2]};
    return NativeVisualReplay::MountFinite(trackingBox,12);
}
static bool SharedRightBodyVolumeHit(const EquipmentSnapshot& snapshot,unsigned item,EquipmentBody::Point anchor){
    float box[12],mount[12],inverse[12],relative[12];
    EquipmentBody::Point half;
    if(!SharedRightHandBox(snapshot,box,half)||!EquipmentMount(item,snapshot.body,anchor,mount)
        ||!NativeVisualReplay::MountInverse(mount,inverse))return false;
    NativeVisualReplay::MountMultiply(inverse,box,relative);
    const float scale=TrackingWorldScale();
    for(float& value:relative)value*=scale;
    return EquipmentGrabHit(item,relative,half);
}
static bool SharedRightBodyContactHit(const EquipmentSnapshot& snapshot,unsigned item,EquipmentBody::Point anchor,float* depth=nullptr){
    if(!snapshot.rightValid)return false;
    SharedBodyGrab::Contact contact;
    AcquireSRWLockShared(&sSharedRightContactLock);contact=sSharedRightContact;ReleaseSRWLockShared(&sSharedRightContactLock);
    if(!contact.Matches(snapshot.frame,snapshot.recenter,sHealingInputRightIndex,snapshot.body.epoch))return false;
    float mount[12],inverse[12],relative[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    if(!EquipmentMount(item,snapshot.body,anchor,mount)||!NativeVisualReplay::MountInverse(mount,inverse))return false;
    float trackingPoint[3];
    for(unsigned r=0;r<3;++r)trackingPoint[r]=snapshot.right[r*4]*contact.point[0]+snapshot.right[r*4+1]*contact.point[1]
        +snapshot.right[r*4+2]*contact.point[2]+snapshot.right[r*4+3];
    const float scale=TrackingWorldScale();if(!std::isfinite(scale)||scale<=0)return false;
    for(unsigned r=0;r<3;++r)relative[r*4+3]=scale*(inverse[r*4]*trackingPoint[0]+inverse[r*4+1]*trackingPoint[1]
        +inverse[r*4+2]*trackingPoint[2]+inverse[r*4+3]);
    // Mask, filter and lighter all use the centre of the measured hand.
    if(item!=EquipmentLayout::Mask&&item!=EquipmentLayout::Filter&&item!=EquipmentLayout::Lighter)return false;
    if(depth){
        AcquireSRWLockShared(&sEquipmentGrabLock);const auto settings=sEquipmentGrabSettings;ReleaseSRWLockShared(&sEquipmentGrabLock);
        *depth=EquipmentGrab::PalmDepth(EquipmentGrab::ContactBounds(item,scale,settings),relative);
    }
    return EquipmentGrabHit(item,relative,{});
}
static bool SharedBodyRightOwns(){return InterlockedCompareExchange(&sSharedBodyRightOwns,0,0)!=0;}
static bool BodyHandNearHead(const EquipmentSnapshot& snapshot,bool rightHand,float radius){
    if(!rightHand)return radius==.32f?IsLeftHandNearHead():IsLeftHandPulledAwayFromHead();
    const float x=snapshot.right[3]-snapshot.head[3],y=snapshot.right[7]-snapshot.head[7],z=snapshot.right[11]-snapshot.head[11];
    const float distance=x*x+y*y+z*z;
    return radius==.32f?distance<=radius*radius:distance>=radius*radius;
}
static bool BodyRightNearChest(const EquipmentSnapshot& snapshot){
    const auto p=snapshot.body.ToLocal({snapshot.right[3],snapshot.right[7],snapshot.right[11]});
    const float x=VRMenu::LeftHandedActive()?-p.x:p.x;
    return x>=-.38f&&x<=.22f&&p.y>=-.34f&&p.y<=-.10f&&p.z>=-.58f&&p.z<=.12f;
}
