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
        Grab(h,c,s);assert(h.Consumes()&&s.State()==Phase::AwaitUnload);
        c.enabled=false;h.Update(c,s);assert(h.Consumes()&&s.State()==Phase::Ready&&!s.Pending().Valid());
        c.grip=false;h.Update(c,s);assert(!h.Consumes());
        c.grip=true;h.Update(c,s);assert(!h.Consumes());
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();c.grip=true;assert(h.Update(c,s)==Cue::None);assert(s.State()==Phase::Ready);
        c.grip=false;h.Update(c,s);c.grip=true;c.trigger=true;assert(h.Update(c,s)==Cue::None);assert(s.State()==Phase::Ready);
        c.trigger=false;assert(h.Update(c,s)==Cue::None);Grab(h,c,s);assert(s.State()==Phase::AwaitUnload&&h.HasMagazine());
        assert(h.State()==Mode::Carry&&s.Pending().action==Action::Unload);
        AckNative(s,AmmoValue(0,1,46));assert(s.State()==Phase::Held);
        HandAtMagazine(c,h,c.sample.seat);c.now+=100;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::None&&s.State()==Phase::Held); // original must clear first
        float away[12];std::memcpy(away,c.sample.seat,48);away[3]+=.1f;HandAtMagazine(c,h,away);assert(h.Update(c,s)==Cue::None);
        HandAtMagazine(c,h,c.sample.seat);c.sample.magazine[7]-=.05f;
        assert(h.Update(c,s)==Cue::Seat&&c.grip);assert(s.State()==Phase::AwaitLoad);
        AckNative(s,AmmoValue());assert(h.Consumes());c.now+=200;c.grip=false;h.Update(c,s);assert(!h.Consumes()&&s.State()==Phase::Ready);
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();Grab(h,c,s);
        const auto sequence=s.Pending().sequence;float release[12];std::memcpy(release,c.sample.seat,48);release[3]+=.3f;
        HandAtMagazine(c,h,release);c.grip=false;h.Update(c,s);const auto releasedAt=h.ReleasedAt();
        assert(h.State()==Mode::Carry&&s.State()==Phase::AwaitUnload&&s.Pending().sequence==sequence);
        // Release before native acknowledgement waits for that exact receipt.
        // It never cancels the already queued unload or invents a second refund.
        HandAtMagazine(c,h,c.sample.seat);c.now+=100; // moving after release cannot change the drop to a seat
        AckNative(s,AmmoValue(0,1,46));assert(h.Update(c,s)==Cue::Drop);
        assert(h.ReleasedAt()==releasedAt&&!std::memcmp(release,h.ReleaseWorld(),48));
        c.now+=200;h.Update(c,s);assert(s.State()==Phase::Empty&&s.NativeAmmo().Total()==47&&!h.Consumes());
    }
    {
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue(0,0,46));assert(s.BeginExtraction(false)&&s.FinishExtraction());AckNative(s,AmmoValue(0,0,46));assert(s.Stow());
        auto c=Initial();std::memcpy(c.sample.rawReference,c.sample.supply,48);c.sample.rawReference[7]-=.11f;c.sample.rawReference[11]+=.035f;std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
        Grab(h,c,s);assert(s.State()==Phase::Held&&s.Carried().amount==30&&s.NativeAmmo().reserve==46&&!s.Pending().Valid());
        HandAtMagazine(c,h,c.sample.seat);c.now+=100;CompleteSample(c,Evaluate(h,c));
        assert(h.Update(c,s)==Cue::Seat&&c.grip);assert(s.State()==Phase::NeedsCycle&&!s.Pending().Valid());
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
        const auto sequence=s.Pending().sequence;c.presentationReady=false;c.now+=500;h.Update(c,s);
        assert(h.State()==Mode::Carry&&s.State()==Phase::AwaitUnload&&s.Pending().sequence==sequence);
        AckNative(s,AmmoValue(0,1,46));h.Update(c,s);assert(s.State()==Phase::Held);
        c.grip=false;assert(h.Update(c,s)==Cue::Drop&&s.State()==Phase::Empty&&!s.Pending().Valid());
        assert(s.NativeAmmo().Total()==47);
        c.enabled=false;h.Update(c,s);assert(s.State()==Phase::Ready&&s.NativeAmmo().Total()==47);
    }
    for(float scale:{.5f,1.f,2.f}){
        Handling h;Session s;s.Observe(OwnerValue(),AmmoValue());auto c=Initial();
        for(float* m:{c.sample.seat,c.sample.rawReference,c.sample.visibleReference})
            for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col)m[r*4+col]*=scale;
        Grab(h,c,s);assert(h.State()==Mode::Carry&&s.Pending().action==Action::Unload);
        const auto sequence=s.Pending().sequence;
        for(unsigned i=0;i<48;++i){
            float magazine[12];assert(ManualReloadGuide::RockPose(c.sample.seat,float(i)*.19f,magazine));
            magazine[3]+=(i%2?1.f:-1.f)*.35f;magazine[7]-=.15f+float(i)*.02f;magazine[11]+=(i%3?1.f:-1.f)*.45f;
            HandAtMagazine(c,h,magazine);c.now+=20;auto rendered=Evaluate(h,c);
            assert(rendered.valid&&!rendered.guide&&NearPose(rendered.magazine,magazine,.00001f,.001f));
            CompleteSample(c,rendered);h.Update(c,s);
            assert(h.State()==Mode::Carry&&!h.ReturningAttached()&&s.Pending().sequence==sequence);
        }
        AckNative(s,AmmoValue(0,1,46));
        for(unsigned axis=0;axis<3;++axis)for(float direction:{-1.f,1.f}){
            float magazine[12];std::memcpy(magazine,c.sample.seat,48);magazine[axis*4+3]+=direction*.5f;
            HandAtMagazine(c,h,magazine);c.now+=20;const auto rendered=Evaluate(h,c);CompleteSample(c,rendered);h.Update(c,s);
            assert(rendered.valid&&!rendered.guide&&NearPose(rendered.magazine,magazine,.00001f,.001f));
            assert(h.State()==Mode::Carry&&s.State()==Phase::Held&&!s.Pending().Valid());
        }
    }
    {
        const auto i=HandFingerPose::Identity();float out[12];assert(Blend(i.m,i.m,0,out)&&!std::memcmp(out,i.m,48));
        float displaced[12];std::memcpy(displaced,i.m,48);displaced[3]=.025f;
        assert(!NearPose(i.m,displaced,.002f));assert(NearPose(i.m,i.m,.002f));
        for(float scale:{.5f,1.f,2.f}){float m[12];std::memcpy(m,i.m,48);m[0]=m[5]=m[10]=scale;float hand[12];std::memcpy(hand,i.m,48);hand[7]=-.11f*scale;hand[11]=.035f*scale;
            ManualReloadGuide::RockGrab grab;assert(grab.Capture(hand,m));float rockPose[12],inverse[12],target[12];assert(ManualReloadGuide::RockPose(m,.2f,rockPose));assert(MountInverse(grab.Attachment(),inverse));MountMultiply(rockPose,inverse,target);
            const auto p=grab.Project(m,target);assert(p.valid&&std::abs(p.angle-.2f)<.000001f&&p.positionError<.000001f);
            assert(Blend(m,rockPose,.5f,out));assert(std::abs(Scale(out)-scale)<.000001f);
        }
    }

    { // Menus/tracking loss preserve physical possession; switching only rebinds native state.
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());Grab(h,c,s);AckNative(s,AmmoValue(0,1,46));h.Update(c,s);
        const auto unit=s.Carried();c.carryEnabled=true;c.carrySuspended=true;c.enabled=false;c.grip=false;c.sample.valid=false;c.now+=5000;
        assert(h.Update(c,s)==Cue::None&&h.HasMagazine()&&s.State()==Phase::Held&&s.NativeAmmo().reserve==46);
        auto other=c.owner;other.weapon=44;other.configuration=45;auto foreign=AmmoValue(14,1,8);foreign.stock=88;s.Observe(other,foreign);c.owner=other;c.retainedUnit=unit;
        c.carrySuspended=false;c.sample.valid=true;c.grip=true;assert(h.Update(c,s)==Cue::None&&h.HasMagazine());
        float free[12];Identity(free);free[3]=1.2f;free[7]=-.8f;free[11]=-.5f;HandAtMagazine(c,h,free);assert(h.Update(c,s)==Cue::None&&h.HasMagazine());
        c.grip=false;assert(h.Update(c,s)==Cue::Drop&&!h.HasMagazine());assert(s.NativeAmmo().magazine==14&&s.NativeAmmo().reserve==8&&!s.Pending().Valid());
    }
    { // Switching back to the emptied Kalash permits seating without a second unload/refund.
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());Grab(h,c,s);AckNative(s,AmmoValue(0,1,46));h.Update(c,s);const auto unit=s.Carried();const auto original=c.owner;
        auto other=original;other.weapon=33;auto foreign=AmmoValue(14,1,6);foreign.stock=99;s.Observe(other,foreign);c.owner=other;c.retainedUnit=unit;c.carryEnabled=true;c.enabled=false;
        assert(h.Update(c,s)==Cue::None&&h.HasMagazine());auto returned=original;++returned.viewGeneration;s.Observe(returned,AmmoValue(0,1,46));assert(s.RestoreEmptyMagazine());c.owner=returned;c.enabled=true;
        float clear[12];std::memcpy(clear,c.sample.seat,48);clear[3]+=.1f;HandAtMagazine(c,h,clear);assert(h.Update(c,s)==Cue::None);
        HandAtMagazine(c,h,c.sample.seat);c.grip=false;assert(h.Update(c,s)==Cue::Seat&&s.State()==Phase::AwaitLoad&&s.Pending().amount==29&&s.Pending().owner==returned);
        AckNative(s,AmmoValue());assert(s.NativeAmmo().Total()==47);
    }
    { // A retained unit cannot seat into a loaded gun or a different ammunition pool.
        Session s;auto owner=OwnerValue();auto ammo=AmmoValue(0,1,3);s.Observe(owner,ammo);Unit unit;unit.stock=8;unit.type=0;unit.amount=29;
        assert(s.AdoptHeld(owner,ammo,unit)&&s.Carried().amount==3&&s.NativeAmmo().reserve==3&&!s.Pending().Valid());s.Abort();
        ammo.magazine=2;s.Observe(owner,ammo);assert(!s.AdoptHeld(owner,ammo,unit));ammo.magazine=0;unit.stock=90;assert(!s.AdoptHeld(owner,ammo,unit));
    }
    { // A seated magazine survives native owner rebinding without bypassing the bolt.
        auto owner=OwnerValue();Unit unit;unit.stock=8;unit.amount=30;unit.type=0;unit.fresh=true;Session s;auto ammo=AmmoValue(0,0,46);s.Observe(owner,ammo);
        assert(s.RestoreSeated(owner,ammo,unit)&&s.State()==Phase::NeedsCycle&&!s.Pending().Valid());s.Invalidate();++owner.viewGeneration;s.Observe(owner,ammo);
        assert(s.RestoreSeated(owner,ammo,unit)&&s.State()==Phase::NeedsCycle&&!s.Pending().Valid());assert(s.FinishCycle());AckNative(s,AmmoValue(29,1,16));assert(s.NativeAmmo().Total()==46);
        s.Abort();ammo=AmmoValue(0,1,46);s.Observe(owner,ammo);assert(s.RestoreSeated(owner,ammo,unit)&&s.State()==Phase::AwaitLoad&&s.Pending().amount==30);
    }

    { // The next magazine can be acquired immediately after release, with no return-hand lockout.
        Handling h;Session s;auto c=Initial();s.Observe(c.owner,AmmoValue());Grab(h,c,s);AckNative(s,AmmoValue(0,1,46));h.Update(c,s);
        float release[12];Identity(release);release[3]=.6f;HandAtMagazine(c,h,release);c.grip=false;assert(h.Update(c,s)==Cue::Drop&&!h.Consumes());
        std::memcpy(c.sample.visibleReference,c.sample.supply,48);c.sample.visibleReference[7]-=.11f;c.sample.visibleReference[11]+=.035f;std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);c.now+=10;c.grip=true;
        assert(h.Update(c,s)==Cue::Grab&&h.HasMagazine()&&s.Carried().fresh);
    }
    { // Approved physical snap volume, independent of palm radius and mesh scale.
        const auto identity=HandFingerPose::Identity();
        for(float units:{.25f,.5f,1.f,2.f,4.f})for(float meshScale:{.5f,1.f,2.f}){
            float seat[12],magazine[12];std::memcpy(seat,identity.m,48);seat[0]=seat[5]=seat[10]=meshScale;
            for(unsigned axis=0;axis<3;++axis)for(float direction:{-1.f,1.f}){
                std::memcpy(magazine,seat,48);magazine[axis*4+3]=direction*.0599f*units;assert(InSocket(seat,magazine,units));
                magazine[axis*4+3]=direction*.0601f*units;assert(!InSocket(seat,magazine,units));
            }
            for(float degrees:{59.9f,60.1f,180.f}){
                const float angle=degrees*3.14159265358979323846f/180;std::memcpy(magazine,seat,48);
                magazine[0]=magazine[10]=cosf(angle)*meshScale;magazine[2]=sinf(angle)*meshScale;magazine[8]=-sinf(angle)*meshScale;
                constexpr float top[]={-.00018310546875f,-.0018310546875f,.00933837890625f};
                for(unsigned r=0;r<3;++r)for(unsigned col=0;col<3;++col)magazine[r*4+3]+=(seat[r*4+col]-magazine[r*4+col])*top[col];
                assert(InSocket(seat,magazine,units)==(degrees<60.f));
            }
        }
    }
    {
        // Dustin identified MR31/MR32 as upright but front/back reversed.
        // Keep the measured long-axis direction and reverse its front vector.
        const auto* grasp=ManualReloadGrip::ReferenceFromMagazine();
        const float priorTop[3]={0,-1,0},priorFront[3]={0.8763249104f,0,-0.4817205118f};
        float topDot=0,frontDot=0;
        for(unsigned row=0;row<3;++row){topDot+=grasp[row*4+1]*priorTop[row];frontDot+=grasp[row*4+2]*priorFront[row];}
        assert(topDot>.99999f&&frontDot<-.99999f);
        // Approach orientation never becomes the carried orientation. Original
        // and fresh acquisitions share one measured grasp and retain mesh scale.
        for(bool fresh:{false,true})for(float scale:{.5f,1.f,2.f})for(float angle:{0.f,1.f,3.14159265f}){
            Handling h;Session s;s.Observe(OwnerValue(),fresh?AmmoValue(0,1,46):AmmoValue());
            if(fresh)assert(s.RestoreEmptyMagazine());
            auto c=Initial();const auto identity=HandFingerPose::Identity();
            std::memcpy(c.sample.seat,identity.m,48);std::memcpy(c.sample.supply,identity.m,48);
            c.sample.seat[0]=c.sample.seat[5]=c.sample.seat[10]=scale;
            c.sample.supply[0]=c.sample.supply[5]=c.sample.supply[10]=scale;
            c.sample.visibleReference[0]=cosf(angle);c.sample.visibleReference[2]=sinf(angle);
            c.sample.visibleReference[8]=-sinf(angle);c.sample.visibleReference[10]=cosf(angle);
            c.sample.visibleReference[7]=-.11f*scale;c.sample.visibleReference[11]=.035f*scale;
            std::memcpy(c.sample.rawReference,c.sample.visibleReference,48);Grab(h,c,s);
            const auto* expected=ManualReloadGrip::ReferenceFromMagazine();
            for(unsigned i=0;i<12;++i)assert(std::abs(h.Attachment()[i]-expected[i]*scale)<.000001f);
        }
        float curls[5];ManualReloadGrip::Curls(curls);for(float v:curls)assert(v>=0&&v<=1);
    }
    std::puts("PASS: canonical original/fresh grasp independent of pickup angle, grip edges, free extraction, one unload, delayed acknowledgement, tactical/empty bolt sequences, automatic 6 cm / 60 degree seating, original clearance arming, no reacquisition while grip remains held, scaled snap boundaries");
}
