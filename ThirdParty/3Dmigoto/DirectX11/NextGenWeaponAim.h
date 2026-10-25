#pragma once
#include "ControllerGripPose.h"

namespace NextGenWeaponAim {
inline bool Normalize(float v[3]) {
    const float length=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if(!std::isfinite(length)||length<1.e-6f)return false;
    for(unsigned i=0;i<3;++i)v[i]/=length;return true;
}
// Read the actual whole-rig affine after the view correction. Its +Z/+X
// columns are the mounted native barrel/right axes, including world scale.
inline bool RenderedBasis(const float affine[12],const float view[12],float forward[3],float right[3]) {
    if(!forward||!right||!NativeVisualReplay::MountFinite(affine,12)
        ||!ControllerGripPose::Rigid(view))return false;
    float f[3]={},r[3]={};
    for(unsigned c=0;c<3;++c)for(unsigned k=0;k<3;++k){
        f[c]+=view[k*4+c]*affine[k*4+2];r[c]+=view[k*4+c]*affine[k*4];
    }
    if(!Normalize(f)||!Normalize(r))return false;
    const float dot=f[0]*r[0]+f[1]*r[1]+f[2]*r[2];
    if(!std::isfinite(dot)||std::fabs(dot)>.002f)return false;
    std::memcpy(forward,f,sizeof(f));std::memcpy(right,r,sizeof(r));return true;
}
// Same named runtime aim and OpenVR-to-game chart as FromBarrelPose. Native
// spread consumes FORWARD and RIGHT (not up). World-to-view rows form the
// inverse rotation's columns. Eye translation cannot affect these directions.
inline bool Basis(const float headBarrel[12], const float view[12],
    float forward[3], float right[3]) {
    if (!forward || !right || !ControllerGripPose::Rigid(headBarrel)
        || !ControllerGripPose::Rigid(view)) return false;
    const float f[3] = {-headBarrel[2], -headBarrel[6], headBarrel[10]};
    const float r[3] = {headBarrel[0], headBarrel[4], -headBarrel[8]};
    float ff[3] = {}, rr[3] = {};
    for (unsigned c=0;c<3;++c) for (unsigned k=0;k<3;++k) {
        ff[c] += view[k*4+c]*f[k]; rr[c] += view[k*4+c]*r[k];
    }
    if (!NativeVisualReplay::MountFinite(ff,3) || !NativeVisualReplay::MountFinite(rr,3)) return false;
    std::memcpy(forward,ff,sizeof(ff)); std::memcpy(right,rr,sizeof(rr)); return true;
}
}
