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
    float backpack[12]={};
    bool backpackAvailable=false, backpackValid=false;
    unsigned frame=~0u,recenter=0;unsigned long long generation=0;
    bool armsEnabled=true;bool tracked[2]={};unsigned devices[2]={~0u,~0u};
};
inline bool Ready(const Context& c,unsigned target,bool current){
    if(target==Body)return c.body.valid;
    if(target==Backpack)return c.backpackAvailable&&c.backpackValid;
    if(target>=TargetCount||!c.armsEnabled)return false;
    const unsigned side=target-1;const auto& a=c.arms[side];
    return c.tracked[side]&&a.valid&&a.pose.reference&&a.pose.epoch==c.body.epoch
        &&a.pose.recenter==c.recenter&&a.pose.generation==c.generation
        &&(current?a.pose.frame==c.frame:c.frame-a.pose.frame<=1);
}
inline unsigned EffectiveTarget(unsigned target,const Context& c,bool armsEnabled){
    if(target==Backpack)return c.backpackAvailable?Backpack:Body;
    return armsEnabled?target:Body;
}
inline bool SamePackPoint(EquipmentBody::Point a,EquipmentBody::Point b){
    return std::abs(a.x-b.x)<.0001f&&std::abs(a.y-b.y)<.0001f&&std::abs(a.z-b.z)<.0001f;
}
inline const float* StockPackPose(unsigned id,EquipmentBody::Point point){
    namespace Pack=RadioBackpackGeometry;
    switch(id){
    case Mask: return SamePackPoint(point,Pack::Mask)?Pack::MaskPose:nullptr;
    case Charger: return SamePackPoint(point,Pack::Charger)?Pack::ChargerPose:nullptr;
    case Filter: return SamePackPoint(point,Pack::Filter)?Pack::FilterPose:nullptr;
    case Grenade: return SamePackPoint(point,Pack::Grenade)?Pack::GrenadePose:nullptr;
    case StickyGrenade: return SamePackPoint(point,Pack::Sticky)?Pack::StickyPose:nullptr;
    case Incendiary: return SamePackPoint(point,Pack::Incendiary)?Pack::IncendiaryPose:nullptr;
    default: return nullptr;
    }
}
// Migrate only earlier stock slots. The saved body/pack target stays intact.
inline EquipmentBody::Point PackSuspensionPoint(unsigned id,EquipmentBody::Point p){
    const auto same=[p](EquipmentBody::Point stored){return SamePackPoint(p,stored);};
    constexpr float unit=3.f/8192.f;
    switch(id){
    case Mask:
        if(same({-.27f,-.36f,-.215f})||same({-686*unit,-900*unit,-479*unit})
            ||same({-.270f,-.273f,-.151f})||same({-.376f,-.176f,-.167f}))
            return RadioBackpackGeometry::Mask;
        break;
    case Charger:
        if(same({.27f,-.36f,-.215f})||same({665*unit,-986*unit,-485*unit})
            ||same({.268f,-.305f,-.151f})||same({.306f,-.218f,-.136f}))
            return RadioBackpackGeometry::Charger;
        break;
    case Filter: if(same({0,-.257f,-.225f})||same({0,-.297f,-.300f}))return RadioBackpackGeometry::Filter;break;
    case Grenade: if(same({-.153f,-.520f,-.217f})||same({-.150f,-.377f,-.225f}))return RadioBackpackGeometry::Grenade;break;
    case StickyGrenade: if(same({0,-.520f,-.217f})||same({0,-.390f,-.179f}))return RadioBackpackGeometry::Sticky;break;
    case Incendiary: if(same({.153f,-.520f,-.217f})||same({.151f,-.377f,-.225f}))return RadioBackpackGeometry::Incendiary;break;
    }
    return p;
}
struct PackYaw {
    float forward[12], reverse[12];
    explicit PackYaw(float degrees){
        const float angle=degrees*(EquipmentBody::Pi/180.f);
        const float c=std::cos(angle),s=std::sin(angle);
        const float a[12]={c,0,s,0,0,1,0,0,-s,0,c,0};
        const float b[12]={c,0,-s,0,0,1,0,0,s,0,c,0};
        std::memcpy(forward,a,sizeof(a));std::memcpy(reverse,b,sizeof(b));
    }
};
// The charger pivots at the apex of its fixed handle, with its dial facing
// the outer panel. The mask hangs below its crown strap, lenses facing out.
inline void HangFromPack(unsigned id,float mount[12],bool inverse=false){
    if(id==Charger){
        static const PackYaw yaw(180.f+RadioBackpackGeometry::ChargerSideDegrees);
        NativeVisualReplay::MountMultiply(mount,inverse?yaw.reverse:yaw.forward,mount);
        return;
    }
    if(id!=Mask)return;
    constexpr float unit=3.f/8192.f;
    constexpr float x=24.f*unit-.00018310546875f;
    constexpr float y=507.f*unit-.00787353515625f;
    constexpr float z=-331.f*unit+.02783203125f;
    static const float strap=std::hypot(y,z), c=y/strap, s=-z/strap;
    static const float hang[12]={-1,0,0,x,0,c,-s,-strap,0,-s,-c,0};
    static const float detach[12]={-1,0,0,x,0,c,-s,y,0,-s,-c,z};
    static const PackYaw yaw(RadioBackpackGeometry::MaskSideDegrees);
    if(inverse)NativeVisualReplay::MountMultiply(mount,detach,mount);
    NativeVisualReplay::MountMultiply(mount,inverse?yaw.reverse:yaw.forward,mount);
    if(!inverse)NativeVisualReplay::MountMultiply(mount,hang,mount);
}
inline void PackLocalPose(unsigned id,const float stored[12],EquipmentBody::Point slot,float out[12]){
    if(const float* stock=StockPackPose(id,slot)){
        std::memcpy(out,stock,48);
        return;
    }
    std::memcpy(out,stored,48);
    out[3]=slot.x;out[7]=slot.y;out[11]=slot.z;
    HangFromPack(id,out);
}
inline bool Pose(const Layout& layout,unsigned id,const Context& c,
    EquipmentBody::Point original,bool armsEnabled,float out[12],bool current=false,bool* stockStowed=nullptr){
    if(stockStowed)*stockStowed=false;
    if(id>=Count||!out||layout.targets[id]>=TargetCount)return false;
    const unsigned target=EffectiveTarget(layout.targets[id],c,armsEnabled);
    if(target==Body)return EquipmentLayout::Pose(layout,id,c.body,original,out);
    if(!Ready(c,target,current))return false;
    float root[12];
    if(target==Backpack){
        float mount[12];
        const auto& saved=layout.backpackMounts[id];
        const auto seam=PackSuspensionPoint(id,{saved[3],saved[7],saved[11]});
        PackLocalPose(id,saved,seam,mount);
        if(stockStowed)*stockStowed=StockPackPose(id,seam)!=nullptr;
        NativeVisualReplay::MountMultiply(c.backpack,mount,root);
    }
    else {
        const auto& a=c.arms[target-1];HandFingerPose::Affine native;
        if(!ArmEquipment::Pose(a.pose,layout.arms[id],native)
            ||!ArmEquipmentSpace::ToTracking(native.m,a.head,a.correction,a.eye,a.units,root))return false;
    }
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
    }else if(target==Backpack){
        if(!BackpackItem(id))return false;
        float inverse[12],local[12];
        if(!NativeVisualReplay::MountInverse(c.backpack,inverse))return false;
        NativeVisualReplay::MountMultiply(inverse,tracking,local);
        HangFromPack(id,local,true);
        // Attach around the measured pack shell, including its side pockets.
        if(!ValidMount(local)||std::fabs(local[3])>.39f||local[7]<-.64f||local[7]>.16f
            ||local[11]<-.47f||local[11]>-.025f)return false;
        std::memcpy(layout.backpackMounts[id],local,sizeof(local));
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
    bool NeedsArm(unsigned side,const Layout& saved,int destination,const int hits[2],const bool grips[2],
        bool armsEnabled=true,bool bodyOnly=false)const{
        if(owner_>=0)return source_==side+1||target_==side+1;
        for(unsigned h=0;h<2;++h)if(WantsPickup(h,grips[h])&&hits[h]>=0&&hits[h]<Count){
            if(hits[h]==Revolver||(bodyOnly&&(GrenadeItem(hits[h])||saved.targets[hits[h]]==Backpack)))return false;
            const unsigned source=armsEnabled?saved.targets[hits[h]]:Body,target=destination<0?source:unsigned(destination);
            return source==side+1||target==side+1;
        }
        return false;
    }
    Event Update(const bool grips[2],const bool tracked[2],const int hits[2],bool usable,
        const Context& c,const float* const controllers[2],int destination,const Layout& saved,Layout& preview,
        bool bodyOnly=false){
        bool pressed[2];for(unsigned h=0;h<2;++h){pressed[h]=grips[h]&&!previous_[h];previous_[h]=grips[h];if(!grips[h])armed_[h]=true;}
        bool continuous=owner_<0||(tracked[owner_]&&device_==c.devices[owner_]&&epoch_==c.body.epoch&&recenter_==c.recenter);
        if(owner_>=0)for(unsigned side=0;side<2;++side)if(source_==side+1||target_==side+1)
            continuous=continuous&&Ready(c,side+1,true)&&generation_==c.generation&&references_[side]==c.arms[side].pose.reference;
        if(!usable||!c.body.valid||!continuous){const bool owned=owner_>=0;Cancel(grips);preview=saved;return owned?Event::Cancelled:Event::None;}
        if(owner_<0){
            preview=saved;
            for(unsigned h=0;h<2;++h)if(pressed[h]&&armed_[h]&&tracked[h]&&hits[h]>=0&&hits[h]<Count){
                const unsigned id=unsigned(hits[h]);
                const bool bodySlot=bodyOnly&&GrenadeItem(id);
                const unsigned source=bodySlot?Body:EffectiveTarget(saved.targets[id],c,c.armsEnabled);
                if(bodyOnly&&!bodySlot&&saved.targets[id]==Backpack)continue;
                const unsigned target=bodySlot||id==Revolver?unsigned(Body):destination<0?source:unsigned(destination);
                if(bodyOnly&&target==Backpack)continue;
                float pose[12];
                if(!Ready(c,target,true)||(bodySlot?!EquipmentLayout::Pose(saved,id,c.body,Anchor(id),pose)
                    :!Pose(saved,id,c,Anchor(id),c.armsEnabled,pose,true)))return Event::Unavailable;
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
            if(bodyOnly&&GrenadeItem(unsigned(item_)))candidate.targets[item_]=saved.targets[item_];
            preview=candidate;Cancel(grips);return Event::Placed;
        }
        return Event::None;
    }
};
}
