#pragma once
#include "ManualReloadBreakAction.h"
#include "ManualReloadVisual.h"

namespace ManualReloadDuplet {
using namespace NativeVisualReplay;
constexpr float OpenAngle=1.8611f; // Native state9 ->76/77 open stop, both reloads.
constexpr float UsableAngle=1.4f;
enum class BarrelAttachment { None, Long, Quad, Suppressor, Laser };
constexpr unsigned BarrelAttachmentSlots = 3;

inline BarrelAttachment AttachmentKind(unsigned indices){
    switch(indices){
    case 708: case 366: return BarrelAttachment::Long;
    case 5232: case 1731: case 501: return BarrelAttachment::Quad;
    case 792: case 96: return BarrelAttachment::Suppressor;
    case 1392: case 114: case 24: case 36: return BarrelAttachment::Laser;
    default: return BarrelAttachment::None;
    }
}
inline unsigned AttachmentPartSlot(unsigned indices){
    switch(indices){
    case 708: case 5232: case 792: case 1392: return 0;
    case 366: case 1731: case 96: case 114: return 1;
    case 36: return 3;
    default: return 2;
    }
}
inline bool LaserModelMatches(const unsigned char* sha){
    static constexpr unsigned char expected[]={
        0x27,0x96,0xe4,0xcf,0xb4,0x54,0xb3,0x61,0x0c,0xce,0x47,0xf6,0xe0,0xd6,0x62,0xb5,
        0x05,0x5f,0x5e,0x96,0xc5,0xd3,0x39,0x4d,0x31,0x7c,0x37,0x67,0x6a,0xda,0x9a,0x2b
    };
    return sha&&!std::memcmp(sha,expected,sizeof(expected));
}
inline bool SuppressorModelMatches(const unsigned char* sha){
    static constexpr unsigned char expected[]={
        0xea,0x02,0x61,0xce,0xb7,0x02,0x86,0xbd,0x1d,0x90,0xf4,0x93,0xfd,0x66,0xd0,0xb7,
        0xe8,0x9a,0x0b,0x94,0x5c,0x0c,0x40,0x29,0x2a,0x14,0x5a,0x17,0xb6,0x6f,0xb3,0xdd
    };
    return sha&&!std::memcmp(sha,expected,sizeof(expected));
}
inline bool LongBarrelModelMatches(const unsigned char* sha){
    static constexpr unsigned char expected[]={
        0x34,0xda,0x29,0xff,0xdf,0xe4,0x60,0xdd,0xab,0x70,0x9b,0x97,0x18,0x5e,0xa5,0xb1,
        0x6e,0xbd,0x34,0x9a,0x4e,0x5c,0x92,0x25,0x22,0x44,0x7b,0x37,0x28,0x5c,0x4b,0x90
    };
    return sha&&!std::memcmp(sha,expected,sizeof(expected));
}
inline unsigned Bones(unsigned indices){return indices==11229?11u:indices==4716?3u:indices==1056?8u:0u;}
inline bool Part(unsigned indices,std::uint64_t vertex,std::uint64_t pixel){return Bones(indices)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;}
inline unsigned Global(unsigned indices,unsigned local){
    static constexpr unsigned body[]={0,1,2,3,4,8,9,20,21,23,24},detail[]={3,4,20};
    return indices==11229&&local<11?body[local]:indices==4716&&local<3?detail[local]:indices==1056&&local<8?local+10:~0u;
}
inline const float* ShellGrip(){
    // Thumb and index pinch with the insertion end pointing out of the hand.
    static constexpr float m[]={
        .579724311829f,-.710973203182f,.398041248322f,.070453710854f,
        -.507863879204f,-.697295188904f,-.505819797516f,.087842889130f,
        .637176573277f,.091085255146f,-.765316605568f,.085113935173f
    };return m;
}
inline void ShellCurls(float out[5]){
    static constexpr float curls[]={.075817629695f,.726461291313f,.341129392385f,0,0};std::memcpy(out,curls,sizeof(curls));
}
inline bool NearClosedBarrels(const float point[3], float radius){
    if(!MountFinite(point,3)||!std::isfinite(radius)||radius<=0)return false;
    static constexpr float low[]={-.0435791015625f,.022705078125f,.1029052734375f},high[]={.043212890625f,.123779296875f,.5064697265625f};
    float distance=0;
    for(unsigned r=0;r<3;++r){const float value=point[r];
        const float delta=value<low[r]?low[r]-value:value>high[r]?value-high[r]:0;distance+=delta*delta;}
    return distance<=radius*radius;
}
inline bool ClosedBarrelPoint(const float localReference[12], float currentAngle, float point[3]){
    if(!MountFinite(localReference,12))return false;
    if(currentAngle==0.f){
        for(unsigned r=0;r<3;++r)point[r]=localReference[r*4+3];
        return true;
    }
    float hinge[12],inverse[12],relative[12];
    if(!ManualReloadBreakAction::Hinge(currentAngle,hinge)||!MountInverse(hinge,inverse))return false;
    MountMultiply(inverse,localReference,relative);
    for(unsigned r=0;r<3;++r)point[r]=relative[r*4+3];
    return true;
}
inline bool NearBarrel(const float localReference[12],float currentAngle,float radius){
    float point[3];
    return ClosedBarrelPoint(localReference,currentAngle,point)&&NearClosedBarrels(point,radius);
}
inline const float* ForeEndGrip(){
    // Centre of the native under-barrel grip at the receiver's 214.6–221.9 mm section.
    static constexpr float centre[] = {-.00018310546875f, .0435791015625f, .21826171875f};
    return centre;
}
inline bool NearForeEndGrip(const float point[3], float radius){
    // Bounds of the welded wooden fore-end mesh on native barrel bone 24.
    // The barrel tubes start above the wood, so keep that face a hard limit.
    static constexpr float low[] = {-.019775390625f, .0362548828125f, .13623046875f};
    static constexpr float high[] = {.0194091796875f, .0794677734375f, .2691650390625f};
    if (!MountFinite(point, 3) || !std::isfinite(radius) || radius <= 0.f || point[1] > high[1])
        return false;
    float distance = 0;
    for (unsigned r = 0; r < 3; ++r) {
        const float nearest = (std::max)(low[r], (std::min)(point[r], high[r]));
        const float delta = point[r] - nearest;
        distance += delta * delta;
    }
    return distance <= radius * radius;
}
inline bool NearHingedForeEnd(const float localReference[12], float angle, float radius){
    float point[3];
    return ClosedBarrelPoint(localReference,angle,point)&&NearForeEndGrip(point,radius);
}
inline void ShellSupply(float scale,float out[12]){
    // The native cartridge's +Z is its insertion direction. Stand that axis
    // vertically in the same calibrated open-top pouch; expose its upper end.
    const float m[]={scale,0,0,.01995849609375f*scale,0,0,scale,-.1165673828125f*scale,
        0,-scale,0,.09796142578125f*scale};std::memcpy(out,m,sizeof(m));
}
inline void Socket(unsigned side,float out[12]){
    const float m[]={1,0,0,side?.01922607421875f:-.01995849609375f,
        0,1,0,.09796142578125f,0,0,1,.1065673828125f};std::memcpy(out,m,sizeof(m));
}
inline bool SeatNear(const float receiver[12],float angle,const float shell[12],unsigned side,float* squaredDistance=nullptr){
    if(squaredDistance)*squaredDistance=(std::numeric_limits<float>::infinity)();
    if(side>=2||!MountFinite(receiver,12)||!MountFinite(shell,12))return false;
    float hinge[12],barrel[12],datum[12],socket[12];
    if(!ManualReloadBreakAction::Hinge(angle,hinge))return false;
    MountMultiply(receiver,hinge,barrel);Socket(side,datum);MountMultiply(barrel,datum,socket);
    constexpr float tip[]={-.01995849609375f,.09796142578125f,.179443359375f};
    float distance=0;
    for(unsigned r=0;r<3;++r){float point=shell[r*4+3];for(unsigned c=0;c<3;++c)point+=shell[r*4+c]*tip[c];
        const float error=point-socket[r*4+3];distance+=error*error;}
    float a=0,b=0,dot=0;
    for(unsigned r=0;r<3;++r){a+=receiver[r*4]*receiver[r*4];b+=shell[r*4+2]*shell[r*4+2];dot+=barrel[r*4+2]*shell[r*4+2];}
    const bool within=a>0&&b>0&&distance<=ManualReload::LooseRoundSeatRadiusSquared*a&&dot>=.5f*std::sqrt(a*b);
    if(within&&squaredDistance)*squaredDistance=distance/a;return within;
}
inline bool Patch(unsigned indices,float* palette,unsigned size,const float root[12],float angle,unsigned ejected,unsigned live,bool quad=false){
    const unsigned count=Bones(indices);
    if(!count||!palette||size<4+12*count||size>1024||!MountFinite(root,12))return false;
    if(angle==0&&!ejected)return false;
    float hinge[12],inverse[12],moving[12],delta[12];
    if(!ManualReloadBreakAction::Hinge(angle,hinge)||!MountInverse(root,inverse))return false;
    MountMultiply(root,hinge,moving);MountMultiply(moving,inverse,delta);
    bool modified=false;
    for(unsigned local=0;local<count;++local){const unsigned bone=Global(indices,local);auto* matrix=palette+4+12*local;
        if(bone>=10&&bone<=17){
            // Native loading-hand rounds are replaced by the independently held
            // unit. Loaded/spent lower-barrel shells retain independent sides.
            const unsigned side=bone==14?0:bone==16?1:quad&&bone==15?2:quad&&bone==17?3:4;
            if(side==4||(ejected&(1u<<side))){if(!ManualReloadVisual::Zero(matrix)){std::memset(matrix,0,48);modified=true;}}
            else if(live&(1u<<side)){std::memcpy(matrix,moving,48);modified=true;}
            else if(angle!=0&&!ManualReloadVisual::Zero(matrix)){MountMultiply(delta,matrix,matrix);modified=true;}
        }else if(bone==24&&angle!=0&&!ManualReloadVisual::Zero(matrix)){MountMultiply(delta,matrix,matrix);modified=true;}
    }
    return modified;
}
}
