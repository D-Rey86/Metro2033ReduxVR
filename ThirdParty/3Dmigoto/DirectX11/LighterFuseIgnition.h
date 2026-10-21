#pragma once
#include "ArmEquipmentSpace.h"
#include <cstdint>

namespace LighterFuseIgnition {
// Interaction tolerance in physical metres; geometry supplies the region.
constexpr float ContactSlack=.005f;
constexpr std::uint64_t MaximumGap=75;
struct Identity {
    std::uint64_t player=0,epoch=0,generation=0;
    unsigned recenter=0,lighterDevice=~0u,grenadeDevice=~0u,hand=2,item=0;
    bool operator==(const Identity& b)const{
        return player==b.player&&epoch==b.epoch&&generation==b.generation&&recenter==b.recenter
            &&lighterDevice==b.lighterDevice&&grenadeDevice==b.grenadeDevice&&hand==b.hand&&item==b.item;
    }
};
// A completed physical overlap lights the wick immediately. No dwell timer:
// quick contact is still contact, and coarse wall-clock ticks cannot reject it.
class Contact {
    Identity identity_;
    bool fired_=false;
public:
    void Reset(){fired_=false;}
    bool Update(bool touching,const Identity& id){
        if(!touching||!id.player||!id.epoch||!id.generation||id.hand>1||id.item<1||id.item>3
            ||id.lighterDevice==~0u||id.grenadeDevice==~0u||id.lighterDevice==id.grenadeDevice){Reset();return false;}
        if(!(identity_==id)){Reset();identity_=id;}
        if(fired_)return false;
        fired_=true;return true;
    }
};
inline bool TrackingPoint(const float point[3],const float head[12],const float correction[12],
    const float eyeOffset[3],float units,float out[3]){
    if(!point||!out||!NativeVisualReplay::MountFinite(point,3))return false;
    const float submitted[12]={1,0,0,point[0],0,1,0,point[1],0,0,1,point[2]};
    float tracking[12];
    if(!ArmEquipmentSpace::ToTracking(submitted,head,correction,eyeOffset,units,tracking))return false;
    for(unsigned r=0;r<3;++r)out[r]=tracking[r*4+3];
    return true;
}
}
