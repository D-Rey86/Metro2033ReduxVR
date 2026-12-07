#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadBigun.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadBreakAction.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadPouchGeometry.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadBigun;
static void Reload(unsigned initial,unsigned reserve){
    using ManualReloadBreakAction::Ammo;using ManualReloadBreakAction::Session;using ManualReloadBreakAction::Ack;
    const ManualReload::Owner owner{1,2,3,4,5,6,7,8,9};Ammo ammo{11,initial,reserve,6,(1u<<initial)-1u,0};
    const auto total=ammo.Total();Session session;assert(session.Observe(owner,ammo));Mechanism mechanism;
    assert(mechanism.BeginOpening(initial)&&mechanism.MoveOpening(1)&&session.SetOpen(true));
    // Releasing a fresh shell never changes stock; it is a cosmetic drop.
    assert(session.PickUp()&&session.Drop()&&session.NativeAmmo().Total()==total&&session.NativeAmmo().reserve==reserve);
    while(ammo.rounds<6&&ammo.reserve){
        assert(mechanism.CanLoad()&&session.PickUp()&&session.Seat(ammo.rounds));
        Ack ack;ack.owner=owner;ack.sequence=session.Pending().sequence;ack.before=ammo;ack.after=ammo;ack.issued=true;
        ++ack.after.rounds;--ack.after.reserve;ack.after.present=(1u<<ack.after.rounds)-1;
        assert(session.Acknowledge(ack)&&!session.Acknowledge(ack));mechanism.Loaded(ammo.rounds);ammo=ack.after;
        assert(ammo.Total()==total);
        if(ammo.rounds==1&&!initial){
            assert(!mechanism.CanLoad()&&mechanism.needsCock&&mechanism.MoveOpening(0)&&session.SetOpen(false));
            assert(mechanism.Pull(HammerAngle)&&mechanism.Release(1000)&&mechanism.ClaimIndex());
            assert(mechanism.AcceptIndex(2,3)&&mechanism.Advance(1000+ReturnMs)&&mechanism.BlocksFire());
            assert(mechanism.SettleIndex()&&!mechanism.BlocksFire());
            if(ammo.reserve){assert(mechanism.BeginOpening(1)&&mechanism.MoveOpening(1)&&session.SetOpen(true));}
        }else assert(!mechanism.needsCock);
    }
    assert(mechanism.MoveOpening(0)&&session.SetOpen(false)&&!session.BlocksFire()&&!mechanism.BlocksFire());
    assert(ammo.Total()==total&&ammo.rounds==(initial+reserve<6?initial+reserve:6));
}
int main(){
    Reload(0,6);Reload(0,1);Reload(3,2);Reload(5,7);
    Layout layout;Range root{11,12,1539422ull*32,5093283ull*2,7929,32,2};
    const auto vbSize=root.vertexByte+VertexBytes,ibSize=root.indexByte+IndexBytes;
    assert(!layout.RootRange(root,99,8,vbSize,ibSize,false));
    assert(!layout.Find(root,99,8));
    assert(layout.RootRange(root,99,8,vbSize,ibSize,true));
    unsigned count=0;const auto* parts=Parts(count);assert(count==41);
    unsigned incoming=0,otherShells=0;
    for(unsigned p=0;p<count;++p){Range draw=root;draw.indexCount=parts[p].indices;
        draw.vertexByte+=parts[p].vertexByte;draw.indexByte+=parts[p].indexByte;
        assert(layout.Find(draw,99,8)==parts+p&&layout.Find(draw,99,9)==parts+p);
        assert(!layout.Find(draw,98,8)&&!layout.Find(draw,99,10));
        if(parts[p].bone==15){++incoming;assert(parts[p].indices==522||parts[p].indices==6);}
        else if(parts[p].indices==522||parts[p].indices==6)++otherShells;
        auto wrong=draw;wrong.vertices=13;assert(!layout.Find(wrong,99,8));
        wrong=draw;wrong.indices=13;assert(!layout.Find(wrong,99,8));
        wrong=draw;++wrong.indexByte;assert(!layout.Find(wrong,99,8));
        wrong=draw;++wrong.vertexByte;assert(!layout.Find(wrong,99,8));
        wrong=draw;++wrong.indexCount;assert(!layout.Find(wrong,99,8));
    }
    assert(incoming==2&&otherShells==26);
    // A truncated allocation, wrong root, or unqualified owner discards the
    // entire cache rather than retaining a previous matching pooled address.
    assert(!layout.RootRange(root,99,8,vbSize-1,ibSize,true));assert(!layout.Find(root,99,8));
    assert(layout.RootRange(root,99,8,vbSize,ibSize,true));
    assert(!layout.RootRange(root,99,8,vbSize,ibSize-1,true));
    assert(layout.RootRange(root,99,~0u,vbSize,ibSize,true));assert(layout.Find(root,99,0));
    assert(!layout.Find(root,99,1));
    auto wrong=root;wrong.indexCount=522;assert(!layout.RootRange(wrong,99,8,vbSize,ibSize,true));
    float inverse[12],product[12];assert(MountInverse(Grip(),inverse));MountMultiply(Grip(),inverse,product);
    const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};
    for(unsigned i=0;i<12;++i)assert(std::abs(product[i]-identity[i])<.000001f);
    for(unsigned digit=0;digit<5;++digit)assert(std::isfinite(Curls()[digit])&&Curls()[digit]>=0&&Curls()[digit]<=1);
    float opened[12];assert(Opening(true,1,opened)&&opened[11]==EmptyTravel&&opened[0]==1);
    assert(Opening(false,1,opened)&&opened[1]>.57f&&opened[3]>.013f&&opened[11]>.022f);
    assert(!Opening(false,std::numeric_limits<float>::quiet_NaN(),opened));
    Mechanism mechanism;assert(mechanism.BeginOpening(0)&&mechanism.emptyOpening);
    assert(mechanism.MoveOpening(1)&&mechanism.CanLoad()&&mechanism.BlocksFire());
    mechanism.Loaded(0);assert(!mechanism.CanLoad()&&!mechanism.CanCock());
    assert(mechanism.MoveOpening(0)&&mechanism.CanCock());
    assert(!mechanism.BeginOpening(1));
    assert(mechanism.Pull(HammerAngle*.4f)&&mechanism.Release(1000));
    assert(!mechanism.Advance(1050)&&!mechanism.Advance(2000)&&mechanism.needsCock&&!mechanism.indexed);
    assert(mechanism.Pull(HammerAngle)&&mechanism.Release(3000));
    assert(!mechanism.Advance(3000+ReturnMs-1)&&mechanism.BlocksFire());
    assert(mechanism.indexRequested&&mechanism.ClaimIndex()&&!mechanism.ClaimIndex());
    assert(mechanism.Advance(3000+ReturnMs)&&mechanism.BlocksFire()&&mechanism.indexed);
    assert(!mechanism.AcceptIndex(1,1)&&!mechanism.AcceptIndex(6,1)&&!mechanism.SettleIndex());
    assert(mechanism.AcceptIndex(5,0)&&!mechanism.AcceptIndex(5,0)&&mechanism.BlocksFire());
    assert(mechanism.SettleIndex()&&!mechanism.SettleIndex()&&!mechanism.BlocksFire());
    assert(mechanism.BeginOpening(1)&&!mechanism.emptyOpening&&mechanism.MoveOpening(1)&&mechanism.CanLoad());
    mechanism.Loaded(1);assert(!mechanism.needsCock&&mechanism.MoveOpening(0)&&!mechanism.BlocksFire());
    HammerPose pose;assert(!Pose(-.1f,false,pose)&&!Pose(1.1f,true,pose));
    for(unsigned step=0;step<=100;++step)for(bool returning:{false,true}){
        assert(Pose(step/100.f,returning,pose));
        for(const auto& matrix:pose.delta){assert(MountFinite(matrix,12));assert(MountInverse(matrix,inverse));}
    }
    assert(Pose(1,true,pose));assert(std::abs(pose.delta[1][0]-1)<.0001f);
    assert(std::abs(pose.delta[0][0]-.5f)<.003f); // Native60-degree chamber indexing persists after hammer return.
    ReloadMagazineAppearance::Snapshot appearance;appearance.shell=true;appearance.bigun=true;appearance.mask=3;
    assert(ReloadMagazineAppearance::RequiredMask(appearance)==3);
    ReloadMagazineDrop::Body body;assert(body.Begin(identity,{1,2,3},{},100,false,true,false,false,false,false,false,false,false,false,true));
    assert(body.bigun&&body.shell);float restored[12];body.Magazine(restored);
    for(unsigned i=0;i<12;++i)assert(std::abs(restored[i]-identity[i])<.000001f);
    const auto mass=body.MassCentre();assert(mass.x==Centre()[0]&&mass.y==Centre()[1]&&mass.z==Centre()[2]);
    for(unsigned part=0;part<2;++part){ReloadMagazineDrop::Box box;WorldContact::Affine world;body.Shape(part,box,world);
        assert(box.half.x>0&&box.half.y>0&&box.half.z>0);const auto* bounds=Bounds()+part*6;
        assert(std::abs(box.half.z-(bounds[5]-bounds[2])*.5f)<.000001f);}
    assert(!body.Expired(5099)&&body.Expired(5100));
    for(float scale:{.25f,1.f,4.f}){float supply[12];Supply(scale,supply);assert(MountFinite(supply,12));
        // The measured projectile-facing end points upward in the pouch.
        float up=0;for(unsigned i=0;i<3;++i)up+=supply[4+i]*LoadAxis()[i];assert(up>.999f*scale);}
    float round[12], bounds[12], low[3], high[3], fittedLow[3], fittedHigh[3];
    ReloadPouchGeometry::CarrierRound(1.f,false,false,true,round);
    ReloadPouchGeometry::RoundBounds(false,false,true,bounds);
    ReloadPouchGeometry::TransformedBounds(round,bounds,low,high);
    ReloadPouchGeometry::CarrierRoundBounds(round,1.f,false,false,true,fittedLow,fittedHigh);
    for(unsigned axis=0;axis<3;++axis){
        const float nativeCenter=(low[axis]+high[axis])*.5f;
        const float fittedCenter=(fittedLow[axis]+fittedHigh[axis])*.5f;
        assert(std::abs(fittedCenter-nativeCenter)<.004f);
    }
    assert(fittedHigh[2]-fittedLow[2]<.035f && high[2]-low[2]>.12f);
    const auto compact=ReloadPouchGeometry::CarrierFor(fittedLow,fittedHigh,1.f,true,true);
    const auto regular=ReloadPouchGeometry::CarrierFor(fittedLow,fittedHigh,1.f,true);
    assert(compact.rows==1 && compact.columns==4 && compact.Slots()==4);
    assert(compact.spacing==regular.spacing && compact.drop==0 && compact.step==0);
    ReloadPouchReserve::GrabVolume pouch;
    ReloadPouchGeometry::GrabVolume(identity,compact,1.f,fittedLow,fittedHigh,true,pouch);
    assert(pouch.valid && pouch.high[0]>0 && pouch.low[0]<0);
    for(unsigned phase=0;phase<6;++phase){assert(NativeIndexStop(phase)&&MountInverse(NativeIndexStop(phase),inverse));}
    assert(!NativeIndexStop(6));
    Mechanism cock;cock.needsCock=true;cock.emptyOpening=true;
    for(unsigned step=0;step<=100;++step){cock.opening=step/100.f;
        assert(HammerTarget(1,cock,0,restored)&&MountFinite(restored,12)&&MountInverse(restored,inverse));
        assert(!HammerTarget(0,cock,0,restored)&&!HammerTarget(22,cock,0,restored)&&!HammerTarget(2,cock,0,restored));
    }
    // Native rigid barrel chart and the measured shell loading axis define
    // the socket. Seating tolerates5cm and rejects7cm, without a path test.
    float shell[12];const float* axis=LoadAxis();
    const float length=std::sqrt(axis[1]*axis[1]+axis[2]*axis[2]);
    const float alignment[]={1,0,0,0,0,axis[2]/length,-axis[1]/length,0,0,axis[1]/length,axis[2]/length,0};
    // This rotation maps the native diagonal projectile-facing axis to+Z.
    for(unsigned side=0;side<6;++side){std::memcpy(shell,alignment,48);const auto* chamber=Chamber(side);
        for(unsigned r=0;r<3;++r){shell[r*4+3]=chamber[r];for(unsigned c=0;c<3;++c)shell[r*4+3]-=shell[r*4+c]*Tip()[c];}
        assert(SeatNear(identity,shell,side));shell[3]+=.074f;assert(SeatNear(identity,shell,side));shell[3]+=.002f;assert(!SeatNear(identity,shell,side));
    }
    std::puts("PASS: Bigun41 native packed ranges distinguish incoming/loaded/spent shells; owner, frame, bounds and binding guards; finite measured grip");
}
