#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentBodyFrame.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualMount.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
using namespace EquipmentBody;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"equipment frame check %u failed\n",checks);std::exit(1);}}
static void near(float a,float b){check(std::abs(a-b)<3e-5f);}
static void same(Point a,Point b){near(a.x,b.x);near(a.y,b.y);near(a.z,b.z);}
static float yaw(const Frame& f){return std::atan2(f.rightZ,f.rightX);}
int main(){
    const float band=Pi/6; // Test fixture, NOT a shipped comfort setting.
    const Point head={1,1.7f,-2},hand={1.2f,1.04f,-2.05f};
    Orientation body;
    check(!body.Snapshot().valid);
    check(body.Update(0,head,1,true,band));
    check(body.Update(band/2,head,1,true,band));near(yaw(body.Snapshot()),0);
    check(body.Update(2*band,head,1,true,band));near(yaw(body.Snapshot()),band);
    check(body.Update(band,head,1,true,band));near(yaw(body.Snapshot()),band);
    check(body.Update(-band,head,1,true,band));near(yaw(body.Snapshot()),0);
    check(body.Update(-2*band,head,1,true,band));near(yaw(body.Snapshot()),-band);
    // Wraparound and recenter epoch. No long-way turn at +/-pi.
    check(body.Update(Pi-.01f,head,2,true,band));
    check(body.Update(-Pi+.01f,head,2,true,band));near(yaw(body.Snapshot()),Pi-.01f);
    check(body.Update(.7f,head,3,true,band));near(yaw(body.Snapshot()),.7f);
    // Inverse coordinate contract for ANY equipment anchor and head translation.
    for(int i=-180;i<=180;++i){
        check(body.Update(float(i)*Pi/180,head,4,true,0));
        const Frame f=body.Snapshot();
        near(f.rightX*f.rightX+f.rightZ*f.rightZ,1);
        for(Point anchor : {Point{.05f,-.66f,.18f},Point{-.3f,-.7f,0},Point{.1f,-.2f,-.1f}})
            same(f.ToLocal(f.ToTracking(anchor)),anchor);
    }
    // Same monotonic trajectory at different sample rates has same final heading.
    float finalYaw=0;
    for(unsigned rate : {30u,72u,90u,120u,144u}){
        body.Reset();
        for(unsigned i=0;i<=rate;++i)check(body.Update(1.4f*float(i)/float(rate),head,5,true,band));
        if(rate==30)finalYaw=yaw(body.Snapshot());else near(yaw(body.Snapshot()),finalYaw);
    }
    const float nan=std::numeric_limits<float>::quiet_NaN();
    check(!body.Update(nan,head,1,true,band));check(!body.Snapshot().valid);
    check(!body.Update(0,{nan,0,0},1,true,band));
    check(!body.Update(0,head,0,true,band));
    check(!body.Update(0,head,1,false,band));
    for(float bad : {-1.f,Pi/2,nan})check(!body.Update(0,head,1,true,bad));
    check(body.Update(1,head,1,true,band));near(yaw(body.Snapshot()),1);

    Grip grip;Point delta;
    // Held button at startup must be released before ownership can begin.
    check(grip.Update(true,0,body.Snapshot(),hand,true)==GripEvent::None);
    check(grip.Update(false,0,body.Snapshot(),hand,true)==GripEvent::None);
    check(grip.Update(true,0,body.Snapshot(),hand,true)==GripEvent::Acquired);
    check(grip.Item()==0);
    // All HMD rotation/translation changes leave a stationary hand's delta zero.
    for(int i=-180;i<=180;++i){
        check(body.Update(float(i)*Pi/180,{float(i)/10,1,-4},1,true,band));
        check(grip.Update(true,2,body.Snapshot(),hand,true)==GripEvent::None);
        check(grip.Item()==0);check(grip.Displacement(hand,&delta));same(delta,{});
    }
    check(grip.Displacement({hand.x,hand.y+.25f,hand.z},&delta));same(delta,{0,.25f,0});
    check(grip.Update(false,2,body.Snapshot(),hand,true)==GripEvent::Released);
    check(grip.Item()==-1);check(!grip.Displacement(hand,&delta));
    check(grip.Update(true,2,body.Snapshot(),hand,true)==GripEvent::Acquired);
    check(body.Update(0,head,2,true,band));
    check(grip.Update(true,2,body.Snapshot(),hand,true)==GripEvent::Cancelled);
    check(grip.Update(true,2,body.Snapshot(),hand,true)==GripEvent::None);
    check(grip.Update(false,-1,body.Snapshot(),hand,true)==GripEvent::None);
    check(grip.Update(true,1,body.Snapshot(),hand,true)==GripEvent::Acquired);
    check(grip.Update(true,1,body.Snapshot(),hand,false)==GripEvent::Cancelled);
    check(grip.Update(true,1,body.Snapshot(),hand,true)==GripEvent::None);
    check(grip.Update(false,-1,body.Snapshot(),hand,true)==GripEvent::None);
    // Pressing empty space then entering an item while held cannot acquire it.
    check(grip.Update(true,-1,body.Snapshot(),hand,true)==GripEvent::None);
    check(grip.Update(true,1,body.Snapshot(),hand,true)==GripEvent::None);
    // Runtime follow policy: stationary glances, hysteresis, both directions,
    // no overshoot, bounded stall recovery and consistent refresh-rate timing.
    SmoothOrientation smooth;
    const float start=55*Pi/180,stop=35*Pi/180;
    check(smooth.Update(0,head,1,true,0,start,stop,6));
    for(int i=0;i<100;++i) {
        check(smooth.Update(.6f,head,1,true,1.f/90,start,stop,6));
        near(yaw(smooth.Snapshot()),0);
    }
    for(unsigned rate : {30u,72u,90u,120u,144u}) {
        smooth.Reset();check(smooth.Update(0,head,1,true,0,start,stop,6));
        for(unsigned i=0;i<rate*2;++i) {
            check(smooth.Update(1,head,1,true,1.f/rate,start,stop,6));
            check(yaw(smooth.Snapshot())>=0 && yaw(smooth.Snapshot())<=1-stop+1e-6f);
        }
        near(yaw(smooth.Snapshot()),1-stop);
        // Once stopped, inner-band jitter must not restart follow.
        check(smooth.Update(1.01f,head,1,true,.01f,start,stop,6));
        near(yaw(smooth.Snapshot()),1-stop);
    }
    check(smooth.Update(Pi-.01f,head,2,true,.01f,start,stop,6));
    check(smooth.Update(-Pi+.01f,head,2,true,.01f,start,stop,6));
    near(yaw(smooth.Snapshot()),Pi-.01f);
    check(smooth.Update(0,head,3,true,0,start,stop,6));
    check(smooth.Update(-1,head,3,true,20,start,stop,6));
    check(yaw(smooth.Snapshot())<0 && yaw(smooth.Snapshot())>-.3f);
    check(!smooth.Update(0,head,3,true,nan,start,stop,6));
    check(!smooth.Snapshot().valid);
    check(!smooth.Update(0,head,3,true,.01f,stop,start,6));
    check(!smooth.Update(0,head,3,false,.01f,start,stop,6));

    // Pure runtime pull helper: changing body orientation AND origin cannot
    // fabricate displacement; actual upward motion still reaches old threshold.
    check(body.Update(0,head,12,true,band));
    Pull pull;pull.Begin(body.Snapshot(),hand);
    for(int i=-180;i<=180;++i) {
        check(body.Update(float(i)*Pi/180,{float(i),1,-4},12,true,band));
        check(pull.Delta(body.Snapshot(),hand,&delta));same(delta,{});
    }
    check(pull.Delta(body.Snapshot(),{hand.x,hand.y+.25f,hand.z},&delta));same(delta,{0,.25f,0});
    check(body.Update(0,head,13,true,band));
    check(!pull.Delta(body.Snapshot(),hand,&delta));

    // Pitch/roll do not affect forward-projected yaw. Matrix R_y(-yaw)*R_x(pitch)*R_z(roll).
    for(float angle : {-3.f,-1.f,0.f,1.f,3.f})for(float pitch : {-1.4f,0.f,1.4f})
        for(float roll : {-1.5f,0.f,1.5f}) {
            const float c=std::cos(angle),s=std::sin(angle),cp=std::cos(pitch),sp=std::sin(pitch);
            const float cr=std::cos(roll),sr=std::sin(roll);
            float h[12]={c*cr-s*sp*sr,-c*sr-s*sp*cr,-s*cp,0,
                cp*sr,cp*cr,-sp,0,s*cr+c*sp*sr,-s*sr+c*sp*cr,c*cp,0};
            float heading=0;check(HeadYaw(h,&heading));near(heading,angle);
        }
    float vertical[12]={1,0,0,0,0,0,-1,0,0,1,0,0},heading=123;
    check(!HeadYaw(vertical,&heading));near(heading,123);
    vertical[0]=nan;check(!HeadYaw(vertical,&heading));
    // Timing regression: a coarse zero-duration frame freezes an active follow;
    // real elapsed time advances it. Preserve the policy, fix the adapter clock.
    for(unsigned rate : {72u,90u,120u,144u}) {
        SmoothOrientation timed,coarse;
        check(timed.Update(0,head,1,true,0,start,stop,6));
        check(coarse.Update(0,head,1,true,0,start,stop,6));
        check(coarse.Update(1,head,1,true,0,start,stop,6));near(yaw(coarse.Snapshot()),0);
        check(timed.Update(1,head,1,true,1.f/rate,start,stop,6));
        check(yaw(timed.Snapshot())>0);
        near(yaw(timed.Snapshot()),1.f-std::exp(-6.f/rate));
    }
    // Actual rendering/acquisition adapter math. All equipment shares axes;
    // head-space round trip and controller acquisition preserve the same item.
    using namespace NativeVisualReplay;
    for(int angle=-180;angle<=180;angle+=5) {
        check(body.Update(float(angle)*Pi/180,head,20,true,0));
        const auto f=body.Snapshot();
        const float h[12]={.8f,0,-.6f,head.x,0,1,0,head.y,.6f,0,.8f,head.z};
        const float controller[12]={1,0,0,hand.x,0,1,0,hand.y,0,0,1,hand.z};
        float first[12]={};
        for(Point anchor : {Point{.05f,-.58f,.18f},Point{-.3f,-.7f,0},Point{.1f,-.2f,-.1f}}) {
            float item[12],converted[12],recovered[12],held[12];
            check(f.ItemTransform(anchor,item));
            same(f.ToLocal({item[3],item[7],item[11]}),anchor);
            if(first[0]!=0||first[8]!=0)for(unsigned r=0;r<3;++r)
                for(unsigned c=0;c<3;++c)near(item[r*4+c],first[r*4+c]);
            for(unsigned i=0;i<12;++i)first[i]=item[i];
            for(float scale : {1.f,2.f}) {
                check(TrackingItemToHead(h,item,scale,converted));
                converted[3]/=scale;converted[7]/=scale;converted[11]/=scale;
                for(unsigned c=0;c<4;++c)converted[8+c]=-converted[8+c];
                MountMultiply(h,converted,recovered);
                for(unsigned i=0;i<12;++i)near(recovered[i],item[i]);
            }
            ControllerAttachment attachment;
            check(attachment.Begin(controller,item,20));
            check(attachment.Pose(controller,20,held));
            for(unsigned i=0;i<12;++i)near(held[i],item[i]);
        }
    }
    std::printf("%u equipment body/ownership checks passed\n",checks);
}
