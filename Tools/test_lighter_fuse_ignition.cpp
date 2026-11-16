#include "../ThirdParty/3Dmigoto/DirectX11/LighterFuseIgnition.h"
#include "../ThirdParty/3Dmigoto/DirectX11/LighterFlameGeometry.h"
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
static PhysicalThrowables::Context context(){
    PhysicalThrowables::Context c;c.enabled=true;c.player=1;c.epoch=2;c.known=15;c.devices[0]=4;c.devices[1]=5;
    for(auto& count:c.counts)count=3;
    for(auto& h:c.hands){h.valid=h.free=h.motionValid=true;const float m[12]={1,0,0,0,0,1,0,0,0,0,1,0};std::memcpy(h.itemPose,m,sizeof(m));}
    return c;
}
int main(){
    { // Flame materials identify the lighter. Smoke also needs emitter ownership.
        struct Draw {std::uint64_t ps;float material[12];bool lighter;bool smoke=false;};
        const Draw draws[]={
            {0x252FCE3C8790BFBCull,{.125f,1.f/3,8,18,1,.5f,1,0,0,0,0,0},true},
            {0xFB0FCA1B2C641F6Eull,{.125f,.5f,8,16,0,1,0,0,0,0,0,0},true},
            {0xFB0FCA1B2C641F6Eull,{.25f,.5f,4,6,0,1,1,0,0,0,0,0},true},
            {0x252FCE3C8790BFBCull,{.25f,.25f,4,16,1,2,1,0,0,.03f,0,0},false},
            {0xC7170B0AB238E3ECull,{.5f,1.f/3,2,6,0,1,1,0,.1f,.1f,0,0},false,true},
            {0xFB0FCA1B2C641F6Eull,{.5f,1.f/3,2,6,0,.15f,1,0,.1f,.1f,0,0},false,true},
            {0x252FCE3C8790BFBCull,{.25f,.5f,4,6,1,1,1,0,0,0,0,0},false}
        };
        for(const auto& draw:draws)for(float t:{0.f,.5f,1.f}){
            float cb[28]={};cb[3]=100;cb[7]=t;std::memcpy(cb+12,draw.material,sizeof(draw.material));
            check(LighterFlameGeometry::RenderProfile(cb,draw.ps)==draw.lighter);
            check(LighterFlameGeometry::SmokeProfile(cb,draw.ps)==draw.smoke);
            check(!LighterFlameGeometry::RenderProfile(cb,0));
            cb[3]=0;check(!LighterFlameGeometry::RenderProfile(cb,draw.ps));
            check(!LighterFlameGeometry::SmokeProfile(cb,draw.ps));
        }
    }
    {
        const float view[12]={0,0,1,250,0,1,0,12,-1,0,0,725};
        const float correction[12]={0,-1,0,.03f,1,0,0,-.02f,0,0,1,.01f};
        const float lighter[12]={0,-1,0,.25f,1,0,0,-.12f,0,0,1,.60f};
        float world[12]={1,0,0,724.39f,0,1,0,-11.8985f,0,0,1,-249.85f};
        check(LighterFlameGeometry::MatchesSmokeEmitter(world,view,correction,lighter));
        world[11]+=.02f;
        check(!LighterFlameGeometry::MatchesSmokeEmitter(world,view,correction,lighter));
        const float fuseChart[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        check(!LighterFlameGeometry::MatchesSmokeEmitter(fuseChart,view,correction,lighter));
    }
    for(unsigned item=1;item<4;++item){Contact contact;auto id=identity(item);
        check(!contact.Update(false,id));check(contact.Update(true,id));
        check(!contact.Update(true,id));contact.Reset();check(contact.Update(true,id));}
    for(unsigned change=0;change<8;++change){Contact c;auto id=identity();check(c.Update(true,id));
        auto next=id;
        if(change==0)++next.player;if(change==1)++next.epoch;if(change==2)++next.generation;if(change==3)++next.recenter;
        if(change==4)next.lighterDevice+=2;if(change==5)++next.grenadeDevice;if(change==6)next.hand=0;if(change==7)next.item=2;
        check(c.Update(true,next));check(!c.Update(true,next));}
    {Contact c;auto id=identity();id.grenadeDevice=id.lighterDevice;check(!c.Update(true,id));
        id=identity(0);check(!c.Update(true,id));id=identity(4);check(!c.Update(true,id));}
    { // Native quad retains the GS max-V base, animated size and orientation.
        unsigned char packet[64]={};float first[4]={0,0,1,.04f},second[4]={0,0,0,.08f};
        std::memcpy(packet,first,16);std::memcpy(packet+16,second,16);
        const std::uint16_t centre=32767;for(unsigned k=0;k<3;++k)std::memcpy(packet+48+2*k,&centre,2);
        float cb[28]={};cb[3]=100;cb[5]=1;cb[7]=1;
        const float profile[12]={.125f,1.f/3,8,18,1,.5f,1,0,0,0,0,0};std::memcpy(cb+12,profile,sizeof(profile));
        const float eye[3]={},wv[12]={1,0,0,0,0,1,0,0,0,0,1,0},desired[3]={.3f,.2f,-.5f};
        float quad[4][3];check(LighterFlameGeometry::Quad(packet,cb,eye,wv,desired,1,quad));
        float width=0,height=0;for(unsigned k=0;k<3;++k){
            check(std::abs((quad[0][k]+quad[2][k])*.5f-desired[k])<1e-6f);
            width+=(quad[2][k]-quad[0][k])*(quad[2][k]-quad[0][k]);
            height+=(quad[1][k]-quad[0][k])*(quad[1][k]-quad[0][k]);}
        check(std::abs(std::sqrt(width)-.04f)<1e-6f);check(std::abs(std::sqrt(height)-.08f)<1e-6f);
        cb[12]=.25f;check(!LighterFlameGeometry::Quad(packet,cb,eye,wv,desired,1,quad));}
    // Contact anywhere along all three measured wicks, with translated,
    // rotated and non-unit render charts; an offset flame remains outside.
    for(unsigned item=1;item<4;++item)for(float scale:{.5f,1.f,2.f})for(unsigned slice=0;slice<=10;++slice){
        const float* box=ThrowableFuseGeometry::WickBounds(item);check(box!=nullptr);
        const float transform[12]={0,0,scale,.4f,0,scale,0,-.2f,-scale,0,0,.7f};
        float local[4][3],quad[4][3];
        for(unsigned n=0;n<4;++n){local[n][0]=(box[0]+box[3])*.5f+(n/2?.01f:-.01f);
            local[n][1]=(box[1]+box[4])*.5f+(n%2?.01f:-.01f);local[n][2]=box[2]+(box[5]-box[2])*slice/10.f;
            for(unsigned r=0;r<3;++r){quad[n][r]=transform[r*4+3];for(unsigned k=0;k<3;++k)quad[n][r]+=transform[r*4+k]*local[n][k];}}
        check(LighterFlameGeometry::TouchesWick(quad,transform,box,ContactSlack/scale));
        for(auto& q:quad)q[1]+=.12f;
        check(!LighterFlameGeometry::TouchesWick(quad,transform,box,ContactSlack/scale));}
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
