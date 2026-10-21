#include "../ThirdParty/3Dmigoto/DirectX11/LighterFuseIgnition.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ThrowableFuseGeometry.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowables.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace LighterFuseIgnition;
static unsigned checks=0;
static void check(bool value){++checks;assert(value);}
static Identity identity(unsigned item=1){Identity id;id.player=1;id.epoch=2;id.generation=3;id.lighterDevice=4;id.grenadeDevice=5;id.hand=1;id.item=item;return id;}
static const float origin[3]={},closePoint[3]={.02f,0,0},farPoint[3]={.04f,0,0};
static PhysicalThrowables::Context context(){
    PhysicalThrowables::Context c;c.enabled=true;c.player=1;c.epoch=2;c.known=15;c.devices[0]=4;c.devices[1]=5;
    for(auto& count:c.counts)count=3;
    for(auto& h:c.hands){h.valid=h.free=h.motionValid=true;const float m[12]={1,0,0,0,0,1,0,0,0,0,1,0};std::memcpy(h.itemPose,m,sizeof(m));}
    return c;
}
int main(){
    for(unsigned hz:{72u,90u,120u,144u})for(unsigned item=1;item<4;++item){
        Contact contact;auto id=identity(item);unsigned fired=0,first=0;
        for(unsigned frame=0;frame<hz;++frame){const auto now=1000+std::uint64_t(std::lround(frame*1000./hz));
            if(contact.Update(true,id,frame,now,origin,closePoint)){++fired;first=unsigned(now);}
            check(!contact.Update(true,id,frame,now+1,origin,closePoint));}
        check(fired==1&&first>=1150&&first<1170);
    }
    {Contact c;auto id=identity();check(!c.Update(true,id,0,1000,origin,closePoint));
        // A stutter, lost frame, leaving contact, or an unlit frame cannot count
        // as continuous flame contact. Duplicate input calls do not advance it.
        check(!c.Update(true,id,0,1200,origin,closePoint));
        check(!c.Update(true,id,1,1200,origin,closePoint));
        check(!c.Update(false,id,2,1210,origin,closePoint));
        check(!c.Update(true,id,3,1300,origin,closePoint));
        check(!c.Update(true,id,4,1350,origin,farPoint));
        check(!c.Update(true,id,5,1400,origin,closePoint));
        check(!c.Update(true,id,9,1500,origin,closePoint));
        check(!c.Update(true,id,10,1499,origin,closePoint));
        float bad[3]={std::numeric_limits<float>::quiet_NaN(),0,0};
        check(!c.Update(true,id,11,1510,bad,closePoint));}
    for(unsigned change=0;change<8;++change){Contact c;auto id=identity();
        check(!c.Update(true,id,0,1000,origin,closePoint));check(!c.Update(true,id,1,1070,origin,closePoint));
        auto next=id;
        if(change==0)++next.player;if(change==1)++next.epoch;if(change==2)++next.generation;if(change==3)++next.recenter;
        if(change==4)++next.lighterDevice;if(change==5)++next.grenadeDevice;if(change==6)next.hand=0;if(change==7)next.item=2;
        check(!c.Update(true,next,2,1140,origin,closePoint));check(!c.Update(true,next,3,1200,origin,closePoint));}
    {Contact c;auto id=identity();id.grenadeDevice=id.lighterDevice;check(!c.Update(true,id,0,1000,origin,origin));
        id=identity(0);check(!c.Update(true,id,0,1000,origin,origin));
        id=identity(4);check(!c.Update(true,id,0,1000,origin,origin));}
    // Round trip the actual submitted view chart with nontrivial eye correction,
    // head rotation, position, reflected Z and physical world scales.
    for(float units:{.7f,1.f,1.8f}){
        const float head[12]={0,0,1,2,0,1,0,1.7f,-1,0,0,-3};
        const float correction[12]={0,-1,0,.1f,1,0,0,-.2f,0,0,1,.3f};
        const float eye[3]={.032f,-.002f,.006f};const float physical[12]={1,0,0,.3f,0,1,0,1.2f,0,0,1,-.7f};
        float submitted[12],point[3],out[3];check(ArmEquipmentSpace::ToSubmitted(physical,head,correction,eye,units,submitted));
        for(unsigned r=0;r<3;++r)point[r]=submitted[r*4+3];
        check(TrackingPoint(point,head,correction,eye,units,out));
        for(unsigned r=0;r<3;++r)check(std::abs(out[r]-physical[r*4+3])<1e-6f);
    }
    const float expected[3][3]={{10.f/3.f,-50.f/3.f,651},{180.5f,-14,655},{3,-14,656}};
    for(unsigned item=1;item<4;++item){float tip[3];check(ThrowableFuseGeometry::Tip(item,tip));
        for(unsigned r=0;r<3;++r)check(tip[r]==expected[item-1][r]*(3.f/8192.f));}
    // All throwable types, either hand: external ignition enters the existing
    // Arm event without a forged trigger edge or inventory write. Trigger and
    // native release/acknowledgement semantics retain their existing tests.
    for(unsigned hand=0;hand<2;++hand)for(unsigned item=0;item<4;++item){
        PhysicalThrowables::Interaction input;auto c=context();input.Update(c);input.Update(c);
        c.hands[hand].contact=int(item);c.hands[hand].grip=true;c.hands[hand].trigger=true;
        check(input.Update(c).action==PhysicalThrowables::Action::Acquire);
        c.hands[hand].ignition=true;
        const auto arm=input.Update(c);check(arm.action==(item?PhysicalThrowables::Action::Arm:PhysicalThrowables::Action::None));
        check(input.Armed());check(input.Update(c).action==PhysicalThrowables::Action::None);
        check(c.counts[item]==3);c.hands[hand].grip=false;c.hands[hand].contact=-1;
        check(input.Update(c).action==PhysicalThrowables::Action::Release);
        PhysicalThrowables::Release release;check(input.GetRelease(release));
        check(input.Update(c).action==PhysicalThrowables::Action::None);
        check(input.Acknowledge(release.request,PhysicalThrowables::Acknowledgement::Launched));
    }
    {PhysicalThrowables::Interaction input;auto c=context();input.Update(c);input.Update(c);
        c.hands[1].contact=1;c.hands[1].grip=true;check(input.Update(c).action==PhysicalThrowables::Action::Acquire);
        c.hands[1].ignition=true;c.hands[1].grip=false;check(input.Update(c).action==PhysicalThrowables::Action::Return);}
    std::printf("Lighter ignition: %u checks passed\n",checks);
}
