#pragma once
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
#include "PrologueHandContact.h"
#include <array>
namespace HealingVisual {
constexpr float Scale=2.f;
// UX layout in the existing inferred body frame. Units are metres.
inline EquipmentBody::Point Anchor(unsigned slot){return {.12f+.035f*slot,-.25f,.10f};}
// Original shprits_0 bounds centre, exact native VS units. Rotate authored +Z
// (needle direction) to mount +Y; do not bake a guessed Blender pose.
inline const float* MeshToMount(){
    static const float m[12]={Scale,0,0,-.03515625f*Scale,0,0,Scale,.00146484375f*Scale,0,-Scale,0,.01922607421875f*Scale};return m;
}
// Measured preferred-pose finger gaps: index -> little finger needle axis.
// See private healing-implementation-20260929/grip/grip.json. User accepted the 1cm clearance on 2026-09-29.
inline const float* ModelFromGrip(){
    // User-requested 1cm translation away from curled fingers: measured grip +Z
    // points from distal finger surfaces toward the palm. Preserve all basis
    // columns; rendering and needle contact share this same translated grip.
    constexpr float clearance=.01f;
    static const float m[12]={-0.184848984f,0.438388807f,-0.879571547f,0.155633005f-.879571547f*clearance,
        0.803772754f,-0.447547927f,-0.391982415f,-0.115690457f-.391982415f*clearance,
        -0.565491126f,-0.779433196f,-0.269636199f,0.647530201f-.269636199f*clearance};return m;
}
inline const float* ModelFromGripForHand(bool prologue)
{
    if (!prologue)
        return ModelFromGrip();
    static const auto grip = [] {
        std::array<float, 12> result{};
        NativeVisualReplay::MountMultiply(PrologueHandContact::ModelFromNormalPalm(),
            ModelFromGrip(), result.data());
        return result;
    }();
    return grip.data();
}
// Reverse the whole held syringe around its existing grip centre. The native
// needle is mount +Y; a half-turn about mount +X reverses it without mirroring
// the mesh, moving the grip, or changing the stored body placement.
inline void ReverseHeldSyringe(float pose[12]){
    for(unsigned r=0;r<3;++r){pose[r*4+1]=-pose[r*4+1];pose[r*4+2]=-pose[r*4+2];}
}
// SAT against the exact enlarged syringe bounds. Nearest overlapping slot wins.
inline bool PickupOverlap(const float relative[12],EquipmentBody::Point handHalf){
    if(!NativeVisualReplay::MountFinite(relative,12))return false;
    const float half[3]={.0062255859375f*Scale,.0399169921875f*Scale,.00531005859375f*Scale};
    const float size[3]={handHalf.x,handHalf.y,handHalf.z};float edges[3][3];
    for(unsigned a=0;a<3;++a)for(unsigned r=0;r<3;++r)edges[a][r]=relative[r*4+a]*size[a];
    auto overlap=[&](const float axis[3]){
        double d=0,radius=0;
        for(unsigned r=0;r<3;++r){d+=double(axis[r])*relative[r*4+3];radius+=fabs(double(axis[r]))*half[r];}
        for(unsigned a=0;a<3;++a){double dot=0;for(unsigned r=0;r<3;++r)dot+=double(axis[r])*edges[a][r];radius+=fabs(dot);}
        return fabs(d)<=radius;
    };
    auto cross=[](const float a[3],const float b[3],float out[3]){
        for(unsigned r=0;r<3;++r)out[r]=a[(r+1)%3]*b[(r+2)%3]-a[(r+2)%3]*b[(r+1)%3];
    };
    const float axes[3][3]={{1,0,0},{0,1,0},{0,0,1}};
    for(unsigned a=0;a<3;++a){
        if(!overlap(axes[a]))return false;
        float normal[3];cross(edges[(a+1)%3],edges[(a+2)%3],normal);if(!overlap(normal))return false;
        for(unsigned b=0;b<3;++b){cross(edges[a],axes[b],normal);if(!overlap(normal))return false;}
    }
    return true;
}
inline EquipmentBody::Point Tip(const float pose[12]){
    const float y=.0399169921875f*Scale,z=-.00018310546875f*Scale;
    return {pose[1]*y+pose[2]*z+pose[3],pose[5]*y+pose[6]*z+pose[7],pose[9]*y+pose[10]*z+pose[11]};
}
inline float DistanceSquared(EquipmentBody::Point a,EquipmentBody::Point b){
    const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;
}
inline bool InCapsule(EquipmentBody::Point point,EquipmentBody::Point start,
    EquipmentBody::Point end,float radius){
    const float x=end.x-start.x,y=end.y-start.y,z=end.z-start.z;
    const float length=x*x+y*y+z*z;
    const float along=length>1e-6f
        ? ((point.x-start.x)*x+(point.y-start.y)*y+(point.z-start.z)*z)/length : 0.f;
    const float t=along<0.f?0.f:along>1.f?1.f:along;
    return DistanceSquared(point,{start.x+t*x,start.y+t*y,start.z+t*z})<=radius*radius;
}
inline bool InTorso(EquipmentBody::Point tip){
    // Cover the chest, sides, abdomen and belt using the same torso frame as
    // body equipment. The torso is wider across the chest than front to back.
    tip.x *= .75f;
    return InCapsule(tip,{0,-.76f,-.07f},{0,-.24f,-.07f},.205f);
}
inline bool InRightHand(EquipmentBody::Point tip,EquipmentBody::Point right){
    // A five-centimetre injection target around the tracked right-hand grip.
    return DistanceSquared(tip,right)<=.05f*.05f;
}
inline unsigned Count(unsigned bits){unsigned n=0;for(unsigned i=0;i<5;++i)n+=(bits>>i)&1u;return n;}
}
