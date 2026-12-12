#pragma once
#include "EquipmentLayout.h"
#include "ChargerHandleGrab.h"
#include "HealingGeometry.h"
#include "BodyThrowableGrab.h"
#include "MeleeKnifeGeometry.h"
#include "ReloadPouchGeometry.h"
namespace EquipmentGrab {
constexpr unsigned Count=EquipmentLayout::Revolver;
constexpr unsigned HandBoxItem=Count;
constexpr unsigned MaxBoxes=Count+4+2+1+1; // Five syringe slots, both hand contacts, the pack's journal and the charger draw zone.
struct Settings {
    float scale[EquipmentGrab::Count][3];
    // Headset-approved grab sizes, 2026-09-30. Custom files still override these.
    Settings() : scale{{1.f,1.f,1.f},
        {.949999988f,1.f,.849999964f},
        {.699999869f,1.f,.649999917f},
        {1.f,1.f,1.f},
        {.849999964f,.899999917f,.649999857f},
        {1.f,1.f,1.f},{1.f,1.f,1.f},{1.f,1.f,1.f},{1.f,1.f,1.f},{1.f,1.f,1.f},{1.f,1.f,1.f}} {}
};
inline bool Valid(const Settings& s){
    for(const auto& item:s.scale)for(float v:item)if(!std::isfinite(v)||v<.25f||v>4.f)return false;
    return true;
}
struct Box { float low[3],high[3]; };
inline Box Base(unsigned id,float worldScale){
    using namespace EquipmentLayout;
    if(id==AmmoPouch)return {{-ReloadPouchGeometry::HalfWidth,ReloadPouchGeometry::Bottom,-ReloadPouchGeometry::HalfDepth},
        {ReloadPouchGeometry::HalfWidth,ReloadPouchGeometry::Mouth,ReloadPouchGeometry::HalfDepth}};
    if(id==Charger){const auto l=ChargerHandleGrab::Minimum(),h=ChargerHandleGrab::Maximum();return {{l.x,l.y,l.z},{h.x,h.y,h.z}};}
    if(id==Mask)return {{-(.1012573242f+.025f),-(.1777954102f+.025f),-(.1948242188f+.025f)},{.1012573242f+.025f,.1777954102f+.025f,.1948242188f+.025f}};
    if(id==Filter){
        constexpr float r=.11160888671875f,d=RadioBackpackGeometry::FilterHalfDepth+.025f;
        return {{-r,-r,-d},{r,r,d+.05f*worldScale}};
    }
    if(id==Syringes)return {{-.0062255859375f*HealingVisual::Scale,-.0399169921875f*HealingVisual::Scale,-.00531005859375f*HealingVisual::Scale},
        {.0062255859375f*HealingVisual::Scale,.0399169921875f*HealingVisual::Scale,.00531005859375f*HealingVisual::Scale}};
    if(id==Lighter)return {{-(44.5f*3/8192+.025f),-(233.f*3/8192+.025f),-(60.f*3/8192+.025f)},
        {44.5f*3/8192+.025f,233.f*3/8192+.025f,60.f*3/8192+.075f}};
    if(id>=Knife&&id<Count){const float* b=id==EquipmentLayout::MeleeKnife?MeleeKnifeGeometry::PickupBounds():BodyThrowableHeldGeometry::PickupBounds(id-Knife);
        return {{b[0],b[1],b[2]},{b[3],b[4],b[5]}};}
    return {};
}
inline Box Bounds(unsigned id,float worldScale,const Settings& settings){
    Box b=Base(id,worldScale);if(id>=EquipmentGrab::Count)return b;
    for(unsigned a=0;a<3;++a){if(settings.scale[id][a]==1.f)continue;const float c=(b.low[a]+b.high[a])*.5f,h=(b.high[a]-b.low[a])*.5f*settings.scale[id][a];b.low[a]=c-h;b.high[a]=c+h;}
    return b;
}
// Exact rendered gas-mask body (packed bounds * 3/8192, from
// Tools/prepare_gas_mask_visual.py). Unlike Base(), the box is not centred on
// the model origin: the mesh extends 5.6 cm further forward than back.
inline Box MaskMesh(){
    return {{-.1014404296875f,-.169921875f,-.1669921875f},{.10107421875f,.1856689453125f,.22265625f}};
}
// The volume a hand must overlap to touch an item. The mask uses its visible
// mesh, resized only by a player's change from the default grab size.
inline Box ContactBounds(unsigned id,float worldScale,const Settings& settings){
    if(id!=EquipmentLayout::Mask)return Bounds(id,worldScale,settings);
    static const Settings defaults;Box b=MaskMesh();
    for(unsigned a=0;a<3;++a){
        const float ratio=settings.scale[id][a]/defaults.scale[id][a];if(ratio==1.f)continue;
        const float c=(b.low[a]+b.high[a])*.5f,h=(b.high[a]-b.low[a])*.5f*ratio;b.low[a]=c-h;b.high[a]=c+h;
    }
    return b;
}
inline bool VolumeHit(const Box& b,const float relative[12],EquipmentBody::Point handHalf){
    const float bounds[]={b.low[0],b.low[1],b.low[2],b.high[0],b.high[1],b.high[2]};
    return BodyThrowableGrab::HitBounds(bounds,relative,handHalf);
}
// Signed distance from the palm centre to the box surface; negative inside.
// When one press touches two items, the smaller value is the item held.
inline float PalmDepth(const Box& b,const float relative[12]){
    float outside=0.f,inside=-1e30f;
    for(unsigned a=0;a<3;++a){
        const float q=fabsf(relative[a*4+3]-(b.low[a]+b.high[a])*.5f)-(b.high[a]-b.low[a])*.5f;
        if(q>0.f)outside+=q*q;
        inside=q>inside?q:inside;
    }
    return outside>0.f?sqrtf(outside):inside;
}
inline bool BackpackFilterHit(const float relative[12],EquipmentBody::Point handHalf){
    // Use the whole physical canister and the rendered hand volume. The
    // smaller chest contact is calibrated for selecting worn equipment.
    const auto canister=Base(EquipmentLayout::Filter,0.f);
    const float bounds[]={canister.low[0],canister.low[1],canister.low[2],
        canister.high[0],canister.high[1],canister.high[2]};
    return BodyThrowableGrab::HitBounds(bounds,relative,handHalf);
}
inline bool Hit(unsigned id,const float relative[12],EquipmentBody::Point handHalf,float worldScale,const Settings& settings){
    if(id>=EquipmentGrab::Count||!NativeVisualReplay::MountFinite(relative,12))return false;
    if(id!=EquipmentLayout::Charger&&id!=EquipmentLayout::Syringes&&id<EquipmentLayout::Knife){
        const Box b=Bounds(id,worldScale,settings);
        for(unsigned a=0;a<3;++a)if(relative[a*4+3]<b.low[a]||relative[a*4+3]>b.high[a])return false;
        return true;
    }
    // Transform the contact into the original box coordinates. This retains
    // the proven SAT and charger's lateral-centre rule, including at defaults.
    const Box base=Base(id,worldScale);float mapped[12];
    for(unsigned r=0;r<3;++r){
        const float s=settings.scale[id][r],c=(base.low[r]+base.high[r])*.5f;
        if(s==1.f){for(unsigned a=0;a<4;++a)mapped[r*4+a]=relative[r*4+a];continue;}
        for(unsigned a=0;a<3;++a)mapped[r*4+a]=relative[r*4+a]/s;
        mapped[r*4+3]=(relative[r*4+3]-c)/s+c;
    }
    if(id==EquipmentLayout::Charger)return ChargerHandleGrab::CanGrab(mapped,handHalf);
    if(id==EquipmentLayout::Syringes)return HealingVisual::PickupOverlap(mapped,handHalf);
    if(id==EquipmentLayout::AmmoPouch){const float bounds[]={base.low[0],base.low[1],base.low[2],base.high[0],base.high[1],base.high[2]};
        return BodyThrowableGrab::HitBounds(bounds,mapped,handHalf);}
    if(id>=EquipmentLayout::Knife)return BodyThrowableGrab::HitBounds(id==EquipmentLayout::MeleeKnife?
        MeleeKnifeGeometry::PickupBounds():BodyThrowableHeldGeometry::PickupBounds(id-EquipmentLayout::Knife),mapped,handHalf);
    for(unsigned a=0;a<3;++a)if(mapped[a*4+3]<base.low[a]||mapped[a*4+3]>base.high[a])return false;
    return true;
}
// Edge-triggered resize with deliberate repeat, independent of headset rate.
struct Repeat {
    int direction=0;unsigned long long next=0;
    int Step(float v,unsigned long long now){
        const int d=v>.55f?1:v<-.55f?-1:0;
        if(!d){direction=0;return 0;}
        if(d!=direction){direction=d;next=now+350;return d;}
        if(now<next)return 0;next=now+120;return d;
    }
};
}
