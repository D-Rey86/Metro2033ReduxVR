#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadRevolver.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineDrop.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace ManualReloadShambler;
    Mechanism pump;assert(!pump.Move(Travel,true,true));pump.Loaded(3);assert(!pump.needed);
    pump.Loaded(0);assert(pump.needed&&!pump.pulled);
    assert(!pump.Move(Travel,false,true)&&pump.distance==0);
    assert(!pump.Move(Travel,true,false)&&pump.distance==0);
    assert(!pump.Move(NAN,true,true)&&pump.distance==0);
    assert(!pump.Move(Travel*.6f,true,true)&&!pump.pulled);
    assert(!pump.Move(0,true,true)&&pump.needed); // A short stroke cannot cock it.
    assert(!pump.Move(Travel,true,true)&&pump.pulled);
    assert(!pump.Move(0,false,true)&&pump.distance==Travel); // Release holds position.
    assert(!pump.Move(Travel*.4f,true,true)&&pump.returning);
    assert(pump.Move(0,true,true)&&!pump.needed&&pump.distance==0&&pump.cycles==1);
    using namespace ManualReloadBreakAction;
    const Owner owner{1,2,3,4,5,6,7,8,9};
    for(bool unlimited:{false,true})for(unsigned count=0;count<6;++count){
        Ammo before{11,count,unlimited?6u:12u,6,(1u<<count)-1u,0,unlimited};Session session;
        assert(session.Observe(owner,before)&&session.SetOpen(true)&&session.PickUp()&&session.Seat(count));
        auto after=before;++after.rounds;if(!unlimited)--after.reserve;after.present=(1u<<after.rounds)-1u;
        assert(session.Acknowledge({owner,before,after,session.Pending().sequence,true}));
        assert(!session.Held()&&session.SetOpen(false));
        assert(unlimited?after.reserve==before.reserve:after.Total()==before.Total());
        Mechanism cycle;cycle.Loaded(count);assert(cycle.needed==(count==0));
    }
    const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};Pose pose;
    assert(PumpPose(0,false,pose)&&!std::memcmp(identity,pose.delta[0],48));
    assert(PumpPose(Travel,false,pose)&&std::abs(pose.delta[0][11]+Travel)<.000001f);
    for(unsigned indices:{10875u,5292u,4176u,48u}){
        assert(ManualReloadLoose::ShamblerPart(indices));const unsigned bones=Bones(indices);
        float palette[256]={},original[256]={};for(unsigned i=0;i<bones;++i)std::memcpy(palette+4+i*12,identity,48);
        std::memcpy(original,palette,sizeof(palette));assert(Patch(indices,palette,256,identity,pose)==(indices==10875));
        for(unsigned i=0;i<bones;++i){const auto global=Global(indices,i);assert(bool(std::memcmp(original+4+i*12,palette+4+i*12,48))==(global==0||(global>=5&&global<=8)));}
    }
    // Every native slot can be the advanced one, depending on shot history.
    // Preserve it, hidden slots and both helper rows through all six turns.
    for(unsigned cycle=0;cycle<6;++cycle) for(unsigned slot=0;slot<6;++slot)
        for(unsigned indices:{4176u,48u}){
            float rows[100]={}, saved[100]={};
            auto* advanced=rows+4+slot*12;
            std::memcpy(advanced,identity,48);advanced[11]=.0756f;
            std::memcpy(saved,rows,sizeof(rows));
            Pose held;assert(PumpPose(0,false,held,cycle));
            assert(!Patch(indices,rows,100,identity,held));
            assert(!std::memcmp(rows,saved,sizeof(rows))&&!ManualBone(slot+10));
        }
    assert(!PumpPose(-.01f,false,pose)&&!PumpPose(NAN,false,pose));
    Pose complete,next;assert(PumpPose(0,true,complete)&&PumpPose(0,false,next,1));
    for(unsigned i=0;i<12;++i)assert(std::abs(complete.cylinder[i]-next.cylinder[i])<.000001f);
    assert(PumpPose(0,false,next,6));for(unsigned i=0;i<12;++i)assert(std::abs(next.cylinder[i]-identity[i])<.000001f);
    const float rotation=std::atan2(complete.cylinder[4],complete.cylinder[0]);assert(rotation< -1.04f&&rotation> -1.05f);
    assert(PumpPose(Travel*.5f,true,pose));float hand[12];std::memcpy(hand,pose.delta[0],48);
    const auto* p=PumpBounds();const float centre[]={(p[0]+p[3])*.5f,(p[1]+p[4])*.5f,(p[2]+p[5])*.5f};
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)hand[r*4+3]+=hand[r*4+c]*centre[c];
    assert(NearPump(hand,pose,.028f));hand[3]+=1;assert(!NearPump(hand,pose,.028f));
    for(float z:{p[2],centre[2],p[5]}) for(float x:{p[0]-.05f,p[3]+.05f}){
        const float local[]={x,centre[1],z};
        std::memcpy(hand,pose.delta[0],48);
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)hand[r*4+3]+=hand[r*4+c]*local[c];
        assert(!NearPump(hand,pose,.028f)&&NearPump(hand,pose,.06f));
    }
    for(float scale:{.5f,1.f,1.5f}){
        float receiver[12],shell[12];std::memcpy(receiver,identity,48);for(unsigned r=0;r<3;++r)receiver[r*4+r]*=scale;
        NativeVisualReplay::MountMultiply(receiver,Port(),shell);assert(SeatNear(receiver,shell));
        shell[3]+=.074f*scale;assert(SeatNear(receiver,shell));shell[3]+=.002f*scale;assert(!SeatNear(receiver,shell));
        NativeVisualReplay::MountMultiply(receiver,Port(),shell);const auto* tip=Tip();float worldTip[3]={};
        for(unsigned r=0;r<3;++r){worldTip[r]=shell[r*4+3];for(unsigned c=0;c<3;++c)worldTip[r]+=shell[r*4+c]*tip[c];}
        for(unsigned r=0;r<3;++r){shell[r*4]*=-1;shell[r*4+1]*=-1;shell[r*4+3]=worldTip[r];for(unsigned c=0;c<3;++c)shell[r*4+3]-=shell[r*4+c]*tip[c];}assert(SeatNear(receiver,shell)); // Axial roll about the shell is free.
        for(unsigned r=0;r<3;++r){shell[r*4]*=-1;shell[r*4+2]*=-1;shell[r*4+3]=worldTip[r];for(unsigned c=0;c<3;++c)shell[r*4+3]-=shell[r*4+c]*tip[c];}assert(!SeatNear(receiver,shell));
        float supply[12];Supply(scale,supply);float y=supply[7];for(unsigned c=0;c<3;++c)y+=supply[4+c]*tip[c];
        assert(std::abs(y-(96*3.f/8192+.03f)*scale)<.000001f);
    }
    ReloadMagazineDrop::Body dropped;assert(dropped.Begin(identity,{0,0,0},{0,0,0},1,false,true,false,false,false,false,true));
    assert(dropped.shambler&&dropped.shell&&!dropped.bullet&&!dropped.vsv);
    float world[12];dropped.Magazine(world);for(unsigned i=0;i<12;++i)assert(std::abs(world[i]-identity[i])<.000001f);
    ReloadMagazineDrop::Box box;ReloadMagazineDrop::Affine shape;dropped.Shape(0,box,shape);
    assert(std::abs(box.half.z-(Bounds()[5]-Bounds()[2])*.5f)<.000001f);
    puts("Shambler native sequence, conservation, linked pump, insertion port and shell drop tests passed.");
}
