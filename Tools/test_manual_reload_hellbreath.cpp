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
    Identity(c.sample.rawReference);const auto* p=ManualReloadHellbreath::Centre();
    for(unsigned r=0;r<3;++r)c.sample.rawReference[r*4+3]=p[r];c.sample.rawReference[3]+=offset;
    std::memcpy(c.sample.visibleReference,c.sample.rawReference,48);
}
static Cue Tick(Context& c,Handling& h,Session& s,bool grip){c.now+=100;c.grip=grip;return h.Update(c,s);}
static void Reload(unsigned rounds,unsigned reserve){
    Ammo initial{11,rounds,0,reserve,15,0};initial.cycleWhenEmpty=false;
    Session s;assert(s.Observe(owner,initial));Handling h;Context c;c.owner=owner;c.enabled=true;c.sample.valid=true;c.sample.supplyValid=true;c.sample.hellbreath=true;
    Identity(c.sample.receiver);Identity(c.sample.seat);Identity(c.sample.magazine);Identity(c.sample.worldMagazine);Identity(c.sample.supply);c.sample.supply[3]=1;
    Tick(c,h,s,false);Contact(c,0);assert(Tick(c,h,s,true)==Cue::Grab&&s.State()==Phase::AwaitUnload);
    Ack ack;ack.owner=owner;ack.sequence=s.Pending().sequence;ack.before=initial;ack.after=initial;ack.after.magazine=0;ack.after.reserve+=rounds;ack.issued=ack.verified=true;
    assert(s.Acknowledge(ack));c.sample.magazine[3]=100;c.sample.magazine[7]=-40;c.sample.worldMagazine[3]=100;
    Tick(c,h,s,true);assert(h.HandHeld()&&s.State()==Phase::Held&&s.Carried().amount==rounds);
    assert(h.IsHellbreath()&&!h.MechanismOpen());assert(Tick(c,h,s,false)==Cue::Drop&&s.State()==Phase::Empty);
    assert(s.NativeAmmo().reserve==rounds+reserve);
    Contact(c,1);assert(Tick(c,h,s,true)==Cue::Grab&&s.Carried().fresh);
    const unsigned available=(std::min)(15u,rounds+reserve);assert(s.Carried().amount==available);
    std::memcpy(c.sample.magazine,c.sample.seat,48);c.sample.magazine[3]=.05f;
    assert(Tick(c,h,s,true)==Cue::Seat&&s.State()==Phase::AwaitLoad); // Native procedure has no separate bolt action.
    assert(s.Pending().action==Action::Load&&s.Pending().amount==available);
    ack.sequence=s.Pending().sequence;ack.before=s.NativeAmmo();ack.after=ack.before;ack.after.magazine=available;ack.after.reserve-=available;
    assert(s.Acknowledge(ack)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==initial.Total());
}
int main(){
    Reload(15,43);Reload(3,2);Reload(0,3);
    for(unsigned kind=0;kind<3;++kind){const auto p=ManualReloadNativeProfile::Find(0xa81990,kind);assert(p.Valid()&&p.capacity==15&&!p.cycleWhenEmpty&&p.ordinaryAmmo&&p.input==0x304c50&&p.transfer==0x304c70&&p.follower==0x305190&&p.visibility==0x2c4220);}
    const auto family=ManualReloadVisual::Family::Hellbreath;assert(ManualReloadVisual::Part(4647,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,family));
    assert(!ManualReloadVisual::Part(4647,0,0,family)&&!ManualReloadVisual::Part(10926,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,family));
    float palette[964]={};for(unsigned i=0;i<19;++i){Identity(palette+4+i*12);palette[4+i*12+3]=float(i)/100;}
    float before[964];std::memcpy(before,palette,sizeof(before));float delta[12];Identity(delta);delta[3]=.4f;
    assert(ManualReloadVisual::Patch(4647,palette,964,delta,true,nullptr,family));
    for(unsigned i=0;i<19;++i){const auto bone=ManualReloadVisual::Global(4647,i,family);if(ManualReloadHellbreath::MagazineBone(bone))assert(ManualReloadVisual::Zero(palette+4+i*12));else assert(!std::memcmp(palette+4+i*12,before+4+i*12,48));}
    ReloadMagazineAppearance::HellbreathPoses poses;for(unsigned count=0;count<=15;++count)for(unsigned i=0;i<18;++i)Identity(poses.bones[count][i]);
    ReloadMagazineAppearance::Snapshot a;a.hellbreath=true;a.mask=1;assert(ReloadMagazineAppearance::RequiredMask(a)==1&&ReloadMagazineAppearance::ApplyFresh(poses,15,a));
    assert(!ReloadMagazineAppearance::ApplyFresh(poses,16,a));a.tikhar=true;assert(!ReloadMagazineAppearance::ApplyFresh(poses,15,a));
    for(float scale:{.25f,1.f,4.f}){float source[12];Identity(source);for(unsigned r=0;r<3;++r)source[r*4+r]*=scale;
        ReloadMagazineDrop::Body b;assert(b.Begin(source,{1,2,3},{},100,false,false,false,false,false,false,false,false,false,true));assert(b.hellbreath);float out[12];b.Magazine(out);assert(ManualReloadVisual::Near(source,out));
        const auto centre=b.MassCentre();const auto* exact=ManualReloadHellbreath::Centre();assert(centre.x==exact[0]&&centre.y==exact[1]&&centre.z==exact[2]);
        for(unsigned part=0;part<2;++part){ReloadMagazineDrop::Box box;WorldContact::Affine world;b.Shape(part,box,world);const auto* bounds=ManualReloadHellbreath::Bounds()+part*6;const float half[]={box.half.x,box.half.y,box.half.z};for(unsigned r=0;r<3;++r){assert(std::abs(half[r]-(bounds[r+3]-bounds[r])*.5f*scale)<.000001f);assert(std::abs(world.m[r*4+3]-(bounds[r]+bounds[r+3])*.5f*scale)<.000001f);}}
    }
    WorldContact::Vec inertia;const float* axes=nullptr;ReloadMagazineDrop::MassProperties(false,inertia,axes,false,false,false,false,false,false,false,false,true);assert(axes==ManualReloadHellbreath::Axes()&&inertia.x==ManualReloadHellbreath::Inertia()[0]);
    std::puts("PASS: Hellbreath fifteen-round native carrier, conserved free carry/snap, count masks, receiver preservation, all slots and native drop geometry");
}
