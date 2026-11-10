#pragma once
#include "HandFingerPose.h"
#include "ControllerGripPose.h"
#include <cstdint>

// Value-only manipulation policy. The native adapter owns object lifetimes,
// tracking identity, input dispatch, aim limits and the actual animated gun.
namespace MountedTurret {
using Affine = HandFingerPose::Affine;
struct Point { float x=0,y=0,z=0; };
inline Point Sub(Point a,Point b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Point Add(Point a,Point b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Point Mul(Point a,float f){return {a.x*f,a.y*f,a.z*f};}
inline float Dot(Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Point Cross(Point a,Point b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline bool Normalize(Point& p){
    const float length=Dot(p,p);
    if(!std::isfinite(length)||length<1.e-8f)return false;
    p=Mul(p,1.f/std::sqrt(length));return true;
}
inline Point Transform(const float a[12],Point p){
    return {a[0]*p.x+a[1]*p.y+a[2]*p.z+a[3],
        a[4]*p.x+a[5]*p.y+a[6]*p.z+a[7],
        a[8]*p.x+a[9]*p.y+a[10]*p.z+a[11]};
}
inline Point Vector(const float a[12],Point p){
    return {a[0]*p.x+a[1]*p.y+a[2]*p.z,
        a[4]*p.x+a[5]*p.y+a[6]*p.z,
        a[8]*p.x+a[9]*p.y+a[10]*p.z};
}
inline bool Near(Point a,Point b,float radius){
    const auto d=Sub(a,b);const float n=Dot(d,d);
    return std::isfinite(n)&&std::isfinite(radius)&&radius>0&&n<=radius*radius;
}
inline Point Aim(float pitch,float yaw){
    const float c=std::cos(pitch);
    return {c*std::sin(yaw),-std::sin(pitch),c*std::cos(yaw)};
}
inline bool Euler(Point direction,float out[3]){
    if(!out||!Normalize(direction))return false;
    out[0]=std::atan2(-direction.y,std::sqrt(direction.x*direction.x+direction.z*direction.z));
    out[1]=std::atan2(direction.x,direction.z);return true;
}
// A grasp manipulates a direction about the measured pitch hinge. This is an
// input mapping, not a replacement gun transform: the native two-axis solver
// still applies its limits/damping/animation. Rebase on a change of held hands
// so adding/releasing a second hand cannot move the requested aim by itself.
struct AimAnchor {
    Point pivot,ray,direction;
    bool valid=false;
    bool Store(const float worldFromGun[12],Point hinge,Point worldPoint,const float angles[3]){
        valid=false;float inverse[12];
        if(!ControllerGripPose::Rigid(worldFromGun)||!angles
            ||!NativeVisualReplay::MountFinite(angles,3)
            ||!NativeVisualReplay::MountInverse(worldFromGun,inverse))return false;
        pivot=hinge;ray=Sub(Transform(inverse,worldPoint),pivot);
        direction=Vector(inverse,Aim(angles[0],angles[1]));
        return valid=Normalize(ray)&&Normalize(direction);
    }
    bool Get(const float worldFromGun[12],Point worldPoint,float out[3])const{
        float inverse[12];
        if(!valid||!out||!ControllerGripPose::Rigid(worldFromGun)
            ||!NativeVisualReplay::MountInverse(worldFromGun,inverse))return false;
        Point next=Sub(Transform(inverse,worldPoint),pivot);
        if(!Normalize(next))return false;
        const float dot=Dot(ray,next);
        // Going through/behind the hinge is a lost grasp, not a 180-degree
        // barrel jump. A fresh grip edge is required after adapter cancellation.
        if(!std::isfinite(dot)||dot<=0)return false;
        Point imaginary=Cross(ray,next);const float real=1.f+dot;
        const float norm=std::sqrt(Dot(imaginary,imaginary)+real*real);
        imaginary=Mul(imaginary,1.f/norm);const float w=real/norm;
        const Point twice=Mul(Cross(imaginary,direction),2.f);
        const Point rotated=Add(direction,Add(Mul(twice,w),Cross(imaginary,twice)));
        return Euler(Vector(worldFromGun,rotated),out);
    }
};

struct Grips {
    bool held[2]={},wasDown[2]={},needsNeutral[2]={true,true};
    unsigned pressedFrame[2]={~0u,~0u};
    unsigned Mask()const{return unsigned(held[0])|unsigned(held[1])*2;}
    void Cancel(const bool down[2]){
        for(unsigned i=0;i<2;++i){held[i]=false;wasDown[i]=down[i];needsNeutral[i]=true;pressedFrame[i]=~0u;}
    }
    void Update(unsigned frame,bool allowed,const bool valid[2],const bool down[2],const bool contactInside[2]){
        for(unsigned i=0;i<2;++i){
            if(!allowed||!valid[i]){held[i]=false;needsNeutral[i]=true;pressedFrame[i]=~0u;}
            else if(!down[i]){held[i]=false;needsNeutral[i]=false;pressedFrame[i]=~0u;}
            else if(!needsNeutral[i]){
                if(!wasDown[i])pressedFrame[i]=frame;
                // The existing collision solve can discover a contact after
                // this frame's input poll. Admit that one completed frame.
                if(!held[i]&&contactInside[i]&&pressedFrame[i]!=~0u&&frame-pressedFrame[i]<=1)held[i]=true;
            }
            wasDown[i]=down[i];
        }
    }
};

struct Pose {
    bool valid=false;
    Affine grips[2],skin[56];
    bool Decode(const void* bytes,size_t size){
        valid=false;
        if(!bytes||size!=16+58*48)return false;
        const auto p=static_cast<const unsigned char*>(bytes);std::uint32_t header[3];
        std::memcpy(header,p+4,12);
        if(std::memcmp(p,"MTP1",4)||header[0]!=1||header[1]!=56||header[2]!=2)return false;
        std::memcpy(grips,p+16,sizeof(grips));std::memcpy(skin,p+16+sizeof(grips),sizeof(skin));
        for(const auto& grip:grips)if(!ControllerGripPose::Orthogonal(grip.m,true))return false;
        for(const auto& bone:skin)if(!ControllerGripPose::Rigid(bone.m))return false;
        return valid=true;
    }
    bool OppositeGripParent(unsigned side,float out[12])const{
        if(!valid||side>1||!out)return false;
        float inverse[12],other[12];
        if(!NativeVisualReplay::MountInverse(grips[side].m,inverse))return false;
        std::memcpy(other,grips[side^1].m,48);
        NativeVisualReplay::ReflectLocalX(other);
        NativeVisualReplay::MountMultiply(other,inverse,out);
        return ControllerGripPose::Orthogonal(out,true)&&NativeVisualReplay::ReversesWinding(out);
    }
    bool Apply(unsigned family,bool left,float* palette,unsigned floats)const{
        // Exact named-bone compact palettes, independently audited per outfit.
        // Entries are skeleton indices; the slot determines its three rows.
        static const unsigned char normal[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,17,18,19,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,41,42,43};
        static const unsigned char armory[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,17,18,19,21,22,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,41,42,43,45,46};
        static const unsigned char late[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46};
        static const unsigned char opening[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,21,22,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,45,46};
        static const unsigned char* const maps[]={normal,armory,late,opening};
        static const unsigned counts[]={sizeof(normal),sizeof(armory),sizeof(late),sizeof(opening)};
        if(!valid||family>=4||!palette||floats<4+counts[family]*12)return false;
        for(unsigned slot=0;slot<counts[family];++slot){
            const unsigned bone=maps[family][slot];
            if((bone<24)==left)std::memcpy(palette+4+slot*12,skin[bone].m,48);
        }
        return true;
    }
};
}
