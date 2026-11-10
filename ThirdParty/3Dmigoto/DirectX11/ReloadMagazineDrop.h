#pragma once
#include "ManualReloadShambler.h"
#include "ManualReloadBigun.h"
#include "ManualReloadDupletQuad.h"
#include "WorldContact.h"
#include "ManualReloadGuide.h"

// Render/lifetime data only; dynamics belong to the isolated SDK session.
// This value type owns no gameplay actor, inventory, damage or pickup interface.
// Uniform-sheet mass properties are integrated from all 728 shell triangles.
namespace ReloadMagazineDrop {
using namespace WorldContact;
constexpr Vec Centre={-.00013772550328f,-.09458416813f,.036505206519f};
inline Vec CentreFor(bool strip,bool shell=false,bool bullet=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool shambler=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool bigun=false,bool flame=false,bool extended=false){if(extended){const auto* c=ManualReloadExtendedKalash::Centre();return {c[0],c[1],c[2]};}if(flame){const auto* c=ManualReloadFlame::Centre();return {c[0],c[1],c[2]};}if(bigun){const auto* c=ManualReloadBigun::Centre();return {c[0],c[1],c[2]};}if(hellbreath){const auto* c=ManualReloadHellbreath::Centre();return {c[0],c[1],c[2]};}if(helsing){const auto* c=ManualReloadHelsing::Centre();return {c[0],c[1],c[2]};}if(tikhar){const auto* c=ManualReloadTikhar::Centre();return {c[0],c[1],c[2]};}if(shambler){const auto* c=ManualReloadShambler::Centre();return {c[0],c[1],c[2]};}if(vsv){const auto* c=ManualReloadVSV::Centre();return {c[0],c[1],c[2]};}if(beltBox){const auto* c=ManualReloadAbzats::Centre();return {c[0],c[1],c[2]};}if(bullpup){const auto* c=ManualReloadBullpup::Centre();return {c[0],c[1],c[2]};}return bullet?Vec{-.000745564481191f,.100168217799f,-.00368364297428f}:shell?Vec{-.0199824210575f,.0979187091482f,.142455537802f}:strip?Vec{-.0790985764621f,.00348847335959f,.0838593725976f}:Centre;}
inline void MassProperties(bool strip,Vec& inertia,const float*& axes,bool shell=false,bool bullet=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool shambler=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool bigun=false,bool flame=false,bool extended=false){
    if(extended){axes=ManualReloadExtendedKalash::Axes();const auto* v=ManualReloadExtendedKalash::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(bigun){axes=ManualReloadBigun::Axes();const auto* v=ManualReloadBigun::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(helsing){axes=ManualReloadHelsing::Axes();const auto* v=ManualReloadHelsing::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(flame){axes=ManualReloadFlame::Axes();const auto* v=ManualReloadFlame::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(hellbreath){axes=ManualReloadHellbreath::Axes();const auto* v=ManualReloadHellbreath::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(tikhar){axes=ManualReloadTikhar::Axes();const auto* v=ManualReloadTikhar::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(shambler){axes=ManualReloadShambler::Axes();const auto* v=ManualReloadShambler::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(vsv){axes=ManualReloadVSV::Axes();const auto* v=ManualReloadVSV::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(beltBox){axes=ManualReloadAbzats::Axes();const auto* v=ManualReloadAbzats::Inertia();inertia={v[0],v[1],v[2]};return;}
    if(bullpup){axes=ManualReloadBullpup::Axes();const auto* v=ManualReloadBullpup::Inertia();inertia={v[0],v[1],v[2]};return;}
    // Exact uniform-sheet integral of the native cartridge's190 triangles.
    static constexpr float bulletAxes[]={.00001183744395f,.000132208593803f,.999999991190f,.265700627696f,.964055578992f,-.000130601649885f,-.964055587765f,.265700626902f,-.00002371595248f};
    if(bullet){axes=bulletAxes;inertia={.0000334838122625f,.000219377953138f,.000220133705764f};return;}
    // Exact uniform-sheet integral of the Duplet's 44 single-shell triangles.
    static constexpr float shellAxes[]={-.000732022043f,-.000461508912f,.999999625577f,.483893802134f,-.875126725560f,-.0000496578724f,.875126420810f,.483893584602f,.000863933356f};
    if(shell){axes=shellAxes;inertia={.000183410884087f,.000685049415315f,.000685553575484f};return;}
    static constexpr float kalash[]={.00122574218472f,.937669259821f,-.347526771261f,-.00223516449243f,.347528733183f,.937666669799f,.999996750793f,-.000372558093086f,.00252182566386f};
    static constexpr float bastard[]={.999990011732f,.000691049971262f,.00441575427802f,-.00446863331077f,.135120449844f,.990819103242f,.0000880468083735f,-.990828939063f,.135122188274f};
    axes=strip?bastard:kalash;
    inertia=strip?Vec{.000269339444091f,.00431847206812f,.00437720658584f}:Vec{.000633694720131f,.00328707003085f,.00374196013174f};
}
inline void BoundsFor(bool strip,float bounds[12],bool shell=false,bool bullet=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool shambler=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool bigun=false,bool flame=false,bool extended=false){
    if(extended){std::memcpy(bounds,ManualReloadExtendedKalash::Bounds(),48);return;}
    if(bigun){std::memcpy(bounds,ManualReloadBigun::Bounds(),48);return;}
    if(helsing){std::memcpy(bounds,ManualReloadHelsing::Bounds(),48);return;}
    if(flame){std::memcpy(bounds,ManualReloadFlame::Bounds(),48);return;}
    if(hellbreath){std::memcpy(bounds,ManualReloadHellbreath::Bounds(),48);return;}
    if(tikhar){std::memcpy(bounds,ManualReloadTikhar::Bounds(),48);return;}
    if(shambler){std::memcpy(bounds,ManualReloadShambler::Bounds(),48);return;}
    if(vsv){std::memcpy(bounds,ManualReloadVSV::Bounds(),48);return;}
    if(beltBox){std::memcpy(bounds,ManualReloadAbzats::Bounds(),48);return;}
    if(bullpup){std::memcpy(bounds,ManualReloadBullpup::Bounds(),48);return;}
    if(bullet){
        static constexpr float native[]={-.00732421875f,.09375f,-.02490234375f,.005859375f,.1065673828125f,-.00091552734375f,
            -.00732421875f,.09375f,-.00091552734375f,.005859375f,.1065673828125f,.0230712890625f};
        std::memcpy(bounds,native,sizeof(native));return;
    }
    if(shell){
        static constexpr float native[]={-.0355224609375f,.0823974609375f,.1065673828125f,-.00439453125f,.113525390625f,.14300537109375f,
            -.0355224609375f,.0823974609375f,.14300537109375f,-.00439453125f,.113525390625f,.179443359375f};
        std::memcpy(bounds,native,sizeof(native));return;
    }
    // The native strip's cartridge tips extend beyond its empty shell. Cover
    // the measured union of all 31 count poses for harmless floor contact.
    static const float contents[]={-.166993f,-.007691f,.068847f,.013184f,.017579f,.134767f};
    ManualReloadGuide::CollisionBoxes(strip?contents:nullptr,bounds,strip);
}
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
    bool sleeping=false,strip=false,shell=false,bullet=false,bullpup=false,beltBox=false,vsv=false,shambler=false,tikhar=false,helsing=false,hellbreath=false,bigun=false,flame=false,extended=false;
    bool reflected=false;
    unsigned helsingAmount=8;
    unsigned dupletSlot=0;
    Vec MassCentre()const{
        Vec centre;
        if(dupletSlot){const auto* c=ManualReloadDupletQuad::Centre(dupletSlot);centre={c[0],c[1],c[2]};}
        else if(helsing){const auto* c=ManualReloadHelsing::CountCentre(helsingAmount);centre={c[0],c[1],c[2]};}
        else centre=CentreFor(strip,shell,bullet,bullpup,beltBox,vsv,shambler,tikhar,helsing,hellbreath,bigun,flame,extended);
        if(reflected)centre.x=-centre.x;
        return centre;
    }
    void Bounds(float out[12])const{
        if(dupletSlot){const auto* b=ManualReloadDupletQuad::Bounds(dupletSlot);std::memcpy(out,b,24);std::memcpy(out+6,b,24);out[5]=out[8]=(b[2]+b[5])*.5f;}
        else if(helsing)std::memcpy(out,ManualReloadHelsing::CountBounds(helsingAmount),48);
        else BoundsFor(strip,out,shell,bullet,bullpup,beltBox,vsv,shambler,tikhar,helsing,hellbreath,bigun,flame,extended);
        if(reflected)for(unsigned i:{0u,6u}){
            const float low=out[i];out[i]=-out[i+3];out[i+3]=-low;
        }
    }
    float GatherRadius()const{return flame?(std::max)(.2f,ManualReloadFlame::Radius):helsing?(std::max)(.2f,ManualReloadHelsing::CountRadius(helsingAmount)):.2f;}
    bool SetHelsingCount(unsigned amount){
        if(!helsing||amount>8)return false;const auto old=MassCentre();helsingAmount=amount;
        Translate(pose,Vector(pose,Mul(Sub(MassCentre(),old),scale)));return true;
    }
    bool SetDupletSlot(unsigned slot){
        if(slot>=4||!shell||bullet||shambler||bigun)return false;const auto old=MassCentre();dupletSlot=slot;
        Translate(pose,Vector(pose,Mul(Sub(MassCentre(),old),scale)));return true;
    }
    bool Begin(const float worldMagazine[12],Vec linear,Vec spin,std::uint64_t time,bool feedStrip=false,bool singleShell=false,bool singleBullet=false,bool bullpupMagazine=false,bool beltBoxMagazine=false,bool vsvMagazine=false,bool shamblerShell=false,bool tikharMagazine=false,bool helsingMagazine=false,bool hellbreathMagazine=false,bool bigunShell=false,bool flameHose=false,bool extendedMagazine=false){
        if(!NativeVisualReplay::MountFinite(worldMagazine,12)||!WorldCollisionQuery::Finite(linear)||!WorldCollisionQuery::Finite(spin))return false;
        Affine source;std::memcpy(source.m,worldMagazine,48);scale=Length({source.m[0],source.m[4],source.m[8]});
        // A stored rotated float matrix can measure one relative machine
        // epsilon beyond an exact scale endpoint (captured in the boundary
        // control). Validate that rounding interval without clamping its pose.
        const float epsilon=std::numeric_limits<float>::epsilon();
        if(!std::isfinite(scale)||scale<.25f*(1-epsilon)||scale>4*(1+epsilon))return false;
        pose=source;dupletSlot=0;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)pose.m[r*4+c]/=scale;
        reflected=NativeVisualReplay::ReversesWinding(source.m);
        if(reflected)NativeVisualReplay::ReflectLocalX(pose.m);
        if(!HandFingerPose::Rigid(pose))return false;
        strip=feedStrip;shell=singleShell;bullet=singleBullet;bullpup=bullpupMagazine;beltBox=beltBoxMagazine;vsv=vsvMagazine;shambler=shamblerShell;tikhar=tikharMagazine;helsing=helsingMagazine;hellbreath=hellbreathMagazine;bigun=bigunShell;flame=flameHose;extended=extendedMagazine;helsingAmount=8;Translate(pose,Vector(pose,Mul(MassCentre(),scale)));velocity=linear;angular=spin;born=time;quiet=0;sleeping=false;return true;
    }
    bool Expired(std::uint64_t now)const{return now<born||now-born>=5000;}
    void Magazine(float out[12],bool forPhysics=false)const{
        auto result=pose;Translate(result,Vector(pose,Mul(MassCentre(),-scale)));
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result.m[r*4+c]*=scale;
        if(reflected&&!forPhysics)NativeVisualReplay::ReflectLocalX(result.m);
        std::memcpy(out,result.m,48);
    }
    void Shape(unsigned part,Box& box,Affine& world)const{
        float bounds[12];Bounds(bounds);const float* b=bounds+part*6;
        const Vec low={b[0],b[1],b[2]},high={b[3],b[4],b[5]};box.half=Mul(Sub(high,low),.5f*scale);
        world=pose;Translate(world,Vector(pose,Mul(Sub(Mul(Add(low,high),.5f),MassCentre()),scale)));
    }
};
}
