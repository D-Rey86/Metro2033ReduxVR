#pragma once
#include "NativeVisualMount.h"
#include <cstdint>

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
