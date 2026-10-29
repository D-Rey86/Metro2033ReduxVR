#pragma once
#include "NativeVisualMount.h"
#include <cstdint>
#include <cmath>
#include <limits>
#include <algorithm>

namespace ManualReloadVisual {
using namespace NativeVisualReplay;
// Qualified Legacy AK LOD0 compact palettes. All spring/cartridge triangles
// belong wholly to the magazine subtree; no fixed receiver triangle is mixed.
inline bool Part(unsigned indices,std::uint64_t vertex,std::uint64_t pixel){
    return ((indices==19221||indices==7560)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull)
        ||(indices==810&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull);
}
inline unsigned Bones(unsigned indices){return indices==19221?6u:(indices==7560||indices==810)?45u:0u;}
inline unsigned Global(unsigned indices,unsigned local){
    static const unsigned body[]={0,1,47,48,50,51};
    return indices==19221&&local<6?body[local]:(indices==7560||indices==810)&&local<45?local+2:~0u;
}
inline bool Near(const float* a,const float* b,float tolerance=0.000002f){
    if(!MountFinite(a,12)||!MountFinite(b,12))return false;
    for(unsigned i=0;i<12;++i)if(std::abs(a[i]-b[i])>tolerance)return false;return true;
}
// Native HUD world positions and the separate draw instances have already been
// rounded to floats. Subtraction and view conversion can differ by stored-world
// spacings even when they describe the same attachment (measured: 30.517578125
// micrometres at the Defense checkpoint). Propagate those spacings through the
// actual linear world-to-native chart. This qualifies identity only; it never
// changes a rendered matrix or relaxes the rotation comparison.
inline bool RigidJoinTolerance(const float gunWorld[12],const float magazineWorld[12],
    const float nativeGun[12],float out[3],const float* inverseWorld=nullptr){
    float inverse[12],chart[12];
    if(!out||!MountFinite(gunWorld,12)||!MountFinite(magazineWorld,12)||!MountFinite(nativeGun,12))return false;
    if(!inverseWorld){if(!MountInverse(gunWorld,inverse))return false;inverseWorld=inverse;}
    if(!MountFinite(inverseWorld,12))return false;
    MountMultiply(nativeGun,inverseWorld,chart);
    double spacing[3]={};
    for(unsigned j=0;j<3;++j){
        const float g=std::abs(gunWorld[j*4+3]),m=std::abs(magazineWorld[j*4+3]);
        spacing[j]=double(std::nextafter(g,std::numeric_limits<float>::infinity())-g)
            +double(std::nextafter(m,std::numeric_limits<float>::infinity())-m);
    }
    for(unsigned r=0;r<3;++r){
        double bound=0;for(unsigned j=0;j<3;++j)bound+=2.0*std::abs(double(chart[r*4+j]))*spacing[j];
        out[r]=(std::max)(.00003f,float(bound));if(!std::isfinite(out[r]))return false;
    }
    return true;
}
inline bool RigidParentNear(const float a[12],const float b[12],const float translationTolerance[3]){
    if(!translationTolerance||!MountFinite(a,12)||!MountFinite(b,12))return false;
    for(unsigned i=0;i<12;++i){
        const float tolerance=i%4==3?translationTolerance[i/4]:.00003f;
        if(!std::isfinite(tolerance)||tolerance<.00003f||std::abs(a[i]-b[i])>tolerance)return false;
    }
    return true;
}
// A HUD attachment world record can still describe the preceding animation
// update. Learn its fixed joint chart only from an already qualified rigid draw,
// then join subsequent draws to the same render-phase skin as the gun palette.
inline bool JointAttachment(const float nativeGun[12],const float skinJoint[12],
    const float nativeMagazine[12],float jointFromMagazine[12]){
    float parent[12],inverse[12];
    if(!jointFromMagazine||!MountFinite(nativeGun,12)||!MountFinite(skinJoint,12)
        ||!MountFinite(nativeMagazine,12))return false;
    MountMultiply(nativeGun,skinJoint,parent);
    if(!MountInverse(parent,inverse))return false;
    MountMultiply(inverse,nativeMagazine,jointFromMagazine);return MountFinite(jointFromMagazine,12);
}
inline bool Zero(const float* m){for(unsigned i=0;i<12;++i)if(m[i]!=0)return false;return true;}
inline bool MagazineDelta(const float submittedGun[12],const float nativeGunFromMagazine[12],
    const float submittedMagazine[12],float out[12]){
    float gunInverse[12],magInverse[12],relative[12];
    if(!MountFinite(submittedMagazine,12)||!MountInverse(submittedGun,gunInverse)
        ||!MountInverse(nativeGunFromMagazine,magInverse))return false;
    MountMultiply(gunInverse,submittedMagazine,relative);MountMultiply(relative,magInverse,out);
    return MountFinite(out,12);
}
// The palette header, unused rows and fixed gun bones retain their exact bytes.
// Hidden native cartridges have a zero matrix: multiplying an affine delta
// into that matrix would accidentally make them visible at its translation.
inline bool Patch(unsigned indices,float* palette,unsigned count,const float delta[12],bool hide,
    const float* boltDelta=nullptr){
    const unsigned bones=Bones(indices);
    if(!palette||!bones||count<4+bones*12||count>1024||(!hide&&!MountFinite(delta,12))
        ||(boltDelta&&!MountFinite(boltDelta,12)))return false;
    for(unsigned i=0;i<bones;++i){const unsigned global=Global(indices,i);auto* m=palette+4+i*12;
        if(global>=2&&global<=49){
            if(hide)std::memset(m,0,12*sizeof(float));
            else if(!Zero(m)){if(!MountFinite(m,12))return false;MountMultiply(delta,m,m);}
        }else if(global==51&&boltDelta&&!Zero(m))MountMultiply(boltDelta,m,m);
    }
    return true;
}
}
