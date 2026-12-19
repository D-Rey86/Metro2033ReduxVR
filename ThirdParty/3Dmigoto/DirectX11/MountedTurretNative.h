#pragma once
#include "MountedTurretManipulation.h"

// Supported Legacy DSHK consumer layout. No module lookup, enumeration,
// physics queries, allocation or logging in Read. The adapter supplies the
// cached executable base, local player and an existing managed body reference.
namespace MountedTurretNative {
using MountedTurret::Affine;
using MountedTurret::Point;
constexpr unsigned kWeaponVtableRva = 0xa1cfa0;
struct Api {
    const unsigned char* base=nullptr;
    using Assign=void* (*)(void**,void*);
    using Use=void (*)(void*,const void*);
    using Neutral=void (*)(void*,float*,float*);
    using Rotate=void (*)(void*,float,unsigned);
    using RotateButtons=void (*)(void*,bool,bool);
    Assign assign=nullptr;
    Use press=nullptr,release=nullptr;
    Neutral neutral=nullptr;
    Rotate rotatePositive=nullptr,rotateNegative=nullptr;
    RotateButtons rotateButtons=nullptr;
    bool Initialize(const unsigned char* game){
        if(base)return base==game;
        if(!game)return false;
        __try {
            static const unsigned char reference[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x85,0xd2};
            static const unsigned char use[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x48,0x81,0xec,0x80,0x00};
            static const unsigned char orientation[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18};
            static const unsigned char rotate[]={0xf3,0x0f,0x11,0x89,0xf8,0x05,0x00,0x00};
            static const unsigned char buttons[]={0x45,0x84,0xc0,0x74,0x1a,0x84,0xd2,0x75,0x32};
            if(std::memcmp(game+0x238de0,reference,sizeof(reference))
                ||std::memcmp(game+0x235230,use,sizeof(use))
                ||std::memcmp(game+0x2353a0,use,sizeof(use))
                ||std::memcmp(game+0x36b240,orientation,sizeof(orientation))
                ||std::memcmp(game+0x3726b0,rotate,sizeof(rotate))
                ||std::memcmp(game+0x372710,rotate,sizeof(rotate))
                ||std::memcmp(game+0x372650,buttons,sizeof(buttons))
                ||*reinterpret_cast<const void* const*>(game+kWeaponVtableRva+0xe80)!=game+0x375b00
                ||*reinterpret_cast<const void* const*>(game+0xb4d390+0x1b0)!=game+0x1d6568)return false;
            assign=reinterpret_cast<Assign>(const_cast<unsigned char*>(game)+0x238de0);
            press=reinterpret_cast<Use>(const_cast<unsigned char*>(game)+0x235230);
            release=reinterpret_cast<Use>(const_cast<unsigned char*>(game)+0x2353a0);
            neutral=reinterpret_cast<Neutral>(const_cast<unsigned char*>(game)+0x36b240);
            rotatePositive=reinterpret_cast<Rotate>(const_cast<unsigned char*>(game)+0x3726b0);
            rotateNegative=reinterpret_cast<Rotate>(const_cast<unsigned char*>(game)+0x372710);
            rotateButtons=reinterpret_cast<RotateButtons>(const_cast<unsigned char*>(game)+0x372650);
            base=game;return true;
        }__except(1){return false;}
    }
};
struct Reference {
    void* cell=nullptr;
    bool Set(const Api& api,void* entity){
        if(!api.assign)return false;
        __try {api.assign(&cell,entity);return !entity||cell!=nullptr;}
        __except(1){return false;}
    }
};
// Captured from the existing typed native-angular observer, identified by the
// local player's F48/F4C pending-axis pointers. Angle itself is a native stack
// local, not player+650/654. Copy bounds immediately; their pointers are also
// native stack locals. The original scalar evaluator writes only angle and
// pending, so private values preserve the camera, its residual and HMD credit.
struct AngularBounds {
    using Evaluate=void (*)(void*,float*,float*,float,float,bool,const float*,bool,const float*,float);
    void* controller=nullptr;
    float reference=0,factor=0,multiplier=0,hard[2]={},soft[2]={};
    bool bounded=false,softActive=false,valid=false;
    bool Store(void* owner,float anchor,float speed,bool limited,const float* hardPair,
        bool soften,const float* softPair,float gain){
        valid=false;
        if(!owner||!std::isfinite(anchor)||!std::isfinite(speed)||!std::isfinite(gain)
            ||speed<=0||gain<=0||(limited&&!hardPair)||(soften&&!softPair))return false;
        __try {
            if(hardPair)std::memcpy(hard,hardPair,8);
            if(softPair)std::memcpy(soft,softPair,8);
        }__except(1){return false;}
        if((limited&&(!NativeVisualReplay::MountFinite(hard,2)||hard[0]>hard[1]))
            ||(soften&&(!NativeVisualReplay::MountFinite(soft,2)||soft[0]>soft[1])))return false;
        controller=owner;reference=anchor;factor=speed;multiplier=gain;
        bounded=limited;softActive=soften;return valid=true;
    }
    bool Apply(Evaluate evaluate,float requested,float& angle)const{
        if(!valid||!evaluate||!std::isfinite(requested)||!std::isfinite(angle))return false;
        const float scale=factor*multiplier;
        if(!std::isfinite(scale)||scale<1.e-6f)return false;
        float privateAngle=angle;
        float pending=std::remainder(requested-angle,6.2831853071795864769f)/scale;
        if(!std::isfinite(pending))return false;
        evaluate(controller,&privateAngle,&pending,reference,factor,bounded,hard,softActive,soft,multiplier);
        if(!std::isfinite(privateAngle))return false;
        angle=privateAngle;return true;
    }
};
struct Target {
    const unsigned char *reference=nullptr,*entity=nullptr,*resource=nullptr,*usable=nullptr;
    const unsigned char *player=nullptr,*playerReference=nullptr;
    bool mounted=false,available=false,attaching=false;
    Affine world,skin,hinge;
    // Exact native use component's yaw/pitch hard bounds, in radians.
    float yaw[2]={},pitch[2]={};
    float yawDegrees=0,pitchDegrees=0;
};
inline const unsigned char* Pointer(const void* p){return *static_cast<const unsigned char* const*>(p);}
inline bool Read(const Api& api,const void* localPlayer,const void* bodyReference,Target& out){
    if(!api.base||!localPlayer||!bodyReference)return false;
    __try {
        const auto game=api.base;
        const auto player=static_cast<const unsigned char*>(localPlayer);
        const auto reference=static_cast<const unsigned char*>(bodyReference);
        const auto payload=Pointer(reference);
        if(!payload)return false;
        const auto entity=payload-0xa0;
        if(Pointer(entity)!=game+kWeaponVtableRva||Pointer(entity+0xa0)!=reference)return false;
        const auto playerReference=Pointer(player+0xa0);
        if(!playerReference||Pointer(playerReference)!=player+0xa0
            ||!(*reinterpret_cast<const float*>(player+0x308)>0.f))return false;
        const auto visual=Pointer(entity+0x100);
        if(!visual||Pointer(visual)!=game+0xc0c310)return false;
        const auto name=Pointer(visual+0x70);
        static const char model[]="dynamic\\wpn\\wpn_dshk";
        if(!name||std::memcmp(name+0x14,model,sizeof(model)))return false;
        const auto resource=Pointer(visual+0x100);
        const auto skin=resource?reinterpret_cast<const float*>(Pointer(resource+0x50)):nullptr;
        if(!resource||resource[0x89]!=19||!skin)return false;
        const auto usableReference=Pointer(entity+0x4b8);
        const auto usablePayload=usableReference?Pointer(usableReference):nullptr;
        const auto usable=usablePayload?usablePayload-0x88:nullptr;
        if(!usable||Pointer(usable)!=game+0xb4d390||Pointer(usable+0x88)!=usableReference
            ||Pointer(usable+0x180)!=reference)return false;
        Target next;next.reference=reference;next.entity=entity;next.resource=resource;
        next.usable=usable;next.player=player;next.playerReference=playerReference;
        const auto matrix=reinterpret_cast<const float*>(entity+0xc0);
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)next.world.m[r*4+c]=matrix[c*4+r];
        std::memcpy(next.hinge.m,skin+16*36,48);
        std::memcpy(next.skin.m,skin+16*36+12,48);
        if(!ControllerGripPose::Rigid(next.world.m)||!ControllerGripPose::Rigid(next.hinge.m)
            ||!ControllerGripPose::Rigid(next.skin.m))return false;
        std::memcpy(next.yaw,usable+0x168,8);std::memcpy(next.pitch,usable+0x170,8);
        if(!NativeVisualReplay::MountFinite(next.yaw,2)||!NativeVisualReplay::MountFinite(next.pitch,2)
            ||next.yaw[0]>next.yaw[1]||next.pitch[0]>next.pitch[1])return false;
        next.yawDegrees=*reinterpret_cast<const float*>(entity+0x6b8);
        next.pitchDegrees=*reinterpret_cast<const float*>(entity+0x6bc);
        if(!std::isfinite(next.yawDegrees)||!std::isfinite(next.pitchDegrees))return false;
        const auto owner=Pointer(entity+0x4c0);
        const auto ownerPayload=owner?Pointer(owner):nullptr;
        const bool usingGun=entity[0x4b3]!=0;
        const bool owned=owner==playerReference&&ownerPayload==player+0xa0;
        next.mounted=usingGun&&owned&&(*reinterpret_cast<const unsigned*>(entity+0x4a0)&16)
            &&Pointer(player+0xf78)==reference&&*reinterpret_cast<const unsigned short*>(player+0xf90)==0xffff;
        next.attaching=usingGun&&owned&&!next.mounted&&Pointer(player+0xf78)==reference
            &&*reinterpret_cast<const unsigned short*>(player+0xf90)==0xffff;
        // An NPC-owned or transitioning mount is never a grab candidate.
        next.available=next.mounted||(!usingGun&&(!ownerPayload||owned));
        if(Pointer(reference)!=payload||Pointer(entity+0x100)!=visual
            ||Pointer(visual+0x100)!=resource)return false;
        out=next;return true;
    }__except(1){return false;}
}
inline bool ReadMounted(const Api& api,const void* localPlayer,Target& out){
    if(!localPlayer)return false;
    __try {
        const auto p=static_cast<const unsigned char*>(localPlayer);
        const auto reference=Pointer(p+0xf78);
        return reference&&*reinterpret_cast<const unsigned short*>(p+0xf90)==0xffff
            &&Read(api,localPlayer,reference,out)&&out.mounted;
    }__except(1){return false;}
}
inline const unsigned char* TrolleyPlatform(const Api& api,const Target& target){
    if(!api.base||!target.entity)return nullptr;
    __try {
        const auto ref=Pointer(target.entity+0x118);
        const auto payload=ref?Pointer(ref):nullptr;
        if(!payload)return nullptr;
        const auto platform=payload-0xa0;
        if(Pointer(platform)!=api.base+0xa1e050||Pointer(platform+0xa0)!=ref)return nullptr;
        const auto visual=Pointer(platform+0x100);
        const auto name=visual?Pointer(visual+0x70):nullptr;
        static const char model[]="dynamic\\wpn\\bashnya";
        return name&&std::memcmp(name+0x14,model,sizeof(model))==0?platform:nullptr;
    }__except(1){return nullptr;}
}
// The qualified bashnya update integrates and wraps this angle in degrees.
inline bool PlatformAngle(const unsigned char* platform,float& angle){
    if(!platform)return false;
    __try {
        angle=*reinterpret_cast<const float*>(platform+0x5f0);
        return std::isfinite(angle)&&std::abs(angle)<=360.f;
    }__except(1){return false;}
}
inline bool TrolleyMounted(const Api& api,const Target& target){return target.mounted&&TrolleyPlatform(api,target)!=nullptr;}
inline bool ReadFocusedStationary(const Api& api,const unsigned char* player,Target& focused){
    if(!api.base||!player)return false;
    __try {
        const auto reference=Pointer(player+0x10a8);
        const auto payload=reference?Pointer(reference):nullptr;
        if(!payload||Pointer(payload-0xa0)!=api.base+kWeaponVtableRva)return false;
        return Read(api,player,reference,focused)&&!TrolleyPlatform(api,focused);
    }__except(1){return false;}
}
inline bool IdleLookTarget(const Api& api,const void* localPlayer){
    if(!localPlayer)return false;
    __try {
        const auto p=static_cast<const unsigned char*>(localPlayer);Target current;
        return *reinterpret_cast<const unsigned short*>(p+0xf90)==0xffff
            &&Read(api,p,Pointer(p+0xf78),current)
            &&current.available&&!current.mounted&&!current.attaching;
    }__except(1){return false;}
}
inline bool Entering(const Target& target){
    if(!target.entity||!target.attaching)return false;
    __try {
        const unsigned phase=*reinterpret_cast<const unsigned*>(target.entity+0x4a0);
        return phase==0x81||phase==0x82;
    }__except(1){return false;}
}
inline bool StillMounted(const Api& api,const Target& target){
    if(!api.base||!target.player||!target.entity||!target.reference)return false;
    __try {
        const auto p=target.player;const auto t=target.entity;
        return Pointer(target.reference)==t+0xa0&&Pointer(t)==api.base+kWeaponVtableRva
            &&Pointer(t+0xa0)==target.reference&&Pointer(p+0xf78)==target.reference
            &&*reinterpret_cast<const unsigned short*>(p+0xf90)==0xffff
            &&Pointer(t+0x4c0)==target.playerReference&&Pointer(target.playerReference)==p+0xa0
            &&t[0x4b3]&&(*reinterpret_cast<const unsigned*>(t+0x4a0)&16);
    }__except(1){return false;}
}
inline bool StillHandContext(const Api& api,const Target& target,bool ownsGrip){
    if(StillMounted(api,target))return true;
    if(!ownsGrip||!api.base||!target.player||!target.entity||!target.reference)return false;
    __try {
        const auto p=target.player;const auto t=target.entity;
        if(Pointer(target.reference)!=t+0xa0||Pointer(t)!=api.base+kWeaponVtableRva
            ||Pointer(t+0xa0)!=target.reference||Pointer(p+0xa0)!=target.playerReference
            ||Pointer(target.playerReference)!=p+0xa0)return false;
        const auto owner=Pointer(t+0x4c0);
        const auto ownerPayload=owner?Pointer(owner):nullptr;
        const bool local=owner==target.playerReference&&ownerPayload==p+0xa0;
        if(t[0x4b3])return local&&Pointer(p+0xf78)==target.reference
            &&*reinterpret_cast<const unsigned short*>(p+0xf90)==0xffff;
        return !ownerPayload||local;
    }__except(1){return false;}
}
inline bool WorldFromPose(const Target& target,float out[12]){
    NativeVisualReplay::MountMultiply(target.world.m,target.skin.m,out);
    return ControllerGripPose::Rigid(out);
}
inline bool RenderWorldFromPose(const Target& target,float out[12],float rendered[12]){
    if(!target.entity)return false;
    __try {
        // Native +D7B0 publishes three fixed render entries at entity+88.
        // Each entry holds current/previous row-major world affines (96 bytes),
        // with its visual reference at +120. The moving entity's C0 transform
        // can already belong to the next simulation step when these are drawn.
        const auto packet=Pointer(target.entity+0x88);
        const auto visual=Pointer(target.entity+0x100);
        if(!packet||!visual)return false;
        const auto count=*reinterpret_cast<const unsigned*>(packet+0x138);
        if(count==0||count>3)return false;
        for(unsigned i=0;i<count;++i){
            if(Pointer(packet+0x120+i*8)!=visual)continue;
            float world[12];std::memcpy(world,packet+i*96,sizeof(world));
            if(!ControllerGripPose::Rigid(world)||Pointer(target.entity+0x88)!=packet
                ||Pointer(target.entity+0x100)!=visual)return false;
            std::memcpy(rendered,world,sizeof(world));
            NativeVisualReplay::MountMultiply(world,target.skin.m,out);
            return ControllerGripPose::Rigid(out);
        }
    }__except(1){}
    return false;
}
}
