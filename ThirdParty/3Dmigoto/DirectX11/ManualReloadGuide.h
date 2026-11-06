#pragma once
#include "ManualReloadHelsing.h"
#include "ManualReloadHellbreath.h"
#include "ManualReloadFlame.h"
#include "ManualReloadExtendedKalash.h"
#include "ManualReloadTikhar.h"
#include "ManualReloadVSV.h"
#include "NativeVisualMount.h"
#include "ManualReloadBolt.h"
#include "ManualReloadBullpup.h"
#include "ManualReloadAbzats.h"
#include "ChargerHandleGrab.h"
#include <algorithm>
#include <limits>

// Kalash geometry and allocation-free interaction math. Distances are native
// model units. Adapters must qualify ownership and convert the shared render
// chart before using these tests; this core never reads/writes engine state.
namespace ManualReloadGuide {
using namespace NativeVisualReplay;
constexpr float PivotY=-.0084228515625f,PivotZ=.044677734375f;
constexpr float ClearAngle=.29653809742639275f;
constexpr float BoltTravel=.074679645f;
constexpr EquipmentBody::Point StripLow={-.1669921875f,-.0069580078125f,.06884765625f};
constexpr EquipmentBody::Point StripHigh={.01318359375f,.016845703125f,.104736328125f};
inline bool StripTouchesHand(const float seat[12],const float hand[12],EquipmentBody::Point half){
    float inverse[12],relative[12];if(!MountInverse(seat,inverse))return false;
    MountMultiply(inverse,hand,relative);
    return ChargerHandleGrab::Intersects(relative,half,StripLow,StripHigh);
}
inline bool TubeTouchesHand(const float seat[12],const float hand[12],EquipmentBody::Point half){
    float inverse[12],relative[12];if(!MountInverse(seat,inverse))return false;
    MountMultiply(inverse,hand,relative);
    const auto* b=ManualReloadTikhar::ShellBounds();
    return ChargerHandleGrab::Intersects(relative,half,{b[0],b[1],b[2]},{b[3],b[4],b[5]});
}
inline float Travel(bool strip,bool vsv=false){return vsv?ManualReloadVSV::Travel:strip?ManualReloadBolt::StripTravel:BoltTravel;}
// Boxes cover all 728 native shell triangles, partitioned by triangle overlap
// at Y=-.095. Add the current spring/cartridge envelope on each side so blended
// influences remain covered. Both pieces join the existing hand solve/budget.
inline bool CollisionBoxes(const float moving[6],float out[12],bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    if(!out||(moving&&!MountFinite(moving,6)))return false;
    if(moving)for(unsigned r=0;r<3;++r)if(moving[r]>moving[3+r])return false;
    // These two clipped boxes already include every one of the46 measured
    // cartridge/follower poses; retain their partition instead of filling the
    // curved magazine's empty space with two identical whole-unit boxes.
    if(extended){std::memcpy(out,ManualReloadExtendedKalash::Bounds(),48);return true;}
    if(flame){std::memcpy(out,ManualReloadFlame::Bounds(),48);return true;}
    if(hellbreath){std::memcpy(out,ManualReloadHellbreath::Bounds(),48);return true;}
    if(helsing){std::memcpy(out,ManualReloadHelsing::Bounds(),48);return true;}
    if(tikhar){std::memcpy(out,ManualReloadTikhar::Bounds(),48);return true;}
    if(vsv){std::memcpy(out,ManualReloadVSV::Bounds(),48);return true;}
    if(beltBox){std::memcpy(out,ManualReloadAbzats::Bounds(),48);return true;}
    if(bullpup){std::memcpy(out,ManualReloadBullpup::Bounds(),48);
        if(moving)for(unsigned part=0;part<2;++part)for(unsigned r=0;r<3;++r){
            out[part*6+r]=(std::min)(out[part*6+r],moving[r]);out[part*6+3+r]=(std::max)(out[part*6+3+r],moving[3+r]);}return true;}
    if(strip){
        constexpr float split=-.076904296875f;
        const float shell[12]={-.1669921875f,-.0069580078125f,.06884765625f,split,.016845703125f,.104736328125f,
            split,-.0069580078125f,.06884765625f,.01318359375f,.016845703125f,.104736328125f};
        std::memcpy(out,shell,sizeof(shell));
        if(moving)for(unsigned part=0;part<2;++part){float low[3]={moving[0],moving[1],moving[2]},high[3]={moving[3],moving[4],moving[5]};
            if(part==0)high[0]=(std::min)(high[0],split);else low[0]=(std::max)(low[0],split);
            if(low[0]>high[0])continue;
            for(unsigned r=0;r<3;++r){out[part*6+r]=(std::min)(out[part*6+r],low[r]);out[part*6+3+r]=(std::max)(out[part*6+3+r],high[r]);}}
        return true;
    }
    const float shell[12]={-.0142822265625f,-.1904296875f,-.005126953125f,.013916015625f,-.0743408203125f,.0970458984375f,
        -.012451171875f,-.11865234375f,-.0281982421875f,.0120849609375f,-.0018310546875f,.073974609375f};
    std::memcpy(out,shell,sizeof(shell));constexpr float split=-.095f;
    if(!moving)return true;
    for(unsigned part=0;part<2;++part){float low[3]={moving[0],moving[1],moving[2]},high[3]={moving[3],moving[4],moving[5]};
        if(part==0)high[1]=(std::min)(high[1],split);else low[1]=(std::max)(low[1],split);
        if(low[1]>high[1])continue;
        for(unsigned r=0;r<3;++r){out[part*6+r]=(std::min)(out[part*6+r],low[r]);out[part*6+3+r]=(std::max)(out[part*6+3+r],high[r]);}
    }return true;
}
// Side silhouette of att_magazin_1.model (SHA256 d3ca3c2a047f169e...):
// exact piecewise-linear compression of the 77 native mesh cross sections.
// The feed lips and floor plate are deliberately excluded from palm acquisition.
struct Slice {float y,lo,hi;};
constexpr Slice Slices[]={
    {-.17431640625f,.0362548828125f,.069930594308f},
    {-.164428710938f,.0299926757812f,.0853271484375f},
    {-.163330078125f,.029296875f,.0867004394531f},
    {-.158569335938f,.0265869140625f,.0926513671875f},
    {-.154541015625f,.0242938701923f,.0963134765625f},
    {-.153442382812f,.0236684945913f,.0970458984375f},
    {-.151977539062f,.0228346604567f,.0970458984375f},
    {-.15087890625f,.0222092848558f,.0963134765625f},
    {-.139526367188f,.0157470703125f,.0894628064386f},
    {-.129638671875f,.0113047724185f,.08349609375f},
    {-.1142578125f,.00439453125f,.0756548713235f},
    {-.110961914062f,.0031343347886f,.073974609375f},
    {-.0908203125f,-.00456686580882f,.0648193359375f},
    {-.08935546875f,-.005126953125f,.0642665647111f},
    {-.0714111328125f,-.0098622639974f,.0574951171875f},
    {-.06298828125f,-.0120849609375f,.0553537142479f},
    {-.052001953125f,-.0146484375f,.0525605799788f},
    {-.0501708984375f,-.0150146484375f,.0520950576006f},
    {-.0498046875f,-.0150833129883f,.052001953125f},
    {-.0443115234375f,-.01611328125f,.0505230243389f},
    {-.03515625f,-.0210066170528f,.0480581430288f}
};
inline float Clamp(float x,float lo,float hi){return (std::max)(lo,(std::min)(hi,x));}
inline float SegmentDistanceSquared(float y,float z,float ay,float az,float by,float bz){
    const float dy=by-ay,dz=bz-az,denom=dy*dy+dz*dz;
    const float t=denom>0?Clamp(((y-ay)*dy+(z-az)*dz)/denom,0,1):0;
    const float ey=y-ay-t*dy,ez=z-az-t*dz;return ey*ey+ez*ez;
}
inline float MagazineDistanceSquared(const float p[3],bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    if(extended){if(!MountFinite(p,3))return (std::numeric_limits<float>::infinity)();
        unsigned count=0;const auto* v=ManualReloadExtendedKalash::Silhouette(count);float side=(std::numeric_limits<float>::infinity)();
        for(unsigned i=1;i<count;++i){const auto a=v[i-1],b=v[i];if(p[1]>=a.y&&p[1]<=b.y){const float t=(p[1]-a.y)/(b.y-a.y);if(p[2]>=a.lo+t*(b.lo-a.lo)&&p[2]<=a.hi+t*(b.hi-a.hi)){side=0;break;}}
            side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],a.y,a.lo,b.y,b.lo));side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],a.y,a.hi,b.y,b.hi));}
        side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],v[0].y,v[0].lo,v[0].y,v[0].hi));const auto a=v[count-1];side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],a.y,a.lo,a.y,a.hi));
        const auto* b=ManualReloadExtendedKalash::ShellBounds();const float dx=p[0]-Clamp(p[0],b[0],b[3]);return side+dx*dx;
    }
    if(flame){const auto* b=ManualReloadFlame::GrabBounds();float sum=0;for(unsigned r=0;r<3;++r){const float v=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=v*v;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(hellbreath){const auto* b=ManualReloadHellbreath::ShellBounds();float sum=0;for(unsigned r=0;r<3;++r){const float v=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=v*v;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(helsing){const auto* b=ManualReloadHelsing::ShellBounds();float sum=0;for(unsigned r=0;r<3;++r){const float v=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=v*v;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(tikhar){const auto* b=ManualReloadTikhar::ShellBounds();float sum=0;for(unsigned r=0;r<3;++r){const float v=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=v*v;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(vsv){const auto* b=ManualReloadVSV::ShellBounds();float sum=0;for(unsigned r=0;r<3;++r){const float d=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=d*d;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(beltBox){const auto* b=ManualReloadAbzats::BoxBounds();float sum=0;for(unsigned r=0;r<3;++r){const float d=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=d*d;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(bullpup){const auto* b=ManualReloadBullpup::ShellBounds();float sum=0;for(unsigned r=0;r<3;++r){const float d=p[r]-Clamp(p[r],b[r],b[r+3]);sum+=d*d;}return MountFinite(p,3)?sum:(std::numeric_limits<float>::infinity)();}
    if(!MountFinite(p,3))return (std::numeric_limits<float>::infinity)();
    if(strip){
        constexpr float low[]={StripLow.x,StripLow.y,StripLow.z},high[]={StripHigh.x,StripHigh.y,StripHigh.z};
        float squared=0;for(unsigned r=0;r<3;++r){const float d=p[r]-Clamp(p[r],low[r],high[r]);squared+=d*d;}return squared;
    }
    float side=(std::numeric_limits<float>::infinity)();
    for(unsigned i=1;i<sizeof(Slices)/sizeof(*Slices);++i){const auto a=Slices[i-1],b=Slices[i];
        if(p[1]>=a.y&&p[1]<=b.y){const float t=(p[1]-a.y)/(b.y-a.y);
            if(p[2]>=a.lo+t*(b.lo-a.lo)&&p[2]<=a.hi+t*(b.hi-a.hi)){side=0;break;}}
        side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],a.y,a.lo,b.y,b.lo));
        side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],a.y,a.hi,b.y,b.hi));
    }
    side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],Slices[0].y,Slices[0].lo,Slices[0].y,Slices[0].hi));
    const auto last=Slices[sizeof(Slices)/sizeof(*Slices)-1];
    side=(std::min)(side,SegmentDistanceSquared(p[1],p[2],last.y,last.lo,last.y,last.hi));
    const float dx=p[0]-Clamp(p[0],-.0142822265625f,.013916015625f);return side+dx*dx;
}
inline bool ReferenceInMagazine(const float chartFromMagazine[12],const float chartFromReference[12],float out[3]){
    if(!out||!MountFinite(chartFromReference,12))return false;
    float inverse[12],local[12];if(!MountInverse(chartFromMagazine,inverse))return false;
    MountMultiply(inverse,chartFromReference,local);for(unsigned r=0;r<3;++r)out[r]=local[r*4+3];return MountFinite(out,3);
}
inline bool Touches(const float chartFromMagazine[12],const float chartFromReference[12],float radius,bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    float p[3];return std::isfinite(radius)&&radius>=0&&ReferenceInMagazine(chartFromMagazine,chartFromReference,p)
        &&MagazineDistanceSquared(p,strip,bullpup,beltBox,vsv,tikhar,helsing,hellbreath,flame,extended)<=radius*radius;
}
// This is a NEW docking aid around a measured front-lip datum. Metro's authored
// reload carries the magazine and does not supply a fixed physical hinge.
inline bool RockPose(const float seat[12],float angle,float out[12]){
    if(!MountFinite(seat,12)||!std::isfinite(angle)||!out)return false;
    const float c=std::cos(angle),s=std::sin(angle);
    const float rock[12]={1,0,0,0,0,c,s,PivotY-c*PivotY-s*PivotZ,
        0,-s,c,PivotZ+s*PivotY-c*PivotZ};
    MountMultiply(seat,rock,out);return MountFinite(out,12);
}
struct Projection {
    float magazine[12]={},reference[12]={};
    float angle=0,positionError=0,rotationError=0;
    bool valid=false;
};
class RockGrab {
    float referenceFromMagazine_[12]={};bool valid_=false;
public:
    void Reset(){valid_=false;}
    bool Valid()const{return valid_;}
    const float* Attachment()const{return referenceFromMagazine_;}
    bool Capture(const float reference[12],const float magazine[12]){
        Reset();float inverse[12];if(!MountFinite(magazine,12)||!MountInverse(reference,inverse))return false;
        MountMultiply(inverse,magazine,referenceFromMagazine_);valid_=MountFinite(referenceFromMagazine_,12);return valid_;
    }
    bool FreePose(const float reference[12],float magazine[12])const{
        if(!valid_||!MountFinite(reference,12)||!magazine)return false;
        MountMultiply(reference,referenceFromMagazine_,magazine);return MountFinite(magazine,12);
    }
    Projection Project(const float seat[12],const float rawReference[12])const{
        Projection result;if(!valid_||!MountFinite(rawReference,12))return result;
        float inverseSeat[12],magazineFromReference[12],localReference[12],rawMagazine[12],localMagazine[12];
        if(!MountInverse(seat,inverseSeat)||!MountInverse(referenceFromMagazine_,magazineFromReference)
            ||!FreePose(rawReference,rawMagazine))return result;
        MountMultiply(inverseSeat,rawReference,localReference);MountMultiply(inverseSeat,rawMagazine,localMagazine);
        const float ly=magazineFromReference[7]-PivotY,lz=magazineFromReference[11]-PivotZ;
        const float ry=localReference[7]-PivotY,rz=localReference[11]-PivotZ;
        if(ly*ly+lz*lz<.001225f)return result;
        // Closest one-DOF fit combines the actual grasp lever and orientation.
        // 4 cm orientation weight is an explicit ergonomic design parameter.
        constexpr float weight=.04f*.04f;
        const float sine=ry*lz-rz*ly+weight*(localMagazine[6]-localMagazine[9]);
        const float cosine=ry*ly+rz*lz+weight*(localMagazine[5]+localMagazine[10]);
        result.angle=Clamp(std::atan2(sine,cosine),0,ClearAngle);
        if(!RockPose(seat,result.angle,result.magazine))return result;
        MountMultiply(result.magazine,magazineFromReference,result.reference);
        float squared=0;for(unsigned r=0;r<3;++r){const float e=result.reference[r*4+3]-rawReference[r*4+3];squared+=e*e;}
        result.positionError=std::sqrt(squared);
        float inverse[12],error[12];if(!MountInverse(result.reference,inverse))return result;
        MountMultiply(inverse,rawReference,error);
        result.rotationError=std::acos(Clamp((error[0]+error[5]+error[10]-1)*.5f,-1,1));
        result.valid=MountFinite(result.reference,12)&&std::isfinite(result.rotationError);return result;
    }
};
// Native stroke magnitude, projected onto receiver-local negative Z. Require a
// deliberate pull AND return; neither speed nor render refresh rate is involved.
class Cycle {
    bool pulled_=false;
public:
    void Reset(){pulled_=false;}
    bool Pulled()const{return pulled_;}
    bool Update(float distance,bool held,bool visibleAtTarget,float travel=BoltTravel){
        if(!held||!std::isfinite(distance)){Reset();return false;}
        if(!visibleAtTarget)return false;
        if(!std::isfinite(travel)||travel<=.002f){Reset();return false;}
        if(distance>=travel-.002f)pulled_=true;
        if(pulled_&&distance<=.002f){Reset();return true;}return false;
    }
};
}
