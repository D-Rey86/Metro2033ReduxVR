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
inline bool PositiveAffine(const Affine& a){
    if(!HandFingerPose::Finite(a))return false;
    const double det=double(a.m[0])*(double(a.m[5])*a.m[10]-double(a.m[6])*a.m[9])
        -double(a.m[1])*(double(a.m[4])*a.m[10]-double(a.m[6])*a.m[8])
        +double(a.m[2])*(double(a.m[4])*a.m[9]-double(a.m[5])*a.m[8]);
    return std::isfinite(det)&&det>0;
}
inline bool StretchAtPivot(const Affine& rigid,Vector direction,double scale,Affine& out){
    Vector axis;
    if(!HandFingerPose::Rigid(rigid)||!Normalize(direction,axis)||!std::isfinite(scale)||scale<=0)return false;
    if(scale==1){out=rigid;return true;}
    const double v[3]={axis.x,axis.y,axis.z};Affine next=rigid;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){
        double value=0;for(unsigned k=0;k<3;++k)value+=((r==k?1.:0.)+(scale-1)*v[r]*v[k])*rigid.m[k*4+c];
        next.m[r*4+c]=float(value);
    }
    if(!PositiveAffine(next))return false;out=next;return true;
}
struct StretchDeltas { Deltas rigid,scaled; double factors[2]={1,1}; Vector axes[2]; };
inline bool BuildStretch(const Source& source,Vector shoulder,const HandArmIK::Result& solved,StretchDeltas& out){
    if(solved.reachClamped)return false;
    Vector normal;if(!Normalize(Scale(Cross(solved.reachDirection,solved.bendDirection),-1),normal))return false;
    const Vector starts[2]={source.shoulder,source.elbow},ends[2]={source.elbow,source.wrist};
    const Vector targets[2]={shoulder,solved.elbow},tips[2]={solved.elbow,solved.wrist};
    StretchDeltas next;Affine* rigid[2]={&next.rigid.upper,&next.rigid.lower};Affine* scaled[2]={&next.scaled.upper,&next.scaled.lower};
    for(unsigned i=0;i<2;++i){
        const double oldLength=Length(Subtract(ends[i],starts[i])),newLength=Length(Subtract(tips[i],targets[i]));
        if(!std::isfinite(oldLength)||oldLength<=0||!std::isfinite(newLength)||newLength<=0
            ||!Normalize(Subtract(tips[i],targets[i]),next.axes[i]))return false;
        next.factors[i]=newLength/oldLength;
        if(!SegmentDelta(starts[i],ends[i],source.normal,targets[i],Add(targets[i],Scale(next.axes[i],oldLength)),normal,*rigid[i])
            ||!StretchAtPivot(*rigid[i],next.axes[i],next.factors[i],*scaled[i]))return false;
        // StretchAtPivot preserves the matrix's translation. Segment delta's
        // translation is not its pivot, so explicitly map the original root.
        const Vector point=Point(*scaled[i],starts[i]),shift=Subtract(targets[i],point);
        scaled[i]->m[3]+=float(shift.x);scaled[i]->m[7]+=float(shift.y);scaled[i]->m[11]+=float(shift.z);
    }
    out=next;return true;
}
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
inline bool ContinuousTwist(const Affine& residual,Vector direction,const double* previous,double& out,bool& held){
    Vector axis;
    if(!HandFingerPose::Rigid(residual)||!Normalize(direction,axis)||(previous&&!std::isfinite(*previous)))return false;
    double next;bool fallback=false;
    if(Twist(residual,axis,next)) {
        if(previous&&!UnwrapNear(next,*previous,next))return false;
    }else { next=previous?*previous:0.;fallback=true; }
    out=next;held=fallback;return true;
}
inline double SleeveAngularStep(double seconds){
    // Bound rotation to two revolutions per second, even across a frame stall.
    return 4*std::acos(-1.0)*(seconds>.05?.05:seconds);
}
struct SleeveTwist {
    double input=0;
    double angle=0;
    Vector cuffRotation={};
    bool cuffValid=false;
};
constexpr double SleeveHalfTurn=3.14159265358979323846;
constexpr double SleeveTwistTail=SleeveHalfTurn/4;
constexpr double SleeveTwistLimit=SleeveHalfTurn+SleeveTwistTail;

inline bool BoundedSleeveTwist(const Affine& residual,Vector direction,const SleeveTwist* previous,
    double seconds,SleeveTwist& out,bool& held){
    Vector axis;
    constexpr double fullTurn=2*SleeveHalfTurn;
    if(!HandFingerPose::Rigid(residual)||!Normalize(direction,axis)
        ||!std::isfinite(seconds)||seconds<0
        ||(previous&&(!std::isfinite(previous->input)||std::fabs(previous->input)>fullTurn
            ||!std::isfinite(previous->angle)||std::fabs(previous->angle)>SleeveTwistLimit)))return false;
    double wrapped;
    if(!Twist(residual,axis,wrapped)){
        out=previous?*previous:SleeveTwist{};
        held=true;return true;
    }

    // A half-turn changes the sign of the principal angle. Follow the
    // observed direction through that seam before applying fractional twist.
    double input=wrapped;
    if(previous&&!UnwrapNear(wrapped,previous->input,input))return false;
    // A deliberate full controller revolution returns to the neutral branch.
    // Keeping that turn would wind fractional sleeve bones by different amounts.
    if(std::fabs(input)>=fullTurn-64*std::numeric_limits<float>::epsilon())input=wrapped;

    double angle=input;
    const double beyondHalfTurn=std::fabs(input)-SleeveHalfTurn;
    if(beyondHalfTurn>0){
        // Preserve the response at the seam and taper the additional rotation.
        angle=std::copysign(SleeveHalfTurn+beyondHalfTurn/(1+beyondHalfTurn/SleeveTwistTail),input);
    }
    if(previous){
        const double step=SleeveAngularStep(seconds);
        const double delta=angle-previous->angle;
        if(delta>step)angle=previous->angle+step;
        else if(delta < -step)angle=previous->angle-step;
    }
    out={input,angle};held=false;return true;
}
inline bool StablePole(Vector pole,Vector reach,const Affine& body,Vector& out){
    Vector direction,projected;
    if(!Finite(pole)||!Normalize(reach,direction)||!HandFingerPose::Rigid(body))return false;
    Vector next=pole;
    if(!HandArmIK::ProjectBend(next,direction,projected)) {
        unsigned axis=0;double parallel=2;
        for(unsigned i=0;i<3;++i){const Vector candidate={body.m[i],body.m[4+i],body.m[8+i]};
            const double value=std::fabs(Dot(candidate,direction));if(value<parallel){axis=i;parallel=value;}}
        next={body.m[axis],body.m[4+axis],body.m[8+axis]};
    }
    if(!HandArmIK::ProjectBend(next,direction,projected))return false;
    out=next;return true;
}
// Steer around the shoulder-to-wrist line using the direction back toward
// the elbow in the measured palm frame. A roll about that forearm axis
// leaves the hint unchanged. The torso remains the dominant reference.
constexpr double WristBendWeight=1.0/3.0;
inline Vector WristBendHint(Vector neutral,Vector reach,Vector towardElbow){
    Vector base;
    if(!HandArmIK::ProjectBend(neutral,reach,base))return neutral;
    const auto projected=Subtract(towardElbow,Scale(reach,Dot(towardElbow,reach)));
    // A unit wrist hint at one third strength limits swivel to under 20°.
    return Add(base,Scale(projected,WristBendWeight));
}

inline double CrossBodyReachWeight(Vector wrist,Vector shoulder,const Affine& body,Vector outward){
    const double halfWidth=Dot(Subtract(shoulder,Point(body,{})),outward);
    if(halfWidth<=0)return 0;
    const auto reach=Subtract(wrist,shoulder);
    const double inward=-Dot(reach,outward);
    const double forward=Dot(reach,{body.m[2],body.m[6],body.m[10]});
    if(inward<=0||forward<=0)return 0;
    const auto ease=[](double ratio){
        const double t=ratio<1?ratio:1;
        return t*t*(3-2*t);
    };
    // Grow the correction from the shoulder line to the torso centre.
    return ease(inward/halfWidth)*ease(forward/halfWidth);
}

// When reaching down near the lap, the neutral pole can line up with the
// wrist. Its projected direction then changes sign across tiny movements.
// Transport the last bend in the current torso frame through that region.
// Outside it, recover the normal bend at the existing sleeve rotation limit.
inline bool ContinuousElbowBend(Vector pole,Vector preferred,Vector reach,const Affine& body,
    unsigned side,const Vector* previous,double seconds,Vector& bend,Vector& localBend){
    Vector neutral,desired;
    if(!Normalize(pole,neutral)||!HandArmIK::ProjectBend(preferred,reach,desired))return false;
    const double projection=Length(Subtract(neutral,Scale(reach,Dot(neutral,reach))));
    const double confidence=projection>WristBendWeight
        ?(projection-WristBendWeight)/(1-WristBendWeight):0;
    Vector carried;
    if(previous&&HandArmIK::ProjectBend(Subtract(Point(body,*previous),Point(body,{})),reach,carried)){
        if(confidence>0){
            const Vector tangent=Cross(reach,carried);
            const double step=SleeveAngularStep(seconds)*confidence;
            double angle=std::atan2(Dot(tangent,desired),Dot(carried,desired));
            if(angle>step)angle=step;
            if(angle < -step)angle=-step;
            desired=Add(Scale(carried,std::cos(angle)),Scale(tangent,std::sin(angle)));
        }else desired=carried;
    }else if(confidence==0){
        // A fresh pose has no bend history. Start on the outside of its arm.
        const Vector outward=Scale({body.m[0],body.m[4],body.m[8]},side?1.0:-1.0);
        if(!HandArmIK::ProjectBend(outward,reach,desired))return false;
    }
    bend=desired;
    localBend={Dot(desired,{body.m[0],body.m[4],body.m[8]}),
        Dot(desired,{body.m[1],body.m[5],body.m[9]}),Dot(desired,{body.m[2],body.m[6],body.m[10]})};
    return true;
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
