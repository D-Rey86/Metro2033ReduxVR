#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowables.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace PhysicalThrowables;
static unsigned checks=0;
static void check(bool v){assert(v);++checks;}
static bool near(float a,float b){return std::abs(a-b)<.0002f;}
static Context scene(){
    Context c;c.enabled=true;c.player=44;c.epoch=10;c.devices[0]=1;c.devices[1]=2;
    c.known=15;for(auto& count:c.counts)count=4;
    for(auto& h:c.hands){h.valid=h.free=h.motionValid=true;
        const float pose[12]={1,0,0,.2f,0,1,0,1.3f,0,0,1,-.4f};
        std::memcpy(h.itemPose,pose,sizeof(pose));h.velocity={1,2,-3};h.angular={0,4,0};}
    return c;
}
int main(){
    {GripLatch grip(.7f,.25f);
        check(!grip.Update(true,true,.9f,false).valid); // pre-held pressure must release
        auto value=grip.Update(true,true,.1f,false);check(value.valid&&!value.down);
        value=grip.Update(true,true,.8f,false);check(value.valid&&value.down);
        for(float pressure:{.65f,.35f,.6f,.26f})check(grip.Update(true,true,pressure,false).down);
        check(!grip.Update(true,true,.25f,false).down);
        check(!grip.Update(true,true,.6f,false).down);check(grip.Update(true,true,.7f,false).down);
        check(!grip.Update(true,false,0,true).valid); // binding/source change is interruption, not release
        check(!grip.Update(true,false,0,false).down);check(grip.Update(true,false,0,true).down);
        check(!grip.Update(false,false,0,false).valid);check(!grip.Update(true,false,0,true).valid);
        check(!grip.Update(true,false,0,false).down);check(grip.Update(true,false,0,true).down);
        check(!grip.Update(true,true,std::numeric_limits<float>::quiet_NaN(),false).valid);
        GripLatch invalid(.2f,.5f);check(!invalid.Update(true,false,0,false).valid);}
    // Same analytical path at refresh rates and uneven timing. Time is seconds,
    // not frame count; a recenter, stale sample, NaN or duplicate time invalidates it.
    for(unsigned hz:{72u,90u,120u})for(bool uneven:{false,true}){
        MotionHistory history;std::uint64_t time=1000000;
        for(unsigned n=0;n<120;++n){time+=std::uint64_t((1000000/hz)*(uneven?(n%2?1.4:.6):1.));
            const float t=float(time-1000000)/1000000.f;
            check(history.Add(time,10,{.1f+2*t,.3f-t,-.4f+3*t}));
        }
        Vector v;check(history.Estimate(time,10,80000,20,v));
        check(near(v.x,2)&&near(v.y,-1)&&near(v.z,3));
        check(!history.Estimate(time+90000,10,80000,20,v));
        check(!history.Estimate(time,11,80000,20,v));
        check(!history.Estimate(time,10,80000,1,v));
        history.Add(time,10,{});check(!history.Estimate(time,10,80000,20,v));
        history.Add(time+1,11,{});check(!history.Estimate(time+1,11,80000,20,v));
        check(!history.Add(time+2,11,{std::numeric_limits<float>::quiet_NaN(),0,0}));
        check(!history.Estimate(time+2,11,80000,20,v));
    }
    {MotionHistory history;Vector v;
        // A stopped/cancelled swing does not inherit an old peak outside the window.
        for(unsigned n=0;n<=20;++n)history.Add(n*10000,1,{n<10?float(n)*.1f:1.f,0,0});
        check(history.Estimate(200000,1,80000,20,v)&&near(v.x,0));
        check(!history.Estimate(200000,1,0,20,v));
    }
    {Vector v;check(VelocityAtGrip({1,0,0},{0,0,4},{.1f,0,0},20,v));
        check(near(v.x,1)&&near(v.y,.4f)&&near(v.z,0));
        check(!VelocityAtGrip({100,0,0},{},{},20,v));
        check(!VelocityAtGrip({}, {0,std::numeric_limits<float>::infinity(),0},{},20,v));}
    for(unsigned hand=0;hand<2;++hand)for(unsigned item=0;item<4;++item){
        auto c=scene();Interaction input;c.hands[hand].contact=int(item);
        check(input.Update(c).action==Action::None);
        c.hands[hand].grip=true;check(input.Update(c).action==Action::Acquire);
        check(input.Owner()==int(hand)&&input.DisplayCount(item,4)==3);
        const unsigned untouched=1-hand;c.hands[untouched].contact=int(item);
        c.hands[untouched].grip=c.hands[untouched].trigger=true;
        check(input.Update(c).action==Action::None&&input.Owner()==int(hand));
        if(item){c.hands[hand].trigger=true;check(input.Update(c).action==Action::Arm);}
        c.hands[hand].contact=-1;c.hands[hand].grip=false;c.time=123456;
        check(input.Update(c).action==Action::Release&&input.Pending());
        Release released;check(input.GetRelease(released)&&released.hand==hand&&unsigned(released.item)==item);
        check(released.time==c.time&&near(released.velocity.z,-3));
        c.hands[hand].itemPose[3]=10;c.hands[hand].velocity={};
        c.enabled=false;c.epoch++;c.devices[hand]=8;
        check(input.Update(c).action==Action::None&&input.Pending());
        Release retained;check(input.GetRelease(retained)&&!std::memcmp(&released,&retained,sizeof(released)));
        check(input.DisplayCount(item,3,true)==3); // consumption acknowledgement prevents double subtraction
        check(!input.Acknowledge(released.request+1,Acknowledgement::Launched));
        check(!input.Acknowledge(released.request,Acknowledgement::None));
        check(input.Acknowledge(released.request,Acknowledgement::Launched)&&input.Owner()==-1);
        check(!input.Acknowledge(released.request,Acknowledgement::Launched));
        // A fresh transaction cannot be cleared by a previous one's acknowledgement.
        c=scene();input.Update(c);c.hands[hand].contact=int(item);c.hands[hand].grip=true;
        check(input.Update(c).action==Action::Acquire);
        if(item){c.hands[hand].trigger=true;input.Update(c);}
        c.hands[hand].contact=-1;c.hands[hand].grip=false;check(input.Update(c).action==Action::Release);
        Release next;check(input.GetRelease(next)&&next.request>released.request);
        check(!input.Acknowledge(released.request,Acknowledgement::Rejected));
        check(input.Acknowledge(next.request,Acknowledgement::Rejected));
    }
    for(unsigned hand=0;hand<2;++hand){
        {auto c=scene();Interaction input;c.hands[hand].grip=true;c.hands[hand].contact=0;
            check(input.Update(c).action==Action::None);check(input.Update(c).action==Action::None);
            c.hands[hand].grip=false;input.Update(c);c.hands[hand].grip=true;
            check(input.Update(c).action==Action::Acquire);c.hands[hand].grip=false;
            check(input.Update(c).action==Action::Return&&!input.Pending());}
        {auto c=scene();Interaction input;c.hands[hand].trigger=true;input.Update(c);
            c.hands[hand].contact=1;c.hands[hand].grip=true;input.Update(c);
            check(!input.Armed());c.hands[hand].trigger=false;input.Update(c);
            c.hands[hand].trigger=true;check(input.Update(c).action==Action::Arm);
            c.hands[hand].grip=false;check(input.Update(c).action==Action::Release);}
        {auto c=scene();Interaction input;input.Update(c);c.hands[hand].grip=true;c.hands[hand].contact=2;
            input.Update(c);c.hands[hand].contact=-1;c.hands[hand].grip=false;
            check(input.Update(c).action==Action::Return);}
        {auto c=scene();Interaction input;input.Update(c);c.hands[hand].grip=true;c.hands[hand].contact=3;
            input.Update(c);c.hands[hand].trigger=true;c.hands[hand].grip=false;c.hands[hand].contact=-1;
            check(input.Update(c).action==Action::Release);}
        for(unsigned interruption=0;interruption<5;++interruption){auto c=scene();Interaction input;
            input.Update(c);c.hands[hand].grip=true;c.hands[hand].contact=0;input.Update(c);
            if(interruption==0)c.hands[hand].valid=false;
            if(interruption==1)c.recenter++;
            if(interruption==2)c.player++;
            if(interruption==3)c.devices[hand]++;
            if(interruption==4)c.enabled=false;
            check(input.Update(c).action==Action::Cancel&&!input.Pending());}
    }
    {auto c=scene();Interaction input;input.Update(c);c.known=0;
        c.hands[0].contact=1;c.hands[0].grip=true;check(input.Update(c).action==Action::None);
        c.known=15;check(input.Update(c).action==Action::None); // stock becoming known does not acquire a held grip
        c.hands[0].grip=false;input.Update(c);c.counts[1]=0;c.hands[0].grip=true;
        check(input.Update(c).action==Action::None);}
    {auto c=scene();Interaction input;input.Update(c);
        for(auto& h:c.hands){h.contact=0;h.grip=true;}
        check(input.Update(c).hand==0&&input.Owner()==0);
        c.hands[0].contact=-1;c.hands[0].motionValid=false;c.hands[0].grip=false;
        check(input.Update(c).action==Action::Cancel&&!input.Pending());}
    std::printf("PASS %u physical throwable motion/ownership/arming/release/acknowledgement checks\n",checks);
}
