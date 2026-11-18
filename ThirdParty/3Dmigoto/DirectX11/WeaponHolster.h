#pragma once
#include "EquipmentBodyFrame.h"
#include <cstdint>

namespace WeaponHolster {
// OpenVR legacy profiles can expose the same authored grip click through the
// axis-2 button. Accept that alias only when the cached grip-axis contract is
// supported; unrelated axis buttons are never treated as grip.
inline bool GripButton(bool namedGrip,bool axisClick,bool supportedGripAxis){
    return namedGrip||(supportedGripAxis&&axisClick);
}
// Interaction volume in the existing torso frame, whose origin is the tracked
// head. This is an explicit prototype UX placement, not a measured shoulder bone.
struct Shoulder {
    EquipmentBody::Point centre{.22f,-.18f,-.08f};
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
inline bool DroppedWeaponShoulder(EquipmentBody::Point p){
    if(!EquipmentBody::Finite(p))return false;
    const Shoulder shoulder;
    p.x=std::fabs(p.x);
    const float x=p.x-shoulder.centre.x,y=p.y-shoulder.centre.y,z=p.z-shoulder.centre.z;
    return p.z<0&&p.x>=shoulder.centre.x*.5f&&x*x+y*y+z*z<=shoulder.radius*shoulder.radius;
}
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
        return armed_&&!previous_&&shoulder.Contains(local,shoulder.radius);
    }
    bool Update(bool valid,bool blocked,unsigned device,unsigned long long epoch,
        bool grip,EquipmentBody::Point local,const Shoulder& shoulder) {
        if(!valid||!epoch||device==~0u||blocked||!EquipmentBody::Finite(local)) {
            epoch_=epoch;device_=device;previous_=true;armed_=false;return false;
        }
        if(epoch!=epoch_||device!=device_) {
            epoch_=epoch;device_=device;previous_=true;armed_=false;
        }
        // Loss/menu/recenter requires a neutral observation. Another toggle
        // requires leaving the shoulder volume as well as releasing grip.
        if(!grip&&!shoulder.Contains(local,shoulder.releaseRadius))armed_=true;
        const bool fire=grip&&!previous_&&armed_&&shoulder.Contains(local,shoulder.radius);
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
inline bool PrimaryWeapon(unsigned kind){return kind<=2;}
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
