#pragma once
#include "NativeVisualMount.h"
#include <initializer_list>

namespace PhysicalThrowables {
// Native poses are column-major Matrix16; rendered instances are row-major
// 3x4. Physics callers require a proper rotation. Render snapshots may
// retain reflection explicitly. Material row four is never pose data.
inline bool RigidNativePose(const float* m,bool allowReflected=false){
    if(!NativeVisualReplay::MountFinite(m,16))return false;
    if(std::abs(m[3])>.0001f||std::abs(m[7])>.0001f||std::abs(m[11])>.0001f
        ||std::abs(m[15]-1)>.0001f)return false;
    for(unsigned a=0;a<3;++a)for(unsigned b=a;b<3;++b){
        double dot=0;for(unsigned r=0;r<3;++r)dot+=double(m[a*4+r])*m[b*4+r];
        if(std::abs(dot-(a==b?1.0:0.0))>.001)return false;
    }
    const double determinant=double(m[0])*(double(m[5])*m[10]-double(m[6])*m[9])
        -double(m[4])*(double(m[1])*m[10]-double(m[2])*m[9])
        +double(m[8])*(double(m[1])*m[6]-double(m[2])*m[5]);
    return std::abs((allowReflected?std::abs(determinant):determinant)-1)<.001;
}
inline bool RigidAffine(const float frame[12]){
    if(!NativeVisualReplay::MountFinite(frame,12))return false;
    float native[16]={};native[15]=1;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)native[c*4+r]=frame[r*4+c];
    return RigidNativePose(native);
}
// Use the actual first-eye view AND its viewmodel correction from one completed
// render snapshot. PatchMappedVRCameraData publishes C = V_new * inverse(V_old).
// Thus inverse(V_new) * C * submittedItem is precisely its native world pose.
// This includes tracked head translation, roomscale, crouch compensation and
// the eye offset exactly once, without rereading a transient native camera.
// Caller must qualify frame/generation/hand identity before taking the snapshot.
inline bool SubmittedItemToWorld(const float firstEyeView[12],const float firstCorrection[12],
    const float submittedItem[12],float nativePose[16],float inverseViewOut[12]=nullptr,
    bool allowReflected=false){
    using namespace NativeVisualReplay;
    if(!nativePose||!MountFinite(firstCorrection,12)||!MountFinite(submittedItem,12))return false;
    float inverseView[12],eyeItem[12],worldItem[12],result[16]={};
    if(!MountInverse(firstEyeView,inverseView))return false;
    MountMultiply(firstCorrection,submittedItem,eyeItem);
    MountMultiply(inverseView,eyeItem,worldItem);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)result[c*4+r]=worldItem[r*4+c];
    result[15]=1;
    if(!RigidNativePose(result,allowReflected))return false;
    std::memcpy(nativePose,result,sizeof(result));
    if(inverseViewOut)std::memcpy(inverseViewOut,inverseView,sizeof(inverseView));
    return true;
}
// Rotate an instantaneous PHYSICAL tracking-space linear velocity, expressed
// in metres/second, through the same head-centred render chart as the item.
// Camera/locomotion translation is deliberately absent: differentiating world
// positions across frames would turn thumbstick movement or recenter into a throw.
// Z reflection is the established TrackingItemToHead convention. Unlike pose
// orientation, a vector needs no second reflection or arbitrary model-axis flip.
inline bool TrackingVelocityToWorld(const float trackingFromHead[12],const float firstEyeView[12],
    float gameUnitsPerMetre,const float trackingVelocity[3],float worldVelocity[3]){
    using namespace NativeVisualReplay;
    if(!worldVelocity||!MountFinite(trackingVelocity,3)||!std::isfinite(gameUnitsPerMetre)
        ||gameUnitsPerMetre<=0)return false;
    float inverseHead[12],inverseView[12],local[3]={},result[3]={};
    if(!MountInverse(trackingFromHead,inverseHead)||!MountInverse(firstEyeView,inverseView))return false;
    // Require rotations, not scaled/sheared inputs. Both are existing rigid camera
    // and OpenVR pose matrices; failure must cancel, never normalize a bad frame.
    if(!RigidAffine(trackingFromHead)||!RigidAffine(firstEyeView))return false;
    for(unsigned r=0;r<3;++r){
        for(unsigned c=0;c<3;++c)local[r]+=inverseHead[r*4+c]*trackingVelocity[c];
        local[r]*=(r==2?-1.f:1.f)*gameUnitsPerMetre;
    }
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result[r]+=inverseView[r*4+c]*local[c];
    if(!MountFinite(result,3))return false;
    std::memcpy(worldVelocity,result,sizeof(result));return true;
}
// Angular velocity is an axial vector. The tracking -> native chart has one
// reflection, so spin needs the opposite sign to a linear vector. Radians per
// second are independent of world scale and camera/locomotion translation.
inline bool TrackingAngularVelocityToWorld(const float trackingFromHead[12],const float firstEyeView[12],
    const float trackingAngular[3],float worldAngular[3]){
    if(!NativeVisualReplay::MountFinite(trackingAngular,3))return false;
    const float axial[3]={-trackingAngular[0],-trackingAngular[1],-trackingAngular[2]};
    return TrackingVelocityToWorld(trackingFromHead,firstEyeView,1.f,axial,worldAngular);
}
}
