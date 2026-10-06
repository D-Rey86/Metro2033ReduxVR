#include "../ThirdParty/3Dmigoto/DirectX11/ChargerHandleGrab.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
using namespace EquipmentBody;
static unsigned checks=0;
static void check(bool ok) { ++checks;if(!ok){std::fprintf(stderr,"check %u failed\n",checks);std::exit(1);} }
static Point add(Point a,Point b) {return {a.x+b.x,a.y+b.y,a.z+b.z};}
int main() {
    const Point anchor={.05f,-.50f,.08f};
    const Point low=ChargerHandleGrab::Minimum(),high=ChargerHandleGrab::Maximum();
    const Point center={(low.x+high.x)/2,(low.y+high.y)/2,(low.z+high.z)/2};
    check(ChargerHandleGrab::Contains(add(anchor,center),anchor));
    check(ChargerHandleGrab::Contains(add(anchor,low),anchor));
    check(ChargerHandleGrab::Contains(add(anchor,high),anchor));
    // All six faces reject points 1mm outside: no extra grab width/depth.
    const Point misses[]={ {low.x-.001f,center.y,center.z},{high.x+.001f,center.y,center.z},
        {center.x,low.y-.001f,center.z},{center.x,high.y+.001f,center.z},
        {center.x,center.y,low.z-.001f},{center.x,center.y,high.z+.001f} };
    for(auto p:misses)check(!ChargerHandleGrab::Contains(add(anchor,p),anchor));
    check(!ChargerHandleGrab::Contains({.2f,-.66f,.3f},anchor)); // Old broad waist zone.
    check(!ChargerHandleGrab::Contains({-.3f,-.7f,0},anchor)); // Mask zone.
    check(!ChargerHandleGrab::Contains({0,-.2f,0},anchor)); // Filter zone.
    Orientation orientation;
    for(int angle=-180;angle<=180;++angle) {
        check(orientation.Update(float(angle)*Pi/180,{1,1.6f,-2},1,true,0));
        const auto frame=orientation.Snapshot();
        // A point carried by the shared visible item remains selectable.
        check(ChargerHandleGrab::Contains(frame.ToLocal(frame.ToTracking(add(anchor,center))),anchor));
        for(auto p:misses)check(!ChargerHandleGrab::Contains(frame.ToLocal(frame.ToTracking(add(anchor,p))),anchor));
    }
    const float nan=std::numeric_limits<float>::quiet_NaN();
    check(!ChargerHandleGrab::Contains({nan,0,0},anchor));
    check(!ChargerHandleGrab::Contains(anchor,{0,nan,0}));
    using namespace NativeVisualReplay;
    const Point half=ChargerHandleGrab::ContactHalfSize();
    const float size[3]={half.x,half.y,half.z};
    for(int yaw=0;yaw<360;yaw+=15)for(int pitch=0;pitch<360;pitch+=30)for(int roll=0;roll<360;roll+=45){
        const float y=yaw*Pi/180,p=pitch*Pi/180,r=roll*Pi/180;
        const float ry[12]={std::cos(y),0,std::sin(y),0,0,1,0,0,-std::sin(y),0,std::cos(y),0};
        const float rx[12]={1,0,0,0,0,std::cos(p),-std::sin(p),0,0,std::sin(p),std::cos(p),0};
        const float rz[12]={std::cos(r),-std::sin(r),0,0,std::sin(r),std::cos(r),0,0,0,0,1,0};
        float a[12],m[12];MountMultiply(ry,rx,a);MountMultiply(a,rz,m);
        m[3]=center.x;m[7]=center.y;m[11]=center.z;
        check(ChargerHandleGrab::Intersects(m,half));
        check(ChargerHandleGrab::CanGrab(m,half));
        // Every point across the full handle can contact the rotated hand.
        for(Point target:{low,high,Point{low.x,high.y,low.z},Point{high.x,low.y,high.z}}){
            m[3]=target.x;m[7]=target.y;m[11]=target.z;check(ChargerHandleGrab::Intersects(m,half));
            check(ChargerHandleGrab::CanGrab(m,half));
        }
        // Regression: volume overlap alone accepted a hand beside the handle.
        // Both exact ends remain eligible above, at every tested rotation.
        m[7]=center.y;m[11]=center.z;
        for(float x:{low.x-.001f,high.x+.001f}){
            m[3]=x;check(ChargerHandleGrab::Intersects(m,half));
            check(!ChargerHandleGrab::CanGrab(m,half));
        }
        // Reject a full 1mm air gap beyond each handle face after accounting
        // for the actual rotated hand radius. No angular-dependent padding.
        for(unsigned axis=0;axis<3;++axis){
            float radius=0;for(unsigned col=0;col<3;++col)radius+=std::abs(m[axis*4+col])*size[col];
            const float boundsLo[3]={low.x,low.y,low.z},boundsHi[3]={high.x,high.y,high.z};
            m[3]=center.x;m[7]=center.y;m[11]=center.z;
            m[axis*4+3]=boundsHi[axis]+radius+.001f;check(!ChargerHandleGrab::Intersects(m,half));
            check(!ChargerHandleGrab::CanGrab(m,half));
            m[axis*4+3]=boundsLo[axis]-radius-.001f;check(!ChargerHandleGrab::Intersects(m,half));
            check(!ChargerHandleGrab::CanGrab(m,half));
        }
    }
    float invalid[12]={};check(!ChargerHandleGrab::Intersects(invalid,half));
    check(!ChargerHandleGrab::CanGrab(invalid,half));
    invalid[0]=nan;check(!ChargerHandleGrab::Intersects(invalid,half));
    check(!ChargerHandleGrab::CanGrab(invalid,half));
    // Shared-space chain matches the exact rendered hand and handle. Current
    // head/controller poses move; the cached controller-local calibration does
    // not. Include the real structural eye0 convention, never a fitted offset.
    const float calibration[12]={0,0,1,.02f,0,1,0,-.1f,-1,0,0,.07f};
    const float eye[3]={-.0315f,.001f,-.002f};
    for(bool prologue:{false,true})for(unsigned n=0;n<80;++n){
        const float angle=n*.1f;
        const float controller[12]={std::cos(angle),0,std::sin(angle),.01f*n,
            0,1,0,-.2f,-std::sin(angle),0,std::cos(angle),.003f*n};
        const float handle[12]={1,0,0,.05f,0,1,0,-.5f,0,0,1,.08f};
        float actual[12],model[12],expected[12],restored[12];
        check(ChargerHandleGrab::ContactInHandle(controller,calibration,handle,eye,actual,prologue));
        MountMultiply(controller,calibration,model);for(unsigned r=0;r<3;++r)model[r*4+3]+=eye[r];
        MountMultiply(model,ChargerHandleGrab::ModelFromContactBox(prologue),expected);
        MountMultiply(handle,actual,restored);
        for(unsigned i=0;i<12;++i)check(std::abs(restored[i]-expected[i])<1e-6f);
    }
    std::printf("%u measured charger handle checks passed\n",checks);
}
