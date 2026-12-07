#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include <cassert>
#include <cstdio>
using namespace ManualReload;
using namespace ManualReloadHandling;
static const Owner owner{1,2,3,4,5,6,7,8,9};
static void Identity(float m[12]){const auto a=HandFingerPose::Identity();std::memcpy(m,a.m,48);}
static void PointReference(Context& c,const float point[3]){
    Identity(c.sample.rawReference);for(unsigned r=0;r<3;++r)c.sample.rawReference[r*4+3]=point[r];
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
}
static void LeafReference(Context& c,bool latch,float angle){
    const auto* b=ManualReloadAbzats::LeafBounds(latch);float ref[12],hinge[12];Identity(ref);
    if(latch)std::memcpy(ref,ManualReloadAbzats::LeverGrip(),48);
    for(unsigned r=0;r<3;++r)ref[r*4+3]=(b[r]+b[r+3])*.5f;
    assert(ManualReloadAbzats::Hinge(latch,angle,hinge));NativeVisualReplay::MountMultiply(hinge,ref,c.sample.rawReference);
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
}
static Cue Tick(Context& c,Handling& h,Session& s,bool grip){c.now+=100;c.grip=grip;return h.Update(c,s);}
static void AcquireLeaf(Context& c,Handling& h,Session& s,bool latch){
    Tick(c,h,s,false);LeafReference(c,latch,latch?h.LatchAngle():h.CoverAngle());
    assert(Tick(c,h,s,true)==Cue::Grab);assert(h.State()==(latch?Mode::Latch:Mode::Cover));
}
int main(){
    // The lever must respond to wrist rotation even at a stationary grip, at
    // different initial orientations and across the whole acquisition region.
    // Common receiver motion and hand translation must not rotate the latch.
    for(float offset:{-.02f,0.f,.02f})for(float initialAngle:{-.8f,0.f,.9f}){
        Context c;c.owner=owner;c.enabled=c.presentationReady=c.sample.valid=true;c.sample.beltBox=true;
        Identity(c.sample.receiver);Identity(c.sample.seat);Identity(c.sample.supply);
        Session s;const Ammo ammo{11,20,0,35,20,0};assert(s.Observe(owner,ammo));Handling h;
        LeafReference(c,true,0);Tick(c,h,s,false);Tick(c,h,s,false);
        const float origin[3]={};const auto oblique=HandFingerPose::Transform({0,std::sin(initialAngle*.5f),0,std::cos(initialAngle*.5f)},origin);
        const float* initial=oblique.m;
        for(unsigned r=0;r<3;++r)for(unsigned k=0;k<3;++k)c.sample.rawReference[r*4+k]=initial[r*4+k];
        c.sample.rawReference[3]+=offset;std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
        assert(Tick(c,h,s,true)==Cue::Grab&&h.State()==Mode::Latch);
        float start[12];std::memcpy(start,c.sample.rawReference,48);
        for(unsigned i=1;i<=60;++i){
            float rotation[12],local[12],receiver[12],inverseGrip[12],step[12],handLocalStep[12];ManualReloadAbzats::Hinge(true,.02f*i,rotation);
            assert(NativeVisualReplay::MountInverse(ManualReloadAbzats::LeverGrip(),inverseGrip));
            NativeVisualReplay::MountMultiply(inverseGrip,rotation,step);
            NativeVisualReplay::MountMultiply(step,ManualReloadAbzats::LeverGrip(),handLocalStep);
            NativeVisualReplay::MountMultiply(start,handLocalStep,local);
            // Hold the controller position still, then deliberately translate
            // it far away. Neither position changes the measured wrist twist.
            for(unsigned r=0;r<3;++r)local[r*4+3]=start[r*4+3]+(i>30?.2f:0.f);
            ManualReloadAbzats::Hinge(false,.009f*i,receiver);receiver[3]+=.004f*i;
            std::memcpy(c.sample.receiver,receiver,48);NativeVisualReplay::MountMultiply(receiver,local,c.sample.rawReference);
            Tick(c,h,s,true);
            if(i<=5)assert(h.LatchAngle()==0);
            if(i>=10)assert(h.LatchAngle()==ManualReloadAbzats::OpenAngle(true));
        }
        const auto rendered=h.Evaluate(c.sample.rawReference,c.sample.seat,c.sample.magazine,c.sample.worldMagazine,c.sample.boltHome,c.sample.receiver,c.now+200);
        float hinge[12],moving[12],expected[12];ManualReloadAbzats::Hinge(true,h.LatchAngle(),hinge);
        NativeVisualReplay::MountMultiply(c.sample.receiver,hinge,moving);NativeVisualReplay::MountMultiply(moving,ManualReloadAbzats::LeverGrip(),expected);
        assert(rendered.valid&&rendered.hand&&ManualReloadVisual::Near(rendered.reference,expected));
        Tick(c,h,s,false);assert(h.State()==Mode::None&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==ammo.Total());
    }
    for(bool latch:{false,true})for(unsigned i=0;i<=100;++i){
        const float angle=ManualReloadAbzats::OpenAngle(latch)*float(i)/100;float hinge[12];assert(ManualReloadAbzats::Hinge(latch,angle,hinge));
        auto affine=HandFingerPose::Identity();std::memcpy(affine.m,hinge,48);assert(HandFingerPose::Rigid(affine));
        const auto* pivot=ManualReloadAbzats::Pivot(latch);
        for(unsigned r=0;r<3;++r){float transformed=hinge[r*4+3];for(unsigned j=0;j<3;++j)transformed+=hinge[r*4+j]*pivot[j];assert(std::abs(transformed-pivot[r])<.000001f);}
        if(!latch)for(float direction:{0.f,.25f,.5f,1.f}){float knob[12];ManualReloadAbzats::KnobRelative(angle,direction,knob);std::memcpy(affine.m,knob,48);assert(HandFingerPose::Rigid(affine));}
    }
    for(float scale:{.25f,1.f,4.f}){
        auto pose=HandFingerPose::Identity();for(unsigned r=0;r<3;++r)pose.m[r*4+r]*=scale;
        ReloadMagazineDrop::Body body;assert(body.Begin(pose.m,{1,2,3},{0,1,0},100,false,false,false,false,true));
        float restored[12];body.Magazine(restored);assert(ManualReloadVisual::Near(restored,pose.m));
        for(unsigned part=0;part<2;++part){ReloadMagazineDrop::Box shape;WorldContact::Affine world;body.Shape(part,shape,world);assert(shape.half.x>0&&shape.half.y>0&&shape.half.z>0);}
        assert(!body.Expired(5099)&&body.Expired(5100));
    }
    Context c;c.owner=owner;c.enabled=true;c.presentationReady=true;c.sample.valid=true;c.sample.beltBox=true;c.sample.supplyValid=true;
    Identity(c.sample.receiver);Identity(c.sample.seat);Identity(c.sample.magazine);Identity(c.sample.worldMagazine);Identity(c.sample.supply);c.sample.supply[3]=1;
    Ammo initial{11,20,0,35,20,0};Session s;assert(s.Observe(owner,initial));Handling h;Tick(c,h,s,false);Tick(c,h,s,false);
    // The original box is not pulled through a closed native feed cover.
    const auto* b=ManualReloadAbzats::BoxBounds();float centre[]={(b[0]+b[3])*.5f,(b[1]+b[4])*.5f,(b[2]+b[5])*.5f};
    PointReference(c,centre);assert(Tick(c,h,s,true)==Cue::None&&s.State()==Phase::Ready);
    AcquireLeaf(c,h,s,true);LeafReference(c,true,ManualReloadAbzats::OpenAngle(true));Tick(c,h,s,true);
    assert(h.LatchAngle()>=ManualReloadAbzats::UsableAngle(true)&&h.MechanismOpen());Tick(c,h,s,false);
    AcquireLeaf(c,h,s,false);LeafReference(c,false,ManualReloadAbzats::OpenAngle(false));Tick(c,h,s,true);
    assert(h.CoverAngle()>=ManualReloadAbzats::UsableAngle(false));Tick(c,h,s,false);
    PointReference(c,centre);assert(Tick(c,h,s,true)==Cue::Grab&&s.State()==Phase::AwaitUnload);
    Ack a;a.owner=owner;a.sequence=s.Pending().sequence;a.issued=a.verified=true;a.before=initial;a.after=initial;a.after.magazine=0;a.after.reserve=55;
    assert(s.Acknowledge(a));c.sample.magazine[3]=100;c.sample.worldMagazine[3]=100;
    Tick(c,h,s,true);assert(h.HandHeld()&&s.State()==Phase::Held); // unrestricted free carry
    assert(Tick(c,h,s,false)==Cue::Drop&&s.State()==Phase::Empty&&s.NativeAmmo().reserve==55);
    float supplyPoint[]={centre[0]+1,centre[1],centre[2]};PointReference(c,supplyPoint);
    assert(Tick(c,h,s,true)==Cue::Grab&&s.Carried().amount==20&&s.Carried().fresh);
    Identity(c.sample.magazine);assert(Tick(c,h,s,true)==Cue::Seat&&s.State()==Phase::NeedsCycle);
    assert(!s.Pending().Valid());
    // Native order closes the cover before returning/locking the rear lever.
    AcquireLeaf(c,h,s,true);LeafReference(c,true,0);Tick(c,h,s,true);
    assert(h.LatchAngle()>=ManualReloadAbzats::UsableAngle(true)&&!s.Pending().Valid());Tick(c,h,s,false);
    AcquireLeaf(c,h,s,false);LeafReference(c,false,0);Tick(c,h,s,true);assert(h.CoverAngle()==0&&!s.Pending().Valid());Tick(c,h,s,false);
    AcquireLeaf(c,h,s,true);LeafReference(c,true,ManualReloadAbzats::OpenAngle(true)-.2f);
    assert(Tick(c,h,s,true)==Cue::Cycle&&s.State()==Phase::AwaitLoad&&!h.MechanismOpen());
    a.sequence=s.Pending().sequence;a.before=s.NativeAmmo();a.after=a.before;a.after.magazine=20;a.after.reserve=35;
    assert(s.Acknowledge(a)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==initial.Total());
    // Every native count owns six belt bones plus the measured suffix of up to
    // six visible shells; a fresh unit does not inherit the gun's last count.
    ReloadMagazineAppearance::BeltBoxPoses poses;const auto identity=HandFingerPose::Identity();
    for(unsigned count=0;count<=20;++count){for(unsigned i=0;i<6;++i)std::memcpy(poses.bones[count][i],identity.m,48);
        for(unsigned i=6-(std::min)(count,6u);i<6;++i)std::memcpy(poses.bones[count][i+6],identity.m,48);}
    for(unsigned count=0;count<=20;++count){ReloadMagazineAppearance::Snapshot snapshot;snapshot.mask=7;snapshot.beltBox=true;
        assert(ReloadMagazineAppearance::ApplyFresh(poses,count,snapshot));
        for(unsigned i=0;i<15;++i){const bool belt=i>=3&&i<=8;assert(belt?ManualReloadVisual::Near(snapshot.palette[0]+4+i*12,identity.m):ManualReloadVisual::Zero(snapshot.palette[0]+4+i*12));}
        for(unsigned i=0;i<6;++i){const bool visible=i>=6-(std::min)(count,6u);assert(visible?ManualReloadVisual::Near(snapshot.palette[1]+4+i*12,identity.m):ManualReloadVisual::Zero(snapshot.palette[1]+4+i*12));}
    }
    std::puts("PASS: Abzats native lever/cover order, free box carry/drop, reserve conservation, closure-gated load and all21 fresh counts");
}
