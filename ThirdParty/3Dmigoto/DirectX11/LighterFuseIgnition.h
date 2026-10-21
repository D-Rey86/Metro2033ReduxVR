#pragma once
#include "ArmEquipmentSpace.h"
#include <cstdint>

namespace LighterFuseIgnition {
constexpr float ContactRadius=.03f;
constexpr std::uint64_t ContactMilliseconds=150,MaximumGap=75;
struct Identity {
    std::uint64_t player=0,epoch=0,generation=0;
    unsigned recenter=0,lighterDevice=~0u,grenadeDevice=~0u,hand=2,item=0;
    bool operator==(const Identity& b)const{
        return player==b.player&&epoch==b.epoch&&generation==b.generation&&recenter==b.recenter
            &&lighterDevice==b.lighterDevice&&grenadeDevice==b.grenadeDevice&&hand==b.hand&&item==b.item;
    }
};
// No native writes or simulated button edges. An actual, recently rendered
// flame base must stay near the wick in physical tracking metres.
class Contact {
    Identity identity_;
    bool touching_=false,fired_=false;
    unsigned frame_=~0u;
    std::uint64_t started_=0,last_=0;
public:
    void Reset(){touching_=fired_=false;frame_=~0u;started_=last_=0;}
    bool Update(bool allowed,const Identity& id,unsigned frame,std::uint64_t now,
        const float flame[3],const float wick[3]){
        float distance=0;
        if(!allowed||!id.player||!id.epoch||!id.generation||id.hand>1||id.item<1||id.item>3
            ||id.lighterDevice==~0u||id.grenadeDevice==~0u||id.lighterDevice==id.grenadeDevice
            ||!flame||!wick||!NativeVisualReplay::MountFinite(flame,3)||!NativeVisualReplay::MountFinite(wick,3)){
            Reset();return false;
        }
        for(unsigned r=0;r<3;++r){const float d=flame[r]-wick[r];distance+=d*d;}
        if(distance>ContactRadius*ContactRadius){Reset();return false;}
        if(!(identity_==id)){Reset();identity_=id;}
        if(touching_&&frame==frame_)return false;
        if(touching_&&(now<=last_||now-last_>MaximumGap||frame-frame_>2))Reset();
        if(!touching_){touching_=true;started_=now;}
        frame_=frame;last_=now;
        if(fired_||now-started_<ContactMilliseconds)return false;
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
