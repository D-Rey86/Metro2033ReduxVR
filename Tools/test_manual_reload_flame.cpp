#include "../ThirdParty/3Dmigoto/DirectX11/ManualReload.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadFlame.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadPouchGeometry.h"
#include "../ThirdParty/3Dmigoto/DirectX11/FlamePumpGeometry.h"
#include <cassert>
#include <cstdio>
using namespace ManualReload;
static Owner owner(){Owner o;o.player=1;o.equipment=2;o.weapon=3;o.configuration=4;o.inventoryReference=5;o.epoch=6;o.lifetime=7;return o;}
static Ammo fuel(unsigned loaded,unsigned reserve){Ammo a;a.stock=8;a.magazine=loaded;a.reserve=reserve;a.capacity=200;a.cycleWhenEmpty=false;a.fuel=true;return a;}
static void cycle(unsigned loaded,unsigned reserve){
 Session s;const auto o=owner();const auto before=fuel(loaded,reserve);assert(before.Valid()&&s.Observe(o,before));
 assert(s.BeginExtraction(false)&&s.FinishExtraction());const auto unload=s.Pending();assert(unload.Valid()&&unload.action==Action::Unload);
 const auto empty=fuel(0,loaded+reserve);Ack a;a.owner=o;a.sequence=unload.sequence;a.issued=a.verified=true;a.before=before;a.after=empty;assert(s.Acknowledge(a)&&s.State()==Phase::Held);
 assert(s.Stow()&&s.State()==Phase::Empty&&s.BlocksFire());
 if(empty.reserve){assert(s.PickUpFresh());assert(s.Carried().amount==(std::min)(200u,empty.reserve));assert(s.BeginInsertion()&&s.FinishInsertion());assert(s.State()==Phase::AwaitLoad);const auto load=s.Pending();a.sequence=load.sequence;a.before=empty;a.after=fuel(load.amount,empty.reserve-load.amount);assert(s.Acknowledge(a)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==before.Total());}
 else assert(!s.PickUpFresh());
}
int main(){
 assert(FlamePump::NeedsPressure(0.f,9.f)&&!FlamePump::NeedsPressure(.1f,9.f));
 PneumaticPump::Stroke stroke;
 const auto pump=[&](float angle){return stroke.Update(true,true,true,angle,FlamePump::MaximumAngle,
     FlamePump::StrokeOpenFraction,FlamePump::StrokeReturnFraction);};
 assert(!pump(0.f)&&!pump(1.08f)&&pump(.18f)&&!pump(.18f));
 assert(!pump(.76f)&&!pump(0.f));
 assert(!pump(1.08f)&&pump(.18f));
 for(unsigned kind=0;kind<3;++kind){const auto p=ManualReloadNativeProfile::Find(0xa6f4b0,kind);assert(p.Valid()&&p.capacity==200&&!p.cycleWhenEmpty&&p.ordinaryAmmo&&p.input==0x2e3a70&&p.transfer==0x2e01d0&&p.follower==0x1ea620&&p.visibility==0x1d5104);}
 assert(!ManualReloadNativeProfile::Find(0xa6f4b0,3).Valid());
 auto a=fuel(200,400);assert(a.Valid());a.fuel=false;assert(!a.Valid());a=fuel(200,0);a.chamber=1;assert(!a.Valid());a=fuel(200,0);a.cycleWhenEmpty=true;assert(!a.Valid());a=fuel(200,0);a.type=3;assert(!a.Valid());a=fuel(201,0);assert(!a.Valid());
 cycle(130,0);cycle(0,130);cycle(200,400);cycle(9,0);cycle(0,0);
 const float id[]={1,0,0,0,0,1,0,0,0,0,1,0};float m[12];std::memcpy(m,id,48);
 assert(ManualReloadHandling::InSocket(id,m,1,false,false,false,false,false,false,false,true));m[3]=.06f;assert(ManualReloadHandling::InSocket(id,m,1,false,false,false,false,false,false,false,true));m[3]=.061f;assert(!ManualReloadHandling::InSocket(id,m,1,false,false,false,false,false,false,false,true));
 assert(ManualReloadVisual::Part(40740,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,ManualReloadVisual::Family::Flame));assert(!ManualReloadVisual::Part(40740,0,0,ManualReloadVisual::Family::Flame));
 assert(ManualReloadVisual::Global(40740,4,ManualReloadVisual::Family::Flame)==29&&ManualReloadVisual::Global(40740,6,ManualReloadVisual::Family::Flame)==31);
 float palette[112];for(unsigned i=0;i<112;++i)palette[i]=float(i)*.001f;float copy[112];std::memcpy(copy,palette,sizeof(copy));assert(ManualReloadVisual::Patch(40740,palette,112,id,true,nullptr,ManualReloadVisual::Family::Flame));assert(!std::memcmp(copy,palette,sizeof(copy)));assert(!ManualReloadVisual::Patch(40740,palette,112,id,false,nullptr,ManualReloadVisual::Family::Flame));
 ReloadMagazineAppearance::Snapshot snap;snap.flame=true;snap.mask=1;ReloadMagazineAppearance::FlamePose pose;for(unsigned b=0;b<9;++b)std::memcpy(pose.bones[b],id,48);assert(ReloadMagazineAppearance::ApplyFresh(pose,200,snap));assert(!ReloadMagazineAppearance::ApplyFresh(pose,201,snap));ReloadMagazineAppearance::FreshPoses rifle;assert(!ReloadMagazineAppearance::ApplyFresh(rifle,30,snap));
 const auto c=ReloadMagazineDrop::CentreFor(false,false,false,false,false,false,false,false,false,false,false,true);const auto* expected=ManualReloadFlame::Centre();assert(c.x==expected[0]&&c.y==expected[1]&&c.z==expected[2]);
 const auto* bounds=ManualReloadFlame::Bounds();for(unsigned p=0;p<2;++p)for(unsigned r=0;r<3;++r)assert(bounds[p*6+r]<=bounds[p*6+r+3]);
 ReloadMagazineDrop::Body dropped;assert(dropped.Begin(id,{0,0,0},{0,0,0},1,false,false,false,false,false,false,false,false,false,false,false,true));assert(dropped.flame&&dropped.GatherRadius()>=ManualReloadFlame::Radius);
 float canvas[12],supply[12];ReloadPouchGeometry::FlameCanvas(1,canvas);ReloadPouchGeometry::Magazine(1,supply,false,false,false,false,false,false,false,true);const auto* b=ManualReloadFlame::ShellBounds();const float floor=canvas[5]*ReloadPouchGeometry::Bottom+canvas[7];assert(std::abs(canvas[5]*ReloadPouchGeometry::Mouth+canvas[7]-ReloadPouchGeometry::Mouth)<.000001f);assert(std::abs(supply[6]*b[2]+supply[7]-floor-.01f)<.000001f);assert(std::abs(supply[6]*b[5]+supply[7]-ReloadPouchGeometry::Mouth-.03f)<.000001f);
 std::puts("PASS: Flame200-unit accounting, no chamber, exact family gates, socket, preserved receiver palette and drop centre");
}
