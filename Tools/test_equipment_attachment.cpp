#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentAttachment.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayoutFile.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandArmRetarget.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace EquipmentAttachment;
using NativeVisualReplay::MountMultiply;
using NativeVisualReplay::MountInverse;
static unsigned checks=0;
static void Check(bool v){++checks;if(!v){std::fprintf(stderr,"equipment attachment check %u failed\n",checks);std::exit(1);}}
static void Near(const float* a,const float* b){for(unsigned i=0;i<12;++i)Check(std::fabs(a[i]-b[i])<.00003f);}
static HandFingerPose::Affine Rotate(float y,float x,float z){
    const float p[3]={x,-.3f,z};return HandFingerPose::Transform({0,std::sin(y*.5f),0,std::cos(y*.5f)},p);
}
static Context MakeContext(float angle=0,double stretch=1){
    Context c;c.body={{.1f,1.6f,-.2f},std::cos(angle),std::sin(angle),11,true};c.frame=100;c.recenter=3;c.generation=9;
    c.tracked[0]=c.tracked[1]=true;c.devices[0]=5;c.devices[1]=8;
    for(unsigned side=0;side<2;++side){auto& a=c.arms[side];a.valid=true;a.pose.frame=c.frame;a.pose.recenter=c.recenter;
        a.pose.epoch=c.body.epoch;a.pose.reference=71+side;a.pose.generation=c.generation;
        const auto head=Rotate(.27f,.3f,-.1f),correction=Rotate(-.2f,.01f,.02f);
        std::memcpy(a.head,head.m,48);std::memcpy(a.correction,correction.m,48);a.eye[0]=-.031f;a.eye[1]=.004f;a.eye[2]=.008f;a.units=1;
        for(unsigned seg=0;seg<2;++seg){auto& s=a.pose.segments[seg];s.rigid=Rotate(angle+(side?-.31f:.24f),side?.35f:-.35f,.2f+seg*.25f);
            Check(HandArmRetarget::StretchAtPivot(s.rigid,{0,0,1},stretch,s.deformed));
            for(unsigned r=0;r<3;++r){s.start[r]=s.rigid.m[r*4+3];s.end[r]=s.start[r]+.25f*s.rigid.m[r*4+2];}
        }
    }
    return c;
}
static HandFingerPose::Affine RootFor(unsigned target,const Context& c,unsigned segment){
    HandFingerPose::Affine result;
    if(target==Body){float body[12];Check(c.body.ItemTransform({},body));const auto local=Rotate(.4f,.06f,.04f);MountMultiply(body,local.m,result.m);}
    else{const auto& a=c.arms[target-1];ArmEquipment::Placement p;p.segment=segment;p.local=Rotate(.37f,.025f,.04f);p.local.m[7]=.03f;
        HandFingerPose::Affine native;Check(ArmEquipment::Pose(a.pose,p,native));Check(ArmEquipmentSpace::ToTracking(native.m,a.head,a.correction,a.eye,a.units,result.m));}
    return result;
}
int main(){
    // Every item, source/destination, controller and arm segment. Moving the
    // receiving arm during the drag must not pull the carried item off its hand.
    for(unsigned id=0;id<Count;++id)for(unsigned source=0;source<TargetCount;++source)
      for(unsigned target=0;target<TargetCount;++target)for(unsigned hand=0;hand<2;++hand)for(unsigned seg=0;seg<2;++seg){
        auto c=MakeContext();Layout saved,preview;saved.targets[id]=source;saved.arms[id].segment=seg;
        saved.arms[id].local=Rotate(-.3f,.02f,.05f);saved.arms[id].local.m[7]=.02f;
        float initial[12];Check(Pose(saved,id,c,Anchor(id),true,initial,true));
        EquipmentAttachment::Drag drag;bool grips[2]={},tracked[2]={true,true};int hits[2]={int(id),int(id)};
        HandFingerPose::Affine controllers[2]={Rotate(.12f,-.2f,-.4f),Rotate(-.17f,.2f,-.5f)};
        const float* pointers[2]={controllers[0].m,controllers[1].m};
        Check(drag.Update(grips,tracked,hits,true,c,pointers,int(target),saved,preview)==Event::None);
        grips[hand]=true;Check(drag.Update(grips,tracked,hits,true,c,pointers,int(target),saved,preview)==Event::Acquired);Check(drag.Owner()==int(hand));
        auto moved=MakeContext(.53f,1.35);moved.frame=101;for(auto& a:moved.arms)a.pose.frame=moved.frame;
        const auto desired=RootFor(target,moved,seg);float inverse[12],delta[12],next[12];Check(MountInverse(initial,inverse));MountMultiply(desired.m,inverse,delta);MountMultiply(delta,controllers[hand].m,next);std::memcpy(controllers[hand].m,next,48);
        grips[hand]=false;grips[1-hand]=true;
        Check(drag.Update(grips,tracked,hits,true,moved,pointers,int(target),saved,preview)==Event::None);
        float carried[12];Check(drag.Carried(id,carried));Near(carried,desired.m);Check(drag.Owner()==int(hand));
        grips[hand]=true;Check(drag.Update(grips,tracked,hits,true,moved,pointers,int(target),saved,preview)==Event::Placed);
        Check(drag.Owner()==-1&&preview.targets[id]==target);
        float placed[12];Check(Pose(preview,id,moved,Anchor(id),true,placed,true));Near(placed,desired.m);
        for(unsigned other=0;other<Count;++other)if(other!=id){Check(preview.targets[other]==saved.targets[other]);Near(preview.mounts[other],saved.mounts[other]);Near(preview.arms[other].local.m,saved.arms[other].local.m);}
        // Original grouped-item offsets are rigid local offsets, not stretch.
        const auto anchor=Anchor(id);const EquipmentBody::Point child={anchor.x+.02f,anchor.y-.01f,anchor.z+.03f};float pose[12];Check(Pose(preview,id,moved,child,true,pose,true));
        const float offset[12]={1,0,0,.02f,0,1,0,-.01f,0,0,1,.03f};float expected[12];MountMultiply(placed,offset,expected);Near(pose,expected);
    }
    // Cancellation and ownership: scene, device, tracking, skeleton generation,
    // reference or menu changes cannot save an interrupted arm/body transfer.
    for(unsigned reason=0;reason<9;++reason){auto c=MakeContext();Layout saved,preview;saved.targets[Filter]=LeftArm;
        EquipmentAttachment::Drag drag;bool grips[2]={},tracked[2]={true,true};int hits[2]={-1,Filter};auto controller=Rotate(.2f,.1f,-.2f);const float* pointers[2]={controller.m,controller.m};
        drag.Update(grips,tracked,hits,true,c,pointers,RightArm,saved,preview);grips[1]=true;
        Check(drag.Update(grips,tracked,hits,true,c,pointers,RightArm,saved,preview)==Event::Acquired);
        if(reason==0)++c.body.epoch;if(reason==1)++c.recenter;if(reason==2)++c.devices[1];if(reason==3)tracked[1]=false;
        if(reason==4)++c.generation;if(reason==5)++c.arms[0].pose.reference;if(reason==6)++c.arms[1].pose.reference;if(reason==7)c.tracked[0]=false;
        Check(drag.Update(grips,tracked,hits,reason!=8,c,pointers,RightArm,saved,preview)==Event::Cancelled);
        Check(drag.Owner()==-1&&preview.targets[Filter]==saved.targets[Filter]);Near(preview.arms[Filter].local.m,saved.arms[Filter].local.m);
    }
    auto c=MakeContext();Check(Ready(c,LeftArm,true));--c.arms[0].pose.frame;Check(!Ready(c,LeftArm,true)&&Ready(c,LeftArm,false));--c.arms[0].pose.frame;Check(!Ready(c,LeftArm,false));
    // Version 3 persists both parent identity and precise poses for every item.
    Layout fileLayout;for(unsigned i=0;i<Count;++i){fileLayout.targets[i]=i%3;fileLayout.arms[i].segment=i%2;fileLayout.arms[i].local=Rotate(i*.11f,i*.01f,i*.02f);}
    FILE* f=nullptr;Check(!tmpfile_s(&f));Check(Write(f,fileLayout));rewind(f);Layout restored;unsigned version=0;Check(Read(f,restored,&version)&&version==4);fclose(f);
    for(unsigned i=0;i<Count;++i){Check(restored.targets[i]==fileLayout.targets[i]);Check(restored.arms[i].segment==fileLayout.arms[i].segment);Near(restored.mounts[i],fileLayout.mounts[i]);Near(restored.arms[i].local.m,fileLayout.arms[i].local.m);}
    for(unsigned reason=0;reason<4;++reason){auto bad=fileLayout;
        if(reason==0)bad.targets[0]=3;if(reason==1)bad.arms[0].segment=2;if(reason==2)bad.arms[0].local.m[0]=2;if(reason==3)bad.mounts[0][3]=std::numeric_limits<float>::quiet_NaN();
        Check(!Valid(bad));Check(!tmpfile_s(&f));Check(!Write(f,bad));fclose(f);
    }
    Check(!tmpfile_s(&f));Check(Write(f,fileLayout));fputs("JUNK",f);rewind(f);restored=Layout{};Check(!Read(f,restored));Check(restored.targets[Knife]==LeftArm);fclose(f);
    std::printf("Equipment attachment: %u checks passed\n",checks);
}
