#pragma once
#include "ManualReloadHelsing.h"
#include "ManualReloadHellbreath.h"
#include "ManualReloadFlame.h"
#include "ManualReloadTikhar.h"
#include "ManualReloadVSV.h"
#include "NativeVisualMount.h"
#include "ManualReloadBullpup.h"
#include "ManualReloadAbzats.h"
#include <cstdint>
#include <cmath>
#include <limits>
#include <algorithm>

namespace ManualReloadVisual {
struct PackedWeaponDraw {
    std::uintptr_t vertices=0,indices=0;
    std::uint64_t vertexByte=0,indexByte=0;
    unsigned indexCount=0,stride=0,indexSize=0;
    bool Valid()const{return vertices&&indices&&stride==32&&indexSize==2;}
    bool operator==(const PackedWeaponDraw& other)const{
        return vertices==other.vertices&&indices==other.indices&&vertexByte==other.vertexByte
            &&indexByte==other.indexByte&&indexCount==other.indexCount&&stride==other.stride&&indexSize==other.indexSize;
    }
};
using namespace NativeVisualReplay;
enum class Family { Kalash, Bastard, Bullpup, BeltBox, VSV, Tikhar, Helsing, Hellbreath, Flame, AKSU };
// Qualified Legacy AK LOD0 compact palettes. All spring/cartridge triangles
// belong wholly to the magazine subtree; no fixed receiver triangle is mixed.
inline bool Part(unsigned indices,std::uint64_t vertex,std::uint64_t pixel,Family family=Family::Kalash){
    if(family==Family::AKSU)return ((indices==13494||indices==7560)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull)
        ||(indices==810&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull);
    if(family==Family::Flame)return indices==40740&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;
    if(family==Family::Hellbreath)return indices==4647&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;
    if(family==Family::Helsing)return indices==10926&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;
    if(family==Family::Tikhar)return indices==21948&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;
    if(family==Family::VSV)return ((indices==13329||indices==4320)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull)
        ||(indices==360&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull);
    if(family==Family::BeltBox)return (indices==12060||indices==972)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;
    if(family==Family::Bullpup)return ((indices==14562||indices==8640)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull)
        ||(indices==720&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull);
    if(family==Family::Bastard)
        return ((indices==16251||indices==4320)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull)
            ||(indices==180&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull);
    return ((indices==19221||indices==7560)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull)
        ||(indices==810&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull);
}
inline unsigned Bones(unsigned indices,Family family=Family::Kalash){
    if(family==Family::AKSU)return indices==13494?5u:(indices==7560||indices==810)?45u:0u;
    if(family==Family::Flame)return indices==40740?9u:0u;
    if(family==Family::Hellbreath)return indices==4647?19u:0u;
    if(family==Family::Helsing)return indices==10926?13u:0u;
    if(family==Family::Tikhar)return indices==21948?26u:0u;
    if(family==Family::VSV)return indices==13329?7u:(indices==4320||indices==360)?20u:0u;
    if(family==Family::BeltBox)return indices==12060?15u:indices==972?6u:0u;
    if(family==Family::Bullpup)return indices==14562?7u:(indices==8640||indices==720)?40u:0u;
    if(family==Family::Bastard)return indices==16251?12u:(indices==4320||indices==180)?30u:0u;
    return indices==19221?6u:(indices==7560||indices==810)?45u:0u;
}
inline unsigned Global(unsigned indices,unsigned local,Family family=Family::Kalash){
    if(family==Family::AKSU){static constexpr unsigned body[]={0,1,47,48,51};return indices==13494&&local<5?body[local]:(indices==7560||indices==810)&&local<45?local+2:~0u;}
    if(family==Family::Flame){static constexpr unsigned body[]={25,26,27,28,29,30,31,32,35};return indices==40740&&local<9?body[local]:~0u;}
    if(family==Family::Hellbreath){static constexpr unsigned body[]={0,1,2,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31};return indices==4647&&local<19?body[local]:~0u;}
    if(family==Family::Helsing){static constexpr unsigned body[]={0,2,5,7,8,9,10,11,12,13,14,15,16};return indices==10926&&local<13?body[local]:~0u;}
    if(family==Family::Tikhar){static constexpr unsigned body[]={0,2,3,4,5,6,7,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27};return indices==21948&&local<26?body[local]:~0u;}
    if(family==Family::VSV){static constexpr unsigned body[]={0,7,9,32,38,39,40};return indices==13329&&local<7?body[local]:(indices==4320||indices==360)&&local<20?local+11:~0u;}
    if(family==Family::BeltBox){static constexpr unsigned body[]={0,2,3,5,6,7,8,9,10,11,18,19,20,21,22};
        return indices==12060&&local<15?body[local]:indices==972&&local<6?local+12:~0u;}
    if(family==Family::Bullpup){static constexpr unsigned body[]={0,6,7,9,11,54,55};
        return indices==14562&&local<7?body[local]:(indices==8640||indices==720)&&local<40?local+14:~0u;}
    if(family==Family::Bastard){
        static const unsigned body[]={0,1,2,3,4,5,36,37,38,39,40,41};
        return indices==16251&&local<12?body[local]:(indices==4320||indices==180)&&local<30?local+6:~0u;
    }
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
inline bool ViewParentTolerance(const float world[12],const float view[12],
    const float inverseCorrection[12],const float nativeParent[12],float out[3]){
    if(!MountFinite(view,12)||!MountFinite(inverseCorrection,12)
        ||!RigidJoinTolerance(world,world,nativeParent,out))return false;
    // Two float affine evaluations can round differently before their large
    // world and camera translations cancel. Bound that roundoff from the
    // actual terms in the view calculation, before they cancel.
    constexpr double unit=std::numeric_limits<float>::epsilon()/2.0;
    constexpr double roundoff=16*unit/(1-16*unit);
    double magnitude[3];
    for(unsigned r=0;r<3;++r){
        magnitude[r]=std::abs(double(view[r*4+3]));
        for(unsigned c=0;c<3;++c)magnitude[r]+=std::abs(double(view[r*4+c])*world[c*4+3]);
    }
    for(unsigned r=0;r<3;++r){
        double sum=std::abs(double(inverseCorrection[r*4+3]));
        for(unsigned c=0;c<3;++c)sum+=std::abs(double(inverseCorrection[r*4+c]))*magnitude[c];
        out[r]+=float(roundoff*sum);
    }
    return MountFinite(out,3);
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
inline bool LocalRigidDelta(const float original[12],const float desired[12],float out[12]){
    float inverse[12];if(!MountInverse(original,inverse))return false;
    MountMultiply(inverse,desired,out);return MountFinite(out,12);
}
inline void ApplyLocalRigidDelta(float parent[12],const float delta[12]){
    if(Zero(delta))std::memset(parent,0,48);
    else MountMultiply(parent,delta,parent);
}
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
    const float* boltDelta=nullptr,Family family=Family::Kalash){
    const unsigned bones=Bones(indices,family);
    if(!palette||!bones||count<4+bones*12||count>1024||(!hide&&!MountFinite(delta,12))
        ||(boltDelta&&!MountFinite(boltDelta,12)))return false;
    // The canister shares the receiver's root. Its index mask leaves the
    // receiver palette, hose, and pressure mechanism intact.
    if(family==Family::Flame)return hide;
    for(unsigned i=0;i<bones;++i){const unsigned global=Global(indices,i,family);auto* m=palette+4+i*12;
        const bool magazine=family==Family::Hellbreath?ManualReloadHellbreath::MagazineBone(global):family==Family::Helsing?ManualReloadHelsing::MagazineBone(global):family==Family::Tikhar?ManualReloadTikhar::MagazineBone(global):family==Family::VSV?ManualReloadVSV::MagazineBone(global):family==Family::BeltBox?ManualReloadAbzats::MagazineBone(global):family==Family::Bullpup?ManualReloadBullpup::MagazineBone(global):family==Family::Bastard?(global>=5&&global<=35):(global>=2&&global<=49);
        if(magazine){
            if(hide)std::memset(m,0,12*sizeof(float));
            else if(!Zero(m)){if(!MountFinite(m,12))return false;MountMultiply(delta,m,m);}
        }else if(family!=Family::Hellbreath&&family!=Family::Tikhar&&family!=Family::Helsing&&(family==Family::VSV?ManualReloadVSV::BoltBone(global):global==(family==Family::Bastard?41u:51u))&&boltDelta&&!Zero(m))MountMultiply(boltDelta,m,m);
    }
    return true;
}
}
