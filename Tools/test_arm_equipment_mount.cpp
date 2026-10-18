#include "../ThirdParty/3Dmigoto/DirectX11/ArmEquipmentMount.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ArmEquipmentSpace.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandArmRetarget.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace ArmEquipment;
static unsigned checks=0;
static void Check(bool value){++checks;if(!value){std::fprintf(stderr,"arm attachment check %u failed\n",checks);std::exit(1);}}
static void Near(const Affine& a,const Affine& b){for(unsigned i=0;i<12;++i)Check(std::fabs(a.m[i]-b.m[i])<.000003f);}
static Affine Rotate(unsigned axis,float angle,const float p[3]){
    HandFingerPose::Quaternion q={0,0,0,std::cos(angle*.5f)};
    if(axis==0)q.x=std::sin(angle*.5f);else if(axis==1)q.y=std::sin(angle*.5f);else q.z=std::sin(angle*.5f);
    return HandFingerPose::Transform(q,p);
}
static Frame MakeFrame(unsigned axis,float angle,double stretch){
    Frame f;f.epoch=9;f.reference=3;f.generation=7;f.recenter=5;
    for(unsigned side=0;side<2;++side){
        auto& s=f.segments[side];const float p[3]={.2f+side*.11f,-.4f,.3f};
        s.rigid=Rotate(axis,angle,p);
        Check(HandArmRetarget::StretchAtPivot(s.rigid,{.3,.4,.5},stretch,s.deformed));
        for(unsigned r=0;r<3;++r){s.start[r]=p[r];s.end[r]=p[r]+s.rigid.m[r*4]*.28f;}
    }
    return f;
}
int main(){
    const float localPoint[3]={.05f,.013f,-.02f};
    const double scales[]={1.,1.02,1.1,1.35};
    for(unsigned axis=0;axis<3;++axis)for(int degrees=-360;degrees<=360;degrees+=5)
        for(double stretch:scales)for(unsigned side=0;side<2;++side){
            const auto f=MakeFrame(axis,float(degrees)*.01745329252f,stretch);
            Placement p;p.segment=side;p.local=Rotate((axis+1)%3,.37f,localPoint);
            Affine posed;Check(Pose(f,p,posed));Check(HandFingerPose::Rigid(posed));
            Placement roundTrip;Check(Relative(f,side,posed,roundTrip));Near(p.local,roundTrip.local);
            // The position is the exact point transformed by the sleeve's
            // existing stretch operator. Its rotation remains rigid at 1.35x.
            auto point=HandFingerPose::Identity();for(unsigned r=0;r<3;++r)point.m[r*4+3]=localPoint[r];
            const auto skinPoint=HandFingerPose::Multiply(f.segments[side].deformed,point);
            for(unsigned r=0;r<3;++r)Check(std::fabs(posed.m[r*4+3]-skinPoint.m[r*4+3])<.0000003f);
        }
    auto f=MakeFrame(2,.13f,1.1);Placement saved,preview;saved.local.m[11]=.05f;
    // The tracking-from-model chart includes a reflection; it is not a grip
    // orientation. Nonzero eye offsets must be removed/added exactly once.
    const float eye[3]={-.031f,.004f,.008f},headPosition[3]={.7f,1.65f,-.3f};
    const auto head=Rotate(1,.72f,headPosition),correction=Rotate(0,-.19f,localPoint);
    const float worldUnits[]={.5f,1.f,2.f};
    for(float units:worldUnits)for(int angle=-180;angle<=180;angle+=5){
        const auto submitted=Rotate(2,float(angle)*.01745329252f,localPoint);Affine tracking,restored;
        Check(ArmEquipmentSpace::ToTracking(submitted.m,head.m,correction.m,eye,units,tracking.m));
        Check(!HandFingerPose::Rigid(tracking));
        Check(ArmEquipmentSpace::ToSubmitted(tracking.m,head.m,correction.m,eye,units,restored.m));Near(submitted,restored);
    }
    Drag drag;bool grips[2]={},tracked[2]={true,true},hits[2]={false,true};
    Affine controllers[2]={HandFingerPose::Identity(),HandFingerPose::Identity()};
    const float* pointers[2]={controllers[0].m,controllers[1].m};
    Check(drag.Update(grips,tracked,hits,true,f,pointers,saved,preview)==DragEvent::None);
    grips[1]=true;Check(drag.Update(grips,tracked,hits,true,f,pointers,saved,preview)==DragEvent::Acquired);Check(drag.Owner()==1);
    grips[1]=false;controllers[1].m[3]+=.01f;
    Check(drag.Update(grips,tracked,hits,true,f,pointers,saved,preview)==DragEvent::None);
    Affine original,moved;Check(Pose(f,saved,original));Check(Pose(f,preview,moved));original.m[3]+=.01f;Near(original,moved);
    // A second hand cannot save/steal an existing drag.
    grips[0]=true;Check(drag.Update(grips,tracked,hits,true,f,pointers,saved,preview)==DragEvent::None);Check(drag.Owner()==1);
    // Moving/stretching the arm under a carried holder must not drag that
    // holder away from the picking controller. Saving uses the new arm pose.
    const auto movedArm=MakeFrame(1,-.45f,1.35);
    Check(drag.Update(grips,tracked,hits,true,movedArm,pointers,saved,preview)==DragEvent::None);
    Check(Pose(movedArm,preview,moved));Near(original,moved);
    grips[1]=true;Check(drag.Update(grips,tracked,hits,true,movedArm,pointers,saved,preview)==DragEvent::Placed);Check(drag.Owner()==-1);
    // Each continuity owner must independently cancel without a placement.
    for(unsigned reason=0;reason<6;++reason){
        grips[0]=grips[1]=false;drag.Cancel(grips);auto changed=f;
        Check(drag.Update(grips,tracked,hits,true,f,pointers,saved,preview)==DragEvent::None);
        grips[1]=true;Check(drag.Update(grips,tracked,hits,true,f,pointers,saved,preview)==DragEvent::Acquired);
        if(reason==0)++changed.epoch;if(reason==1)++changed.reference;if(reason==2)++changed.generation;
        if(reason==3)++changed.recenter;if(reason==4)tracked[1]=false;
        Check(drag.Update(grips,tracked,hits,reason!=5,changed,pointers,saved,preview)==DragEvent::Cancelled);
        Check(drag.Owner()==-1);Near(preview.local,saved.local);tracked[1]=true;
    }
    Affine unchanged=HandFingerPose::Identity(),out=unchanged;Placement invalid=saved;invalid.local.m[0]=2;
    // Either owner captures the original controller offset, rotates the holder,
    // and places it against the current arm rather than the pickup arm sample.
    for(unsigned owner=0;owner<2;++owner){
        Drag either;bool g[2]={},t[2]={true,true},h[2]={true,true};
        Affine c[2]={HandFingerPose::Identity(),HandFingerPose::Identity()};
        const float* cp[2]={c[0].m,c[1].m};Placement p=saved;
        Check(either.Update(g,t,h,true,f,cp,saved,p)==DragEvent::None);
        g[owner]=true;Check(either.Update(g,t,h,true,f,cp,saved,p)==DragEvent::Acquired);
        Check(either.Owner()==int(owner));g[owner]=false;
        c[owner]=Rotate(0,.7f,localPoint);
        const auto arm=MakeFrame(2,-.2f,1.1);
        Check(either.Update(g,t,h,true,arm,cp,saved,p)==DragEvent::None);
        Affine before,after;Check(Pose(f,saved,before));Check(Pose(arm,p,after));
        Near(HandFingerPose::Multiply(c[owner],before),after);
        g[owner]=true;Check(either.Update(g,t,h,true,arm,cp,saved,p)==DragEvent::Placed);
        Check(either.Owner()==-1);
    }
    Check(!Pose(f,invalid,out));Near(out,unchanged);
    f.segments[1].deformed.m[0]=std::numeric_limits<float>::quiet_NaN();
    Check(!Pose(f,saved,out));Near(out,unchanged);
    std::printf("Arm equipment: %u checks passed\n",checks);
}
