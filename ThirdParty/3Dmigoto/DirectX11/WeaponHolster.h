#pragma once
#include "EquipmentBodyFrame.h"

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
    float radius=.18f;
    float releaseRadius=.25f;
    bool Contains(EquipmentBody::Point p,float r)const {
        if(!EquipmentBody::Finite(p)||!EquipmentBody::Finite(centre)
            ||!std::isfinite(r)||r<=0)return false;
        const float x=p.x-centre.x,y=p.y-centre.y,z=p.z-centre.z;
        return x*x+y*y+z*z<=r*r;
    }
};
class Press {
    unsigned long long epoch_=0;
    unsigned device_=~0u;
    bool previous_=true,armed_=false;
public:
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
inline bool PrimaryWeapon(unsigned kind){return kind<=2;}
inline bool EmptyPrimary(unsigned kind,unsigned state){return kind==0xffff&&state==0xff;}
// Render admission needs completed and pending empty states. A missing weapon
// draw alone can also mean an unrecognized gun or a selection transition.
inline bool FreeHandPrimary(unsigned kind,unsigned state,unsigned pendingKind,
    unsigned pendingState,bool quiet){
    return quiet&&EmptyPrimary(kind,state)&&EmptyPrimary(pendingKind,pendingState);
}
}
