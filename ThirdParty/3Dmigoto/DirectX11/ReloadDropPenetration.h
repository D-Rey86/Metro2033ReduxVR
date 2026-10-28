#pragma once
#include "ReloadMagazineDrop.h"
#include "WorldCollisionNative.h"

namespace ReloadDropPenetration {
using namespace WorldContact;
using ReloadMagazineDrop::Box;
using Transform=WorldCollisionQuery::Transform;
struct alignas(16) Geometry {unsigned char bytes[64]={};};
struct Surface {const void* shape=nullptr;const void* actor=nullptr;Geometry geometry;Transform pose;bool moving=false;};
static Surface surfaces[32];static unsigned frame=~0u,next=0,count=0;static const void* scene=nullptr;
inline bool Pose(const Transform& pose,Affine& out){
    Quaternion q={pose.q[0],pose.q[1],pose.q[2],pose.q[3]};
    if(!WorldCollisionQuery::Finite(pose.p)||!HandFingerPose::Normalize(q))return false;
    const float position[]={pose.p.x,pose.p.y,pose.p.z};out=HandFingerPose::Transform(q,position);
    return HandFingerPose::Rigid(out);
}
inline const Surface* Read(const WorldCollisionNative::Context& native,const WorldCollisionQuery::Hit& hit,unsigned current){
    if(frame!=current||scene!=native.scene.object){frame=current;scene=native.scene.object;count=next=0;}
    for(unsigned i=0;i<count;++i)if(surfaces[i].shape==hit.shape&&surfaces[i].actor==hit.actor)return surfaces+i;
    const auto shape=static_cast<const unsigned char*>(hit.shape);const auto actor=static_cast<const unsigned char*>(hit.actor);
    if(!shape||!actor)return nullptr;
    const auto vt=*reinterpret_cast<const void*const*const*>(shape),av=*reinterpret_cast<const void*const*const*>(actor);
    const auto physics=native.physics;
    // Exact 3.3.1 public getters, independently matched to this library's
    // shape/rigid-actor vtables. No Metro actor callback or inventory function.
    if(!vt||!av||vt[5]!=physics+0x7e260||vt[17]!=physics+0x7eb50||vt[33]!=physics+0x7f8a0)return nullptr;
    const bool rigidStatic=av[1]==physics+0x646c0&&av[20]==physics+0x639b0;
    const bool rigidDynamic=av[1]==physics+0x5f150&&av[20]==physics+0x5f320;
    const bool articulation=av[1]==physics+0x3efa0&&av[20]==physics+0x3ab80;
    if(!rigidStatic&&!rigidDynamic&&!articulation)return nullptr;
    const unsigned type=*reinterpret_cast<const unsigned*>(shape+0x98);
    static const unsigned slots[]={9,11,10,8,12,13,14};
    static const unsigned getters[]={0x7e5a0,0x7e6a0,0x7e620,0x7e520,0x7e720,0x7e7c0,0x7e880};
    if(type>6||vt[slots[type]]!=physics+getters[type])return nullptr;
    Surface surface;surface.shape=shape;surface.actor=actor;surface.moving=!rigidStatic;
    using GeometryGetter=bool(*)(const void*,void*);
    if(!reinterpret_cast<GeometryGetter>(const_cast<void*>(vt[slots[type]]))(shape,surface.geometry.bytes)
        ||*reinterpret_cast<const unsigned*>(surface.geometry.bytes)!=type)return nullptr;
    using PoseGetter=Transform*(*)(const void*,Transform*);
    Transform local,global;Affine a,b;
    if(reinterpret_cast<PoseGetter>(const_cast<void*>(vt[17]))(shape,&local)!=&local
        ||reinterpret_cast<PoseGetter>(const_cast<void*>(av[20]))(actor,&global)!=&global
        ||!Pose(local,a)||!Pose(global,b))return nullptr;
    surface.pose=NativePose(Product(b,a));
    const unsigned slot=count<32?count++:next++%32;surfaces[slot]=surface;return surfaces+slot;
}
}
