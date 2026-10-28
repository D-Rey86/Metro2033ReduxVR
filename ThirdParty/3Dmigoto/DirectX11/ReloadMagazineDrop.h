#pragma once
#include "WorldContact.h"
#include "ManualReloadGuide.h"

// Render/lifetime data only; dynamics belong to the isolated SDK session.
// This value type owns no gameplay actor, inventory, damage or pickup interface.
// Uniform-sheet mass properties are integrated from all 728 shell triangles.
namespace ReloadMagazineDrop {
using namespace WorldContact;
constexpr Vec Centre={-.00013772550328f,-.09458416813f,.036505206519f};
struct Box {std::int32_t type=3;Vec half;};
static_assert(sizeof(Box)==16,"PxBoxGeometry 3.3 x64 layout");
inline Vec Cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec Vector(const Affine& a,Vec v){return {a.m[0]*v.x+a.m[1]*v.y+a.m[2]*v.z,
    a.m[4]*v.x+a.m[5]*v.y+a.m[6]*v.z,a.m[8]*v.x+a.m[9]*v.y+a.m[10]*v.z};}
inline Vec TransposeVector(const Affine& a,Vec v){return {a.m[0]*v.x+a.m[4]*v.y+a.m[8]*v.z,
    a.m[1]*v.x+a.m[5]*v.y+a.m[9]*v.z,a.m[2]*v.x+a.m[6]*v.y+a.m[10]*v.z};}
struct Body {
    Affine pose=HandFingerPose::Identity(); // World COM, proper unit rotation.
    Vec velocity,angular;
    float scale=1,quiet=0;
    std::uint64_t born=0;
    bool sleeping=false;
    bool Begin(const float worldMagazine[12],Vec linear,Vec spin,std::uint64_t time){
        if(!NativeVisualReplay::MountFinite(worldMagazine,12)||!WorldCollisionQuery::Finite(linear)||!WorldCollisionQuery::Finite(spin))return false;
        Affine source;std::memcpy(source.m,worldMagazine,48);scale=Length({source.m[0],source.m[4],source.m[8]});
        // A stored rotated float matrix can measure one relative machine
        // epsilon beyond an exact scale endpoint (captured in the boundary
        // control). Validate that rounding interval without clamping its pose.
        const float epsilon=std::numeric_limits<float>::epsilon();
        if(!std::isfinite(scale)||scale<.25f*(1-epsilon)||scale>4*(1+epsilon))return false;
        pose=source;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)pose.m[r*4+c]/=scale;
        if(!HandFingerPose::Rigid(pose))return false;
        Translate(pose,Vector(pose,Mul(Centre,scale)));velocity=linear;angular=spin;born=time;quiet=0;sleeping=false;return true;
    }
    bool Expired(std::uint64_t now)const{return now<born||now-born>=5000;}
    void Magazine(float out[12])const{
        auto result=pose;Translate(result,Vector(pose,Mul(Centre,-scale)));
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result.m[r*4+c]*=scale;
        std::memcpy(out,result.m,48);
    }
    void Shape(unsigned part,Box& box,Affine& world)const{
        float bounds[12];ManualReloadGuide::CollisionBoxes(nullptr,bounds);const float* b=bounds+part*6;
        const Vec low={b[0],b[1],b[2]},high={b[3],b[4],b[5]};box.half=Mul(Sub(high,low),.5f*scale);
        world=pose;Translate(world,Vector(pose,Mul(Sub(Mul(Add(low,high),.5f),Centre),scale)));
    }
};
}
