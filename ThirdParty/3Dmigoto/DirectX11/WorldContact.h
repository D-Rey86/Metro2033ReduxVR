#pragma once
#include "WorldCollisionQuery.h"
#include "HandFingerPose.h"
#include <algorithm>
#include <cfloat>

namespace WorldContact {
using Vec=WorldCollisionQuery::Vec;
using Affine=HandFingerPose::Affine;
using Quaternion=HandFingerPose::Quaternion;
inline Vec Add(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec Sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec Mul(Vec a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float Dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float Length(Vec a){return std::sqrt(Dot(a,a));}
inline Vec Point(const Affine& a,Vec p){return {
    a.m[0]*p.x+a.m[1]*p.y+a.m[2]*p.z+a.m[3],
    a.m[4]*p.x+a.m[5]*p.y+a.m[6]*p.z+a.m[7],
    a.m[8]*p.x+a.m[9]*p.y+a.m[10]*p.z+a.m[11]};}
inline Affine Product(const Affine& a,const Affine& b){Affine c={};
    for(unsigned r=0;r<3;++r)for(unsigned k=0;k<4;++k){
        c.m[r*4+k]=k==3?a.m[r*4+3]:0;
        for(unsigned j=0;j<3;++j)c.m[r*4+k]+=a.m[r*4+j]*b.m[j*4+k];
    }return c;
}
inline Vec Position(const Affine& a){return {a.m[3],a.m[7],a.m[11]};}
inline void Translate(Affine& a,Vec v){a.m[3]+=v.x;a.m[7]+=v.y;a.m[11]+=v.z;}
inline float RotationAngle(const Affine& a,const Affine& b){
    auto x=HandFingerPose::Rotation(a),y=HandFingerPose::Rotation(b);
    HandFingerPose::Normalize(x);HandFingerPose::Normalize(y);
    // acos(dot) rounds small, real rotations to zero in float32. The vector
    // part of conjugate(x)*y retains them and keeps the swept-arc bound valid.
    const double dx=double(x.w)*y.x-double(x.x)*y.w-double(x.y)*y.z+double(x.z)*y.y;
    const double dy=double(x.w)*y.y+double(x.x)*y.z-double(x.y)*y.w-double(x.z)*y.x;
    const double dz=double(x.w)*y.z-double(x.x)*y.y+double(x.y)*y.x-double(x.z)*y.w;
    const double d=std::fabs(double(x.x)*y.x+double(x.y)*y.y+double(x.z)*y.z+double(x.w)*y.w);
    return float(2*std::atan2(std::sqrt(dx*dx+dy*dy+dz*dz),d));
}
inline Affine Interpolate(const Affine& a,const Affine& b,float t){
    // Preserve exact endpoints: unobstructed contact must not perturb calibration.
    if(t<=0)return a;if(t>=1)return b;
    auto x=HandFingerPose::Rotation(a),y=HandFingerPose::Rotation(b);
    HandFingerPose::Normalize(x);HandFingerPose::Normalize(y);
    float d=x.x*y.x+x.y*y.y+x.z*y.z+x.w*y.w;
    if(d<0){y={-y.x,-y.y,-y.z,-y.w};d=-d;}
    float u=1-t,v=t;
    if(d<.9995f){const float theta=std::acos((std::min)(1.f,d)),s=std::sin(theta);
        u=std::sin((1-t)*theta)/s;v=std::sin(t*theta)/s;}
    Quaternion q={u*x.x+v*y.x,u*x.y+v*y.y,u*x.z+v*y.z,u*x.w+v*y.w};
    HandFingerPose::Normalize(q);
    const Vec p=Add(Position(a),Mul(Sub(Position(b),Position(a)),t));
    const float position[]={p.x,p.y,p.z};return HandFingerPose::Transform(q,position);
}
struct Proxy {
    WorldCollisionQuery::Capsule geometry;
    Affine local=HandFingerPose::Identity();
    bool blade=false;
    WorldCollisionQuery::Box box;
    bool useBox=false;
    float Reach()const{
        return Length(Position(local))+(useBox?Length(box.half):geometry.halfHeight+geometry.radius);
    }
    bool Valid()const{
        return HandFingerPose::Rigid(local)&&(useBox?box.Valid():geometry.Valid())&&std::isfinite(Reach());
    }
};
// A capsule enclosing the entire measured box is convex, so enclosing its eight
// corners also encloses every mesh triangle inside it. No weapon-length guess.
inline bool FromBounds(Vec minimum,Vec maximum,Proxy& out){
    if(!WorldCollisionQuery::Finite(minimum)||!WorldCollisionQuery::Finite(maximum))return false;
    const Vec h=Mul(Sub(maximum,minimum),.5f),c=Mul(Add(maximum,minimum),.5f);
    if(h.x<0||h.y<0||h.z<0)return false;
    const float half[]={h.x,h.y,h.z};unsigned axis=0;
    if(half[1]>half[axis])axis=1;if(half[2]>half[axis])axis=2;
    Proxy result;result.geometry.halfHeight=half[axis];
    result.geometry.radius=std::sqrt(half[(axis+1)%3]*half[(axis+1)%3]
        +half[(axis+2)%3]*half[(axis+2)%3]);
    if(result.geometry.radius<=1.e-6f)return false;
    result.local={};for(unsigned column=0;column<3;++column)result.local.m[((axis+column)%3)*4+column]=1;
    result.local.m[3]=c.x;result.local.m[7]=c.y;result.local.m[11]=c.z;
    if(!result.Valid())return false;out=result;return true;
}

// The fitted capsule encloses the same convex skinning envelope. Its radial
// bound comes from measured corners and each end moves inward as far as its
// spherical cap can still cover those corners.
inline bool FitCapsule(const Vec* points,unsigned count,Vec low,Vec high,Proxy& out){
    if(!points||!count||!WorldCollisionQuery::Finite(low)||!WorldCollisionQuery::Finite(high))return false;
    const Vec center=Mul(Add(low,high),.5f),span=Sub(high,low);
    const float size[]={span.x,span.y,span.z};
    unsigned axis=size[1]>size[0]?1u:0u;
    if(size[2]>size[axis])axis=2;
    const unsigned u=(axis+1)%3,v=(axis+2)%3;
    const auto radial=[&](Vec point){
        const auto offset=Sub(point,center);
        const float value[]={offset.x,offset.y,offset.z};
        return value[u]*value[u]+value[v]*value[v];
    };
    float radius2=0;
    for(unsigned i=0;i<count;++i)radius2=(std::max)(radius2,radial(points[i]));
    if(!std::isfinite(radius2)||radius2<=1.e-12f)return false;
    const float radius=std::sqrt(radius2)+.00001f;
    float start=FLT_MAX,end=-FLT_MAX;
    for(unsigned i=0;i<count;++i){
        const Vec p=points[i];const float axial[]={p.x,p.y,p.z};
        const float cap=std::sqrt((std::max)(0.f,radius*radius-radial(p)));
        start=(std::min)(start,axial[axis]+cap);
        end=(std::max)(end,axial[axis]-cap);
    }
    Proxy result;
    result.geometry.radius=radius;
    result.geometry.halfHeight=(std::max)(0.f,(end-start)*.5f);
    float position[]={center.x,center.y,center.z};
    position[axis]=(start+end)*.5f;
    result.local={};
    for(unsigned i=0;i<3;++i){
        result.local.m[((axis+i)%3)*4+i]=1;
        result.local.m[i*4+3]=position[i];
    }
    if(!result.Valid())return false;
    out=result;
    return true;
}
inline WorldCollisionQuery::Transform NativePose(const Affine& a){
    auto q=HandFingerPose::Rotation(a);HandFingerPose::Normalize(q);
    return {{q.x,q.y,q.z,q.w},Position(a)};
}
struct Limits {
    unsigned queries=32,recoverySteps=4,subdivisions=10;
    float skin=.002f,maximumRecovery=.5f;
    bool prioritizeSliding=false;
    bool freeHandSliding=false;
    bool Valid()const{return queries>0&&queries<=128&&recoverySteps>0&&recoverySteps<=8
        &&subdivisions<=16&&std::isfinite(skin)&&skin>0
        &&std::isfinite(maximumRecovery)&&maximumRecovery>=skin;}
};
struct Result {
    Affine pose=HandFingerPose::Identity();
    unsigned queries=0;
    bool valid=false,contact=false,budgetLimited=false;
    Vec impactNormal{};
    const void* impactActor=nullptr;
};
// Oracle(pose, proxy, unit direction, distance, inflation, hit, blocked) returns
// false on invalid native state. One caller-held scene read lock covers it all.
// Each rotational segment is conservatively enclosed by inflating its starting
// shape by 2*reach*sin(angle/2). This bounds the entire arc, not just endpoints.
template<class Oracle> class Solver {
    const Proxy* proxies_;unsigned count_;Oracle& oracle_;const Limits& limits_;Result result_;
    float reaches_[4]={};
    Vec lastNormal_,normals_[3];unsigned normalCount_=0;
    void Remember(Vec normal){
        for(unsigned i=0;i<normalCount_;++i)if(Dot(normals_[i],normal)>.999f)return;
        if(normalCount_<3)normals_[normalCount_++]=normal;
    }
    bool Cast(const Affine& pose,unsigned i,Vec direction,float distance,float inflation,
        WorldCollisionQuery::Hit& hit,bool& blocked,bool* ambiguous=nullptr){
        if(ambiguous)*ambiguous=false;
        if(result_.queries==limits_.queries){result_.budgetLimited=true;return false;}
        const WorldCollisionQuery::Answer answer=oracle_(NativePose(Product(pose,proxies_[i].local)),proxies_[i],
            direction,distance,inflation,hit,blocked);
        if(answer.cost>limits_.queries-result_.queries){result_.budgetLimited=true;return false;}
        result_.queries+=answer.cost;
        if(answer.budgetLimited){result_.budgetLimited=true;return false;}
        if(ambiguous)*ambiguous=answer.ambiguousOverlap;return answer;
    }
    bool RecoverAmbiguous(unsigned i,float& recovered){
        // A probe offset only selects a finite native MTD. It is never itself
        // accepted as a correction: requery the original capsule at the full
        // proposed pose, then let Recover check every other proxy as usual.
        const Vec axes[]={{1,0,0},{0,1,0},{0,0,1},{-1,0,0},{0,-1,0},{0,0,-1}};
        for(Vec axis:axes){
            const auto offset=Mul(axis,limits_.skin*.25f);Affine probe=result_.pose;Translate(probe,offset);
            WorldCollisionQuery::Hit hit;bool blocked=false,ambiguous=false;
            if(!Cast(probe,i,{1,0,0},0,0,hit,blocked,&ambiguous)){
                if(ambiguous)continue;return false;
            }
            Vec movement=offset;
            if(blocked&&hit.distance<0)movement=Add(offset,Mul(hit.normal,-hit.distance+limits_.skin));
            const float distance=Length(movement);
            if(!std::isfinite(distance)||recovered+distance>limits_.maximumRecovery)continue;
            Affine candidate=result_.pose;Translate(candidate,movement);
            if(!Cast(candidate,i,{1,0,0},0,0,hit,blocked,&ambiguous)){
                if(ambiguous)continue;return false;
            }
            if(blocked&&hit.distance<0)continue;
            result_.pose=candidate;recovered+=distance;result_.contact=true;return true;
        }
        return false;
    }
    bool ClearBoxContact(unsigned i,float& recovered){
        // The native box/triangle sweep can report zero depth with its normal
        // set to -sweepDirection, including on withdrawal. Test only skin-sized
        // displacements of the original uninflated box and accept a clear pose.
        if(recovered+limits_.skin>limits_.maximumRecovery)return false;
        const Vec axes[]={{0,1,0},{1,0,0},{0,0,1},{0,-1,0},{-1,0,0},{0,0,-1}};
        for(const auto axis:axes){
            Affine candidate=result_.pose;
            Translate(candidate,Mul(axis,limits_.skin));
            WorldCollisionQuery::Hit hit;bool blocked=false;
            if(!Cast(candidate,i,{1,0,0},0,0,hit,blocked))return false;
            if(blocked)continue;
            result_.pose=candidate;
            recovered+=limits_.skin;
            result_.contact=true;
            return true;
        }
        return false;
    }
    bool Recover(){
        float recovered=0;
        for(unsigned step=0;step<limits_.recoverySteps;++step){
            bool moved=false;
            for(unsigned i=0;i<count_;++i){
                WorldCollisionQuery::Hit hit;bool blocked=false,ambiguous=false;
                if(!Cast(result_.pose,i,{1,0,0},0,0,hit,blocked,&ambiguous)){
                    if(!ambiguous||!RecoverAmbiguous(i,recovered))return false;
                    moved=true;continue;
                }
                if(blocked&&hit.distance==0&&proxies_[i].useBox){
                    if(!ClearBoxContact(i,recovered))return false;
                    moved=true;continue;
                }
                if(!blocked||hit.distance>=0)continue;
                const float distance=-hit.distance+limits_.skin;
                if(!std::isfinite(distance)||recovered+distance>limits_.maximumRecovery)return false;
                Translate(result_.pose,Mul(hit.normal,distance));recovered+=distance;
                moved=true;result_.contact=true;
            }
            if(!moved)return true;
        }
        // An unresolved overlap is never published as a valid contact pose.
        for(unsigned i=0;i<count_;++i){WorldCollisionQuery::Hit hit;bool blocked=false;
            if(!Cast(result_.pose,i,{1,0,0},0,0,hit,blocked)
                ||(blocked&&(hit.distance<0||(proxies_[i].useBox&&hit.distance==0))))return false;}
        return true;
    }
    bool SlideToward(const Affine& desired,unsigned depth){
        for(unsigned slide=0;slide<2&&normalCount_;++slide){
            Vec remaining=Sub(Position(desired),Position(result_.pose));
            // Keep the earlier contact planes in corners. Every translated
            // candidate still goes through the native sweep.
            for(unsigned pass=0;pass<3;++pass)for(unsigned i=0;i<normalCount_;++i){
                const float inward=Dot(remaining,normals_[i]);
                if(inward<0)remaining=Sub(remaining,Mul(normals_[i],inward));
            }
            if(Length(remaining)<1.e-6f)break;
            Affine tangent=result_.pose;Translate(tangent,remaining);
            if(!Segment(tangent,depth))return false;
        }
        return true;
    }
    bool Segment(const Affine& target,unsigned depth){
        const Affine from=result_.pose;
        const Vec travel=Sub(Position(target),Position(from));const float distance=Length(travel);
        const Vec direction=distance>1.e-8f?Mul(travel,1/distance):Vec{1,0,0};
        const float angle=RotationAngle(from,target);
        float fraction=1;bool obstructed=false,initial=false;
        for(unsigned i=0;i<count_;++i){WorldCollisionQuery::Hit hit;bool blocked=false;
            // Keep rotation clearance above native float precision. Do not
            // inflate translations merely because quaternion roundoff is nonzero.
            const float inflation=2*reaches_[i]*std::sin(angle*.5f)
                +(angle>1.e-5f?limits_.skin:0);
            if(!Cast(from,i,direction,distance,inflation,hit,blocked))return false;
            if(!blocked)continue;
            obstructed=true;initial=initial||hit.distance<=0;
            const float accepted=distance>1.e-8f?(std::max)(0.f,hit.distance-limits_.skin)/distance:0;
            if(accepted<=fraction){fraction=accepted;lastNormal_=hit.normal;}
            // Only a real inward translation supplies a haptic normal.
            // Inflated rotation bounds and overlap recovery are conservative.
            if(angle<=1.e-5f&&distance>1.e-6f&&hit.distance>=0
                &&Dot(direction,hit.normal)<-.25f&&Dot(result_.impactNormal,result_.impactNormal)==0){
                result_.impactNormal=hit.normal;
                result_.impactActor=hit.actor;
            }
        }
        if(!obstructed){result_.pose=target;return true;}
        result_.contact=true;
        // An inflated initial overlap is only a conservative rotation bound.
        // PhysX may return -sweepDirection here rather than a surface normal;
        // projecting withdrawal against it would erase the escape direction.
        if(!initial||angle<=1.e-5f)Remember(lastNormal_);
        if(depth==0&&angle>1.e-5f&&distance>1.e-8f){
            // Preserve clear withdrawal for all rigs. If translation is
            // blocked, try turning from the original checked pose first: a
            // long rotated gun can otherwise wedge between two supports.
            // These are solver candidates, never intermediate rendered poses.
            // All alternatives consume the same bounded query budget.
            Affine translation=from;Translate(translation,travel);
            if(!Segment(translation,depth+1))return false;
            if(Length(Sub(Position(result_.pose),Position(translation)))<=1.e-6f)
                return Segment(target,depth+1);
            if(limits_.freeHandSliding){
                // A conservative wrist rotation can exhaust its budget at
                // contact. A free hand can slide first, then turn from the
                // already checked position without throwing away that motion.
                if(!SlideToward(target,depth+1))return false;
                Affine rotation=target;
                const auto p=Position(result_.pose);
                rotation.m[3]=p.x;rotation.m[7]=p.y;rotation.m[11]=p.z;
                return Segment(rotation,depth+1);
            }
            if(limits_.prioritizeSliding){
                if(!SlideToward(target,depth+1))return false;
                if(Length(Sub(Position(result_.pose),Position(from)))>1.e-6f)return true;
            }
            result_.pose=from;
            Affine rotation=target;rotation.m[3]=from.m[3];rotation.m[7]=from.m[7];rotation.m[11]=from.m[11];
            if(!Segment(rotation,depth+1))return false;
            translation=result_.pose;Translate(translation,travel);
            if(!Segment(translation,depth+1))return false;
            return Segment(target,depth+1);
        }
        if(angle>1.e-5f&&depth<limits_.subdivisions){
            // Narrow conservative rotation envelopes near a surface. Fixed
            // depth and one shared query budget bound even a 180-degree turn.
            const Affine middle=Interpolate(from,target,.5f);
            if(!Segment(middle,depth+1))return false;
            if(RotationAngle(result_.pose,middle)>1.e-4f
                ||Length(Sub(Position(result_.pose),Position(middle)))>limits_.skin)return true;
            return Segment(target,depth+1);
        }
        if(!initial&&fraction>0)result_.pose=Interpolate(from,target,fraction);
        return true;
    }
public:
    Solver(const Proxy* proxies,unsigned count,Oracle& oracle,const Limits& limits)
        :proxies_(proxies),count_(count),oracle_(oracle),limits_(limits){}
    Result Run(const Affine& initial,const Affine& desired){
        result_.pose=initial;
        if(!proxies_||count_==0||count_>4||!limits_.Valid()
            ||!HandFingerPose::Rigid(initial)||!HandFingerPose::Rigid(desired))return result_;
        for(unsigned i=0;i<count_;++i){
            if(!proxies_[i].Valid())return result_;
            reaches_[i]=proxies_[i].Reach();
        }
        if(!Recover())return result_;
        // Recovery already checked every current capsule. A stationary clear
        // pose needs no duplicate zero-distance sweep; moving props are still
        // detected by that overlap check on every frame.
        if(!std::memcmp(result_.pose.m,desired.m,sizeof(desired.m))){result_.valid=true;return result_;}
        bool complete=Segment(desired,0);
        // At contact, preserve tangential translation. Two further planes
        // cover a corner; never iterate until convergence in a frame callback.
        if(complete&&result_.contact)complete=SlideToward(desired,0);
        // Budget exhaustion retains only an already checked pose. A native
        // error instead invalidates this solve and leaves fallback to the caller.
        result_.valid=complete||result_.budgetLimited;return result_;
    }
};
template<class Oracle> inline Result Resolve(const Affine& initial,const Affine& desired,
    const Proxy* proxies,unsigned count,Oracle& oracle,const Limits& limits=Limits{}){
    return Solver<Oracle>(proxies,count,oracle,limits).Run(initial,desired);
}
}
