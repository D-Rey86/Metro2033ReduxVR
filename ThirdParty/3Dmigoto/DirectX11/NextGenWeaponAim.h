#pragma once
#include "ControllerGripPose.h"

namespace NextGenWeaponAim {
// Apply only the matching completed render's world contact. Native float4's
// fourth lane is opaque and is preserved, including when input/output alias.
inline bool ContactOrigin(const float origin[4],const float correction[12],float out[4]){
    if(!origin||!out||!ControllerGripPose::Rigid(correction)
        ||!NativeVisualReplay::MountFinite(origin,3))return false;
    float result[4];std::memcpy(result,origin,sizeof(result));
    for(unsigned r=0;r<3;++r)result[r]=correction[r*4]*origin[0]+correction[r*4+1]*origin[1]
        +correction[r*4+2]*origin[2]+correction[r*4+3];
    if(!NativeVisualReplay::MountFinite(result,3))return false;
    std::memcpy(out,result,sizeof(result));return true;
}
// C = V_rendered * inverse(V_native). The native camera point is therefore
// C.translation in rendered-eye space. The central rendered camera is -eye
// in that space. Rotate their DIFFERENCE into world space; do not subtract
// large world positions or add the eye offset to a projectile origin.
inline bool RenderedTranslation(const float view[12],const float correction[12],
    const float eye[3],float out[3]) {
    if(!out||!view||!correction||!eye||!ControllerGripPose::Rigid(view)
        ||!NativeVisualReplay::MountFinite(correction,12)
        ||!NativeVisualReplay::MountFinite(eye,3))return false;
    float relative[3],result[3]={};
    for(unsigned k=0;k<3;++k)relative[k]=-eye[k]-correction[k*4+3];
    for(unsigned c=0;c<3;++c)for(unsigned k=0;k<3;++k)
        result[c]+=view[k*4+c]*relative[k];
    if(!NativeVisualReplay::MountFinite(result,3))return false;
    std::memcpy(out,result,sizeof(result));return true;
}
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
