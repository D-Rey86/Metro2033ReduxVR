#pragma once
#include "BodyThrowableHeldGeometry.h"
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
namespace BodyThrowableGrab {
inline float CentreDistanceSquared(unsigned item,const float relative[12]){
    const float* bounds=BodyThrowableHeldGeometry::PickupBounds(item);
    if(!bounds)return INFINITY;
    float distance=0;
    for(unsigned r=0;r<3;++r){
        const float delta=relative[r*4+3]-(bounds[r]+bounds[r+3])*.5f;
        distance+=delta*delta;
    }
    return distance;
}
// Actual native knife handle / grenade body AABB versus the existing measured
// hand contact OBB. This is independent of the broad label-proximity sphere.
inline bool HitBounds(const float* bounds,const float relative[12],EquipmentBody::Point handHalf){
    if(!bounds||!NativeVisualReplay::MountFinite(relative,12)||!EquipmentBody::Finite(handHalf)
        ||handHalf.x<=0||handHalf.y<=0||handHalf.z<=0)return false;
    float inverse[12];if(!NativeVisualReplay::MountInverse(relative,inverse))return false;
    float delta[3],half[3],edges[3][3];const float size[3]={handHalf.x,handHalf.y,handHalf.z};
    for(unsigned r=0;r<3;++r){delta[r]=relative[r*4+3]-(bounds[r]+bounds[r+3])*.5f;
        half[r]=(bounds[r+3]-bounds[r])*.5f;}
    for(unsigned a=0;a<3;++a)for(unsigned r=0;r<3;++r)edges[a][r]=relative[r*4+a]*size[a];
    auto overlaps=[&](const float axis[3]){
        double distance=0,radius=0;
        for(unsigned r=0;r<3;++r){distance+=double(axis[r])*delta[r];radius+=std::abs(double(axis[r]))*half[r];}
        for(unsigned a=0;a<3;++a){double d=0;for(unsigned r=0;r<3;++r)d+=double(axis[r])*edges[a][r];radius+=std::abs(d);}
        return std::abs(distance)<=radius;
    };
    auto cross=[](const float a[3],const float b[3],float out[3]){
        out[0]=a[1]*b[2]-a[2]*b[1];out[1]=a[2]*b[0]-a[0]*b[2];out[2]=a[0]*b[1]-a[1]*b[0];
    };
    const float axes[3][3]={{1,0,0},{0,1,0},{0,0,1}};float axis[3];
    for(const auto& a:axes)if(!overlaps(a))return false;
    for(unsigned a=0;a<3;++a){cross(edges[(a+1)%3],edges[(a+2)%3],axis);if(!overlaps(axis))return false;}
    for(const auto& a:axes)for(const auto& b:edges){cross(a,b,axis);if(!overlaps(axis))return false;}
    return true;
}
inline bool Hit(unsigned item,const float relative[12],EquipmentBody::Point handHalf){
    return HitBounds(BodyThrowableHeldGeometry::PickupBounds(item),relative,handHalf);
}
}
