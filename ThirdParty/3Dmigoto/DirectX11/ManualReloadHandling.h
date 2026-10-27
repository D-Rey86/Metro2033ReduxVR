#pragma once
#include "ManualReload.h"
#include "ManualReloadGuide.h"
#include "WorldContact.h"

// One deliberate support-hand owner. The adapter supplies completed visible
// contacts and acknowledges the copied Session under its native ownership lock.
// No input devices, engine calls, inventory writes, allocations or clock reads.
namespace ManualReloadHandling {
using namespace NativeVisualReplay;
using ManualReload::Phase;
enum class Mode { None, Extract, Carry, Insert, ReturnSeat, ReturnSupply, ReturnHand, Bolt };
enum class Cue { None, Grab, Removed, Seat, Cycle, Return };
struct Sample {
    float rawReference[12]={},visibleReference[12]={},seat[12]={},magazine[12]={},worldMagazine[12]={},supply[12]={};
    float boltHome[12]={},receiver[12]={};
    float guideAngle=0,guidePositionError=0,guideRotationError=0,guideBlend=0,boltDistance=0;
    bool valid=false,supplyValid=false,boltValid=false,guideVisible=false;
};
struct Context {
    ManualReload::Owner owner;
    std::uint64_t now=0;
    bool enabled=false,grip=false,trigger=false;
    // Draw completion can briefly lag while native ownership and tracking are
    // valid. Suspend physical progress; never discard a carried unit for it.
    bool presentationReady=true;
    float contactRadius=.028f;
    float unitsPerMetre=1;
    Sample sample;
};
inline WorldContact::Affine Affine(const float m[12]){WorldContact::Affine a;std::memcpy(a.m,m,48);return a;}
inline float Smooth(float t){t=ManualReloadGuide::Clamp(t,0,1);return t*t*(3-2*t);}
inline float Scale(const float m[12]){return std::sqrt(m[0]*m[0]+m[4]*m[4]+m[8]*m[8]);}
inline bool RigidScale(const float m[12],float& scale){
    if(!MountFinite(m,12))return false;scale=Scale(m);if(!std::isfinite(scale)||scale<.25f||scale>4)return false;
    auto normalized=Affine(m);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)normalized.m[r*4+c]/=scale;
    return HandFingerPose::Rigid(normalized);
}
// Both magazine endpoints retain the same uniform native mesh scale. Rotation
// interpolation operates on proper rotations rather than normalizing scaled
// matrices as if they were quaternions.
inline bool Blend(const float a[12],const float b[12],float t,float out[12]){
    float sa=0,sb=0;if(!RigidScale(a,sa)||!RigidScale(b,sb)||std::abs(sa-sb)>.0001f||!out)return false;
    if(t<=0){std::memcpy(out,a,48);return true;}if(t>=1){std::memcpy(out,b,48);return true;}
    auto x=Affine(a),y=Affine(b);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){x.m[r*4+c]/=sa;y.m[r*4+c]/=sb;}
    auto result=WorldContact::Interpolate(x,y,t);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result.m[r*4+c]*=sa;
    std::memcpy(out,result.m,48);return MountFinite(out,12);
}
inline bool NearPose(const float a[12],const float b[12],float positionTolerance,float angleTolerance=.025f){
    float sa=0,sb=0;if(!RigidScale(a,sa)||!RigidScale(b,sb)||std::abs(sa-sb)>.0001f)return false;
    float distance=0;for(unsigned r=0;r<3;++r){const float e=a[r*4+3]-b[r*4+3];distance+=e*e;}
    if(distance>positionTolerance*positionTolerance)return false;
    auto x=Affine(a),y=Affine(b);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){x.m[r*4+c]/=sa;y.m[r*4+c]/=sb;}
    return WorldContact::RotationAngle(x,y)<=angleTolerance;
}
class Approach {
    bool below_=false;
public:
    void Reset(){below_=false;}
    bool Update(const float seat[12],const float magazine[12]){
        float inverse[12],relative[12];if(!MountInverse(seat,inverse)||!MountFinite(magazine,12)){Reset();return false;}
        MountMultiply(inverse,magazine,relative);const float pivot[]={0,ManualReloadGuide::PivotY,ManualReloadGuide::PivotZ};
        float delta[3];for(unsigned r=0;r<3;++r)delta[r]=relative[r*4+1]*pivot[1]+relative[r*4+2]*pivot[2]+relative[r*4+3]-pivot[r];
        if(delta[1]<=-.012f)below_=true;
        const float angle=std::atan2(relative[6]-relative[9],relative[5]+relative[10]);
        const float c=std::cos(angle),s=std::sin(angle);
        const float trace=relative[0]+c*(relative[5]+relative[10])+s*(relative[6]-relative[9]);
        const float offAxis=std::acos(ManualReloadGuide::Clamp((trace-1)*.5f,-1,1));
        return below_&&delta[1]>=-.008f&&delta[1]<=.012f&&std::abs(delta[0])<=.018f&&std::abs(delta[2])<=.025f
            &&angle>=ManualReloadGuide::ClearAngle-.14f&&angle<=ManualReloadGuide::ClearAngle+.14f&&offAxis<=.30f;
    }
};
struct Render {
    float reference[12]={},magazine[12]={};
    float targetReference[12]={};
    float angle=0,positionError=0,rotationError=0,blend=0,boltDistance=0;
    bool guide=false,hand=false,magazineOverride=false,valid=false;
};
class Handling {
    ManualReload::Owner owner_;
    Mode mode_=Mode::None;
    ManualReloadGuide::RockGrab grab_;
    ManualReloadGuide::Cycle cycle_;
    Approach approach_;
    bool previousGrip_=true,armed_=false,releaseGate_=false;
    std::uint64_t since_=0,offsetSince_=0;
    float referenceOffset_[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    float returningWorld_[12]={},boltGrab_[12]={};
    float units_=1;
    static constexpr unsigned HandBlendMs=120,GuideBlendMs=90,ReturnMs=180;
    void Offset(const Context& c){
        float inverse[12];if(MountInverse(c.sample.rawReference,inverse)){
            MountMultiply(inverse,c.sample.visibleReference,referenceOffset_);offsetSince_=c.now;
        }
    }
    void Return(const Context& c,Mode mode){
        mode_=mode;since_=c.now;Offset(c);std::memcpy(returningWorld_,c.sample.worldMagazine,48);releaseGate_=c.grip;
    }
public:
    Mode State()const{return mode_;}
    const ManualReload::Owner& Identity()const{return owner_;}
    const float* Attachment()const{return grab_.Attachment();}
    bool HandHeld()const{return mode_==Mode::Extract||mode_==Mode::Carry||mode_==Mode::Insert;}
    bool ReturningAttached()const{return mode_==Mode::ReturnSeat;}
    bool Consumes()const{return mode_!=Mode::None||releaseGate_;}
    bool HasMagazine()const{return HandHeld()&&grab_.Valid();}
    void Reset(){*this=Handling{};}
    Cue Update(const Context& c,ManualReload::Session& session){
        // Ammo-session progress can outlive hand ownership (empty gun or an
        // inserted magazine awaiting the bolt). Only a hand already claimed
        // by this handler may retain a release gate during cancellation.
        const bool previouslyOwned=Consumes();
        const bool changed=c.owner!=owner_;
        if(changed){Reset();owner_=c.owner;}
        const bool edge=c.grip&&!previousGrip_;previousGrip_=c.grip;
        if(!c.enabled||!c.sample.valid||!c.owner.Valid()||session.Identity()!=c.owner){
            session.Abort();mode_=Mode::None;grab_.Reset();cycle_.Reset();approach_.Reset();armed_=false;
            releaseGate_=c.grip&&previouslyOwned;return Cue::None;
        }
        if(!std::isfinite(c.unitsPerMetre)||c.unitsPerMetre<.25f||c.unitsPerMetre>4){session.Abort();Reset();return Cue::None;}
        units_=c.unitsPerMetre;
        if(!c.grip){armed_=true;releaseGate_=false;}
        if(changed||!armed_)return Cue::None;
        const auto phase=session.State();
        // Native reload/use, owner loss or a failed native acknowledgement owns
        // the result. Never replay a physical action or refill during cleanup.
        if(phase==Phase::Ready&&mode_!=Mode::None&&mode_!=Mode::ReturnHand){Return(c,Mode::ReturnHand);grab_.Reset();}
        if(mode_==Mode::ReturnSeat){if(c.now>=since_&&c.now-since_>=ReturnMs){session.CancelExtraction();mode_=Mode::None;grab_.Reset();}return Cue::None;}
        if(mode_==Mode::ReturnSupply||mode_==Mode::ReturnHand){if(c.now>=since_&&c.now-since_>=ReturnMs)mode_=Mode::None;return Cue::None;}
        if(mode_==Mode::Extract){
            if(!c.grip){Return(c,Mode::ReturnSeat);return Cue::Return;}
            if(!c.presentationReady)return Cue::None;
            if(c.sample.guidePositionError>.08f*units_||c.sample.guideRotationError>.8f){Return(c,Mode::ReturnSeat);return Cue::Return;}
            if(c.sample.guideVisible&&c.sample.guideBlend>=1&&c.sample.guideAngle>=ManualReloadGuide::ClearAngle-.002f
                &&session.FinishExtraction()){mode_=Mode::Carry;Offset(c);approach_.Reset();return Cue::Removed;}return Cue::None;
        }
        if(mode_==Mode::Carry||mode_==Mode::Insert){
            if(!c.grip){if(session.Stow()){Return(c,Mode::ReturnSupply);grab_.Reset();return Cue::Return;}return Cue::None;}
            if(!c.presentationReady)return Cue::None;
            if(mode_==Mode::Carry){
                if(phase==Phase::Held&&approach_.Update(c.sample.seat,c.sample.magazine)&&session.BeginInsertion()){
                    mode_=Mode::Insert;since_=c.now;return Cue::Grab;}
            }else{
                if(c.sample.guidePositionError>.06f*units_||c.sample.guideRotationError>.65f){
                    if(session.WithdrawInsertion()){mode_=Mode::Carry;Offset(c);approach_.Reset();}return Cue::None;}
                if(c.sample.guideVisible&&c.sample.guideBlend>=1&&c.sample.guideAngle<=.015f&&session.FinishInsertion()){
                    Return(c,Mode::ReturnHand);grab_.Reset();return Cue::Seat;}
            }return Cue::None;
        }
        if(mode_==Mode::Bolt){
            if(!c.grip){cycle_.Reset();Return(c,Mode::ReturnHand);return Cue::None;}
            if(!c.presentationReady)return Cue::None;
            if(c.sample.guidePositionError>.08f*units_||c.sample.guideRotationError>.8f){cycle_.Reset();Return(c,Mode::ReturnHand);return Cue::None;}
            if(cycle_.Update(c.sample.boltDistance,true,c.sample.guideVisible)&&session.FinishCycle()){
                Return(c,Mode::ReturnHand);return Cue::Cycle;}return Cue::None;
        }
        if(!edge||releaseGate_||!c.presentationReady)return Cue::None;
        if(phase==Phase::Ready&&!c.trigger&&ManualReloadGuide::Touches(c.sample.seat,c.sample.visibleReference,c.contactRadius)){
            if(grab_.Capture(c.sample.visibleReference,c.sample.seat)&&session.BeginExtraction(false)){
                mode_=Mode::Extract;since_=c.now;return Cue::Grab;}
        }else if(phase==Phase::Empty&&c.sample.supplyValid&&ManualReloadGuide::Touches(c.sample.supply,c.sample.visibleReference,c.contactRadius)){
            if(grab_.Capture(c.sample.visibleReference,c.sample.supply)&&session.PickUpFresh()){
                mode_=Mode::Carry;Offset(c);approach_.Reset();return Cue::Grab;}
        }else if(phase==Phase::NeedsCycle&&c.sample.boltValid){
            float local[3];if(ManualReloadGuide::ReferenceInMagazine(c.sample.boltHome,c.sample.visibleReference,local)
                &&local[0]*local[0]+local[1]*local[1]+local[2]*local[2]<=c.contactRadius*c.contactRadius){
                float inverse[12];if(MountInverse(c.sample.boltHome,inverse)){
                    MountMultiply(inverse,c.sample.visibleReference,boltGrab_);mode_=Mode::Bolt;since_=c.now;cycle_.Reset();return Cue::Grab;
                }
            }
        }return Cue::None;
    }
    Render Evaluate(const float rawReference[12],const float seat[12],const float supply[12],
        const float eyeFromWorld[12],const float boltHome[12],const float receiver[12],std::uint64_t now)const{
        Render out;if(!MountFinite(rawReference,12))return out;std::memcpy(out.reference,rawReference,48);out.valid=true;
        const float elapsed=now>=since_?float(now-since_):0;
        if(mode_==Mode::Extract||mode_==Mode::Insert){
            const auto p=grab_.Project(seat,rawReference);if(!p.valid){out.valid=false;return out;}
            out.angle=p.angle;out.positionError=p.positionError;out.rotationError=p.rotationError;out.blend=Smooth(elapsed/GuideBlendMs);
            std::memcpy(out.targetReference,p.reference,48);
            const float escape=1-Smooth((p.positionError-.04f*units_)/(.04f*units_));
            out.valid=Blend(rawReference,p.reference,out.blend*escape,out.reference);out.hand=out.guide=out.valid;
        }else if(mode_==Mode::Carry||mode_==Mode::ReturnSeat||mode_==Mode::ReturnSupply||mode_==Mode::ReturnHand){
            const float remaining=1-Smooth((now>=offsetSince_?float(now-offsetSince_):0)/HandBlendMs);
            if(remaining>0){const auto identity=HandFingerPose::Identity();float offset[12];
                if(!Blend(identity.m,referenceOffset_,remaining,offset)){out.valid=false;return out;}
                MountMultiply(rawReference,offset,out.reference);out.hand=true;
            }
            if(mode_==Mode::ReturnSeat||mode_==Mode::ReturnSupply){
                float source[12];if(!MountFinite(eyeFromWorld,12)){out.valid=false;return out;}
                MountMultiply(eyeFromWorld,returningWorld_,source);
                out.valid=Blend(source,mode_==Mode::ReturnSeat?seat:supply,Smooth(elapsed/ReturnMs),out.magazine);out.magazineOverride=out.valid;
            }
        }else if(mode_==Mode::Bolt){
            float inverse[12],raw[12],reference[12];if(!MountInverse(receiver,inverse)||!MountFinite(boltHome,12)){out.valid=false;return out;}
            MountMultiply(boltHome,boltGrab_,reference);MountMultiply(inverse,rawReference,raw);
            float home[12];MountMultiply(inverse,reference,home);
            out.boltDistance=ManualReloadGuide::Clamp(home[11]-raw[11],0,ManualReloadGuide::BoltTravel);
            float moved[12];std::memcpy(moved,boltHome,48);
            for(unsigned r=0;r<3;++r)moved[r*4+3]-=receiver[r*4+2]*out.boltDistance;
            MountMultiply(moved,boltGrab_,reference);out.blend=Smooth(elapsed/GuideBlendMs);
            std::memcpy(out.targetReference,reference,48);
            float error=0;for(unsigned r=0;r<3;++r){const float e=reference[r*4+3]-rawReference[r*4+3];error+=e*e;}
            out.positionError=std::sqrt(error);out.rotationError=WorldContact::RotationAngle(Affine(reference),Affine(rawReference));
            const float escape=1-Smooth((out.positionError-.04f*units_)/(.04f*units_));
            out.valid=Blend(rawReference,reference,out.blend*escape,out.reference);out.hand=out.guide=out.valid;
        }
        if(HandHeld()&&grab_.Valid())out.valid=grab_.FreePose(out.reference,out.magazine);
        return out;
    }
};
}
