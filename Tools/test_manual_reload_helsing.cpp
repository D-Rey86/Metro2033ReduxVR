#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include <cassert>
#include <cstdio>
using namespace ManualReload;
using namespace ManualReloadHandling;
static const Owner owner{1,2,3,4,5,6,7,8,9};
static void Identity(float m[12]){const auto v=HandFingerPose::Identity();std::memcpy(m,v.m,48);}
static void Contact(Context& c,float offset){
    Identity(c.sample.rawReference);const auto* p=ManualReloadHelsing::Centre();
    for(unsigned r=0;r<3;++r)c.sample.rawReference[r*4+3]=p[r];c.sample.rawReference[3]+=offset;
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
}
static Cue Tick(Context& c,Handling& h,Session& s,bool grip){c.now+=100;c.grip=grip;return h.Update(c,s);}
static void Reload(unsigned rounds,unsigned reserve){
    Ammo initial{11,rounds,0,reserve,8,0};initial.cycleWhenEmpty=false;
    Session s;assert(s.Observe(owner,initial));Handling h;Context c;c.owner=owner;c.enabled=true;c.sample.valid=true;c.sample.supplyValid=true;c.sample.helsing=true;
    Identity(c.sample.receiver);Identity(c.sample.seat);Identity(c.sample.magazine);Identity(c.sample.worldMagazine);Identity(c.sample.supply);c.sample.supply[3]=1;
    Tick(c,h,s,false);Contact(c,0);assert(Tick(c,h,s,true)==Cue::Grab&&s.State()==Phase::AwaitUnload);
    Ack ack;ack.owner=owner;ack.sequence=s.Pending().sequence;ack.before=initial;ack.after=initial;ack.after.magazine=0;ack.after.reserve+=rounds;ack.issued=ack.verified=true;
    assert(s.Acknowledge(ack));c.sample.magazine[3]=100;c.sample.magazine[7]=-40;c.sample.worldMagazine[3]=100;
    Tick(c,h,s,true);assert(h.HandHeld()&&s.State()==Phase::Held&&s.Carried().amount==rounds);
    assert(h.IsHelsing()&&!h.MechanismOpen());assert(Tick(c,h,s,false)==Cue::Drop&&s.State()==Phase::Empty);
    assert(s.NativeAmmo().reserve==rounds+reserve);
    Contact(c,1);assert(Tick(c,h,s,true)==Cue::Grab&&s.Carried().fresh);
    const unsigned available=(std::min)(8u,rounds+reserve);assert(s.Carried().amount==available);
    std::memcpy(c.sample.magazine,c.sample.seat,48);c.sample.magazine[3]=.05f;
    assert(Tick(c,h,s,true)==Cue::Seat&&s.State()==Phase::AwaitLoad); // Native procedure has no separate bolt action.
    assert(s.Pending().action==Action::Load&&s.Pending().amount==available);
    ack.sequence=s.Pending().sequence;ack.before=s.NativeAmmo();ack.after=ack.before;ack.after.magazine=available;ack.after.reserve-=available;
    assert(s.Acknowledge(ack)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==initial.Total());
}
int main(){
    Reload(8,15);Reload(3,2);Reload(0,3);
    for(unsigned kind=0;kind<3;++kind){const auto p=ManualReloadNativeProfile::Find(0xa67ec0,kind);assert(p.Valid()&&p.capacity==8&&!p.cycleWhenEmpty&&p.ordinaryAmmo&&p.input==0x2cb9b0&&p.transfer==0x2cf5d0&&p.visibility==0x2cfb90);}
    const auto family=ManualReloadVisual::Family::Helsing;assert(ManualReloadVisual::Part(10926,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,family));
    float palette[964]={};for(unsigned i=0;i<13;++i){Identity(palette+4+i*12);palette[4+i*12+3]=float(i)/100;}
    float before[964];std::memcpy(before,palette,sizeof(before));float delta[12];Identity(delta);delta[3]=.4f;
    assert(ManualReloadVisual::Patch(10926,palette,964,delta,true,nullptr,family));
    for(unsigned i=0;i<13;++i){const auto bone=ManualReloadVisual::Global(10926,i,family);if(ManualReloadHelsing::MagazineBone(bone))assert(ManualReloadVisual::Zero(palette+4+i*12));else assert(!std::memcmp(palette+4+i*12,before+4+i*12,48));}
    // These original receiver/pump rows also have minor weights on carrier
    // faces, so their exact replay copies must survive appearance capture.
    assert(ManualReloadHelsing::ReplayBone(0)&&ManualReloadHelsing::ReplayBone(5)&&!ManualReloadHelsing::MagazineBone(5));
    ReloadMagazineAppearance::HelsingPoses poses;for(unsigned count=0;count<=8;++count)for(unsigned i=0;i<14;++i)Identity(poses.bones[count][i]);
    ReloadMagazineAppearance::Snapshot a;a.helsing=true;a.mask=3;assert(ReloadMagazineAppearance::RequiredMask(a)==3&&ReloadMagazineAppearance::ApplyFresh(poses,8,a));
    assert(!ReloadMagazineAppearance::ApplyFresh(poses,9,a));a.tikhar=true;assert(!ReloadMagazineAppearance::ApplyFresh(poses,8,a));
    for(float scale:{.25f,1.f,4.f}){float source[12];Identity(source);for(unsigned r=0;r<3;++r)source[r*4+r]*=scale;
        ReloadMagazineDrop::Body b;assert(b.Begin(source,{1,2,3},{},100,false,false,false,false,false,false,false,false,true));float out[12];b.Magazine(out);assert(ManualReloadVisual::Near(source,out));
        for(unsigned count=0;count<=8;++count){
            assert(b.SetHelsingCount(count));b.Magazine(out);assert(ManualReloadVisual::Near(source,out));
            for(unsigned part=0;part<2;++part){ReloadMagazineDrop::Box box;WorldContact::Affine world;b.Shape(part,box,world);const auto* bounds=ManualReloadHelsing::CountBounds(count)+part*6;const float half[]={box.half.x,box.half.y,box.half.z};for(unsigned r=0;r<3;++r){assert(std::abs(half[r]-(bounds[r+3]-bounds[r])*.5f*scale)<.000001f);assert(std::abs(world.m[r*4+3]-(bounds[r]+bounds[r+3])*.5f*scale)<.000001f);}}
            const auto* axes=ManualReloadHelsing::CountAxes(count);const auto* moments=ManualReloadHelsing::CountInertia(count);float axialMoment=0;auto principal=HandFingerPose::Identity();
            for(unsigned r=0;r<3;++r)for(unsigned col=0;col<3;++col)principal.m[r*4+col]=axes[col*3+r];assert(HandFingerPose::Rigid(principal));
            for(unsigned col=0;col<3;++col)axialMoment+=axes[col*3+2]*axes[col*3+2]*moments[col];assert(axialMoment<.001f);
            assert(b.GatherRadius()+.000001f>=ManualReloadHelsing::CountRadius(count));
        }
        assert(!b.SetHelsingCount(9));
    }
    assert(ManualReloadHelsing::CountBounds(8)[11]-ManualReloadHelsing::CountBounds(0)[11]>.16f);
    std::puts("PASS: Helsing whole carrier, unrestricted carry/drop, reserve-limited fresh supply, forgiving held snap, conserved loading without a bolt, exact receiver/pump rows and drop bounds");
}
