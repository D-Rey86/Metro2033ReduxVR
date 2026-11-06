#pragma once
#include "NativeVisualMount.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <algorithm>
// Measured Legacy Tikhar: cap2, breech27, free tube4 and fifteen balls.
namespace ManualReloadTikhar {
using namespace NativeVisualReplay;
constexpr unsigned Capacity=15,Root=0,Magazine=4,BoneCount=28;
inline bool MagazineBone(unsigned b){return b==4||b==5||(b>=12&&b<=26);}
inline bool CoverBone(unsigned b){return b==27;}
inline const float* Grip(){static constexpr float v[]={-0.771082949954f,0.13576912632f,-0.622090757339f,0.127303239863f,-0.564421152049f,0.306471673681f,0.766487673651f,-0.17317222339f,0.294718656908f,0.94214730663f,-0.159684010834f,0.0154213181159f};return v;}
inline const float* Curls(){static constexpr float v[]={0.846044460382f,0.776131081038f,0.503238290627f,0.25f,0.748557621973f};return v;}
inline const float* Centre(){static constexpr float v[]={0.000485250859335f,0.00110238784967f,0.114637529504f};return v;}
inline const float* Inertia(){static constexpr float v[]={9.56857261145e-05f,0.00516058965103f,0.0051713615292f};return v;}
inline const float* Axes(){static constexpr float v[]={-0.00245906642428f,0.44672571532f,-0.894667585343f,0.00126639203735f,0.894670964144f,0.446723921643f,0.999996174614f,-3.44761095189e-05f,-0.00276578521747f};return v;}
inline const float* Bounds(){static constexpr float v[]={-0.0106201171875f,-0.0084228515625f,-0.003662109375f,0.009521484375f,0.01171875f,0.113342285156f,-0.0106201171875f,-0.0084228515625f,0.113342285156f,0.009521484375f,0.01171875f,0.230346679688f};return v;}
inline const float* ShellBounds(){static constexpr float v[]={-0.0106201171875f,-0.0084228515625f,-0.003662109375f,0.009521484375f,0.01171875f,0.230346679688f};return v;}
inline const float* Top(){static constexpr float v[]={-0.00054931640625f,0.00164794921875f,0.230346679688f};return v;}
inline const float* Axis(bool latch){static constexpr float cap[]={-0.999999999723f,2.35140374875e-05f,1.22469352425e-06f},breech[]={-3.57899890085e-05f,4.35260301343e-05f,0.999999998412f};return latch?cap:breech;}
inline const float* Pivot(bool latch){static constexpr float cap[]={-0.0279251064837f,-0.0594928751418f,-0.0532677343279f},breech[]={-0.000183343776247f,-0.0259537305665f,0.0640584247295f};return latch?cap:breech;}
inline const float* LeafBounds(bool latch){static constexpr float cap[]={-0.0479736328125f,-0.0721435546875f,-0.063720703125f,-0.03955078125f,-0.0472412109375f,-0.043212890625f},breech[]={-0.046142578125f,-0.050537109375f,-0.0106201171875f,0.0234375f,0.015380859375f,0.285278320312f};return latch?cap:breech;}
inline float OpenAngle(bool latch){return latch?2.26892802759f:1.08210413624f;}
inline float UsableAngle(bool latch){return OpenAngle(latch)-.15f;}
inline bool Hinge(bool latch,float angle,float out[12]){
    if(!out||!std::isfinite(angle))return false;
    const auto* a=Axis(latch);const auto* p=Pivot(latch);const float c=std::cos(angle),s=std::sin(angle),t=1-c;
    const float x=a[0],y=a[1],z=a[2];
    const float m[]={t*x*x+c,t*x*y-s*z,t*x*z+s*y,0,t*x*y+s*z,t*y*y+c,t*y*z-s*x,0,t*x*z-s*y,t*y*z+s*x,t*z*z+c,0};
    std::memcpy(out,m,48);for(unsigned r=0;r<3;++r){out[r*4+3]=p[r];for(unsigned j=0;j<3;++j)out[r*4+3]-=out[r*4+j]*p[j];}
    return MountFinite(out,12);
}

inline float Polar(bool latch,const float local[12]){
    const auto* a=Axis(latch);const auto* p=Pivot(latch);float v[3]={local[3]-p[0],local[7]-p[1],local[11]-p[2]};
    const float base[3]={latch?0.f:1.f,0,latch?1.f:0.f};const float projection=base[0]*a[0]+base[1]*a[1]+base[2]*a[2];
    float u[3];float norm=0;for(unsigned i=0;i<3;++i){u[i]=base[i]-projection*a[i];norm+=u[i]*u[i];}norm=std::sqrt(norm);for(float& x:u)x/=norm;
    const float cross[3]={u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]};
    return std::atan2(a[0]*cross[0]+a[1]*cross[1]+a[2]*cross[2],u[0]*v[0]+u[1]*v[1]+u[2]*v[2]);
}
inline float NearSquared(bool latch,const float local[12],float angle){
    float hinge[12],inverse[12],p[12];if(!Hinge(latch,angle,hinge)||!MountInverse(hinge,inverse))return (std::numeric_limits<float>::infinity)();
    MountMultiply(inverse,local,p);const auto* box=LeafBounds(latch);float sum=0;for(unsigned i=0;i<3;++i){const float value=p[i*4+3],clamped=(std::max)(box[i],(std::min)(box[i+3],value)),d=value-clamped;sum+=d*d;}return sum;
}
}
