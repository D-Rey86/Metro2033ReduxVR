#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadBreakAction.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadPouchGeometry.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadBreakAction;
int main(int argc,char** argv){
    Owner owner;owner.player=1;owner.equipment=2;owner.weapon=3;owner.configuration=4;owner.inventoryReference=5;owner.epoch=6;owner.lifetime=7;
    unsigned checks=0;
    // Test one fresh grip and one native transfer per empty chamber.
    for(unsigned initial=0;initial<=4;++initial)for(unsigned reserve=0;reserve<=8;++reserve){
        Ammo ammo{8,initial,reserve,4,QuadLive(initial),0};assert(ammo.Valid());
        Session s;assert(s.Observe(owner,ammo)&&s.SetOpen(true));
        const unsigned carried=(std::min)(reserve,4-initial);
        assert(s.PickUp()==bool(carried));++checks;
        if(!carried)continue;
        assert(s.HeldAmount()==1&&!s.Bundle());
        const auto total=ammo.Total();unsigned remaining=carried;
        while(remaining){
            const auto before=s.NativeAmmo();const unsigned side=before.rounds<2?1:0;
            assert(!s.Seat(side^1));assert(s.Seat(side));
            const auto cmd=s.Pending();assert(cmd.Valid());const unsigned amount=1;
            assert(cmd.amount==amount);
            Ammo after=before;after.rounds+=amount;after.reserve-=amount;after.present=QuadLive(after.rounds);
            assert(s.Acknowledge({owner,before,after,cmd.sequence,true}));remaining-=amount;
            assert(s.NativeAmmo().Total()==total&&s.HeldAmount()==0&&!s.Held());
            assert(s.HeldShells()==0);
            if(remaining){assert(!s.Seat(s.NativeAmmo().rounds<2?1:0));assert(s.PickUp()&&s.SeatArmed());}
            checks+=7;
        }
        assert(s.SetOpen(false)&&!s.BlocksFire());
    }
    Ammo empty{8,0,10,4,15,15};Session s;assert(empty.Valid()&&s.Observe(owner,empty)&&s.SetOpen(true));
    assert(s.Ejected()==15&&s.PickUp()&&s.HeldAmount()==1);const auto total=empty.Total();
    assert(s.Drop()&&s.NativeAmmo().Total()==total&&!s.Held());
    // Reject replayed, over-crediting and foreign receipts without refunds.
    for(unsigned failure=0;failure<5;++failure){
        s.Invalidate();assert(s.Observe(owner,empty)&&s.SetOpen(true)&&s.PickUp()&&s.Seat(1));
        const auto cmd=s.Pending();Ammo after{8,1,9,4,2,0};Ack ack{owner,empty,after,cmd.sequence,true};
        if(failure==0)++ack.after.reserve;
        if(failure==1){ack.after.rounds=2;ack.after.reserve=8;ack.after.present=10;}
        if(failure==2)ack.after.present=5;
        if(failure==3)ack.issued=false;
        if(failure==4)++ack.owner.lifetime;
        assert(!s.Acknowledge(ack));checks+=2;
    }
    // Existing two- and six-round sessions retain one-unit carry/transfer.
    for(unsigned capacity:{2u,6u}){
        Ammo a{8,0,8,capacity,0,0};s.Invalidate();assert(s.Observe(owner,a)&&s.SetOpen(true)&&s.PickUp());
        assert(s.HeldAmount()==1&&!s.Bundle()&&s.Seat(0)&&s.Pending().amount==1);
    }
    using namespace NativeVisualReplay;namespace Q=ManualReloadDupletQuad;
    const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};
    float bundleCentre[3]={};
    for(unsigned shell=0;shell<4;++shell){
        const auto* transform=Q::Relative(shell);
        const auto* centre=Q::Centre(shell);
        for(unsigned row=0;row<3;++row){
            float coordinate=transform[row*4+3];
            for(unsigned axis=0;axis<3;++axis)coordinate+=transform[row*4+axis]*centre[axis];
            bundleCentre[row]+=coordinate*.25f;
        }
    }
    const auto* pickup=Q::PickupGrip();
    const auto* grasp=Q::Grip();
    for(unsigned row=0;row<3;++row){
        float before=pickup[row*4+3],after=grasp[row*4+3];
        for(unsigned axis=0;axis<3;++axis){
            before+=pickup[row*4+axis]*bundleCentre[axis];
            after+=grasp[row*4+axis]*bundleCentre[axis];
        }
        assert(std::abs(before-after)<.000002f);
        assert(std::abs(pickup[row*4+2]+grasp[row*4+2])<.000002f);
        checks+=2;
    }
    for(unsigned slots=1;slots<16;++slots){
        float palette[100];for(unsigned i=0;i<100;++i)palette[i]=float(i+1);
        assert(Q::Palette(slots,true,palette,100));for(unsigned i=0;i<4;++i)assert(palette[i]==float(i+1));
        for(unsigned slot=0;slot<8;++slot){const auto* p=palette+4+12*slot;
            if(slot<4&&(slots&(1u<<slot)))assert(!std::memcmp(p,Q::Relative(slot),48));
            else for(unsigned i=0;i<12;++i)assert(p[i]==0);
        }
        assert(Q::BundleBounds(slots));checks+=10;
    }
    for(float scale:{.25f,1.f,4.f})for(unsigned rounds=0;rounds<4;++rounds)for(bool bundle:{false,true}){
        float receiver[]={0,-scale,0,2,0,0,scale,-3,-scale,0,0,4};
        float hinge[12],barrel[12],unit[12],local[12],held[12];assert(Hinge(ManualReloadDuplet::OpenAngle,hinge));
        MountMultiply(receiver,hinge,barrel);std::memcpy(local,identity,48);
        const unsigned slot=Q::NextSlot(rounds);const auto* tip=Q::Tip(bundle?slot:0);const auto* box=Q::Bounds(slot);
        const float socket[]={(box[0]+box[3])*.5f,(box[1]+box[4])*.5f,box[2]};
        for(unsigned r=0;r<3;++r)local[r*4+3]=socket[r]-tip[r];MountMultiply(barrel,local,unit);
        if(bundle){float inverse[12];assert(MountInverse(Q::Relative(slot),inverse));MountMultiply(unit,inverse,held);}else std::memcpy(held,unit,48);
        assert(Q::SeatNear(receiver,ManualReloadDuplet::OpenAngle,held,rounds,bundle,1u<<slot));
        const float offset=bundle?.059f:.074f;
        for(unsigned r=0;r<3;++r)held[r*4+3]+=offset*receiver[r*4];
        assert(Q::SeatNear(receiver,ManualReloadDuplet::OpenAngle,held,rounds,bundle,1u<<slot));
        for(unsigned r=0;r<3;++r)held[r*4+3]+=.002f*receiver[r*4];
        assert(!Q::SeatNear(receiver,ManualReloadDuplet::OpenAngle,held,rounds,bundle,1u<<slot));checks+=3;
    }
    for(unsigned slot=0;slot<4;++slot){
        ReloadMagazineDrop::Body body;float pose[12];std::memcpy(pose,Q::Relative(slot),48);
        assert(body.Begin(pose,{1,2,3},{.1f,.2f,.3f},100,false,true));assert(body.SetDupletSlot(slot));
        float restored[12];body.Magazine(restored);for(unsigned i=0;i<12;++i)assert(std::abs(restored[i]-pose[i])<.000002f);
        float bounds[12];body.Bounds(bounds);const auto* source=Q::Bounds(slot);
        assert(bounds[0]<=source[0]&&bounds[1]<=source[1]&&bounds[2]<=source[2]&&bounds[9]>=source[3]&&bounds[10]>=source[4]&&bounds[11]>=source[5]);
        assert(!body.Expired(5099)&&body.Expired(5100));assert(body.Begin(identity,{},{},200));assert(body.dupletSlot==0);checks+=15;
    }
    for(float scale:{.25f,1.f,4.f}){
        float supply[12],canvas[12];Q::Supply(scale,supply);ReloadPouchGeometry::DupletQuadCanvas(scale,canvas);
        const auto* b=Q::BundleBounds();const float low[]={-ReloadPouchGeometry::HalfWidth,ReloadPouchGeometry::Bottom,-ReloadPouchGeometry::HalfDepth};
        const float high[]={ReloadPouchGeometry::HalfWidth,ReloadPouchGeometry::Mouth,ReloadPouchGeometry::HalfDepth};float wallLow[3],wallHigh[3];
        for(unsigned r=0;r<3;++r){wallLow[r]=canvas[r*4+r]*low[r]+canvas[r*4+3];wallHigh[r]=canvas[r*4+r]*high[r]+canvas[r*4+3];}
        assert(std::abs(wallHigh[1]-Q::SupplyMouth*scale)<.000001f);++checks;
        for(unsigned corner=0;corner<8;++corner){
            const float p[]={b[(corner&1)?3:0],b[(corner&2)?4:1],b[(corner&4)?5:2]};float out[3];
            for(unsigned r=0;r<3;++r){out[r]=supply[r*4+3];for(unsigned c=0;c<3;++c)out[r]+=supply[r*4+c]*p[c];}
            assert(out[0]>=wallLow[0]+.0049f*scale&&out[0]<=wallHigh[0]-.0049f*scale);
            assert(out[2]>=wallLow[2]+.0049f*scale&&out[2]<=wallHigh[2]-.0049f*scale);
            assert(out[1]>=wallLow[1]+.0099f*scale&&out[1]<=wallHigh[1]+.0251f*scale);checks+=5;
        }
    }
    // Real native animation matrices establish the attachment-parent mapping;
    // they are not generated by the helper being tested.
    assert(argc==2);FILE* f=nullptr;assert(!fopen_s(&f,argv[1],"rb")&&f);char tag[4];unsigned count=0;
    assert(fread(tag,1,4,f)==4&&!std::memcmp(tag,"DQA1",4)&&fread(&count,4,1,f)==1&&count==128);
    for(unsigned row=0;row<count;++row){
        float record[48],delta[12],actual[12];assert(fread(record,sizeof(float),48,f)==48);
        assert(Q::AttachmentDelta(record,record+12,record+24,delta));MountMultiply(record+12,delta,actual);
        for(unsigned i=0;i<12;++i){assert(std::abs(actual[i]-record[36+i])<.000002f);++checks;}
    }
    assert(fgetc(f)==EOF);fclose(f);
    std::printf("Duplet quad transactions, grip, drops and native attachment: %u checks passed\n",checks);
}
