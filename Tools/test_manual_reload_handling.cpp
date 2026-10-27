#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadHandling;
using namespace ManualReload;
static Owner OwnerValue(){Owner o;o.player=1;o.equipment=2;o.weapon=3;o.configuration=4;o.inventoryReference=5;o.epoch=6;o.viewGeneration=7;return o;}
static Ammo AmmoValue(unsigned mag=29,unsigned ch=1,unsigned reserve=17){Ammo a;a.stock=8;a.magazine=mag;a.chamber=ch;a.reserve=reserve;a.capacity=30;return a;}
static void Identity(float m[12]){const auto a=HandFingerPose::Identity();std::memcpy(m,a.m,48);}
static Context Initial(){Context c;c.owner=OwnerValue();c.enabled=true;c.now=1000;c.sample.valid=true;
    Identity(c.sample.rawReference);c.sample.rawReference[7]=-.11f;c.sample.rawReference[11]=.035f;
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);Identity(c.sample.seat);Identity(c.sample.magazine);Identity(c.sample.worldMagazine);Identity(c.sample.supply);Identity(c.sample.receiver);
    c.sample.supply[3]=-.4f;c.sample.supply[7]=-.4f;c.sample.supplyValid=true;return c;}
static void AckNative(Session& s,const Ammo& after){Ack ack;ack.owner=s.Identity();ack.sequence=s.Pending().sequence;ack.issued=ack.verified=true;ack.before=s.NativeAmmo();ack.after=after;assert(s.Acknowledge(ack));}
static void Grab(Handling& h,Context& c,Session& s){c.grip=false;h.Update(c,s);++c.now;c.grip=true;assert(h.Update(c,s)==Cue::Grab);}
static void HandAtMagazine(Context& c,const Handling& h,const float mag[12]){
    float inverse[12];assert(MountInverse(h.Attachment(),inverse));MountMultiply(mag,inverse,c.sample.rawReference);std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
    std::memcpy(c.sample.magazine,mag,48);std::memcpy(c.sample.worldMagazine,mag,48);
}
static void CompleteSample(Context& c,const Render& r){
    c.sample.guideAngle=r.angle;c.sample.guidePositionError=r.positionError;c.sample.guideRotationError=r.rotationError;c.sample.guideBlend=r.blend;c.sample.boltDistance=r.boltDistance;c.sample.guideVisible=true;
    std::memcpy(c.sample.visibleReference,r.reference,48);if(r.magazineOverride||r.guide)std::memcpy(c.sample.magazine,r.magazine,48);
}
static Render Evaluate(const Handling& h,Context& c){const auto eye=HandFingerPose::Identity();return h.Evaluate(c.sample.rawReference,c.sample.seat,c.sample.supply,eye.m,c.sample.boltHome,c.sample.receiver,c.now);}
int main(){
    for(bool seated:{false,true}){
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue(0,0,46));
        assert(s.BeginExtraction(false)&&s.FinishExtraction());AckNative(s,AmmoValue(0,0,46));
        assert(s.Stow());
        if(seated){assert(s.PickUpFresh()&&s.BeginInsertion()&&s.FinishInsertion());assert(s.State()==Phase::NeedsCycle);}
        auto c=Initial();c.enabled=false;c.grip=true;
        h.Update(c,s);assert(!h.Consumes()); // an idle empty/chamber session never owned this grip
    }
    {
        Handling h;Session s;auto c=Initial();c.enabled=false;c.grip=true;
        h.Update(c,s);assert(!h.Consumes()); // another tool/unsupported gun owns grip
        s.Observe(OwnerValue(),AmmoValue());h.Update(c,s);assert(!h.Consumes());
        c.enabled=true;h.Update(c,s);assert(!h.Consumes()&&s.State()==Phase::Ready);
        Grab(h,c,s);assert(h.Consumes()&&s.State()==Phase::Extracting);
        c.enabled=false;h.Update(c,s);assert(h.Consumes()&&s.State()==Phase::Ready&&!s.Pending().Valid());
        c.grip=false;h.Update(c,s);assert(!h.Consumes());
        c.grip=true;h.Update(c,s);assert(!h.Consumes());
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();c.grip=true;assert(h.Update(c,s)==Cue::None);assert(s.State()==Phase::Ready);
        c.grip=false;h.Update(c,s);c.grip=true;c.trigger=true;assert(h.Update(c,s)==Cue::None);assert(s.State()==Phase::Ready);
        c.trigger=false;assert(h.Update(c,s)==Cue::None);Grab(h,c,s);assert(s.State()==Phase::Extracting&&h.HasMagazine());
        float rock[12];assert(ManualReloadGuide::RockPose(c.sample.seat,ManualReloadGuide::ClearAngle,rock));HandAtMagazine(c,h,rock);c.now+=100;
        CompleteSample(c,Evaluate(h,c));assert(h.Update(c,s)==Cue::Removed);assert(s.State()==Phase::AwaitUnload);
        AckNative(s,AmmoValue(0,1,46));assert(s.State()==Phase::Held);
        rock[7]-=.03f;HandAtMagazine(c,h,rock);h.Update(c,s);assert(s.State()==Phase::Held);
        rock[7]+=.027f;HandAtMagazine(c,h,rock);assert(h.Update(c,s)==Cue::Grab);assert(s.State()==Phase::Inserting);
        HandAtMagazine(c,h,c.sample.seat);c.now+=100;CompleteSample(c,Evaluate(h,c));assert(h.Update(c,s)==Cue::Seat);assert(s.State()==Phase::AwaitLoad);
        AckNative(s,AmmoValue());assert(h.Consumes());c.now+=200;c.grip=false;h.Update(c,s);assert(!h.Consumes()&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();Grab(h,c,s);c.grip=false;
        assert(h.Update(c,s)==Cue::Return&&h.ReturningAttached());assert(s.State()==Phase::Extracting&&!s.Pending().Valid());
        c.now+=200;h.Update(c,s);assert(s.State()==Phase::Ready&&s.NativeAmmo().Total()==47&&!h.Consumes());
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue(0,0,46));assert(s.BeginExtraction(false)&&s.FinishExtraction());AckNative(s,AmmoValue(0,0,46));assert(s.Stow());
        auto c=Initial();std::memcpy(c.sample.rawReference,c.sample.supply,48);c.sample.rawReference[7]-=.11f;c.sample.rawReference[11]+=.035f;std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
        Grab(h,c,s);assert(s.State()==Phase::Held&&s.Carried().amount==30&&s.NativeAmmo().reserve==46&&!s.Pending().Valid());
        float rock[12];assert(ManualReloadGuide::RockPose(c.sample.seat,ManualReloadGuide::ClearAngle,rock));rock[7]-=.03f;HandAtMagazine(c,h,rock);h.Update(c,s);
        rock[7]+=.027f;HandAtMagazine(c,h,rock);assert(h.Update(c,s)==Cue::Grab);HandAtMagazine(c,h,c.sample.seat);c.now+=100;CompleteSample(c,Evaluate(h,c));assert(h.Update(c,s)==Cue::Seat);assert(s.State()==Phase::NeedsCycle&&!s.Pending().Valid());
        c.grip=false;c.now+=200;h.Update(c,s);Identity(c.sample.boltHome);c.sample.boltHome[3]=.04f;c.sample.boltHome[7]=.02f;c.sample.boltHome[11]=-.03f;c.sample.boltValid=true;
        std::memcpy(c.sample.rawReference,c.sample.boltHome,48);std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);c.grip=true;assert(h.Update(c,s)==Cue::Grab);assert(h.State()==Mode::Bolt);
        c.now+=100;c.sample.rawReference[11]-=ManualReloadGuide::BoltTravel;CompleteSample(c,Evaluate(h,c));c.sample.guideVisible=false;assert(h.Update(c,s)==Cue::None);
        c.sample.guideVisible=true;h.Update(c,s);assert(!s.Pending().Valid());c.sample.rawReference[11]+=ManualReloadGuide::BoltTravel;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::Cycle&&s.Pending().amount==30);AckNative(s,AmmoValue(29,1,16));assert(s.NativeAmmo().Total()==46&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();
        c.presentationReady=false;h.Update(c,s);c.grip=true;assert(h.Update(c,s)==Cue::None&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();Grab(h,c,s);
        c.presentationReady=false;c.sample.guideVisible=true;c.sample.guideBlend=1;c.sample.guideAngle=ManualReloadGuide::ClearAngle;
        c.now+=500;h.Update(c,s);assert(h.State()==Mode::Extract&&s.State()==Phase::Extracting&&!s.Pending().Valid());
        c.grip=false;assert(h.Update(c,s)==Cue::Return);c.now+=200;h.Update(c,s);assert(s.State()==Phase::Ready);
        c.presentationReady=true;Grab(h,c,s);c.now+=100;
        assert(h.Update(c,s)==Cue::Removed);AckNative(s,AmmoValue(0,1,46));
        // A carried magazine retains ownership during a missed draw. Release
        // still stows it once, without waiting for a new presentation sample.
        h.Update(c,s);c.presentationReady=false;h.Update(c,s);assert(s.State()==Phase::Held);
        c.grip=false;assert(h.Update(c,s)==Cue::Return&&s.State()==Phase::Empty&&!s.Pending().Valid());
        assert(s.NativeAmmo().Total()==47);
        c.enabled=false;h.Update(c,s);assert(s.State()==Phase::Ready&&s.NativeAmmo().Total()==47);
    }
    {
        Approach a;const auto seat=HandFingerPose::Identity();float rock[12];assert(ManualReloadGuide::RockPose(seat.m,ManualReloadGuide::ClearAngle,rock));
        assert(!a.Update(seat.m,rock));rock[3]=.03f;rock[7]-=.02f;assert(!a.Update(seat.m,rock));rock[7]+=.02f;assert(!a.Update(seat.m,rock));rock[3]=0;assert(a.Update(seat.m,rock));
        const auto i=HandFingerPose::Identity();float out[12];assert(Blend(i.m,i.m,0,out)&&!std::memcmp(out,i.m,48));
        float displaced[12];std::memcpy(displaced,i.m,48);displaced[3]=.025f;
        assert(!NearPose(i.m,displaced,.002f));assert(NearPose(i.m,i.m,.002f));
        for(float scale:{.5f,1.f,2.f}){float m[12];std::memcpy(m,i.m,48);m[0]=m[5]=m[10]=scale;float hand[12];std::memcpy(hand,i.m,48);hand[7]=-.11f*scale;hand[11]=.035f*scale;
            ManualReloadGuide::RockGrab grab;assert(grab.Capture(hand,m));float rockPose[12],inverse[12],target[12];assert(ManualReloadGuide::RockPose(m,.2f,rockPose));assert(MountInverse(grab.Attachment(),inverse));MountMultiply(rockPose,inverse,target);
            const auto p=grab.Project(m,target);assert(p.valid&&std::abs(p.angle-.2f)<.000001f&&p.positionError<.000001f);
            assert(Blend(m,rockPose,.5f,out));assert(std::abs(Scale(out)-scale)<.000001f);
        }
    }
    std::puts("PASS: grip edges, no trigger steal, tactical/empty sequences, guided cancellation, docking approach, collision-gated cycling, scaled grasp and exact blend endpoints");
}
