#pragma once
#include "ManualReloadShambler.h"
#include "ManualReloadBigun.h"
#include "ManualReloadDuplet.h"
#include "ManualReloadDupletQuad.h"

namespace ManualReloadRevolver {
using namespace NativeVisualReplay;
constexpr float OpenAngle=1.8352f,UsableAngle=1.4f;
// Native rot joint in the receiver's skin chart. Partial and empty reloads
// agree; the measured joint retains this pivot through the authored wobble.
constexpr float PivotX=-.00105501f,PivotY=.05344426f,PivotZ=.03914706f;
inline bool Hinge(float angle,float out[12]){
    if(!out||!std::isfinite(angle))return false;
    const float c=std::cos(angle),s=std::sin(angle);
    const float m[]={c,-s,0,PivotX-c*PivotX+s*PivotY,s,c,0,PivotY-s*PivotX-c*PivotY,0,0,1,0};
    std::memcpy(out,m,sizeof(m));return true;
}
inline unsigned Bones(unsigned indices){return indices==1224?5u:indices==6273?3u:indices==6840?12u:0u;}
inline bool Part(unsigned indices,std::uint64_t vertex,std::uint64_t pixel){return Bones(indices)&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;}
inline unsigned Global(unsigned indices,unsigned local){
    static constexpr unsigned link[]={10,20,22,23,24},body[]={0,1,22};
    return indices==1224&&local<5?link[local]:indices==6273&&local<3?body[local]:indices==6840&&local<12?(local<6?local+3:local+8):~0u;
}
inline bool Moving(unsigned bone){return bone==0||bone==23||bone==24||(bone>=3&&bone<=8)||(bone>=14&&bone<=19);}
inline const float* BulletGrip(){
    // The native cartridge's nose projects from the thumb and index pinch.
    static constexpr float m[]={
        .865871608257f,-.495067179203f,.071936704218f,.086465463042f,
        -.431127727032f,-.811391413212f,-.394680649042f,.040653169155f,
        .253762245178f,.310728847980f,-.915997982025f,-.068803504109f
    };return m;
}
inline void BulletCurls(float out[5]){const float v[]={.659573554993f,.610634565353f,.305640161037f,0,0};std::memcpy(out,v,sizeof(v));}
inline bool NearCylinder(const float reference[12],float angle,float radius){
    float hinge[12],inverse[12],relative[12];
    if(!MountFinite(reference,12)||!std::isfinite(radius)||radius<=0||!Hinge(angle,hinge)||!MountInverse(hinge,inverse))return false;
    MountMultiply(inverse,reference,relative);
    constexpr float lo[]={-.02490234375f,.0611572265625f,-.024169921875f},hi[]={.0234375f,.109130859375f,.0289306640625f};
    float distance=0;for(unsigned r=0;r<3;++r){const float v=relative[r*4+3];const float d=v<lo[r]?lo[r]-v:v>hi[r]?v-hi[r]:0;distance+=d*d;}
    return distance<=radius*radius;
}
inline float Polar(const float relative[12]){return std::atan2(relative[7]-PivotY,relative[3]-PivotX);}
inline void Supply(float scale,float out[12]){
    // Native cartridge +Z faces the open pouch's upper edge.
    const float m[]={scale,0,0,.000732421875f*scale,0,0,scale,.01490234375f*scale,0,-scale,0,.10015869140625f*scale};std::memcpy(out,m,sizeof(m));
}
inline void Socket(unsigned side,float out[12]){
    constexpr float xy[][2]={{-.000732421875f,.10015869140625f},{.012451171875f,.0926513671875f},{.012451171875f,.07763671875f},
        {-.000732421875f,.0699462890625f},{-.01373291015625f,.07763671875f},{-.01373291015625f,.0926513671875f}};
    const float m[]={1,0,0,side<6?xy[side][0]:0,0,1,0,side<6?xy[side][1]:0,0,0,1,-.02490234375f};std::memcpy(out,m,sizeof(m));
}
inline bool SeatNear(const float receiver[12],float angle,const float bullet[12],unsigned side,float* squaredDistance=nullptr){
    if(squaredDistance)*squaredDistance=(std::numeric_limits<float>::infinity)();
    if(side>=6||!MountFinite(receiver,12)||!MountFinite(bullet,12))return false;
    float hinge[12],barrel[12],datum[12],socket[12];if(!Hinge(angle,hinge))return false;
    MountMultiply(receiver,hinge,barrel);Socket(side,datum);MountMultiply(barrel,datum,socket);
    constexpr float tip[]={-.000732421875f,.10015869140625f,.0230712890625f};
    float distance=0,a=0,b=0,dot=0;
    for(unsigned r=0;r<3;++r){float p=bullet[r*4+3];for(unsigned c=0;c<3;++c)p+=bullet[r*4+c]*tip[c];
        const float d=p-socket[r*4+3];distance+=d*d;a+=receiver[r*4]*receiver[r*4];b+=bullet[r*4+2]*bullet[r*4+2];dot+=barrel[r*4+2]*bullet[r*4+2];}
    const bool within=a>0&&b>0&&distance<=ManualReload::LooseRoundSeatRadiusSquared*a&&dot>=.5f*std::sqrt(a*b);
    if(within&&squaredDistance)*squaredDistance=distance/a;return within;
}
inline bool Patch(unsigned indices,float* palette,unsigned size,const float root[12],float angle,unsigned ejected,unsigned live,const float* cylinder=nullptr){
    const auto bones=Bones(indices);if(!bones||!palette||size<4+12*bones||size>1024||!MountFinite(root,12))return false;
    const bool reconcile=indices==6840&&cylinder&&MountFinite(cylinder,12)&&!ManualReloadVisual::Zero(cylinder);
    if(!angle&&!ejected&&!reconcile)return false;
    float hinge[12],inverse[12],moved[12],delta[12];
    if(angle){if(!Hinge(angle,hinge)||!MountInverse(root,inverse))return false;
        MountMultiply(root,hinge,moved);MountMultiply(moved,inverse,delta);}
    bool changed=false;
    for(unsigned local=0;local<bones;++local){const auto bone=Global(indices,local);auto* matrix=palette+4+12*local;
        if(bone>=3&&bone<=8&&((ejected|(reconcile?live:0))&(1u<<(bone-3)))){
            if(!ManualReloadVisual::Zero(matrix)){std::memset(matrix,0,48);changed=true;}
            continue;
        }
        if(reconcile&&bone>=14&&bone<=19){
            const bool loaded=(live&(1u<<(bone-14)))!=0;
            const bool missing=ManualReloadVisual::Zero(matrix);
            if(!loaded){if(!missing){std::memset(matrix,0,48);changed=true;}continue;}
            // The six idle cartridges share the cylinder's native skin matrix.
            // Their separate positions are baked into their model vertices.
            if(missing){std::memcpy(matrix,cylinder,48);changed=true;}
        }
        if(Moving(bone)&&angle&&!ManualReloadVisual::Zero(matrix)){MountMultiply(delta,matrix,matrix);changed=true;}
    }
    return changed;
}
}

// Shared loose-ammunition mechanics retain each native gun's geometry and
// axis. This dispatch performs no searches, allocations or physics queries.
namespace ManualReloadLoose {
inline unsigned Bones(unsigned indices){if(ManualReloadShambler::Bones(indices))return ManualReloadShambler::Bones(indices);return ManualReloadDuplet::Bones(indices)?ManualReloadDuplet::Bones(indices):ManualReloadRevolver::Bones(indices);}
inline bool Part(unsigned indices,std::uint64_t vs,std::uint64_t ps){return ManualReloadShambler::Part(indices,vs,ps)||ManualReloadDuplet::Part(indices,vs,ps)||ManualReloadRevolver::Part(indices,vs,ps);}
inline unsigned Global(unsigned indices,unsigned local){if(ManualReloadShambler::Bones(indices))return ManualReloadShambler::Global(indices,local);return ManualReloadDuplet::Bones(indices)?ManualReloadDuplet::Global(indices,local):ManualReloadRevolver::Global(indices,local);}
inline unsigned Slot(unsigned indices){if(indices==10875)return 0;if(indices==5292)return 1;if(indices==4176)return 2;if(indices==48)return 3;return indices==11229||indices==1224?0:indices==4716||indices==6273?1:2;}
inline bool RevolverPart(unsigned indices){return ManualReloadRevolver::Bones(indices)!=0;}
inline bool ShamblerPart(unsigned indices){return ManualReloadShambler::Bones(indices)!=0;}
inline unsigned Root(bool revolver,bool shambler=false,bool bigun=false){return bigun?21:shambler?23:revolver?22:20;}
inline unsigned Count(bool revolver,bool shambler=false,bool bigun=false){return bigun?25:shambler?24:revolver?26:27;}
inline float OpenAngle(bool revolver,bool shambler=false){return shambler?ManualReloadShambler::Travel:revolver?ManualReloadRevolver::OpenAngle:ManualReloadDuplet::OpenAngle;}
inline float UsableAngle(bool revolver,bool shambler=false){return shambler?0.f:revolver?ManualReloadRevolver::UsableAngle:ManualReloadDuplet::UsableAngle;}
inline bool Hinge(bool revolver,float angle,float out[12]){return revolver?ManualReloadRevolver::Hinge(angle,out):ManualReloadBreakAction::Hinge(angle,out);}
inline const float* Grip(bool revolver,bool shambler=false,bool bigun=false,bool bundle=false){return bundle?ManualReloadDupletQuad::Grip():bigun?ManualReloadBigun::Grip():shambler?ManualReloadShambler::Grip():revolver?ManualReloadRevolver::BulletGrip():ManualReloadDuplet::ShellGrip();}
inline void Curls(bool revolver,float out[5],bool shambler=false,bool bigun=false,bool bundle=false){if(bundle)std::memcpy(out,ManualReloadDupletQuad::Curls(),20);else if(bigun)std::memcpy(out,ManualReloadBigun::Curls(),20);else if(shambler)std::memcpy(out,ManualReloadShambler::Curls(),20);else if(revolver)ManualReloadRevolver::BulletCurls(out);else ManualReloadDuplet::ShellCurls(out);}
inline void Supply(bool revolver,float scale,float out[12],bool shambler=false,bool bigun=false,bool quad=false){if(quad)ManualReloadDupletQuad::Supply(scale,out);else if(bigun)ManualReloadBigun::Supply(scale,out);else if(shambler)ManualReloadShambler::Supply(scale,out);else if(revolver)ManualReloadRevolver::Supply(scale,out);else ManualReloadDuplet::ShellSupply(scale,out);}
inline bool Near(bool revolver,const float reference[12],float angle,float radius){return revolver?ManualReloadRevolver::NearCylinder(reference,angle,radius):ManualReloadDuplet::NearBarrel(reference,angle,radius);}
inline float Polar(bool revolver,const float reference[12]){return revolver?ManualReloadRevolver::Polar(reference):std::atan2(reference[11]-ManualReloadBreakAction::PivotZ,reference[7]-ManualReloadBreakAction::PivotY);}
inline bool SeatNear(bool revolver,const float receiver[12],float angle,const float unit[12],unsigned side,float* d,bool shambler=false){if(shambler)return ManualReloadShambler::SeatNear(receiver,unit,d);return revolver?ManualReloadRevolver::SeatNear(receiver,angle,unit,side,d):ManualReloadDuplet::SeatNear(receiver,angle,unit,side,d);}
}
