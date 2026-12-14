#pragma once
#include "ManualReload.h"
#include "ManualReloadGuide.h"
#include "ManualReloadGrip.h"
#include "ManualReloadBolt.h"
#include "ReloadPouchReserve.h"
#include "WorldContact.h"

// One deliberate support-hand owner. The adapter supplies completed visible
// contacts and acknowledges the copied Session under its native ownership lock.
// No input devices, engine calls, inventory writes, allocations or clock reads.
namespace ManualReloadHandling {
using namespace NativeVisualReplay;
using ManualReload::Phase;
enum class Mode { None=0, Carry=2, ReturnHand=6, Bolt=7, BoltReturn=8, Cover=9, Latch=10 };
enum class Cue { None, Grab, Removed, Seat, Cycle, Return, Drop };
struct Sample {
    float rawReference[12]={},visibleReference[12]={},seat[12]={},magazine[12]={},worldMagazine[12]={},supply[12]={};
    float boltHome[12]={},receiver[12]={},worldSeat[12]={};
    bool worldSeatValid=false;
    bool originalWeaponOrientation=false;
    float guideAngle=0,guidePositionError=0,guideRotationError=0,guideBlend=0,boltDistance=0;
    bool valid=false,supplyValid=false,boltValid=false,guideVisible=false,strip=false,shell=false,bullet=false,bullpup=false,beltBox=false,vsv=false,shambler=false,tikhar=false,helsing=false,hellbreath=false,bigun=false,flame=false,extended=false;
    unsigned helsingAmount=8;
    float releaseVelocity[3]={},releaseAngular[3]={};
    float contactHandBox[12]={};
    EquipmentBody::Point contactHandHalf={};
    ReloadPouchReserve::GrabVolume pouch;
};
struct Context {
    ManualReload::Owner owner;
    ManualReload::Unit retainedUnit;
    std::uint64_t now=0;
    bool enabled=false,grip=false,trigger=false;
    bool releaseButton=false,releaseEnabled=false;
    bool nativeInterrupted=false;
    bool carryEnabled=false,carrySuspended=false;
    bool ammoSelect=false,pouchContactKnown=false,pouchContact=false;
    // Draw completion can briefly lag while native ownership and tracking are
    // valid. Suspend physical progress; never discard a carried unit for it.
    bool presentationReady=true;
    bool palmOnSupport=false;
    float contactRadius=.028f;
    float unitsPerMetre=1;
    bool (*pouchAssistClear)()=nullptr;
    Sample sample;
};
inline WorldContact::Affine Affine(const float m[12]){WorldContact::Affine a;std::memcpy(a.m,m,48);return a;}
inline float Smooth(float t){t=ManualReloadGuide::Clamp(t,0,1);return t*t*(3-2*t);}
inline float Scale(const float m[12]){return std::sqrt(m[0]*m[0]+m[4]*m[4]+m[8]*m[8]);}
inline float AssistTurn(float start,float fraction){
    if(!std::isfinite(start)||!std::isfinite(fraction))return fraction;
    start=ManualReloadGuide::Clamp(start,0.f,1.f);
    fraction=ManualReloadGuide::Clamp(fraction,0.f,1.f);
    const float goal=fraction>start?1.f:0.f;
    const float travel=goal-start;
    if(std::abs(travel)<.001f)return fraction;
    const float progress=(fraction-start)/travel;
    // Leave the first half entirely manual and ease into the mechanical stop.
    return start+travel*(std::min)(1.f,progress+.25f*Smooth((progress-.5f)/.25f));
}
// Acquisition allowance around a small reload mechanism in tracking metres.
// The original grasp offset and the receiver still define the pull stroke.
constexpr float MechanismGrabMetres=.06f;
// Keep body storage and seating independent of the on-model grab allowance.
constexpr float PartGrabMetres=.045f;
inline float PartReach(const Context& c) {
    const float scale=Scale(c.sample.seat);
    return std::isfinite(scale)&&scale>.001f
        ?(std::max)(c.contactRadius,PartGrabMetres*c.unitsPerMetre/scale):c.contactRadius;
}
inline bool PouchContact(const Context& c){
    const auto& s=c.sample;
    if(s.supplyValid&&s.pouch.Contains(s.visibleReference,.025f*c.unitsPerMetre))return true;
    float local[3];
    if(!s.supplyValid||!ManualReloadGuide::ReferenceInMagazine(s.supply,s.visibleReference,local))return false;
    const float distance=ManualReloadGuide::MagazineDistanceSquared(local,s.strip,s.bullpup,s.beltBox,s.vsv,s.tikhar,s.helsing,s.hellbreath,s.flame,s.extended);
    const float radius=.10f*c.unitsPerMetre/Scale(s.supply);
    return distance<=c.contactRadius*c.contactRadius
        ||(std::isfinite(radius)&&distance<=radius*radius&&c.pouchAssistClear&&c.pouchAssistClear());
}
inline bool RigidScale(const float m[12],float& scale){
    if(!MountFinite(m,12))return false;scale=Scale(m);if(!std::isfinite(scale)||scale<.25f||scale>4)return false;
    auto normalized=Affine(m);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)normalized.m[r*4+c]/=scale;
    if(NativeVisualReplay::ReversesWinding(m))NativeVisualReplay::ReflectLocalX(normalized.m);
    return HandFingerPose::Rigid(normalized);
}
inline float RotationAngle(WorldContact::Affine a,WorldContact::Affine b){
    const bool reflected=NativeVisualReplay::ReversesWinding(a.m);
    if(reflected!=NativeVisualReplay::ReversesWinding(b.m))return std::numeric_limits<float>::infinity();
    if(reflected){NativeVisualReplay::ReflectLocalX(a.m);NativeVisualReplay::ReflectLocalX(b.m);}
    return WorldContact::RotationAngle(a,b);
}
// Both magazine endpoints retain the same uniform native mesh scale. Rotation
// interpolation operates on proper rotations rather than normalizing scaled
// matrices as if they were quaternions.
inline bool Blend(const float a[12],const float b[12],float t,float out[12]){
    float sa=0,sb=0;if(!RigidScale(a,sa)||!RigidScale(b,sb)||std::abs(sa-sb)>.0001f||!out)return false;
    const bool reflected=NativeVisualReplay::ReversesWinding(a);
    if(reflected!=NativeVisualReplay::ReversesWinding(b))return false;
    if(t<=0){std::memcpy(out,a,48);return true;}if(t>=1){std::memcpy(out,b,48);return true;}
    auto x=Affine(a),y=Affine(b);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){x.m[r*4+c]/=sa;y.m[r*4+c]/=sb;}
    if(reflected){NativeVisualReplay::ReflectLocalX(x.m);NativeVisualReplay::ReflectLocalX(y.m);}
    auto result=WorldContact::Interpolate(x,y,t);
    if(reflected)NativeVisualReplay::ReflectLocalX(result.m);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result.m[r*4+c]*=sa;
    std::memcpy(out,result.m,48);return MountFinite(out,12);
}
inline bool NearPose(const float a[12],const float b[12],float positionTolerance,float angleTolerance=.025f){
    float sa=0,sb=0;if(!RigidScale(a,sa)||!RigidScale(b,sb)||std::abs(sa-sb)>.0001f)return false;
    float distance=0;for(unsigned r=0;r<3;++r){const float e=a[r*4+3]-b[r*4+3];distance+=e*e;}
    if(distance>positionTolerance*positionTolerance)return false;
    auto x=Affine(a),y=Affine(b);for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){x.m[r*4+c]/=sa;y.m[r*4+c]/=sb;}
    return RotationAngle(x,y)<=angleTolerance;
}
constexpr float kalashTop[]={-.00018310546875f,-.0018310546875f,.00933837890625f};
constexpr float bullpupTop[]={-.0003662109375f,.02984619140625f,-.046142578125f};

// Dustin approved a 6 cm / 60 degree automatic snap. Compare the measured
// feed-lip top in one shared chart, independent of the palm acquisition radius.
// Moving outside this area never constrains or cancels a held magazine.
inline bool SocketDistance(const float seat[12],const float magazine[12],float unitsPerMetre,float& squared,bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    float sa=0,sb=0;
    if(!RigidScale(seat,sa)||!RigidScale(magazine,sb)||std::abs(sa-sb)>.0001f
        ||!std::isfinite(unitsPerMetre)||unitsPerMetre<.25f||unitsPerMetre>4)return false;
    // Authored Bastard strip joint in its native bind-mesh chart. Seating is
    // tested at the insertion end, rather than at the remote strip centre.
    constexpr float stripEnd[]={.01353521617f,.004726844687f,.08664201399f};
    const auto* box=ManualReloadAbzats::BoxBounds();const float boxTop[]={(box[0]+box[3])*.5f,box[4],(box[2]+box[5])*.5f};
    // The Tikhar tube drops sideways into a channel. Use its centre so a
    // slight wrist angle does not put the remote tip outside the snap radius.
    const float* top=extended?ManualReloadExtendedKalash::Top():flame?ManualReloadFlame::Top():hellbreath?ManualReloadHellbreath::Top():helsing?ManualReloadHelsing::Top():tikhar?ManualReloadTikhar::Centre():vsv?ManualReloadVSV::Top():beltBox?boxTop:bullpup?bullpupTop:strip?stripEnd:kalashTop;
    squared=0;
    for(unsigned r=0;r<3;++r){float difference=magazine[r*4+3]-seat[r*4+3];
        for(unsigned c=0;c<3;++c)difference+=(magazine[r*4+c]-seat[r*4+c])*top[c];
        squared+=difference*difference;}
    return std::isfinite(squared);
}
inline bool InSocket(const float seat[12],const float magazine[12],float unitsPerMetre,bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    float squared=0;if(!SocketDistance(seat,magazine,unitsPerMetre,squared,strip,bullpup,beltBox,vsv,tikhar,helsing,hellbreath,flame,extended))return false;
    const float radius=.06f*unitsPerMetre;
    if(squared>std::nextafter(radius*radius,(std::numeric_limits<float>::infinity)()))return false;
    auto a=Affine(seat),b=Affine(magazine);const float sa=Scale(seat),sb=Scale(magazine);
    if(helsing){
        // The carrier's arrow tips insert along local Z. The seat aligns the
        // carrier during docking, so roll about this axis need not match first.
        const float alignment=(seat[2]*magazine[2]+seat[6]*magazine[6]+seat[10]*magazine[10])/(sa*sb);
        return NativeVisualReplay::ReversesWinding(seat)==NativeVisualReplay::ReversesWinding(magazine)
            &&alignment>=std::nextafter(.5f,0.f);
    }
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){a.m[r*4+c]/=sa;b.m[r*4+c]/=sb;}
    return RotationAngle(a,b)<=std::nextafter(1.0471975511965977f,(std::numeric_limits<float>::infinity)());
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
    bool previousGrip_=true,previousRelease_=true,buttonDrop_=false,armed_=false,releaseGate_=false;
    bool released_=false,snapArmed_=false,strip_=false,bullpup_=false,beltBox_=false,vsv_=false,tikhar_=false,helsing_=false,hellbreath_=false,flame_=false,extended_=false;
    float coverAngle_=0,latchAngle_=0,leafStart_=0,leafWristAngle_=0,leafPolar_=0,leafGrab_[12]={};
    float leafWrist_[12]={};
    float leafWristAxis_[3]={};
    bool coverOpening_=true;float coverWeight_=1,coverFromWeight_=1;std::uint64_t coverDirectionAt_=0;
    std::uint64_t releasedAt_=0;
    float releasedWorld_[12]={};
    float releasedVelocity_[3]={},releasedAngular_[3]={};
    std::uint64_t since_=0,offsetSince_=0;
    float referenceOffset_[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    float boltGrab_[12]={};
    float releasedBoltDistance_=0;
    float units_=1;
    bool CaptureMagazine(const float reference[12],const float magazine[12],const Sample& sample){
        float handScale=0,magazineScale=0;
        if(!RigidScale(reference,handScale)||!RigidScale(magazine,magazineScale))return false;
        const float relativeScale=magazineScale/handScale;
        float attachment[12];std::memcpy(attachment,ManualReloadGrip::ReferenceFromMagazine(
            sample.strip,sample.bullpup,sample.beltBox,sample.vsv,sample.tikhar,sample.helsing,sample.hellbreath,sample.flame),48);
        strip_=sample.strip;bullpup_=sample.bullpup;beltBox_=sample.beltBox;vsv_=sample.vsv;tikhar_=sample.tikhar;
        helsing_=sample.helsing;hellbreath_=sample.hellbreath;flame_=sample.flame;extended_=sample.extended;
        // The support hand already mirrors the entire fitted grasp. If the
        // receiver keeps its authored orientation, undo just the model's
        // lateral reflection through its measured docking landmark. A
        // reflection in hand space also moves the grip and turns the item.
        // Fresh units use the same receiver as extracted ones, not pouch parity.
        if(sample.originalWeaponOrientation && ReversesWinding(reference)!=ReversesWinding(sample.seat)){
            const float* top=extended_?ManualReloadExtendedKalash::Top():vsv_?ManualReloadVSV::Top():
                bullpup_?bullpupTop:kalashTop;
            ReflectLocalX(attachment,top[0]);
        }
        for(float& v:attachment)v*=relativeScale;
        const auto identity=HandFingerPose::Identity();return grab_.Capture(identity.m,attachment);
    }
    bool LeafHinge(bool latch,float angle,float out[12])const{return tikhar_?ManualReloadTikhar::Hinge(latch,angle,out):ManualReloadAbzats::Hinge(latch,angle,out);}
    float LeafPolar(bool latch,const float local[12])const{return tikhar_?ManualReloadTikhar::Polar(latch,local):ManualReloadAbzats::Polar(latch,local);}
    float LeafAngle(bool latch)const{return tikhar_?ManualReloadTikhar::OpenAngle(latch):ManualReloadAbzats::OpenAngle(latch);}
    float LeafUsable(bool latch)const{return tikhar_?ManualReloadTikhar::UsableAngle(latch):ManualReloadAbzats::UsableAngle(latch);}
    float LeafNear(bool latch,const float local[12],float angle)const{return tikhar_?ManualReloadTikhar::NearSquared(latch,local,angle):ManualReloadAbzats::NearSquared(latch,local,angle);}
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
    bool Pressed(bool grip)const{return grip&&!previousGrip_;}
    const ManualReload::Owner& Identity()const{return owner_;}
    const float* Attachment()const{return grab_.Attachment();}
    const float* ReleaseWorld()const{return releasedWorld_;}
    std::uint64_t ReleasedAt()const{return releasedAt_;}
    const float* ReleaseVelocity()const{return releasedVelocity_;}
    const float* ReleaseAngular()const{return releasedAngular_;}
    const ManualReload::Unit& Carried()const{return carried_;}
    bool HandHeld()const{return !released_&&mode_==Mode::Carry;}
    bool ReturningAttached()const{return false;}
    bool Consumes()const{return (!buttonDrop_&&mode_!=Mode::None&&mode_!=Mode::BoltReturn)||releaseGate_;}
    bool HasMagazine()const{return HandHeld()&&grab_.Valid();}
    bool IsStrip()const{return strip_;}
    bool IsBullpup()const{return bullpup_;}
    bool IsBeltBox()const{return beltBox_;}
    bool IsVSV()const{return vsv_;}
    bool IsTikhar()const{return tikhar_;}
    bool IsHelsing()const{return helsing_;}
    bool IsHellbreath()const{return hellbreath_;}
    bool IsFlame()const{return flame_;}
    bool IsExtended()const{return extended_;}
    float CoverAngle()const{return coverAngle_;}
    float CoverOpeningWeight()const{return coverWeight_;}
    float LatchAngle()const{return latchAngle_;}
    float ReturningBoltDistance(std::uint64_t now)const{
        return releasedBoltDistance_*ManualReloadBolt::ReturnFraction(now>=since_?now-since_:0,strip_,vsv_);
    }
    bool MechanismOpen()const{return (beltBox_||tikhar_)&&(coverAngle_>.000001f||latchAngle_>.000001f);}
    void Reset(){*this=Handling{};}
    Cue Update(const Context& c,ManualReload::Session& session){
        // Observe the raw button even when blocked: releasing a menu modifier,
        // changing guns, or regaining tracking while R3 is held never ejects.
        const bool releaseEdge=c.releaseButton&&!previousRelease_;
        previousRelease_=c.releaseButton;
        if(buttonDrop_){
            if(c.owner!=owner_||session.Identity()!=owner_||!c.owner.Valid()){
                Reset();owner_=c.owner;previousRelease_=c.releaseButton;return Cue::None;
            }
            if(session.State()==Phase::AwaitUnload)return Cue::None;
            // A failed/expired native receipt creates no cosmetic duplicate.
            if(session.State()!=Phase::Held){buttonDrop_=false;mode_=Mode::None;return Cue::None;}
            carried_=session.Carried();session.Stow();buttonDrop_=false;mode_=Mode::None;
            releasedAt_=c.now;return Cue::Drop;
        }
        const float directionBlend=Smooth((c.now>=coverDirectionAt_?float(c.now-coverDirectionAt_):0)/90.f);
        coverWeight_=coverFromWeight_+((coverOpening_?1.f:0.f)-coverFromWeight_)*directionBlend;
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
                if(!snapArmed_&&c.enabled&&c.presentationReady&&c.sample.strip==strip_&&c.sample.bullpup==bullpup_&&c.sample.beltBox==beltBox_&&c.sample.vsv==vsv_&&c.sample.tikhar==tikhar_&&c.sample.helsing==helsing_&&c.sample.hellbreath==hellbreath_&&c.sample.flame==flame_&&c.sample.extended==extended_
                    &&SocketDistance(c.sample.seat,c.sample.magazine,c.unitsPerMetre,squared,strip_,bullpup_,beltBox_,vsv_,tikhar_,helsing_,hellbreath_,flame_,extended_)
                    &&squared>std::nextafter(radius*radius,(std::numeric_limits<float>::infinity)()))snapArmed_=true;
                if(snapArmed_&&(!(beltBox_||tikhar_)||coverAngle_>=LeafUsable(false))&&c.enabled&&c.presentationReady&&c.sample.strip==strip_&&c.sample.bullpup==bullpup_&&c.sample.beltBox==beltBox_&&c.sample.vsv==vsv_&&c.sample.tikhar==tikhar_&&c.sample.helsing==helsing_&&c.sample.hellbreath==hellbreath_&&c.sample.flame==flame_&&c.sample.extended==extended_
                    &&InSocket(c.sample.seat,c.sample.magazine,c.unitsPerMetre,strip_,bullpup_,beltBox_,vsv_,tikhar_,helsing_,hellbreath_,flame_,extended_)&&carried_.stock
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
        if(changed){Reset();previousRelease_=c.releaseButton;owner_=c.owner;}
        if(c.nativeInterrupted){coverAngle_=latchAngle_=0;if(mode_==Mode::Cover||mode_==Mode::Latch)mode_=Mode::None;}
        const bool edge=Pressed(c.grip);previousGrip_=c.grip;
        const bool buttonEligible=c.releaseEnabled&&mode_==Mode::None&&session.State()==Phase::Ready;
        if((!c.enabled&&!buttonEligible)||!c.sample.valid||!c.owner.Valid()||session.Identity()!=c.owner){
            session.Abort();mode_=Mode::None;grab_.Reset();cycle_.Reset();armed_=false;
            releaseGate_=c.grip&&previouslyOwned;return Cue::None;
        }
        if(!std::isfinite(c.unitsPerMetre)||c.unitsPerMetre<.25f||c.unitsPerMetre>4){session.Abort();Reset();return Cue::None;}
        units_=c.unitsPerMetre;
        // Native ownership can arrive before this gun's first completed draw.
        // Bind its mechanism only from the qualified presentation.
        if(c.presentationReady){
            strip_=c.sample.strip;bullpup_=c.sample.bullpup;beltBox_=c.sample.beltBox;
            vsv_=c.sample.vsv;tikhar_=c.sample.tikhar;helsing_=c.sample.helsing;
            hellbreath_=c.sample.hellbreath;flame_=c.sample.flame;extended_=c.sample.extended;
        }
        if(!c.grip){armed_=true;releaseGate_=false;}
        const bool accessible=!(beltBox_||tikhar_)||(coverAngle_>=LeafUsable(false)&&latchAngle_>=LeafUsable(true));
        if(!changed&&releaseEdge&&c.releaseEnabled&&c.presentationReady&&!c.trigger
            &&mode_==Mode::None&&session.State()==Phase::Ready&&accessible
            &&c.sample.worldSeatValid&&MountFinite(c.sample.worldSeat,12)){
            float scale=0;
            if(RigidScale(c.sample.worldSeat,scale)&&session.BeginExtraction(false)&&session.FinishExtraction()){
                // Same native unload/ack protocol as a hand grab. Freeze the
                // actual installed pose; never teleport the unit to the hand.
                mode_=Mode::Carry;buttonDrop_=released_=true;carried_={};
                std::memcpy(releasedWorld_,c.sample.worldSeat,48);
                std::fill(releasedVelocity_,releasedVelocity_+3,0.f);
                std::fill(releasedAngular_,releasedAngular_+3,0.f);
                return Cue::Removed;
            }
        }
        if(!c.enabled||changed||!armed_)return Cue::None;
        const auto phase=session.State();
        // Native reload/use, owner loss or a failed native acknowledgement owns
        // the result. Never replay a physical action or refill during cleanup.
        if(phase==Phase::Ready&&mode_!=Mode::None&&mode_!=Mode::ReturnHand&&mode_!=Mode::Cover&&mode_!=Mode::Latch){Return(c,Mode::ReturnHand);grab_.Reset();}
        if(mode_==Mode::Cover||mode_==Mode::Latch){
            const bool latch=mode_==Mode::Latch;
            if(!c.grip||!c.presentationReady){mode_=Mode::None;releaseGate_=c.grip;return Cue::None;}
            float inverse[12],local[12];if(!MountInverse(c.sample.receiver,inverse))return Cue::None;
            MountMultiply(inverse,c.sample.rawReference,local);float movement=LeafPolar(latch,local)-leafPolar_;
            const bool wrist=beltBox_&&latch;
            if(wrist){
                float scale=0;if(!RigidScale(local,scale))return Cue::None;
                for(unsigned r=0;r<3;++r)for(unsigned k=0;k<3;++k)local[r*4+k]/=scale;
                if(!ManualReloadAbzats::WristTwist(leafWrist_,local,leafWristAxis_,movement))return Cue::None;
                std::memcpy(leafWrist_,local,48);
            }
            while(movement>3.14159265f)movement-=6.28318531f;while(movement< -3.14159265f)movement+=6.28318531f;
            const float limit=LeafAngle(latch);
            const float raw=ManualReloadGuide::Clamp((wrist?leafWristAngle_:leafStart_)+movement,0,limit);
            if(wrist)leafWristAngle_=raw;
            if(latch){
                // The lever and breech lock have two usable stops. After a
                // deliberate twist, keep that stop until the next grip.
                constexpr float latchIntent=.14f;
                if(latchAngle_==leafStart_&&coverAngle_<=.08f){
                    if(raw-leafStart_>latchIntent)latchAngle_=limit;
                    if(leafStart_-raw>latchIntent)latchAngle_=0;
                }
            }else{
                float angle=limit*AssistTurn(leafStart_/limit,raw/limit);
                if(angle<.08f)angle=0;
                if(std::abs(angle-coverAngle_)>.000001f){const bool opening=angle>coverAngle_;
                    if(opening!=coverOpening_){coverFromWeight_=coverWeight_;coverOpening_=opening;coverDirectionAt_=c.now;}}
                coverAngle_=angle;
            }
            if(phase==Phase::NeedsCycle&&!coverAngle_&&!latchAngle_&&session.FinishCycle()){
                mode_=Mode::None;releaseGate_=c.grip;return Cue::Cycle;
            }
            return Cue::None;
        }
        if(mode_==Mode::ReturnHand){if(c.now>=since_&&c.now-since_>=ReturnMs)mode_=Mode::None;return Cue::None;}
        if(mode_==Mode::BoltReturn){
            // Releasing frees the hand immediately. Commit only after a fresh
            // draw receipt shows the spring-driven bolt at the closed stop.
            if(!c.presentationReady)return Cue::None;
            if(c.now>=since_&&c.now-since_>=ManualReloadBolt::ReturnDuration(strip_,vsv_)
                &&c.sample.guideVisible&&std::isfinite(c.sample.boltDistance)
                &&c.sample.boltDistance>=0&&c.sample.boltDistance<=.002f){
                const bool loaded=cycle_.Pulled()&&session.FinishCycle();
                cycle_.Reset();mode_=Mode::None;releaseGate_=c.grip;armed_=!c.grip;
                return loaded?Cue::Cycle:Cue::None;
            }
            return Cue::None;
        }
        if(mode_==Mode::Bolt){
            if(!c.sample.boltValid||!std::isfinite(c.sample.boltDistance)){
                cycle_.Reset();Return(c,Mode::ReturnHand);return Cue::None;
            }
            if(!c.grip){
                // Include the final completed held sample if input release
                // arrives before the next handling tick observes full travel.
                if(c.presentationReady&&cycle_.Update(c.sample.boltDistance,true,c.sample.guideVisible,ManualReloadGuide::Travel(strip_,vsv_))
                    &&session.FinishCycle()){
                    Return(c,Mode::ReturnHand);return Cue::Cycle;
                }
                releasedBoltDistance_=ManualReloadGuide::Clamp(c.sample.boltDistance,0,ManualReloadGuide::Travel(strip_,vsv_));
                mode_=Mode::BoltReturn;since_=c.now;releaseGate_=false;return Cue::None;
            }
            if(!c.presentationReady)return Cue::None;
            if(cycle_.Update(c.sample.boltDistance,true,c.sample.guideVisible,ManualReloadGuide::Travel(strip_,vsv_))&&session.FinishCycle()){
                Return(c,Mode::ReturnHand);return Cue::Cycle;}return Cue::None;
        }
        if(!edge||releaseGate_||!c.presentationReady)return Cue::None;
        // The Tikhar's rotating breech surrounds the tube. Once unlocked,
        // touching the tube must acquire it rather than reclaim that enclosing
        // mechanism. A seated unit awaiting closure still gives the breech
        // priority, because that phase cannot extract another magazine.
        const float partReach=PartReach(c);
        const bool tubePickup=tikhar_&&phase==Phase::Ready
            &&coverAngle_>=LeafUsable(false)&&latchAngle_>=LeafUsable(true)
            &&(ManualReloadGuide::Touches(c.sample.seat,c.sample.visibleReference,partReach,false,false,false,false,true)
                ||ManualReloadGuide::TubeTouchesHand(c.sample.seat,c.sample.contactHandBox,c.sample.contactHandHalf));
        if((beltBox_||tikhar_)&&!c.trigger&&!tubePickup){
            float inverse[12],local[12];if(MountInverse(c.sample.receiver,inverse)){
                MountMultiply(inverse,c.sample.visibleReference,local);
                const float latchDistance=LeafNear(true,local,latchAngle_);
                const float coverDistance=latchAngle_>=LeafUsable(true)
                    ?LeafNear(false,local,coverAngle_):(std::numeric_limits<float>::infinity)();
                const float receiverScale=Scale(c.sample.receiver);
                const float latchRadius=MechanismGrabMetres*units_;
                const bool touchesLatch=latchDistance*receiverScale*receiverScale<=latchRadius*latchRadius;
                const bool touchesCover=coverDistance<=partReach*partReach;
                if(touchesLatch||touchesCover){
                    const bool latch=touchesLatch&&(!touchesCover||latchDistance<=coverDistance);
                    float hinge[12],inverseHinge[12];const float angle=latch?latchAngle_:coverAngle_;
                    if(LeafHinge(latch,angle,hinge)&&MountInverse(hinge,inverseHinge)){
                        MountMultiply(inverseHinge,local,leafGrab_);
                        leafStart_=leafWristAngle_=angle;leafPolar_=LeafPolar(latch,local);
                        if(beltBox_&&latch){
                            MountMultiply(inverse,c.sample.rawReference,leafWrist_);
                            float scale=0;if(!RigidScale(leafWrist_,scale))return Cue::None;
                            for(unsigned r=0;r<3;++r)for(unsigned k=0;k<3;++k)leafWrist_[r*4+k]/=scale;
                            ManualReloadAbzats::WristAxis(leafWrist_,leafWristAxis_);
                            std::memcpy(leafGrab_,ManualReloadAbzats::LeverGrip(),48);
                        }
                        mode_=latch?Mode::Latch:Mode::Cover;since_=c.now;return Cue::Grab;
                    }
                }
            }
        }
        const bool magazineAccessible=!(beltBox_||tikhar_)||(coverAngle_>=LeafUsable(false)&&latchAngle_>=LeafUsable(true));
        if(phase==Phase::Ready&&magazineAccessible&&!c.trigger
            &&(ManualReloadGuide::Touches(c.sample.seat,c.sample.visibleReference,partReach,c.sample.strip,c.sample.bullpup,c.sample.beltBox,c.sample.vsv,c.sample.tikhar,c.sample.helsing,c.sample.hellbreath,c.sample.flame,c.sample.extended)
                // The Bastard's strip overlaps the fingers at the authored
                // support pose. Direct palm contact above still wins.
                ||(strip_&&!c.palmOnSupport&&ManualReloadGuide::StripTouchesHand(c.sample.seat,c.sample.contactHandBox,c.sample.contactHandHalf))
                ||tubePickup)){
            if(CaptureMagazine(c.sample.visibleReference,c.sample.seat,c.sample)&&session.BeginExtraction(false)
                &&session.FinishExtraction()){
                // Grabbing detaches the unit. The existing native HUD mailbox
                // acknowledges the single unload; hand motion never supplies
                // an extraction path, angle, distance limit or cancellation.
                mode_=Mode::Carry;released_=false;snapArmed_=false;carried_={};since_=c.now;Offset(c);return Cue::Grab;}
        }else if(phase==Phase::Empty&&c.sample.supplyValid){
            const auto& s=c.sample;
            const auto& ammo=session.NativeAmmo();
            const unsigned type=ammo.selectable?(c.ammoSelect?3u:0u):ammo.type;
            const bool pickup=c.pouchContactKnown?c.pouchContact:PouchContact(c);
            if(pickup&&ammo.StockFor(type).reserve
                &&CaptureMagazine(s.visibleReference,s.supply,s)&&session.PickUpFresh(type)){
                mode_=Mode::Carry;released_=false;snapArmed_=true;carried_=session.Carried();Offset(c);return Cue::Grab;}
        }else if(phase==Phase::NeedsCycle&&!beltBox_&&!tikhar_&&c.sample.boltValid){
            const auto bolt=WorldContact::Position(Affine(c.sample.boltHome));
            const auto palm=WorldContact::Position(Affine(c.sample.visibleReference));
            const auto offset=WorldContact::Sub(palm,bolt);
            const float radius=MechanismGrabMetres*units_;
            if(WorldContact::Dot(offset,offset)<=radius*radius){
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
        }else if(mode_==Mode::Cover||mode_==Mode::Latch){
            const bool latch=mode_==Mode::Latch;float hinge[12],moving[12],reference[12];
            if(!LeafHinge(latch,latch?latchAngle_:coverAngle_,hinge)){out.valid=false;return out;}
            MountMultiply(receiver,hinge,moving);MountMultiply(moving,leafGrab_,reference);std::memcpy(out.targetReference,reference,48);
            out.blend=Smooth(elapsed/GuideBlendMs);float error=0;
            for(unsigned r=0;r<3;++r){const float d=reference[r*4+3]-rawReference[r*4+3];error+=d*d;}
            out.positionError=std::sqrt(error);const float escape=beltBox_&&latch?1:1-Smooth((out.positionError-.04f*units_)/(.04f*units_));
            out.valid=Blend(rawReference,reference,out.blend*escape,out.reference);out.hand=out.guide=out.valid;
        }else if(mode_==Mode::BoltReturn){
            out.boltDistance=ReturningBoltDistance(now);
        }else if(mode_==Mode::Bolt){
            float inverse[12],raw[12],reference[12];if(!MountInverse(receiver,inverse)||!MountFinite(boltHome,12)){out.valid=false;return out;}
            MountMultiply(boltHome,boltGrab_,reference);MountMultiply(inverse,rawReference,raw);
            float home[12];MountMultiply(inverse,reference,home);
            if(strip_){const float* axis=ManualReloadBolt::PullAxis(true);out.boltDistance=0;
                for(unsigned r=0;r<3;++r)out.boltDistance+=(raw[r*4+3]-home[r*4+3])*axis[r];
                out.boltDistance=ManualReloadGuide::Clamp(out.boltDistance,0,ManualReloadGuide::Travel(true));
            }else out.boltDistance=ManualReloadGuide::Clamp(home[11]-raw[11],0,ManualReloadGuide::Travel(false,vsv_));
            float moved[12];std::memcpy(moved,boltHome,48);
            if(strip_){const float* axis=ManualReloadBolt::PullAxis(true);
                for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)moved[r*4+3]+=receiver[r*4+c]*axis[c]*out.boltDistance;
            }else for(unsigned r=0;r<3;++r)moved[r*4+3]-=receiver[r*4+2]*out.boltDistance;
            MountMultiply(moved,boltGrab_,reference);out.blend=Smooth(elapsed/GuideBlendMs);
            // The bolt has one translation axis; the player's wrist remains
            // free to rotate around its acquired contact rather than cancelling.
            for(unsigned r=0;r<3;++r)for(unsigned col=0;col<3;++col)reference[r*4+col]=rawReference[r*4+col];
            std::memcpy(out.targetReference,reference,48);
            float error=0;for(unsigned r=0;r<3;++r){const float e=reference[r*4+3]-rawReference[r*4+3];error+=e*e;}
            out.positionError=std::sqrt(error);out.rotationError=RotationAngle(Affine(reference),Affine(rawReference));
            const float escape=1-Smooth((out.positionError-.04f*units_)/(.04f*units_));
            out.valid=Blend(rawReference,reference,out.blend*escape,out.reference);out.hand=out.guide=out.valid;
        }
        if(HandHeld()&&grab_.Valid())out.valid=grab_.FreePose(out.reference,out.magazine);
        return out;
    }
};
}
