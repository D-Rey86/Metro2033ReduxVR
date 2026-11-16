#pragma once
#include "NativeVisualMount.h"
#include <cstdint>
namespace SharedBodyGrab {
enum class Pickup : unsigned { None, Mask, Filter, Face, Syringe, Lighter, Charger };
class OtherHandRelease {
    bool held_=false;
public:
    bool Update(bool ownsOther,bool grip){
        if(!grip)held_=false;
        else if(ownsOther)held_=true;
        return ownsOther||held_;
    }
};
// One retained body-item route. A source/context change consumes a held press;
// it never transfers an item between hands or acquires on entering a volume.
class RightPress {
    bool previous_=false,owns_=false;
    unsigned device_=~0u,recenter_=~0u;
    std::uint64_t epoch_=0,identity_=0;
public:
    bool NeedsContact(bool grip)const{return grip&&!previous_&&!owns_;}
    bool Update(bool grip,bool valid,bool blocked,bool contact,unsigned device,
        unsigned recenter,std::uint64_t epoch,std::uint64_t identity){
        const bool changed=device!=device_||recenter!=recenter_||epoch!=epoch_||identity!=identity_;
        device_=device;recenter_=recenter;epoch_=epoch;identity_=identity;
        const bool edge=grip&&!previous_&&!changed;previous_=grip;
        if(changed||!valid||blocked||!grip)owns_=false;
        else if(edge&&contact)owns_=true;
        return owns_;
    }
};
// Exact submitted model point -> physical controller coordinates. The camera
// correction, first-eye offset and scale are the existing healing convention.
inline bool ControllerPoint(const float controller[12],const float head[12],
    const float correction[12],const float eye[3],float scale,
    const float parent[12],const float modelPoint[3],float out[3],float* controllerModel=nullptr){
    using namespace NativeVisualReplay;
    if(!out||!MountFinite(head,12)||!MountFinite(correction,12)||!MountFinite(eye,3)
        ||!MountFinite(parent,12)||!MountFinite(modelPoint,3)||!std::isfinite(scale)||scale<=0)return false;
    float inverse[12],headFromSubmitted[12],trackingFromSubmitted[12],relative[12],model[12];
    if(!MountInverse(controller,inverse))return false;
    std::memcpy(headFromSubmitted,correction,sizeof(headFromSubmitted));
    for(unsigned r=0;r<3;++r){
        headFromSubmitted[r*4+3]+=eye[r];
        for(unsigned c=0;c<4;++c)headFromSubmitted[r*4+c]*=(r==2?-1.f:1.f)/scale;
    }
    MountMultiply(head,headFromSubmitted,trackingFromSubmitted);
    MountMultiply(inverse,trackingFromSubmitted,relative);
    MountMultiply(relative,parent,model);
    if(controllerModel)std::memcpy(controllerModel,model,sizeof(model));
    for(unsigned r=0;r<3;++r)out[r]=model[r*4]*modelPoint[0]+model[r*4+1]*modelPoint[1]
        +model[r*4+2]*modelPoint[2]+model[r*4+3];
    return MountFinite(out,3);
}
struct Volume {
    float controllerFromBox[12]={};
    float half[3]={};
    bool valid=false;
    bool Store(const float controllerModel[12],const float bounds[6]){
        using namespace NativeVisualReplay;
        valid=false;
        if(!MountFinite(controllerModel,12)||!MountFinite(bounds,6))return false;
        float modelBox[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        for(unsigned r=0;r<3;++r){
            if(bounds[r]>=bounds[r+3])return false;
            modelBox[r*4+3]=(bounds[r]+bounds[r+3])*.5f;
            half[r]=(bounds[r+3]-bounds[r])*.5f;
        }
        MountMultiply(controllerModel,modelBox,controllerFromBox);
        return valid=MountFinite(controllerFromBox,12)&&MountFinite(half,3);
    }
};
struct Contact {
    float point[3]={};
    unsigned frame=~0u,recenter=0,device=~0u;
    std::uint64_t epoch=0;
    bool valid=false;
    bool Matches(unsigned currentFrame,unsigned currentRecenter,unsigned currentDevice,
        std::uint64_t currentEpoch)const{
        return valid&&currentFrame-frame<=1&&recenter==currentRecenter
            &&device==currentDevice&&epoch==currentEpoch;
    }
};
struct SubmittedHand {
    float anchor[12]={};
    unsigned frame=~0u;
    bool valid=false;
    bool Store(const float parent[12],const float palm[3],unsigned currentFrame){
        using namespace NativeVisualReplay;
        valid=MountFinite(parent,12)&&MountFinite(palm,3);frame=currentFrame;
        if(!valid)return false;
        std::memcpy(anchor,parent,sizeof(anchor));
        for(unsigned r=0;r<3;++r)anchor[r*4+3]=parent[r*4]*palm[0]+parent[r*4+1]*palm[1]
            +parent[r*4+2]*palm[2]+parent[r*4+3];
        return valid=MountFinite(anchor,12);
    }
    bool Get(unsigned currentFrame,float out[12])const{
        if(!out||!valid||frame!=currentFrame)return false;
        std::memcpy(out,anchor,sizeof(anchor));return true;
    }
};
}
