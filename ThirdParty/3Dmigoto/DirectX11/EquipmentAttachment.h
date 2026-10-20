#pragma once
#include "EquipmentLayout.h"
#include "ArmEquipmentSpace.h"

// One item chart for storage, contacts and rendering. Native arm charts keep
// their exact captured head/eye conversion; do not treat them as controller poses.
namespace EquipmentAttachment {
using namespace EquipmentLayout;
struct Arm {
    ArmEquipment::Frame pose;
    float head[12]={},correction[12]={},eye[3]={};float units=1;
    bool valid=false;
};
struct Context {
    EquipmentBody::Frame body;
    Arm arms[2];
    unsigned frame=~0u,recenter=0;unsigned long long generation=0;
    bool armsEnabled=true;bool tracked[2]={};unsigned devices[2]={~0u,~0u};
};
inline bool Ready(const Context& c,unsigned target,bool current){
    if(target==Body)return c.body.valid;
    if(target>=TargetCount||!c.armsEnabled)return false;
    const unsigned side=target-1;const auto& a=c.arms[side];
    return c.tracked[side]&&a.valid&&a.pose.reference&&a.pose.epoch==c.body.epoch
        &&a.pose.recenter==c.recenter&&a.pose.generation==c.generation
        &&(current?a.pose.frame==c.frame:c.frame-a.pose.frame<=1);
}
inline bool Pose(const Layout& layout,unsigned id,const Context& c,
    EquipmentBody::Point original,bool armsEnabled,float out[12],bool current=false){
    if(id>=Count||!out||layout.targets[id]>=TargetCount)return false;
    const unsigned target=armsEnabled?layout.targets[id]:Body;
    if(target==Body)return EquipmentLayout::Pose(layout,id,c.body,original,out);
    if(!Ready(c,target,current))return false;
    const auto& a=c.arms[target-1];HandFingerPose::Affine native;float root[12];
    if(!ArmEquipment::Pose(a.pose,layout.arms[id],native)
        ||!ArmEquipmentSpace::ToTracking(native.m,a.head,a.correction,a.eye,a.units,root))return false;
    const auto anchor=Anchor(id);
    const float child[12]={1,0,0,original.x-anchor.x,0,1,0,original.y-anchor.y,0,0,1,original.z-anchor.z};
    NativeVisualReplay::MountMultiply(root,child,out);return NativeVisualReplay::MountFinite(out,12);
}
inline bool Place(Layout& layout,unsigned id,unsigned target,const Context& c,const float tracking[12]){
    if(id>=Count||!Ready(c,target,true))return false;
    if(target==Body){float body[12],inverse[12],local[12];
        if(!c.body.ItemTransform({},body)||!NativeVisualReplay::MountInverse(body,inverse))return false;
        NativeVisualReplay::MountMultiply(inverse,tracking,local);
        if(!ValidMount(local))return false;
        std::memcpy(layout.mounts[id],local,sizeof(local));
    }else{
        const auto& a=c.arms[target-1];HandFingerPose::Affine native;
        if(!ArmEquipmentSpace::ToSubmitted(tracking,a.head,a.correction,a.eye,a.units,native.m))return false;
        const int segment=ArmEquipment::NearestSegment(a.pose,native);ArmEquipment::Placement p;
        if(segment<0||!ArmEquipment::Relative(a.pose,unsigned(segment),native,p))return false;
        layout.arms[id]=p;
    }
    layout.targets[id]=target;return true;
}
enum class Event { None,Acquired,Placed,Cancelled,Unavailable };
class Drag {
    NativeVisualReplay::ControllerAttachment attachment_;
    bool previous_[2]={true,true},armed_[2]={};
    int owner_=-1,item_=-1;unsigned target_=Body,source_=Body,device_=~0u,recenter_=0;
    unsigned long long epoch_=0,references_[2]={},generation_=0;
    float carried_[12]={};bool carriedValid_=false;
public:
    int Owner()const{return owner_;}int Item()const{return item_;}
    unsigned TargetId()const{return target_;}
    bool WantsPickup(unsigned hand,bool grip)const{return owner_<0&&grip&&!previous_[hand]&&armed_[hand];}
    bool Carried(unsigned id,float out[12])const{
        if(item_!=int(id)||!carriedValid_)return false;std::memcpy(out,carried_,sizeof(carried_));return true;
    }
    void Cancel(const bool grips[2]){
        owner_=item_=-1;attachment_.Reset();carriedValid_=false;
        for(unsigned h=0;h<2;++h){previous_[h]=grips[h];armed_[h]=false;}
    }
    bool NeedsArm(unsigned side,const Layout& saved,int destination,const int hits[2],const bool grips[2],bool armsEnabled=true)const{
        if(owner_>=0)return source_==side+1||target_==side+1;
        for(unsigned h=0;h<2;++h)if(WantsPickup(h,grips[h])&&hits[h]>=0&&hits[h]<Count){
            const unsigned source=armsEnabled?saved.targets[hits[h]]:Body,target=destination<0?source:unsigned(destination);
            return source==side+1||target==side+1;
        }
        return false;
    }
    Event Update(const bool grips[2],const bool tracked[2],const int hits[2],bool usable,
        const Context& c,const float* const controllers[2],int destination,const Layout& saved,Layout& preview){
        bool pressed[2];for(unsigned h=0;h<2;++h){pressed[h]=grips[h]&&!previous_[h];previous_[h]=grips[h];if(!grips[h])armed_[h]=true;}
        bool continuous=owner_<0||(tracked[owner_]&&device_==c.devices[owner_]&&epoch_==c.body.epoch&&recenter_==c.recenter);
        if(owner_>=0)for(unsigned side=0;side<2;++side)if(source_==side+1||target_==side+1)
            continuous=continuous&&Ready(c,side+1,true)&&generation_==c.generation&&references_[side]==c.arms[side].pose.reference;
        if(!usable||!c.body.valid||!continuous){const bool owned=owner_>=0;Cancel(grips);preview=saved;return owned?Event::Cancelled:Event::None;}
        if(owner_<0){
            preview=saved;
            for(unsigned h=0;h<2;++h)if(pressed[h]&&armed_[h]&&tracked[h]&&hits[h]>=0&&hits[h]<Count){
                const unsigned id=unsigned(hits[h]),source=c.armsEnabled?saved.targets[id]:Body,target=destination<0?source:unsigned(destination);float pose[12];
                if(!Ready(c,target,true)||!Pose(saved,id,c,Anchor(id),c.armsEnabled,pose,true))return Event::Unavailable;
                if(!attachment_.Begin(controllers[h],pose,c.body.epoch))return Event::Unavailable;
                owner_=int(h);item_=int(id);source_=source;target_=target;device_=c.devices[h];epoch_=c.body.epoch;recenter_=c.recenter;generation_=c.generation;
                for(unsigned side=0;side<2;++side)references_[side]=c.arms[side].pose.reference;
                std::memcpy(carried_,pose,sizeof(carried_));carriedValid_=true;armed_[h]=false;return Event::Acquired;
            }
            return Event::None;
        }
        const unsigned hand=unsigned(owner_);
        if(!attachment_.Pose(controllers[hand],c.body.epoch,carried_)){Cancel(grips);preview=saved;return Event::Cancelled;}
        carriedValid_=true;
        if(pressed[hand]&&armed_[hand]){
            // A carried object stays at the controller even before it is close
            // enough to attach. Invalid placement never saves or drops it.
            Layout candidate=saved;
            if(!Place(candidate,unsigned(item_),target_,c,carried_)){armed_[hand]=false;return Event::Unavailable;}
            preview=candidate;Cancel(grips);return Event::Placed;
        }
        return Event::None;
    }
};
}
