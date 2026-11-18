#pragma once
#include "WorldContact.h"

// Value-only geometry for the engine's cooked CStatic meshes. Spatial lookup
// and engine resource ownership are confined to WorldStaticNative.h.
namespace WorldStaticContact {
using namespace WorldContact;
struct Bounds {
    Vec low,high;
    bool valid=false;
    void Include(Vec p,float radius=0){
        const Vec a={p.x-radius,p.y-radius,p.z-radius},b={p.x+radius,p.y+radius,p.z+radius};
        if(!valid){low=a;high=b;valid=true;return;}
        low={(std::min)(low.x,a.x),(std::min)(low.y,a.y),(std::min)(low.z,a.z)};
        high={(std::max)(high.x,b.x),(std::max)(high.y,b.y),(std::max)(high.z,b.z)};
    }
    bool Contains(const Bounds& b)const{return valid&&b.valid&&low.x<=b.low.x&&low.y<=b.low.y&&low.z<=b.low.z
        &&high.x>=b.high.x&&high.y>=b.high.y&&high.z>=b.high.z;}
    bool Intersects(const Bounds& b)const{return valid&&b.valid&&low.x<=b.high.x&&low.y<=b.high.y&&low.z<=b.high.z
        &&high.x>=b.low.x&&high.y>=b.low.y&&high.z>=b.low.z;}
};
inline Bounds RefreshBounds(const Bounds& previous,const Bounds& requested,bool sameFrame,float margin){
    Bounds region=requested;
    // Keep the region local while walking and allow an overflow to clear.
    // The caller shares current/previous-frame role demands, not an ever-growing
    // union of every place the player has visited. Only this frame may expand.
    if(sameFrame&&previous.valid){region.Include(previous.low);region.Include(previous.high);}
    region.Include(Sub(requested.low,{margin,margin,margin}));
    region.Include(Add(requested.high,{margin,margin,margin}));return region;
}
inline Bounds SweepBounds(const WorldCollisionQuery::Transform& pose,const WorldCollisionQuery::Capsule& capsule,
    Vec direction,float distance,float inflation){
    // Quaternion column X is the native capsule axis. Include both endpoints
    // at both ends of the translation; this encloses the complete swept shape.
    const float x=pose.q[0],y=pose.q[1],z=pose.q[2],w=pose.q[3];
    const Vec axis={1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)};
    const Vec offset=Mul(axis,capsule.halfHeight),travel=Mul(direction,distance);
    Bounds b;for(Vec p:{Add(pose.p,offset),Sub(pose.p,offset)}){
        b.Include(p,capsule.radius+inflation);b.Include(Add(p,travel),capsule.radius+inflation);
    }return b;
}
inline Bounds SweepBounds(const WorldCollisionQuery::Transform& pose,const WorldCollisionQuery::Box& box,
    Vec direction,float distance,float inflation){
    const auto& q=pose.q;
    const float center[]={pose.p.x,pose.p.y,pose.p.z};
    const auto axes=HandFingerPose::Transform({q[0],q[1],q[2],q[3]},center);
    Vec extent;
    float* e[]={&extent.x,&extent.y,&extent.z};
    for(unsigned r=0;r<3;++r)
        *e[r]=std::fabs(axes.m[4*r])*box.half.x+std::fabs(axes.m[4*r+1])*box.half.y
            +std::fabs(axes.m[4*r+2])*box.half.z+inflation;
    const auto end=Add(pose.p,Mul(direction,distance));
    Bounds bounds;
    bounds.Include(Sub(pose.p,extent));bounds.Include(Add(pose.p,extent));
    bounds.Include(Sub(end,extent));bounds.Include(Add(end,extent));
    return bounds;
}
inline bool MeshPose(const float matrix[16],WorldCollisionQuery::Transform& pose,float scale[3]){
    Affine rigid;
    for(unsigned c=0;c<3;++c){
        const Vec axis={matrix[c*4],matrix[c*4+1],matrix[c*4+2]};scale[c]=Length(axis);
        if(!std::isfinite(scale[c])||scale[c]<=1.e-6f)return false;
    }
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)rigid.m[r*4+c]=matrix[c*4+r]/(c==3?1:scale[c]);
    // Reflections and shear cannot silently become a different collision mesh.
    if(!HandFingerPose::Rigid(rigid))return false;
    pose=NativePose(rigid);return true;
}
inline Bounds TransformBounds(const float matrix[16],Vec lo,Vec hi){
    Bounds b;
    for(unsigned i=0;i<8;++i){const float v[]={(i&1)?hi.x:lo.x,(i&2)?hi.y:lo.y,(i&4)?hi.z:lo.z};
        b.Include({matrix[0]*v[0]+matrix[4]*v[1]+matrix[8]*v[2]+matrix[12],
            matrix[1]*v[0]+matrix[5]*v[1]+matrix[9]*v[2]+matrix[13],
            matrix[2]*v[0]+matrix[6]*v[1]+matrix[10]*v[2]+matrix[14]});
    }return b;
}
struct alignas(8) Triangle {
    std::uint32_t type=5;
    float scale[3]={1,1,1},rotation[4]={0,0,0,1};
    std::uint8_t flags=0,padding[7]={};void* mesh=nullptr;
};
static_assert(sizeof(Triangle)==48&&offsetof(Triangle,mesh)==40,"Measured triangle geometry ABI changed");
inline bool Select(WorldCollisionQuery::Hit candidate,WorldCollisionQuery::Hit& hit,bool& blocked){
    const float norm=Dot(candidate.normal,candidate.normal);
    if(!std::isfinite(candidate.distance)||!WorldCollisionQuery::Finite(candidate.normal)||std::fabs(norm-1)>1.e-2f)return false;
    // Negative depths must win over forward hits. Among overlaps, resolve the
    // deepest first and let the solver recheck every proxy at the resulting pose.
    if(!blocked||candidate.distance<hit.distance){hit=candidate;blocked=true;}return true;
}
}
