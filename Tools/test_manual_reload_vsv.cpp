#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadPouchGeometry.h"
#include <cassert>
#include <memory>
#include <cstdio>

int main(){
    using namespace ManualReload;
    const auto profile=ManualReloadNativeProfile::Find(0xa4ff50,0);
    assert(profile.Valid()&&profile.kind==0&&profile.pool==1&&profile.InventoryOffset()==0x40);
    assert(profile.capacity==20&&profile.cycleWhenEmpty&&!profile.ordinaryAmmo);
    assert(profile.transfer==0x2f6850&&profile.visibility==0x2f6900&&profile.input==0x2e6230);
    const Owner owner{1,2,3,4,5,6,7,8,9};
    for(unsigned chamber:{0u,1u})for(unsigned magazine:{0u,7u,20u})for(unsigned reserve:{0u,3u,60u}){
        Ammo before{11,magazine,chamber,reserve,20,0};Session s;
        assert(s.Observe(owner,before)&&s.BeginExtraction(false)&&s.FinishExtraction());
        auto unloaded=before;unloaded.magazine=0;unloaded.reserve+=magazine;
        Ack a;a.owner=owner;a.sequence=s.Pending().sequence;a.before=before;a.after=unloaded;a.issued=a.verified=true;
        assert(s.Acknowledge(a)&&s.Carried().amount==magazine&&s.Stow());
        if(!unloaded.reserve){assert(!s.PickUpFresh());continue;}
        assert(s.PickUpFresh());const auto amount=(std::min)(20u,unloaded.reserve);
        assert(s.Carried().amount==amount&&s.BeginInsertion()&&s.FinishInsertion());
        assert(s.State()==(chamber?Phase::AwaitLoad:Phase::NeedsCycle));
        if(!chamber)assert(s.FinishCycle());
        auto loaded=unloaded;loaded.magazine=amount;loaded.reserve-=amount;
        if(!chamber){--loaded.magazine;loaded.chamber=1;}
        a.sequence=s.Pending().sequence;a.before=unloaded;a.after=loaded;
        assert(s.Acknowledge(a)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==before.Total());
        assert(!s.Acknowledge(a));
    }
    using namespace ManualReloadVisual;
    assert(Part(13329,0x79ba9f1ecfaf0ca1ull,0x6597099fd3b895dbull,Family::VSV));
    assert(!Part(16251,0x79ba9f1ecfaf0ca1ull,0x6597099fd3b895dbull,Family::VSV));
    assert(Bones(13329,Family::VSV)==7&&Bones(4320,Family::VSV)==20);
    assert(Bones(4320,Family::Bastard)==30); // Same index count, different native family.
    float palette[964]={};for(unsigned b=0;b<7;++b){const auto p=4+b*12;palette[p]=palette[p+5]=palette[p+10]=1;}
    float old[964];std::memcpy(old,palette,sizeof(palette));
    const float move[]={1,0,0,.1f,0,1,0,.2f,0,0,1,.3f};
    const float bolt[]={1,0,0,0,0,1,0,0,0,0,1,-ManualReloadVSV::Travel};
    assert(Patch(13329,palette,964,move,true,bolt,Family::VSV));
    for(unsigned b=0;b<7;++b){const auto global=Global(13329,b,Family::VSV);const auto* p=palette+4+b*12;
        if(ManualReloadVSV::MagazineBone(global))assert(Zero(p));
        else if(ManualReloadVSV::BoltBone(global))assert(std::abs(p[11]+ManualReloadVSV::Travel)<.000001f);
        else assert(!std::memcmp(p,old+4+b*12,48));
    }
    auto poses=std::make_unique<ReloadMagazineAppearance::VSVPoses>();
    for(unsigned count=0;count<=20;++count)for(unsigned b=0;b<22;++b)for(unsigned v=0;v<12;++v)poses->bones[count][b][v]=float(count*1000+b*12+v);
    ReloadMagazineAppearance::Snapshot appearance;appearance.vsv=true;appearance.mask=7;
    for(unsigned count=0;count<=20;++count){assert(ReloadMagazineAppearance::ApplyFresh(*poses,count,appearance));
        assert(!std::memcmp(appearance.palette[0]+4+2*12,poses->bones[count][0],48));
        assert(!std::memcmp(appearance.palette[0]+4+3*12,poses->bones[count][1],48));
        assert(!std::memcmp(appearance.palette[1]+4,poses->bones[count][2],20*48));
        assert(!std::memcmp(appearance.palette[2]+4,poses->bones[count][2],20*48));
        assert(Zero(appearance.palette[0]+4));
    }
    assert(!ReloadMagazineAppearance::ApplyFresh(*poses,21,appearance));appearance.vsv=false;assert(!ReloadMagazineAppearance::ApplyFresh(*poses,20,appearance));
    using namespace ManualReloadHandling;
    auto identity=HandFingerPose::Identity();float shifted[12];std::memcpy(shifted,identity.m,48);shifted[3]=.059f;
    assert(InSocket(identity.m,shifted,1,false,false,false,true));shifted[3]=.061f;assert(!InSocket(identity.m,shifted,1,false,false,false,true));
    assert(ManualReloadGuide::Travel(false,true)>.108f&&ManualReloadGuide::Travel(false,true)<.109f);
    assert(ManualReloadBolt::ReturnDuration(false,true)==96);
    assert(ManualReloadBolt::ReturnFraction(0,false,true)==1&&ManualReloadBolt::ReturnFraction(96,false,true)==0);
    assert(ManualReloadBolt::HandleDatum(false,true)[3]>.05f);
    const auto* bounds=ManualReloadVSV::Bounds();const auto* shell=ManualReloadVSV::ShellBounds();
    for(unsigned k=0;k<3;++k){assert(bounds[k]<=shell[k]&&bounds[9+k]>=shell[3+k]);}
    ReloadMagazineDrop::Body drop;assert(drop.Begin(identity.m,{0,0,0},{0,0,0},1,false,false,false,false,false,true));
    assert(drop.vsv&&!drop.strip&&!drop.beltBox&&!drop.bullpup);
    for(float scale:{.5f,1.f,1.5f}){
        float canvas[12],mag[12];ReloadPouchGeometry::VSVCanvas(scale,canvas);
        ReloadPouchGeometry::Magazine(scale,mag,false,false,false,true);
        const float floor=canvas[5]*ReloadPouchGeometry::Bottom+canvas[7];
        const float mouth=canvas[5]*ReloadPouchGeometry::Mouth+canvas[7];
        assert(std::abs(floor-ReloadPouchGeometry::Bottom*scale)<.000001f);
        assert(std::abs(mag[5]*shell[1]+mag[7]-floor-.01f*scale)<.000001f);
        assert(std::abs(mag[5]*shell[4]+mag[7]-mouth-.03f*scale)<.000001f);
    }
    std::puts("VSV native pool/chamber, per-family palette, contents, snap, bolt and drop contracts pass");
}
