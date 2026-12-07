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
    // The moving lever selects separately from the carry loop. The same
    // palette point stays under the palm after an animated pump stroke.
    using namespace ChargerHandleGrab;
    const float leverContact[12] = {
        1,0,0,(PumpMountLow.x+PumpMountHigh.x)*.5f,
        0,1,0,(PumpMountLow.y+PumpMountHigh.y)*.5f,
        0,0,1,(PumpMountLow.z+PumpMountHigh.z)*.5f};
    check(Intersects(leverContact,half,PumpMountLow,PumpMountHigh));
    check(!Intersects(leverContact,half));
    float palette[160]{};
    const float palm[12]={1,0,0,.24f,0,1,0,-.18f,0,0,1,.41f};
    float parent[12]={0,0,-1,0,-1,0,0,0,0,1,0,0};
    for(float angle : {0.f,.2f,.45f}) {
        const float bone[12]={
            std::cos(angle),0,std::sin(angle),.01f,
            0,1,0,0,-std::sin(angle),0,std::cos(angle),0};
        std::memcpy(palette+PumpBone,bone,sizeof(bone));
        const Point pump=PumpPoint(palette);
        PlacePumpAtPalm(parent,pump,palm);
        check(std::abs(parent[3]-pump.z-palm[3])<1.e-6f);
        check(std::abs(parent[7]-pump.x-palm[7])<1.e-6f);
        check(std::abs(parent[11]+pump.y-palm[11])<1.e-6f);
    }
    const float captureFromRoot[12] = {0,0,-1,.07f,0,1,0,-.02f,1,0,0,.14f};

    for (float winding : {-1.f,1.f}) {
        const float submittedGrip[12] = {0,1,0,.24f,1,0,0,-.18f,0,0,-winding,.41f};
        float submittedFromCapture[12], submittedFromRoot[12], fittedGrip[12];
        check(FitPumpGrip(captureFromRoot,submittedGrip,submittedFromCapture));
        MountMultiply(submittedFromCapture,captureFromRoot,submittedFromRoot);
        check(!ReversesWinding(submittedFromRoot));
        const float fixedGrip[12] = {.05303767f,.38527716f,.92127548f,.11458399f,
            winding*.95327839f,winding*.25522665f,-winding*.16161579f,-.00348123f,
            -.29740093f,.88680374f,-.35373976f,-.03670578f};
        MountMultiply(submittedFromRoot,fixedGrip,fittedGrip);
        // On the mesh, +Z runs from the lever ends toward the housing.
        // In either hand its direction must agree with the thumb side of the palm.
        float housingTowardThumb = 0.f;
        for (unsigned r=0;r<3;++r)
            housingTowardThumb += submittedFromRoot[r*4+2]*submittedGrip[r*4+1];
        check(housingTowardThumb > .88f);
        for (unsigned r=0;r<3;++r) {
            const unsigned i=r*4;
            check(std::abs(fittedGrip[i]-submittedGrip[i])<1.e-6f);
            check(std::abs(fittedGrip[i+1]-submittedGrip[i+1])<1.e-6f);
            check(std::abs(fittedGrip[i+2]-submittedGrip[i+2])<1.e-6f);
            check(std::abs(fittedGrip[i+3]-submittedGrip[i+3])<1.e-6f);
        }
    }
    float restCurls[5],clenchedCurls[5];
    PumpFingerCurls(0,restCurls);PumpFingerCurls(1,clenchedCurls);
    check(restCurls[0]==clenchedCurls[0]);
    for(unsigned i=1;i<5;++i)check(clenchedCurls[i]>restCurls[i]+.5f);
    for(float fraction:{0.f,.5f,1.f}){
        const float sine=fraction*.45702223f,cosine=std::sqrt(1.f-sine*sine);
        const float lever[12]={cosine,0,-sine,0,0,1,0,0,sine,0,cosine,0};
        const float world[12]={0,-2,0,4,0,0,2,-3,-2,0,0,1};
        std::memcpy(palette+148,world,sizeof(world));
        MountMultiply(world,lever,palette+PumpBone);
        float observed=-1;check(LeverStroke(palette,observed)&&std::abs(observed-fraction)<1.e-6f);
    }
    // Replay the ownership transition: the same lever and palm must meet
    // before and after release, even after the carrying hand turns.
    for(float sign:{-1.f,1.f})for(float scale:{.9f,1.f,1.2f})for(unsigned degree=0;degree<360;degree+=15){
        const float a=degree*Pi/180.f;
        const float hand[12]={scale*std::cos(a),0,-sign*scale*std::sin(a),.2f,
            0,scale,0,-.16f,scale*std::sin(a),0,sign*scale*std::cos(a),.31f};
        float fittedParent[12],root[12],fitted[12];
        check(FitPumpGrip(captureFromRoot,hand,fittedParent));
        MountMultiply(fittedParent,captureFromRoot,root);
        check(AtPumpGrip(root,hand,false,fitted));
        for(unsigned k=0;k<12;++k)check(std::abs(fitted[k]-hand[k])<2.e-6f);
        float away[12];std::memcpy(away,hand,sizeof(away));
        for(unsigned r=0;r<3;++r)away[4*r+3]+=.08f*root[4*r];
        check(!AtPumpGrip(root,away,false,fitted));
        check(AtPumpGrip(root,away,true,fitted));
        for(unsigned r=0;r<3;++r)away[4*r+3]+=.04f*root[4*r];
        check(!AtPumpGrip(root,away,true,fitted));
        check(AtPumpGrip(root,hand,false,fitted));
    }
    float rootFromAnchor[12],captureFromAnchor[12];
    check(MountInverse(AnchorFromRoot(),rootFromAnchor));
    MountMultiply(captureFromRoot,rootFromAnchor,captureFromAnchor);
    const float initialParent[12]={0,1,0,.19f,0,0,1,.06f,1,0,0,-.15f};
    std::memcpy(parent,initialParent,sizeof(parent));
    PlaceCarryGripAtPalm(parent,captureFromAnchor,palm);
    float submittedFromAnchor[12];
    MountMultiply(parent,captureFromAnchor,submittedFromAnchor);
    for(unsigned r=0;r<3;++r){
        const unsigned i=r*4;
        for(unsigned c=0;c<3;++c)check(parent[i+c]==initialParent[i+c]);
        check(std::abs(submittedFromAnchor[i+3]+submittedFromAnchor[i+1]*CarryGripCenter.y
            -palm[i+3])<1.e-6f);
    }
    std::printf("%u measured charger handle checks passed\n",checks);
}
