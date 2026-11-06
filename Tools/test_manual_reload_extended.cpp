#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadPouchGeometry.h"
#include <cstdio>
#include <cstdlib>
static unsigned checks=0;
static void check(bool v){++checks;if(!v){std::fprintf(stderr,"extended check %u failed\n",checks);std::exit(1);}}
int main(){
 using namespace ManualReload;using namespace NativeVisualReplay;
 for(unsigned kind=0;kind<3;++kind){const auto p=ManualReloadNativeProfile::Find(0xa454a0,kind);check(p.AcceptsCapacity(30));check(p.AcceptsCapacity(45));check(!p.AcceptsCapacity(31));check(!p.AcceptsCapacity(60));check(!ManualReloadNativeProfile::Find(0xa41b90,kind).AcceptsCapacity(45));}
 Owner o;o.player=1;o.equipment=2;o.weapon=3;o.configuration=4;o.inventoryReference=5;o.epoch=6;
 for(unsigned reserve : {0u,9u,24u,60u}){Ammo a;a.stock=7;a.capacity=45;a.magazine=21;a.chamber=1;a.reserve=reserve;Session s;check(s.Observe(o,a));check(s.BeginExtraction(false)&&s.FinishExtraction());
  Ack ack;ack.owner=o;ack.sequence=s.Pending().sequence;ack.issued=ack.verified=true;ack.before=a;ack.after=a;ack.after.reserve+=21;ack.after.magazine=0;check(s.Acknowledge(ack));check(s.Stow()&&s.PickUpFresh());const unsigned amount=(std::min)(45u,reserve+21);check(s.Carried().fresh&&s.Carried().amount==amount);
  check(s.BeginInsertion()&&s.FinishInsertion());ack.sequence=s.Pending().sequence;ack.before=ack.after;ack.after.magazine=amount;ack.after.reserve-=amount;check(s.Acknowledge(ack));check(s.NativeAmmo().Total()==a.Total()&&s.NativeAmmo().chamber==1);
 }
 ReloadMagazineAppearance::ExtendedPoses poses;ReloadMagazineAppearance::Snapshot out;out.mask=7;out.extended=true;
 for(unsigned count=0;count<=45;++count){poses.bones[count][0][0]=float(count+1);poses.bones[count][45][0]=float(count+2);check(ReloadMagazineAppearance::ApplyFresh(poses,count,out));check(out.palette[1][4]==float(count+1));check(out.palette[0][28]==float(count+2));}
 check(!ReloadMagazineAppearance::ApplyFresh(poses,46,out));out.extended=false;check(!ReloadMagazineAppearance::ApplyFresh(poses,45,out));ReloadMagazineAppearance::FreshPoses standard;out.extended=true;check(!ReloadMagazineAppearance::ApplyFresh(standard,30,out));
 const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};float near[12];std::memcpy(near,identity,48);near[3]=.059f;check(ManualReloadHandling::InSocket(identity,near,1,false,false,false,false,false,false,false,false,true));near[3]=.061f;check(!ManualReloadHandling::InSocket(identity,near,1,false,false,false,false,false,false,false,false,true));
 float supply[12],canvas[12];ReloadPouchGeometry::Magazine(1,supply,false,false,false,false,false,false,false,false,true);ReloadPouchGeometry::ExtendedCanvas(1,canvas);const auto* bounds=ManualReloadExtendedKalash::ShellBounds();check(std::abs(supply[7]+bounds[4]-ReloadPouchGeometry::Mouth-.03f)<1e-6f);check(MountFinite(canvas,12));
 ReloadMagazineDrop::Body body;check(body.Begin(identity,{0,0,0},{0,0,0},100,false,false,false,false,false,false,false,false,false,false,false,false,true));check(body.extended);float restored[12];body.Magazine(restored);for(unsigned k=0;k<12;++k)check(std::abs(restored[k]-identity[k])<1e-6f);check(!body.Expired(5099)&&body.Expired(5100));
 const auto* axes=ManualReloadExtendedKalash::Axes();for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){float dot=0;for(unsigned k=0;k<3;++k)dot+=axes[r*3+k]*axes[c*3+k];check(std::abs(dot-(r==c?1.f:0.f))<1e-5f);}
 std::printf("PASS %u extended Kalash capacity/accounting/appearance/contact/drop checks\n",checks);
}
