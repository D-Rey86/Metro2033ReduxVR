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
    const auto* b=ManualReloadTikhar::LeafBounds(latch);float ref[12],hinge[12];Identity(ref);
    for(unsigned r=0;r<3;++r)ref[r*4+3]=(b[r]+b[r+3])*.5f;
    assert(ManualReloadTikhar::Hinge(latch,angle,hinge));NativeVisualReplay::MountMultiply(hinge,ref,c.sample.rawReference);
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
}
static void MagazineReference(Context& c,Handling& h,const float point[3]){
    float hinge[12];assert(ManualReloadTikhar::Hinge(false,h.CoverAngle(),hinge));float p[3];for(unsigned r=0;r<3;++r){p[r]=hinge[r*4+3];for(unsigned k=0;k<3;++k)p[r]+=hinge[r*4+k]*point[k];}PointReference(c,p);
}
static Cue Tick(Context& c,Handling& h,Session& s,bool grip){assert(ManualReloadTikhar::Hinge(false,h.CoverAngle(),c.sample.seat));c.now+=100;c.grip=grip;return h.Update(c,s);}
static void AcquireLeaf(Context& c,Handling& h,Session& s,bool latch){
    Tick(c,h,s,false);LeafReference(c,latch,latch?h.LatchAngle():h.CoverAngle());
    assert(Tick(c,h,s,true)==Cue::Grab);assert(h.State()==(latch?Mode::Latch:Mode::Cover));
}
int main(){
    {
        // A centred tube should seat after a modest approach angle even
        // when the leading tip alone would miss the snap radius.
        float seat[12],incoming[12];Identity(seat);Identity(incoming);
        constexpr float tilt=.5235987756f;
        incoming[5]=incoming[10]=std::cos(tilt);
        incoming[6]=-std::sin(tilt);incoming[9]=std::sin(tilt);
        const auto* centre=ManualReloadTikhar::Centre();
        for(unsigned r=0;r<3;++r)
            for(unsigned c=0;c<3;++c)incoming[r*4+3]+=(seat[r*4+c]-incoming[r*4+c])*centre[c];
        incoming[7]-=.02f;
        assert(InSocket(seat,incoming,1,false,false,false,false,true));
        incoming[7]-=.05f;
        assert(!InSocket(seat,incoming,1,false,false,false,false,true));
    }
    // Contact anywhere along the rotated tube must beat the surrounding cover,
    // even when the palm reference itself is outside the original 28 mm gate.
    for(float at:{0.f,.115f,.230f}){
        Context c;c.owner=owner;c.enabled=c.presentationReady=true;c.sample.valid=true;c.sample.tikhar=true;
        c.sample.supplyValid=true;c.contactRadius=.028f;c.unitsPerMetre=1;
        Identity(c.sample.receiver);Identity(c.sample.seat);Identity(c.sample.supply);
        Session s;Ammo initial{11,15,0,35,15,0};
        assert(s.Observe(owner,initial));Handling h;
        Tick(c,h,s,false);
        AcquireLeaf(c,h,s,true);LeafReference(c,true,ManualReloadTikhar::OpenAngle(true));Tick(c,h,s,true);Tick(c,h,s,false);
        AcquireLeaf(c,h,s,false);LeafReference(c,false,ManualReloadTikhar::OpenAngle(false));Tick(c,h,s,true);Tick(c,h,s,false);
        const float outside[]={.06f,0,at};MagazineReference(c,h,outside);
        float local[12],hinge[12];Identity(local);local[3]=.04f;local[11]=at;
        ManualReloadTikhar::Hinge(false,h.CoverAngle(),hinge);
        NativeVisualReplay::MountMultiply(hinge,local,c.sample.contactHandBox);
        c.sample.contactHandHalf={.035f,.025f,.025f};
        assert(!ManualReloadGuide::Touches(hinge,c.sample.visibleReference,.028f,false,false,false,false,true));
        assert(ManualReloadGuide::TubeTouchesHand(hinge,c.sample.contactHandBox,c.sample.contactHandHalf));
        assert(Tick(c,h,s,true)==Cue::Grab&&s.State()==Phase::AwaitUnload&&h.HandHeld());
        local[3]=.10f;NativeVisualReplay::MountMultiply(hinge,local,c.sample.contactHandBox);
        assert(!ManualReloadGuide::TubeTouchesHand(hinge,c.sample.contactHandBox,c.sample.contactHandHalf));
    }
    for(bool latch:{false,true})for(unsigned i=0;i<=100;++i){
        const float angle=ManualReloadTikhar::OpenAngle(latch)*float(i)/100;float hinge[12];assert(ManualReloadTikhar::Hinge(latch,angle,hinge));
        auto affine=HandFingerPose::Identity();std::memcpy(affine.m,hinge,48);assert(HandFingerPose::Rigid(affine));
        const auto* pivot=ManualReloadTikhar::Pivot(latch);
        for(unsigned r=0;r<3;++r){float transformed=hinge[r*4+3];for(unsigned j=0;j<3;++j)transformed+=hinge[r*4+j]*pivot[j];assert(std::abs(transformed-pivot[r])<.000001f);}
    }
    for(float scale:{.25f,1.f,4.f}){
        auto pose=HandFingerPose::Identity();for(unsigned r=0;r<3;++r)pose.m[r*4+r]*=scale;
        ReloadMagazineDrop::Body body;assert(body.Begin(pose.m,{1,2,3},{0,1,0},100,false,false,false,false,false,false,false,true));
        float restored[12];body.Magazine(restored);assert(ManualReloadVisual::Near(restored,pose.m));
        for(unsigned part=0;part<2;++part){
            ReloadMagazineDrop::Box shape;WorldContact::Affine world;body.Shape(part,shape,world);
            // Collision extents and centre must describe the measured tube,
            // not the default Kalash magazine around the Tikhar mass centre.
            const auto* bounds=ManualReloadTikhar::Bounds()+part*6;
            const float half[]={shape.half.x,shape.half.y,shape.half.z};
            for(unsigned axis=0;axis<3;++axis){
                assert(std::abs(half[axis]-(bounds[axis+3]-bounds[axis])*.5f*scale)<.000001f);
                assert(std::abs(world.m[axis*4+3]-(bounds[axis]+bounds[axis+3])*.5f*scale)<.000001f);
            }
        }
        assert(!body.Expired(5099)&&body.Expired(5100));
    }
    Context c;c.owner=owner;c.enabled=true;c.presentationReady=true;c.sample.valid=true;c.sample.tikhar=true;c.sample.supplyValid=true;
    Identity(c.sample.receiver);Identity(c.sample.seat);Identity(c.sample.magazine);Identity(c.sample.worldMagazine);Identity(c.sample.supply);c.sample.supply[3]=1;
    Ammo initial{11,15,0,35,15,0};Session s;assert(s.Observe(owner,initial));Handling h;Tick(c,h,s,false);Tick(c,h,s,false);
    // The original tube is not pulled through a closed native latch/breech.
    const auto* b=ManualReloadTikhar::ShellBounds();float centre[]={(b[0]+b[3])*.5f,(b[1]+b[4])*.5f,(b[2]+b[5])*.5f};
    MagazineReference(c,h,centre);assert(Tick(c,h,s,true)==Cue::None&&s.State()==Phase::Ready);
    AcquireLeaf(c,h,s,true);LeafReference(c,true,ManualReloadTikhar::OpenAngle(true));Tick(c,h,s,true);
    assert(h.LatchAngle()>=ManualReloadTikhar::UsableAngle(true)&&h.MechanismOpen());Tick(c,h,s,false);
    AcquireLeaf(c,h,s,false);LeafReference(c,false,ManualReloadTikhar::OpenAngle(false));Tick(c,h,s,true);
    assert(h.CoverAngle()>=ManualReloadTikhar::UsableAngle(false));Tick(c,h,s,false);
    MagazineReference(c,h,centre);assert(Tick(c,h,s,true)==Cue::Grab&&s.State()==Phase::AwaitUnload);
    Ack a;a.owner=owner;a.sequence=s.Pending().sequence;a.issued=a.verified=true;a.before=initial;a.after=initial;a.after.magazine=0;a.after.reserve=50;
    assert(s.Acknowledge(a));c.sample.magazine[3]=100;c.sample.worldMagazine[3]=100;
    Tick(c,h,s,true);assert(h.HandHeld()&&s.State()==Phase::Held); // unrestricted free carry
    assert(Tick(c,h,s,false)==Cue::Drop&&s.State()==Phase::Empty&&s.NativeAmmo().reserve==50);
    float supplyPoint[]={centre[0]+1,centre[1],centre[2]};PointReference(c,supplyPoint);
    assert(Tick(c,h,s,true)==Cue::Grab&&s.Carried().amount==15&&s.Carried().fresh);
    std::memcpy(c.sample.magazine,c.sample.seat,48);c.sample.magazine[3]+=.05f;assert(Tick(c,h,s,true)==Cue::Seat&&s.State()==Phase::NeedsCycle);
    assert(!s.Pending().Valid());
    // Native order closes the breech before returning/locking the rear cap.
    AcquireLeaf(c,h,s,true);LeafReference(c,true,0);Tick(c,h,s,true);
    assert(h.LatchAngle()>=ManualReloadTikhar::UsableAngle(true)&&!s.Pending().Valid());Tick(c,h,s,false);
    AcquireLeaf(c,h,s,false);LeafReference(c,false,0);Tick(c,h,s,true);assert(h.CoverAngle()==0&&!s.Pending().Valid());Tick(c,h,s,false);
    AcquireLeaf(c,h,s,true);LeafReference(c,true,0);assert(Tick(c,h,s,true)==Cue::Cycle&&s.State()==Phase::AwaitLoad&&!h.MechanismOpen());
    a.sequence=s.Pending().sequence;a.before=s.NativeAmmo();a.after=a.before;a.after.magazine=15;a.after.reserve=35;
    assert(s.Acknowledge(a)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==initial.Total());
    // The same affine delta moves only the unit. In particular, all three
    // pressure-pump linkage bones and the gauge keep their native bytes.
    float palette[964]={};for(unsigned i=0;i<26;++i){Identity(palette+4+i*12);palette[4+i*12+3]=float(i)/100;}
    float before[964];std::memcpy(before,palette,sizeof(before));float delta[12];Identity(delta);delta[3]=.3f;delta[7]=-.2f;
    assert(ManualReloadVisual::Patch(21948,palette,964,delta,false,nullptr,ManualReloadVisual::Family::Tikhar));
    for(unsigned i=0;i<26;++i){const unsigned bone=ManualReloadVisual::Global(21948,i,ManualReloadVisual::Family::Tikhar);if(!ManualReloadTikhar::MagazineBone(bone))assert(std::memcmp(before+4+i*12,palette+4+i*12,48)==0);}
    assert(ManualReloadVisual::Patch(21948,palette,964,delta,true,nullptr,ManualReloadVisual::Family::Tikhar));
    for(unsigned i=0;i<26;++i){const unsigned bone=ManualReloadVisual::Global(21948,i,ManualReloadVisual::Family::Tikhar);if(ManualReloadTikhar::MagazineBone(bone))assert(ManualReloadVisual::Zero(palette+4+i*12));else assert(std::memcmp(before+4+i*12,palette+4+i*12,48)==0);}
    for(unsigned slot=0;slot<3;++slot){const auto p=ManualReloadNativeProfile::Find(0xa64450,slot);assert(p.Valid()&&p.capacity==15&&p.ordinaryAmmo&&p.transfer==0x2ce640&&p.input==0x2cb9b0&&p.follower==0x2c4060&&p.visibility==0x2c4220);}
    std::puts("PASS: Tikhar latch/breech ordering, tube ownership, free carry/drop, forgiving held snap, closure-gated conserved loading and pressure-linkage isolation");
}
