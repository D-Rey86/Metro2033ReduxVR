#pragma once
#include "ManualReload.h"
#include "ManualReloadGuide.h"
#include "ManualReloadGrip.h"
#include "WorldContact.h"

// One deliberate support-hand owner. The adapter supplies completed visible
// contacts and acknowledges the copied Session under its native ownership lock.
// No input devices, engine calls, inventory writes, allocations or clock reads.
namespace ManualReloadHandling {
using namespace NativeVisualReplay;
using ManualReload::Phase;
enum class Mode { None=0, Carry=2, ReturnHand=6, Bolt=7 };
enum class Cue { None, Grab, Removed, Seat, Cycle, Return, Drop };
struct Sample {
    float rawReference[12]={},visibleReference[12]={},seat[12]={},magazine[12]={},worldMagazine[12]={},supply[12]={};
    float boltHome[12]={},receiver[12]={};
    float guideAngle=0,guidePositionError=0,guideRotationError=0,guideBlend=0,boltDistance=0;
    bool valid=false,supplyValid=false,boltValid=false,guideVisible=false;
    float releaseVelocity[3]={},releaseAngular[3]={};
};
struct Context {
    ManualReload::Owner owner;
    ManualReload::Unit retainedUnit;
    std::uint64_t now=0;
    bool enabled=false,grip=false,trigger=false;
    bool carryEnabled=false,carrySuspended=false;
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
// Dustin approved a 6 cm / 60 degree automatic snap. Compare the measured
// feed-lip top in one shared chart, independent of the palm acquisition radius.
// Moving outside this area never constrains or cancels a held magazine.
inline bool SocketDistance(const float seat[12],const float magazine[12],float unitsPerMetre,float& squared){
    float sa=0,sb=0;
    if(!RigidScale(seat,sa)||!RigidScale(magazine,sb)||std::abs(sa-sb)>.0001f
        ||!std::isfinite(unitsPerMetre)||unitsPerMetre<.25f||unitsPerMetre>4)return false;
    constexpr float top[]={-.00018310546875f,-.0018310546875f,.00933837890625f};
    squared=0;
    for(unsigned r=0;r<3;++r){float difference=magazine[r*4+3]-seat[r*4+3];
        for(unsigned c=0;c<3;++c)difference+=(magazine[r*4+c]-seat[r*4+c])*top[c];
        squared+=difference*difference;}
    return std::isfinite(squared);
}
inline bool InSocket(const float seat[12],const float magazine[12],float unitsPerMetre){
    float squared=0;if(!SocketDistance(seat,magazine,unitsPerMetre,squared))return false;
    const float radius=.06f*unitsPerMetre;
    if(squared>std::nextafter(radius*radius,(std::numeric_limits<float>::infinity)()))return false;
    auto a=Affine(seat),b=Affine(magazine);const float sa=Scale(seat),sb=Scale(magazine);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){a.m[r*4+c]/=sa;b.m[r*4+c]/=sb;}
    return WorldContact::RotationAngle(a,b)<=std::nextafter(1.0471975511965977f,(std::numeric_limits<float>::infinity)());
}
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
    ManualReload::Unit carried_;
    bool previousGrip_=true,armed_=false,releaseGate_=false;
    bool released_=false,snapArmed_=false;
    std::uint64_t releasedAt_=0;
    float releasedWorld_[12]={};
    float releasedVelocity_[3]={},releasedAngular_[3]={};
    std::uint64_t since_=0,offsetSince_=0;
    float referenceOffset_[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    float boltGrab_[12]={};
    float units_=1;
    bool CaptureMagazine(const float reference[12],const float magazine[12]){
        float handScale=0,magazineScale=0;
        if(!RigidScale(reference,handScale)||!RigidScale(magazine,magazineScale))return false;
        const float relativeScale=magazineScale/handScale;
        float attachment[12];std::memcpy(attachment,ManualReloadGrip::ReferenceFromMagazine(),48);
        for(float& v:attachment)v*=relativeScale;
        const auto identity=HandFingerPose::Identity();return grab_.Capture(identity.m,attachment);
    }
    static constexpr unsigned HandBlendMs=120,GuideBlendMs=90,ReturnMs=180;
    void Offset(const Context& c){
        float inverse[12];if(MountInverse(c.sample.rawReference,inverse)){
            MountMultiply(inverse,c.sample.visibleReference,referenceOffset_);offsetSince_=c.now;
        }
    }
    void Return(const Context& c,Mode mode){
        mode_=mode;since_=c.now;Offset(c);releaseGate_=c.grip;
    }
public:
    Mode State()const{return mode_;}
    const ManualReload::Owner& Identity()const{return owner_;}
    const float* Attachment()const{return grab_.Attachment();}
    const float* ReleaseWorld()const{return releasedWorld_;}
    std::uint64_t ReleasedAt()const{return releasedAt_;}
    const float* ReleaseVelocity()const{return releasedVelocity_;}
    const float* ReleaseAngular()const{return releasedAngular_;}
    const ManualReload::Unit& Carried()const{return carried_;}
    bool HandHeld()const{return !released_&&mode_==Mode::Carry;}
    bool ReturningAttached()const{return false;}
    bool Consumes()const{return mode_!=Mode::None||releaseGate_;}
    bool HasMagazine()const{return HandHeld()&&grab_.Valid();}
    void Reset(){*this=Handling{};}
    Cue Update(const Context& c,ManualReload::Session& session){
        if(mode_==Mode::Carry&&(c.carryEnabled||c.enabled)){
            // Tracking/menu suspension is not a release edge. Preserve the
            // attachment and last valid world pose until live input resumes.
            if(c.carrySuspended||!c.sample.valid)return Cue::None;
            if(c.retainedUnit.stock)carried_=c.retainedUnit;
            if(session.Identity()==owner_&&session.State()==Phase::Held)carried_=session.Carried();
            previousGrip_=c.grip;
            if(!released_){
                float squared=0;const float radius=.06f*c.unitsPerMetre;
                // Only physical clearance arms a removed magazine. Merely
                // twisting it in place must not undo the acquisition.
                if(!snapArmed_&&c.enabled&&c.presentationReady
                    &&SocketDistance(c.sample.seat,c.sample.magazine,c.unitsPerMetre,squared)
                    &&squared>std::nextafter(radius*radius,(std::numeric_limits<float>::infinity)()))snapArmed_=true;
                if(snapArmed_&&c.enabled&&c.presentationReady
                    &&InSocket(c.sample.seat,c.sample.magazine,c.unitsPerMetre)&&carried_.stock
                    &&session.AdoptHeld(c.owner,session.NativeAmmo(),carried_)
                    &&session.BeginInsertion()&&session.FinishInsertion()){
                    owner_=c.owner;mode_=Mode::None;grab_.Reset();releaseGate_=c.grip;armed_=!c.grip;return Cue::Seat;
                }
            }
            if(!c.grip&&!released_){
                released_=true;releasedAt_=c.now;std::memcpy(releasedWorld_,c.sample.worldMagazine,48);
                std::memcpy(releasedVelocity_,c.sample.releaseVelocity,12);std::memcpy(releasedAngular_,c.sample.releaseAngular,12);
            }
            if(!released_)return Cue::None;
            // A native unload already in flight retains its immutable release
            // pose until its acknowledgement. No second unload is published.
            if(session.Identity()==owner_&&session.State()==Phase::AwaitUnload)return Cue::None;
            if(session.Identity()==owner_&&session.State()==Phase::Held)session.Stow();
            mode_=Mode::None;grab_.Reset();releaseGate_=false;armed_=true;return Cue::Drop;
        }
        // Ammo-session progress can outlive hand ownership (empty gun or an
        // inserted magazine awaiting the bolt). Only a hand already claimed
        // by this handler may retain a release gate during cancellation.
        const bool previouslyOwned=Consumes();
        const bool changed=c.owner!=owner_;
        if(changed){Reset();owner_=c.owner;}
        const bool edge=c.grip&&!previousGrip_;previousGrip_=c.grip;
        if(!c.enabled||!c.sample.valid||!c.owner.Valid()||session.Identity()!=c.owner){
            session.Abort();mode_=Mode::None;grab_.Reset();cycle_.Reset();armed_=false;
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
        if(mode_==Mode::ReturnHand){if(c.now>=since_&&c.now-since_>=ReturnMs)mode_=Mode::None;return Cue::None;}
        if(mode_==Mode::Bolt){
            if(!c.grip){cycle_.Reset();Return(c,Mode::ReturnHand);return Cue::None;}
            if(!c.presentationReady)return Cue::None;
            if(c.sample.guidePositionError>.08f*units_||c.sample.guideRotationError>.8f){cycle_.Reset();Return(c,Mode::ReturnHand);return Cue::None;}
            if(cycle_.Update(c.sample.boltDistance,true,c.sample.guideVisible)&&session.FinishCycle()){
                Return(c,Mode::ReturnHand);return Cue::Cycle;}return Cue::None;
        }
        if(!edge||releaseGate_||!c.presentationReady)return Cue::None;
        if(phase==Phase::Ready&&!c.trigger&&ManualReloadGuide::Touches(c.sample.seat,c.sample.visibleReference,c.contactRadius)){
            if(CaptureMagazine(c.sample.visibleReference,c.sample.seat)&&session.BeginExtraction(false)
                &&session.FinishExtraction()){
                // Grabbing detaches the unit. The existing native HUD mailbox
                // acknowledges the single unload; hand motion never supplies
                // an extraction path, angle, distance limit or cancellation.
                mode_=Mode::Carry;released_=false;snapArmed_=false;carried_={};since_=c.now;Offset(c);return Cue::Grab;}
        }else if(phase==Phase::Empty&&c.sample.supplyValid&&ManualReloadGuide::Touches(c.sample.supply,c.sample.visibleReference,c.contactRadius)){
            if(CaptureMagazine(c.sample.visibleReference,c.sample.supply)&&session.PickUpFresh()){
                mode_=Mode::Carry;released_=false;snapArmed_=true;carried_=session.Carried();Offset(c);return Cue::Grab;}
        }else if(phase==Phase::NeedsCycle&&c.sample.boltValid){
            float local[3];if(ManualReloadGuide::ReferenceInMagazine(c.sample.boltHome,c.sample.visibleReference,local)
                &&local[0]*local[0]+local[1]*local[1]+local[2]*local[2]<=c.contactRadius*c.contactRadius){
                float inverse[12];if(MountInverse(c.sample.boltHome,inverse)){
                    MountMultiply(inverse,c.sample.visibleReference,boltGrab_);mode_=Mode::Bolt;since_=c.now;cycle_.Reset();return Cue::Grab;
                }
            }
        }return Cue::None;
    }
    Render Evaluate(const float rawReference[12],const float[12],const float[12],
        const float eyeFromWorld[12],const float boltHome[12],const float receiver[12],std::uint64_t now)const{
        Render out;if(!MountFinite(rawReference,12))return out;std::memcpy(out.reference,rawReference,48);out.valid=true;
        const float elapsed=now>=since_?float(now-since_):0;
        if(released_&&mode_==Mode::Carry){
            if(!MountFinite(eyeFromWorld,12)){out.valid=false;return out;}
            MountMultiply(eyeFromWorld,releasedWorld_,out.magazine);out.magazineOverride=true;
        }else if(mode_==Mode::Carry||mode_==Mode::ReturnHand){
            const float remaining=1-Smooth((now>=offsetSince_?float(now-offsetSince_):0)/HandBlendMs);
            if(remaining>0){const auto identity=HandFingerPose::Identity();float offset[12];
                if(!Blend(identity.m,referenceOffset_,remaining,offset)){out.valid=false;return out;}
                MountMultiply(rawReference,offset,out.reference);out.hand=true;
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
