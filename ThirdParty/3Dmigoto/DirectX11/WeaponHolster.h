#pragma once
#include "EquipmentBodyFrame.h"
#include <algorithm>
#include <cstdint>

namespace WeaponHolster {
constexpr unsigned NoWeapon = 0xffffu;
enum class Mount : unsigned { Shoulder, CrossBodyShoulder, Hip, Backpack, Count };
inline bool PrimaryWeapon(unsigned kind){return kind<=2;}
constexpr EquipmentBody::Point BackpackGrip{-.29f,.018f,-.045f};
constexpr EquipmentBody::Point BodyGrip(Mount mount){
    if(mount==Mount::Shoulder)return {.22f,-.18f,-.08f};
    if(mount==Mount::CrossBodyShoulder)return {-.265f,-.14f,.105f};
    return {.40f,-.63f,-.055f};
}
struct Inventory {
    unsigned present = 0;
    unsigned revolvers = 0;
};
struct Layout {
    unsigned slots[static_cast<unsigned>(Mount::Count)] = {NoWeapon,NoWeapon,NoWeapon,NoWeapon};
    unsigned operator[](Mount mount) const {return slots[static_cast<unsigned>(mount)];}
};
inline Layout PlaceWeapons(Inventory inventory){
    Layout layout;
    constexpr Mount longGunMounts[]={Mount::Shoulder,Mount::CrossBodyShoulder,Mount::Backpack};
    unsigned nextLongGun=0;
    for(unsigned slot=0;slot<3;++slot){
        const unsigned bit=1u<<slot;
        if(!(inventory.present&bit))continue;
        if(inventory.revolvers&bit){
            layout.slots[static_cast<unsigned>(Mount::Hip)]=slot;
        }else{
            layout.slots[static_cast<unsigned>(longGunMounts[nextLongGun++])]=slot;
        }
    }
    return layout;
}

struct BackpackSwap {
    unsigned carried=NoWeapon,packed=NoWeapon;
    explicit operator bool() const {return PrimaryWeapon(carried)&&PrimaryWeapon(packed)&&carried!=packed;}
    Mount CarriedMount(const Layout& layout) const {
        if(!*this||layout[Mount::Backpack]!=packed)return Mount::Count;
        if(layout[Mount::Shoulder]==carried)return Mount::Shoulder;
        if(layout[Mount::CrossBodyShoulder]==carried)return Mount::CrossBodyShoulder;
        return Mount::Count;
    }
    bool Apply(Layout& layout) const {
        const Mount mount=CarriedMount(layout);
        if(mount==Mount::Count)return false;
        layout.slots[static_cast<unsigned>(mount)]=packed;
        layout.slots[static_cast<unsigned>(Mount::Backpack)]=carried;
        return true;
    }
};

// OpenVR legacy profiles can expose the same authored grip click through the
// axis-2 button. Accept that alias only when the cached grip-axis contract is
// supported; unrelated axis buttons are never treated as grip.
inline bool GripButton(bool namedGrip,bool axisClick,bool supportedGripAxis){
    return namedGrip||(supportedGripAxis&&axisClick);
}

// Arm only from a held sample for the same weapon and tracking reference.
// A blocked route supplies no weapon, which discards the previous sample.
class GripRelease {
    const void* weapon_ = nullptr;
    unsigned device_ = 0;
    unsigned long long epoch_ = 0;
    unsigned recenter_ = 0;
public:
    bool Update(const void* weapon, unsigned device, unsigned long long epoch, unsigned recenter, bool held)
    {
        const bool released = !held && weapon && weapon == weapon_ &&
            device == device_ && epoch == epoch_ && recenter == recenter_;
        weapon_ = held ? weapon : nullptr;
        device_ = device;
        epoch_ = epoch;
        recenter_ = recenter;
        return released;
    }
    bool Holding() const { return weapon_ != nullptr; }
};

// Interaction volume in the existing torso frame, whose origin is the tracked
// head. This is an explicit prototype UX placement, not a measured shoulder bone.
struct Shoulder {
    EquipmentBody::Point centre=BodyGrip(Mount::Shoulder);
    // Vertical capsule from shoulder height to beside the ear. Keep the
    // accepted shoulder endpoint and horizontal reach; the upper endpoint
    // lets the user toggle without reaching below the side of the head.
    float headHeight=.02f;
    float radius=.18f;
    float releaseRadius=.25f;
    bool Contains(EquipmentBody::Point p,float r)const {
        if(!EquipmentBody::Finite(p)||!EquipmentBody::Finite(centre)
            ||!std::isfinite(headHeight)||headHeight<centre.y
            ||!std::isfinite(r)||r<=0)return false;
        const float nearestY=p.y<centre.y?centre.y:(p.y>headHeight?headHeight:p.y);
        const float x=p.x-centre.x,y=p.y-nearestY,z=p.z-centre.z;
        return x*x+y*y+z*z<=r*r;
    }
};
inline bool AtBodyMount(Mount mount,EquipmentBody::Point p,bool release=false){
    if(mount==Mount::Shoulder){
        const Shoulder shoulder;
        return shoulder.Contains(p,release?shoulder.releaseRadius:shoulder.radius);
    }
    if(!EquipmentBody::Finite(p))return false;
    if(mount==Mount::Hip){
        const auto centre=BodyGrip(mount);
        const float padding=release?.045f:0.f;
        const float x=(p.x-centre.x)/(.16f+padding);
        const float y=(p.y-centre.y)/(.19f+padding);
        const float z=(p.z-centre.z)/(.17f+padding);
        return x*x+y*y+z*z<=1.f;
    }
    if(mount==Mount::CrossBodyShoulder){
        // The weapon hand crosses in front. The support hand can still take
        // its own backpack strap from the same side of the body.
        const auto centre=BodyGrip(mount);
        const float x=p.x-centre.x,y=p.y-centre.y,z=p.z-centre.z;
        const float range=release?.17f:.12f;
        return x*x+y*y+z*z<=range*range;
    }
    return false;
}
inline bool IsShoulderMount(Mount mount){
    return mount==Mount::Shoulder||mount==Mount::CrossBodyShoulder;
}
inline bool OverShoulderReach(Mount mount, EquipmentBody::Point point, float radius){
    if(!IsShoulderMount(mount))return false;
    if(mount==Mount::CrossBodyShoulder)point.x=-point.x;
    if(point.x<.12f||point.z>.08f)return false;
    const Shoulder shoulder;
    if(point.z<shoulder.centre.z)point.z=(std::min)(point.z+.12f,shoulder.centre.z);
    return shoulder.Contains(point,radius);
}
// Grip clicks can reach farther behind the dominant shoulder or higher on
// the opposite shoulder. Keep the original volumes for other gestures.
inline bool AtShoulderReach(Mount mount,EquipmentBody::Point p){
    if(!EquipmentBody::Finite(p))return false;
    if(OverShoulderReach(mount,p,Shoulder{}.radius))return true;
    if(mount==Mount::CrossBodyShoulder){
        const auto centre=BodyGrip(mount);
        if(p.y>centre.y)p.y=(std::max)(p.y-.12f,centre.y);
        if(AtBodyMount(mount,p))return true;
        // Give the crossing hand room on the approach from the front and
        // centre of the body. Leave the outside and back of the shoulder alone.
        if(p.x<centre.x||p.x>-.12f||p.z<centre.z)return false;
        p.x=(std::max)(centre.x,p.x-.065f);
        p.z=(std::max)(centre.z,p.z-.075f);
        return AtBodyMount(mount,p);
    }
    return false;
}
inline bool AtShoulderForStow(const Layout& layout, unsigned weapon, EquipmentBody::Point point){
    if(!PrimaryWeapon(weapon)||!EquipmentBody::Finite(point))return false;
    for(const auto mount:{Mount::Shoulder,Mount::CrossBodyShoulder}){
        const auto assigned=layout[mount];
        if(PrimaryWeapon(assigned)&&assigned!=weapon)continue;
        // Add 6 cm around the over-shoulder reach on the back side of the
        // torso. The backpack straps and chest contacts are on the front.
        if(AtShoulderReach(mount,point)
            ||(point.z<=0.f&&OverShoulderReach(mount,point,Shoulder{}.radius+.06f)))return true;
    }
    return false;
}
inline bool AtBackpackMount(EquipmentBody::Point p,EquipmentBody::Point grip,bool release=false){
    const float x=p.x-grip.x,y=p.y-grip.y,z=p.z-grip.z;
    const float range=release?.135f:.085f;
    return x*x+y*y+z*z<=range*range;
}
inline bool AtBodyGrip(Mount mount,EquipmentBody::Point p){
    const auto grip=BodyGrip(mount);
    const float x=p.x-grip.x,y=p.y-grip.y,z=p.z-grip.z;
    return x*x+y*y+z*z<=.065f*.065f;
}
inline Mount DroppedWeaponMount(EquipmentBody::Point p){
    const Mount side=p.x<0?Mount::CrossBodyShoulder:Mount::Shoulder;
    return p.z<0&&AtShoulderReach(side,p)?side:Mount::Count;
}
inline bool DroppedWeaponShoulder(EquipmentBody::Point p){return IsShoulderMount(DroppedWeaponMount(p));}
struct DroppedWeaponApproach {
    bool carriedOutside=false,entered=false;
    void Track(bool valid,bool inside){
        if(!valid){*this={};return;}
        if(!inside)carriedOutside=true;
        entered=inside&&carriedOutside;
    }
    bool CanStow(bool inside)const{return entered&&inside;}
};
class Press {
    unsigned long long epoch_=0;
    unsigned device_=~0u;
    bool previous_=true,armed_=false;
public:
    bool Ready(EquipmentBody::Point local,const Shoulder& shoulder)const {
        return Ready(shoulder.Contains(local,shoulder.radius));
    }
    bool Ready(bool inside,bool allowInPlace=false)const {return (armed_||allowInPlace)&&!previous_&&inside;}
    bool Update(bool valid,bool blocked,unsigned device,unsigned long long epoch,
        bool grip,EquipmentBody::Point local,const Shoulder& shoulder) {
        return UpdateVolume(valid&&EquipmentBody::Finite(local),blocked,device,epoch,grip,
            shoulder.Contains(local,shoulder.radius),shoulder.Contains(local,shoulder.releaseRadius));
    }
    bool UpdateVolume(bool valid,bool blocked,unsigned device,unsigned long long epoch,
        bool grip,bool inside,bool insideRelease,bool allowInPlace=false) {
        if(!valid||!epoch||device==~0u||blocked) {
            epoch_=epoch;device_=device;previous_=true;armed_=false;return false;
        }
        if(epoch!=epoch_||device!=device_) {
            epoch_=epoch;device_=device;previous_=true;armed_=false;
        }
        // Loss/menu/recenter always requires a neutral observation. Only
        // shoulder clicks can bypass the leave-to-rearm rule for a fresh press.
        if(!grip&&!insideRelease)armed_=true;
        const bool fire=grip&&Ready(inside,allowInPlace);
        if(grip)armed_=false;
        previous_=grip;return fire;
    }
};
// One brief cue per eligible entry. A cooldown suppresses boundary jitter;
// tracking/menu/context loss clears entry without weakening press rearming.
class EntryFeedback {
    bool entered_=false,pulsed_=false;
    std::uint32_t last_=0;
public:
    bool Update(bool ready,std::uint32_t now){
        const bool edge=ready&&!entered_;entered_=ready;
        if(!edge||(pulsed_&&std::uint32_t(now-last_)<350))return false;
        pulsed_=true;last_=now;return true;
    }
};
inline bool EmptyPrimary(unsigned kind,unsigned state){return kind==0xffff&&state==0xff;}
inline bool ToggleAllowed(bool owned,unsigned saved,unsigned kind,unsigned state,
    unsigned pendingKind,unsigned pendingState){
    return owned?EmptyPrimary(kind,state)&&PrimaryWeapon(saved)
        :PrimaryWeapon(kind)&&state==1&&kind==pendingKind&&pendingState==1;
}
// Render admission needs completed and pending empty states. A missing weapon
// draw alone can also mean an unrecognized gun or a selection transition.
inline bool FreeHandPrimary(unsigned kind,unsigned state,unsigned pendingKind,
    unsigned pendingState,bool quiet){
    return quiet&&EmptyPrimary(kind,state)&&EmptyPrimary(pendingKind,pendingState);
}
}
