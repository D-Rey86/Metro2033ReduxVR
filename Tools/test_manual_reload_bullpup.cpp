#include "../ThirdParty/3Dmigoto/DirectX11/ManualReload.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHandling.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include <cassert>
#include <memory>
#include <cstdio>
int main(){
    for(std::uintptr_t table:{0xa454a0u,0xa41b90u,0xa5d970u}){
        const auto p=ManualReloadNativeProfile::Find(table,table==0xa5d970?0:1);assert(p.Valid());
        const bool bullpup=table==0xa5d970;
        assert(p.kind==(bullpup?0u:1u)&&p.pool==(bullpup?1u:2u)&&p.InventoryOffset()==(bullpup?0x40u:0x48u));
        assert(p.capacity==(bullpup?40u:30u)&&p.cycleWhenEmpty!=bullpup);
    }
    const auto boxProfile=ManualReloadNativeProfile::Find(0xa7dd60,2);
    assert(boxProfile.Valid()&&boxProfile.pool==16&&boxProfile.kind==2&&boxProfile.InventoryOffset()==0xb8&&boxProfile.capacity==20&&boxProfile.ordinaryAmmo);
    assert(boxProfile.input==0x3024d0&&boxProfile.follower==0x1d5104&&boxProfile.visibility==0x302fc0&&boxProfile.transfer==0x302700);
    assert(!ManualReloadNativeProfile::Find(0xdeadc0de,1).Valid());
    using namespace ManualReload;
    const Owner owner{1,2,3,4,5,6,7,8,9};
    for(unsigned initial:{0u,14u,40u})for(unsigned reserve:{0u,9u,40u,204u}){
        Ammo before{11,initial,0,reserve,40,0};before.cycleWhenEmpty=false;
        Session s;assert(s.Observe(owner,before)&&s.BeginExtraction(false)&&s.FinishExtraction());
        Ammo unloaded=before;unloaded.magazine=0;unloaded.reserve+=initial;
        Ack ack;ack.owner=owner;ack.sequence=s.Pending().sequence;ack.issued=ack.verified=true;ack.before=before;ack.after=unloaded;
        assert(s.Acknowledge(ack)&&s.State()==Phase::Held&&s.Carried().amount==initial);
        assert(s.Stow());
        if(!unloaded.reserve){assert(!s.PickUpFresh());continue;}
        assert(s.PickUpFresh());const unsigned amount=(std::min)(40u,unloaded.reserve);
        assert(s.Carried().amount==amount&&s.BeginInsertion()&&s.FinishInsertion());
        // Both native empty and partial 2012 recordings load without a separate
        // chamber token. A seated magazine must not wait on a nonexistent bolt.
        assert(s.State()==Phase::AwaitLoad&&s.Pending().action==Action::Load);
        Ammo loaded=unloaded;loaded.magazine=amount;loaded.reserve-=amount;
        ack.sequence=s.Pending().sequence;ack.before=unloaded;ack.after=loaded;
        assert(s.Acknowledge(ack)&&s.State()==Phase::Ready&&s.NativeAmmo().Total()==before.Total());
        auto different=loaded;different.cycleWhenEmpty=true;assert(!loaded.SamePool(different));
    }
    using namespace ManualReloadVisual;
    const auto identity=HandFingerPose::Identity();float palette[964];
    for(unsigned indices:{14562u,8640u,720u}){
        assert(Part(indices,indices==720?0x03065006306540D5ull:0x79BA9F1ECFAF0CA1ull,
            indices==720?0xC60F5D5B4F618297ull:0x6597099FD3B895DBull,Family::Bullpup));
        assert(!Part(indices,1,2,Family::Bullpup));
        for(unsigned i=0;i<964;++i)palette[i]=0;
        for(unsigned i=0;i<Bones(indices,Family::Bullpup);++i)std::memcpy(palette+4+i*12,identity.m,48);
        assert(Patch(indices,palette,964,identity.m,true,nullptr,Family::Bullpup));
        for(unsigned i=0;i<Bones(indices,Family::Bullpup);++i){
            const unsigned global=Global(indices,i,Family::Bullpup);
            assert(ManualReloadBullpup::MagazineBone(global)?Zero(palette+4+i*12):Near(palette+4+i*12,identity.m));
        }
    }
    using namespace ReloadMagazineAppearance;
    std::unique_ptr<BullpupPoses> poses(new BullpupPoses);
    for(unsigned count=0;count<=40;++count){
        for(unsigned i=0;i<3;++i)std::memcpy(poses->bones[count][i],identity.m,48);
        for(unsigned i=0;i<count;++i)std::memcpy(poses->bones[count][i+3],identity.m,48);
        Snapshot s;s.bullpup=true;s.mask=7;assert(ApplyFresh(*poses,count,s));
        for(unsigned i=0;i<7;++i)assert((i==1||i==2||i==4)?Near(s.palette[0]+4+i*12,identity.m):Zero(s.palette[0]+4+i*12));
        for(unsigned part=1;part<3;++part)for(unsigned i=0;i<40;++i)assert(i<count?Near(s.palette[part]+4+i*12,identity.m):Zero(s.palette[part]+4+i*12));
    }
    ManualReloadHandling::Sample sample;sample.bullpup=true;
    float scale=0;assert(ManualReloadHandling::RigidScale(ManualReloadBullpup::Grip(),scale));
    float curls[5];ManualReloadGrip::Curls(curls,false,true);for(float curl:curls)assert(curl>=0&&curl<=1);
    for(float unit:{.25f,1.f,4.f}){
        float pose[12];std::memcpy(pose,identity.m,48);for(unsigned r=0;r<3;++r)pose[r*4+r]*=unit;
        assert(ManualReloadHandling::InSocket(pose,pose,unit,false,true));
        ReloadMagazineDrop::Body body;assert(body.Begin(pose,{1,2,3},{0,1,0},1,false,false,false,true));
        float restored[12];body.Magazine(restored);assert(Near(restored,pose));
        for(unsigned part=0;part<2;++part){ReloadMagazineDrop::Box box;WorldContact::Affine world;body.Shape(part,box,world);assert(box.half.x>0&&box.half.y>0&&box.half.z>0);}
    }
    std::puts("PASS: native 40-round conservation, no phantom chamber cycle, fixed receiver preservation, 41 independent contents poses and scaled cosmetic drops");
}
