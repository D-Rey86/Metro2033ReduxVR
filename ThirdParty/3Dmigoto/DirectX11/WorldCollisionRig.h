#pragma once
#include "WorldContact.h"
#include "NativeVisualMount.h"
#include "GameplayHaptics.h"

namespace WorldCollisionRig {
using namespace WorldContact;
// All objects here are values. Native scene/object lifetimes stay with the
// guarded adapter; neither a history nor a later eye dereferences old actors.
struct Identity {
    std::uintptr_t scene=0,controller=0,geometry=0;
    std::uint64_t generation=0,epoch=0;
    unsigned recenter=0,device=~0u;
    float scale=0;
    bool operator==(const Identity& b)const{return scene==b.scene&&controller==b.controller
        &&geometry==b.geometry&&generation==b.generation&&epoch==b.epoch
        &&recenter==b.recenter&&device==b.device&&scale==b.scale;}
};
struct History {
    Identity identity;Affine pose=HandFingerPose::Identity(),correction=HandFingerPose::Identity();
    unsigned frame=~0u,queries=0;
    bool valid=false,changed=false,slideNext=false;
    bool contact=false;
    Vec impactNormal{}, requestedPosition{};
    const void* impactActor=nullptr;
    std::uint64_t requestedAt=0;
    GameplayHaptics::ContactCue contactCue;
    void Reset(){*this=History{};}
    bool ContactPoint(unsigned current,const Identity& key,Vec& point)const{
        if(!valid||!changed||frame!=current||!(identity==key)||!WorldCollisionQuery::Finite(point))return false;
        const Vec result=Point(correction,point);
        if(!WorldCollisionQuery::Finite(result))return false;
        point=result;return true;
    }
    template<class Oracle> bool Solve(unsigned current,const Identity& key,const Affine& desired,
        const Proxy* proxies,unsigned count,Oracle& oracle,const Limits& limits){
        if(valid&&frame==current&&identity==key)return true;
        const bool continues=valid&&identity==key&&current-frame==1;
        const Affine initial=continues?pose:desired;
        Limits scheduled=limits;
        scheduled.prioritizeSliding=continues&&slideNext;
        const auto result=Resolve(initial,desired,proxies,count,oracle,scheduled);
        // A blocked turn can exhaust the budget before tangential motion is
        // considered. Give sliding one turn after a stalled solve, then return
        // to normal ordering so sliding cannot starve rotation in a corner.
        slideNext=result.valid&&!scheduled.prioritizeSliding&&result.budgetLimited
            &&Length(Sub(Position(initial),Position(result.pose)))+RotationAngle(initial,result.pose)<1.e-6f;
        valid=false;queries=result.queries;changed=false;
        contact=result.contact;
        impactNormal=result.budgetLimited?Vec{}:result.impactNormal;
        impactActor=result.budgetLimited?nullptr:result.impactActor;
        if(!result.valid)return false;
        Affine inverse;
        if(!NativeVisualReplay::MountInverse(desired.m,inverse.m))return false;
        correction=Product(result.pose,inverse);
        // Avoid any multiply/inverse round trip on a clear pose. Preserving
        // calibration here is a byte identity contract, not a tolerance.
        changed=std::memcmp(desired.m,result.pose.m,sizeof(desired.m))!=0;
        pose=result.pose;identity=key;frame=current;valid=true;return true;
    }
};
// The render chart is a first-eye view with its eye offset removed. The world
// conversion includes that offset once, using the completed existing eye view.
inline bool WorldFromHeadChart(const float view[12],const float eye[3],Affine& out){
    if(!view||!eye||!NativeVisualReplay::MountFinite(eye,3)
        ||!NativeVisualReplay::MountInverse(view,out.m))return false;
    Affine offset=HandFingerPose::Identity();offset.m[3]=-eye[0];offset.m[7]=-eye[1];offset.m[11]=-eye[2];
    out=Product(out,offset);return HandFingerPose::Rigid(out);
}
// Extract a proper rigid frame at a chosen anatomical point, with the original
// uniform scale carried by the measured proxies rather than the physics pose.
inline bool Root(const Affine& parent,Vec anchor,float scale,Affine& out,bool reflected=false){
    if(!HandFingerPose::Finite(parent)||!WorldCollisionQuery::Finite(anchor)
        ||!std::isfinite(scale)||scale<=0)return false;
    out=parent;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)out.m[r*4+c]/=scale;
    if(reflected)NativeVisualReplay::ReflectLocalX(out.m);
    const auto point=Point(parent,anchor);out.m[3]=point.x;out.m[7]=point.y;out.m[11]=point.z;
    return HandFingerPose::Rigid(out);
}
// The box lies in the same pre-mount chart as the measured parts. Its support
// planes stop at the measured extrema, including the front of the muzzle.
inline bool BoxBounds(Vec low,Vec high,Vec anchor,float scale,bool reflected,Proxy& out){
    if(!std::isfinite(scale)||scale<=0)return false;
    low=Mul(Sub(low,anchor),scale);high=Mul(Sub(high,anchor),scale);
    auto center=Mul(Add(low,high),.5f);
    if(reflected)center.x=-center.x;
    Proxy result;result.useBox=true;result.box.half=Mul(Sub(high,low),.5f);
    result.local.m[3]=center.x;result.local.m[7]=center.y;result.local.m[11]=center.z;
    if(!result.Valid())return false;
    out=result;return true;
}
inline void ReflectProxy(Proxy& proxy){
    // The capsule is symmetric under a local-X reflection, so conjugating its
    // pose mirrors its occupied volume and keeps a valid native rotation.
    NativeVisualReplay::ReflectLocalX(proxy.local.m);
    for(unsigned c=0;c<4;++c)proxy.local.m[c]=-proxy.local.m[c];
}
inline bool HeadCorrection(const Affine& worldFromHead,const Affine& worldCorrection,Affine& out){
    Affine inverse;if(!NativeVisualReplay::MountInverse(worldFromHead.m,inverse.m))return false;
    out=Product(Product(inverse,worldCorrection),worldFromHead);return HandFingerPose::Rigid(out);
}
}
