#pragma once
#include "HandArmIK.h"
#include "HandFingerPose.h"

// Geometric bridge from an actual completed native chain to a supplied IK
// solution. No torso estimate, rig indices, twist fractions, controller input,
// persistent state or render hooks. The adapter owns those separate contracts.
namespace HandArmRetarget {
using HandArmIK::Vector;
using HandArmIK::Add;
using HandArmIK::Subtract;
using HandArmIK::Scale;
using HandArmIK::Dot;
using HandArmIK::Length;
using HandArmIK::Normalize;
using HandArmIK::Finite;
using HandFingerPose::Affine;
inline Vector Cross(Vector a,Vector b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline Vector Point(const Affine& m,Vector p){
    return {m.m[0]*p.x+m.m[1]*p.y+m.m[2]*p.z+m.m[3],
        m.m[4]*p.x+m.m[5]*p.y+m.m[6]*p.z+m.m[7],
        m.m[8]*p.x+m.m[9]*p.y+m.m[10]*p.z+m.m[11]};
}
inline bool Basis(Vector direction,Vector normal,Affine& out){
    Vector x,y,z;
    if(!Normalize(direction,x)||!HandArmIK::ProjectBend(normal,x,y)
        ||!Normalize(Cross(x,y),z))return false;
    Affine next={{float(x.x),float(y.x),float(z.x),0,
        float(x.y),float(y.y),float(z.y),0,float(x.z),float(y.z),float(z.z),0}};
    if(!HandFingerPose::Rigid(next))return false;out=next;return true;
}
// Move the pivot and endpoint together. The target endpoint is relative to
// the target pivot; using the old pivot here would count translation twice.
inline bool SegmentDelta(Vector fromStart,Vector fromEnd,Vector fromNormal,
    Vector toStart,Vector toEnd,Vector toNormal,Affine& out){
    if(!Finite(fromStart)||!Finite(fromEnd)||!Finite(toStart)||!Finite(toEnd))return false;
    const Vector oldDirection=Subtract(fromEnd,fromStart),newDirection=Subtract(toEnd,toStart);
    const double oldLength=Length(oldDirection),newLength=Length(newDirection);
    if(!std::isfinite(oldLength)||!std::isfinite(newLength)||oldLength<=0||newLength<=0
        ||std::fabs(oldLength-newLength)>1e-5*(1+oldLength))return false;
    Affine oldBasis,newBasis,next={};
    if(!Basis(oldDirection,fromNormal,oldBasis)||!Basis(newDirection,toNormal,newBasis))return false;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)
        for(unsigned k=0;k<3;++k)next.m[r*4+c]+=newBasis.m[r*4+k]*oldBasis.m[c*4+k];
    const Vector rotated=Point(next,fromStart),shift=Subtract(toStart,rotated);
    next.m[3]=float(shift.x);next.m[7]=float(shift.y);next.m[11]=float(shift.z);
    if(!HandFingerPose::Rigid(next))return false;out=next;return true;
}
struct Source { Vector shoulder,elbow,wrist,normal; };
struct Deltas { Affine upper,lower; };
inline bool Build(const Source& source,Vector shoulder,const HandArmIK::Result& solved,Deltas& out){
    // Tracked hands remain authoritative. A clamped endpoint may not silently
    // become the hand target; caller must resolve reach policy or omit the arm.
    if(solved.reachClamped)return false;
    Vector normal;
    if(!Normalize(Scale(Cross(solved.reachDirection,solved.bendDirection),-1),normal))return false;
    Deltas next;
    if(!SegmentDelta(source.shoulder,source.elbow,source.normal,shoulder,solved.elbow,normal,next.upper)
        ||!SegmentDelta(source.elbow,source.wrist,source.normal,solved.elbow,solved.wrist,normal,next.lower))return false;
    out=next;return true;
}
// Extract only pronation about the supplied segment axis from a residual
// proper rotation. A 180-degree swing perpendicular to that axis has no
// unique twist; reject it rather than manufacturing one.
inline bool Twist(const Affine& residual,Vector direction,double& angle){
    Vector axis;
    if(!HandFingerPose::Rigid(residual)||!Normalize(direction,axis))return false;
    const auto q=HandFingerPose::Rotation(residual);
    double projected=q.x*axis.x+q.y*axis.y+q.z*axis.z,w=q.w;
    if(w<0){w=-w;projected=-projected;}
    if(std::hypot(w,projected)<=64*std::numeric_limits<float>::epsilon())return false;
    const double next=2*std::atan2(projected,w);
    if(!std::isfinite(next))return false;angle=next;return true;
}
inline bool UnwrapNear(double wrapped,double previous,double& out){
    if(!std::isfinite(wrapped)||!std::isfinite(previous))return false;
    const double tau=2*std::acos(-1.0),next=previous+std::remainder(wrapped-previous,tau);
    if(!std::isfinite(next))return false;out=next;return true;
}
inline bool TwistAtPivot(Vector direction,Vector pivot,double angle,Affine& out){
    Vector axis;
    if(!Finite(pivot)||!Normalize(direction,axis)||!std::isfinite(angle))return false;
    const double half=angle*.5,sine=std::sin(half);
    const HandFingerPose::Quaternion q={float(axis.x*sine),float(axis.y*sine),float(axis.z*sine),float(std::cos(half))};
    const float zero[3]={};Affine next=HandFingerPose::Transform(q,zero);
    const Vector shift=Subtract(pivot,Point(next,pivot));
    next.m[3]=float(shift.x);next.m[7]=float(shift.y);next.m[11]=float(shift.z);
    if(!HandFingerPose::Rigid(next))return false;out=next;return true;
}
}
