#pragma once
#include "NativeVisualMount.h"
#include <cstdint>
#include <cstring>

// Steam Redux E1FDE311/252FCE3C, captured 64-byte inst declaration and
// cb_particles. Reconstruct the native flame quad, then the existing GS pivot.
// This is CPU arithmetic on already uploaded bytes, never a GPU readback.
namespace LighterFlameGeometry {
inline bool MatchesProfile(const float* cb,const float expected[12]){
    if(!NativeVisualReplay::MountFinite(cb,28))return false;
    for(unsigned i=0;i<12;++i)if(std::abs(cb[12+i]-expected[i])>.0001f)return false;
    return cb[7]>=0&&cb[7]<=1&&cb[3]>0;
}
inline bool Profile(const float* cb){
    static const float expected[12]={.125f,1.f/3,8,18,1,.5f,1,0,0,0,0,0};
    return MatchesProfile(cb,expected);
}
// Shader hashes/layout/pass alone also match held fuse sparks, fuse smoke
// and world fires. Only the measured native lighter materials may receive
// its controller pivot. Keep the actual upload's atlas, flags and velocity
// together: the same CB object is overwritten for several effects per frame.
inline bool RenderProfile(const float* cb,std::uint64_t pixelShader){
    if(pixelShader==0x252FCE3C8790BFBCull)return Profile(cb);
    if(pixelShader!=0xFB0FCA1B2C641F6Eull)return false;
    static const float glow[12]={.125f,.5f,8,16,0,1,0,0,0,0,0,0};
    static const float transition[12]={.25f,.5f,4,6,0,1,1,0,0,0,0,0};
    return MatchesProfile(cb,glow)||MatchesProfile(cb,transition);
}
inline bool SmokeProfile(const float* cb,std::uint64_t pixelShader){
    static const float nearSmoke[12]={.5f,1.f/3,2,6,0,1,1,0,.1f,.1f,0,0};
    static const float farSmoke[12]={.5f,1.f/3,2,6,0,.15f,1,0,.1f,.1f,0,0};
    if(pixelShader==0xC7170B0AB238E3ECull)return MatchesProfile(cb,nearSmoke);
    if(pixelShader==0xFB0FCA1B2C641F6Eull)return MatchesProfile(cb,farSmoke);
    return false;
}
inline bool MatchesSmokeEmitter(const float world[12],const float view[12],
    const float correction[12],const float lighter[12]){
    // The smoke profiles are shared. The native lighter emitter is 0.1285
    // units up the lighter's local Y axis in the authored viewmodel transform.
    // Compare origins in the same eye space. The tolerance covers the float
    // world/view round trip, including large chapter coordinates.
    static constexpr double emitterY=.1285;
    static constexpr double tolerance=.001;
    double emitter[3];
    for(unsigned i=0;i<3;++i)emitter[i]=lighter[i*4+3]+lighter[i*4+1]*emitterY;
    double squaredDistance=0;
    for(unsigned row=0;row<3;++row){
        const unsigned offset=row*4;
        double actual=view[offset+3], expected=correction[offset+3];
        for(unsigned col=0;col<3;++col){
            actual+=double(view[offset+col])*world[col*4+3];
            expected+=double(correction[offset+col])*emitter[col];
        }
        const double error=actual-expected;
        squaredDistance+=error*error;
    }
    return squaredDistance<=tolerance*tolerance;
}
inline float Packed(const unsigned char* bytes,unsigned offset){
    std::uint16_t value;std::memcpy(&value,bytes+offset,2);return value/65535.f;
}
inline bool Normalize(float v[3]){
    float n=0;for(unsigned i=0;i<3;++i)n+=v[i]*v[i];
    if(!std::isfinite(n)||n<1e-12f)return false;
    n=1.f/std::sqrt(n);for(unsigned i=0;i<3;++i)v[i]*=n;return true;
}
inline void Cross(const float a[3],const float b[3],float out[3]){
    for(unsigned i=0;i<3;++i)out[i]=a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3];
}
inline bool Quad(const unsigned char* instance,const float cb[28],const float eye[3],
    const float nativeWV[12],const float desiredEye[3],float scale,float out[4][3]){
    if(!instance||!out||!Profile(cb)||!NativeVisualReplay::MountFinite(eye,3)
        ||!NativeVisualReplay::MountFinite(nativeWV,12)||!NativeVisualReplay::MountFinite(desiredEye,3)
        ||!std::isfinite(scale)||scale<=0)return false;
    float previous[4],current[4];std::memcpy(previous,instance,16);std::memcpy(current,instance+16,16);
    if(!NativeVisualReplay::MountFinite(previous,4)||!NativeVisualReplay::MountFinite(current,4))return false;
    const float t=cb[7];float direction[3],right[3],up[3];
    for(unsigned i=0;i<3;++i)direction[i]=previous[i]
        +(Packed(instance,48+i*2)*32.000488f-16.f)*(1-t)-eye[i];
    // Native flags.x == 1: camera-facing particle constrained by particles_R.
    if(!Normalize(direction))return false;
    Cross(direction,cb+4,right);if(!Normalize(right))return false;
    Cross(right,direction,up);if(!Normalize(up))return false;
    const float half[2]={.5f*((Packed(instance,32)*cb[3])*(1-t)+previous[3]*t),
        .5f*((Packed(instance,34)*cb[3])*(1-t)+current[3]*t)};
    if(half[0]<=0||half[1]<=0)return false;
    const float angle=(Packed(instance,42)*25.133125f-12.566371f)*(1-t)
        +Packed(instance,40)*6.28318548f*t;
    const float sn=std::sin(angle),cs=std::cos(angle);
    float a[3],b[3];
    for(unsigned i=0;i<3;++i){a[i]=half[0]*(sn*up[i]+cs*right[i]);b[i]=half[1]*(sn*right[i]-cs*up[i]);}
    // UV max-V midpoint is -b. The accepted GS pins it to desiredEye;
    // its other edge is +b. Keep the native billboard's orientation/scale.
    for(unsigned n=0;n<4;++n){float offset[3];
        for(unsigned i=0;i<3;++i)offset[i]=(n<2?-a[i]:a[i])+(n%2?2*b[i]:0);
        for(unsigned i=0;i<3;++i){out[n][i]=desiredEye[i];
            for(unsigned k=0;k<3;++k)out[n][i]+=scale*nativeWV[i*4+k]*offset[k];}
    }
    return NativeVisualReplay::MountFinite(&out[0][0],12);
}

// A triangle against the measured wick AABB in item space (13 SAT axes).
// The wick box encloses its complete connected native mesh, not the grenade.
inline bool TriangleBox(const float p[3][3],const float bounds[6],float slack){
    float v[3][3],edge[3][3],half[3];
    for(unsigned i=0;i<3;++i){half[i]=(bounds[i+3]-bounds[i])*.5f+slack;
        for(unsigned n=0;n<3;++n)v[n][i]=p[n][i]-(bounds[i+3]+bounds[i])*.5f;}
    for(unsigned n=0;n<3;++n)for(unsigned i=0;i<3;++i)edge[n][i]=v[(n+1)%3][i]-v[n][i];
    auto overlaps=[&](const float axis[3]){float lo=INFINITY,hi=-INFINITY,r=0;
        for(unsigned i=0;i<3;++i)r+=std::abs(axis[i])*half[i];
        for(unsigned n=0;n<3;++n){float d=0;for(unsigned i=0;i<3;++i)d+=axis[i]*v[n][i];lo=std::fmin(lo,d);hi=std::fmax(hi,d);}
        return lo<=r&&hi>=-r;};
    const float axes[3][3]={{1,0,0},{0,1,0},{0,0,1}};
    for(const auto& axis:axes)if(!overlaps(axis))return false;
    float normal[3];Cross(edge[0],edge[1],normal);if(!overlaps(normal))return false;
    for(const auto& e:edge)for(const auto& axis:axes){float cross[3];Cross(e,axis,cross);if(!overlaps(cross))return false;}
    return true;
}
inline bool TouchesWick(const float trackingQuad[4][3],const float trackingFromItem[12],
    const float bounds[6],float slack){
    using namespace NativeVisualReplay;
    if(!trackingQuad||!bounds||!MountFinite(&trackingQuad[0][0],12)||!MountFinite(bounds,6)
        ||!std::isfinite(slack)||slack<0)return false;
    for(unsigned i=0;i<3;++i)if(bounds[i]>=bounds[i+3])return false;
    float inverse[12];if(!MountInverse(trackingFromItem,inverse))return false;
    float local[4][3];
    for(unsigned n=0;n<4;++n)for(unsigned i=0;i<3;++i){local[n][i]=inverse[i*4+3];
        for(unsigned k=0;k<3;++k)local[n][i]+=inverse[i*4+k]*trackingQuad[n][k];}
    const unsigned indices[2][3]={{0,1,2},{2,1,3}};
    for(const auto& t:indices){float triangle[3][3];for(unsigned n=0;n<3;++n)std::memcpy(triangle[n],local[t[n]],sizeof(triangle[n]));
        if(TriangleBox(triangle,bounds,slack))return true;}
    return false;
}
}
