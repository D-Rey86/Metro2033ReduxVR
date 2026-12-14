#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentAttachment.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayoutFile.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HandArmRetarget.h"
#include "../ThirdParty/3Dmigoto/DirectX11/BackpackCarry.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentTransfer.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ControllerHandMount.h"
#include "../ThirdParty/3Dmigoto/DirectX11/JournalButtonPulse.h"
#include "../ThirdParty/3Dmigoto/DirectX11/JournalHandRouting.h"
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
    c.backpackAvailable=c.backpackValid=c.body.ItemTransform(BackpackCarry::Placement,c.backpack);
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
    else if(target==Backpack){const auto local=Rotate(.4f,.06f,-.24f);MountMultiply(c.backpack,local.m,result.m);}
    else{const auto& a=c.arms[target-1];ArmEquipment::Placement p;p.segment=segment;p.local=Rotate(.37f,.025f,.04f);p.local.m[7]=.03f;
        HandFingerPose::Affine native;Check(ArmEquipment::Pose(a.pose,p,native));Check(ArmEquipmentSpace::ToTracking(native.m,a.head,a.correction,a.eye,a.units,result.m));}
    return result;
}
int main(){
    // Every item, source/destination, controller and arm segment. Moving the
    // receiving arm during the drag must not pull the carried item off its hand.
    for(unsigned id=0;id<Count;++id)for(unsigned source=0;source<TargetCount;++source)
      for(unsigned target=0;target<TargetCount;++target)for(unsigned hand=0;hand<2;++hand)for(unsigned seg=0;seg<2;++seg){
        if(id==Revolver&&(source!=Body||target!=Body))continue;
        if ((source==Backpack||target==Backpack)&&!BackpackItem(id)) continue;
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
        for(unsigned other=0;other<Count;++other)if(other!=id){Check(preview.targets[other]==saved.targets[other]);Near(preview.mounts[other],saved.mounts[other]);Near(preview.arms[other].local.m,saved.arms[other].local.m);Near(preview.backpackMounts[other],saved.backpackMounts[other]);}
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
    Layout fileLayout;for(unsigned i=0;i<Revolver;++i){fileLayout.targets[i]=i%3;fileLayout.arms[i].segment=i%2;fileLayout.arms[i].local=Rotate(i*.11f,i*.01f,i*.02f);}
    FILE* f=nullptr;Check(!tmpfile_s(&f));Check(Write(f,fileLayout));rewind(f);Layout restored;unsigned version=0;Check(Read(f,restored,&version)&&version==5);fclose(f);
    for(unsigned i=0;i<Count;++i){Check(restored.targets[i]==fileLayout.targets[i]);Check(restored.arms[i].segment==fileLayout.arms[i].segment);Near(restored.mounts[i],fileLayout.mounts[i]);Near(restored.arms[i].local.m,fileLayout.arms[i].local.m);}
    for(unsigned reason=0;reason<4;++reason){auto bad=fileLayout;
        if(reason==0)bad.targets[0]=TargetCount;if(reason==1)bad.arms[0].segment=2;if(reason==2)bad.arms[0].local.m[0]=2;if(reason==3)bad.mounts[0][3]=std::numeric_limits<float>::quiet_NaN();
        Check(!Valid(bad));Check(!tmpfile_s(&f));Check(!Write(f,bad));fclose(f);
    }
    Check(!tmpfile_s(&f));Check(Write(f,fileLayout));fputs("JUNK",f);rewind(f);restored=Layout{};Check(!Read(f,restored));Check(restored.targets[Knife]==LeftArm);fclose(f);
    fileLayout.targets[Filter]=Backpack;
    const auto mount=Rotate(.2f,-.18f,-.20f);
    std::memcpy(fileLayout.backpackMounts[Filter],mount.m,48);
    Check(!tmpfile_s(&f));Check(Write(f,fileLayout));rewind(f);
    Check(Read(f,restored,&version)&&version==6);fclose(f);
    Check(restored.targets[Filter]==Backpack);
    Near(restored.backpackMounts[Filter],mount.m);
    const auto hip=Rotate(.12f,.41f,-.07f);
    std::memcpy(fileLayout.mounts[Revolver],hip.m,48);
    Check(!tmpfile_s(&f));Check(Write(f,fileLayout));rewind(f);
    Check(Read(f,restored,&version)&&version==7);fclose(f);
    Check(restored.targets[Revolver]==Body);
    Near(restored.mounts[Revolver],hip.m);
    Near(restored.backpackMounts[Filter],mount.m);
    auto packContext=MakeContext();
    float packItem[12], expected[12];
    Check(Pose(restored,Filter,packContext,Anchor(Filter),false,packItem));
    MountMultiply(packContext.backpack,mount.m,expected);
    Near(packItem,expected);
    packContext.backpackValid=false;
    Check(!Pose(restored,Filter,packContext,Anchor(Filter),true,packItem));
    packContext.backpackAvailable=false;
    Check(Pose(restored,Filter,packContext,Anchor(Filter),true,packItem));
    Check(EquipmentLayout::Pose(restored,Filter,packContext.body,Anchor(Filter),expected));
    Near(packItem,expected);

    // The dominant hand's backpack grabs leave its weapon shoulder clear.
    const WeaponHolster::Shoulder shoulder;
    for(int x=-46;x<=46;++x)for(int y=-30;y<=10;++y)for(int z=-42;z<=25;++z){
        const EquipmentBody::Point p{x*.01f,y*.01f,z*.01f};
        if(BackpackCarry::HandleReach(p,p.x>=0?1:-1,false))
            Check(!shoulder.Contains({std::fabs(p.x),p.y,p.z},shoulder.radius));
    }
    for(int side : {-1,1}) {
        const EquipmentBody::Point reachable{.347f*side,-.069f,.216f};
        Check(BackpackCarry::HandleReach(reachable,side,false));
        Check(BackpackCarry::HandleReach(reachable,side,true));
        Check(!BackpackCarry::HandleReach(reachable,-side,true));
        Check(!BackpackCarry::HandleReach({.1f*side,0,.15f},side,true));

        EquipmentBody::Frame body={{0,1.6f,0},1,0,1,true};
        const auto shoulderReach=body.ToTracking({.26f*side,-.12f,-.08f});
        Check(ManualReloadShoulder::Contains(body,shoulderReach,side==1));
        for(unsigned role=0;role<2;++role){
            BackpackCarry::Carry carry;
            auto hand=HandFingerPose::Identity();
            hand.m[3]=shoulderReach.x;hand.m[7]=shoulderReach.y;hand.m[11]=shoulderReach.z;
            BackpackCarry::Hand hands[2]={};
            hands[role]={hand.m,8,false,true,side};
            const bool canGrab=role==0&&ManualReloadShoulder::UseWaistPouch;
            Check(carry.Update(body,hands,100).entered==(canGrab?1u:0u));
            hands[role].down=true;
            const auto sample=carry.Update(body,hands,110);
            Check(sample.owner==(canGrab?0:-1)&&sample.consumed==(canGrab?1u:0u));
        }
    }
    for(unsigned h=0;h<2;++h){
        BackpackCarry::Carry carry;
        EquipmentBody::Frame body={{0,1.6f,0},1,0,1,true};
        auto hand=HandFingerPose::Identity();
        hand.m[7]=1.43f;hand.m[11]=.28f;
        BackpackCarry::Hand hands[2]={};
        hands[h]={hand.m,8,false,true,h?1:-1};
        auto sample=carry.Update(body,hands,100);
        Check(sample.visible&&sample.owner<0&&sample.entered==(1u<<h));
        const auto dock=sample.pose;
        hands[h].down=true;sample=carry.Update(body,hands,110);
        Check(sample.owner==int(h)&&sample.consumed==(1u<<h));
        hands[h].empty=false; // Existing opposite-hand body route now reports busy.
        hand=Rotate(.7f,h?.25f:-.25f,-.47f);
        hand.m[7]=1.4f;
        auto palm=Rotate(-.9f,h?.28f:-.28f,-.44f);
        palm.m[7]=1.43f;
        hands[h].palm=palm.m;
        sample=carry.Update(body,hands,190);
        Check(sample.owner==int(h));
        const auto carried=sample.pose;
        const auto handle=BackpackCarry::TopGrip;
        for (unsigned r=0;r<3;++r) {
            const auto* row=carried.m+r*4;
            Check(std::fabs(row[0]*handle.x+row[1]*handle.y+row[2]*handle.z+row[3]-palm.m[r*4+3])<.0001f);
        }
        Check(carried.m[1]==0 && carried.m[5]==1 && carried.m[9]==0);
        const float dist=std::hypot(palm.m[3],palm.m[11]);
        Check(std::fabs(carried.m[2]-palm.m[3]/dist)<.0001f);
        Check(std::fabs(carried.m[10]-palm.m[11]/dist)<.0001f);

        const auto initialPalm=palm;
        palm=Rotate(.51f,palm.m[3],palm.m[11]);
        palm.m[7]=initialPalm.m[7];
        float inverse[12],delta[12],rotated[12];
        Check(MountInverse(initialPalm.m,inverse));
        MountMultiply(palm.m,inverse,delta);
        MountMultiply(delta,carried.m,rotated);
        sample=carry.Update(body,hands,191);
        Near(sample.pose.m,rotated);
        body.rightX=0;body.rightZ=1;
        Near(carry.Update(body,hands,192).pose.m,rotated);
        body.rightX=1;body.rightZ=0;
        palm=initialPalm;
        sample=carry.Update(body,hands,193);

        const auto journal=BackpackJournal::Center;
        const float offset[12]={1,0,0,journal.x,0,1,0,journal.y,0,0,1,journal.z};
        float freeHand[12]; MountMultiply(carried.m,offset,freeHand);
        float packFromTracking[12];
        Check(MountInverse(carried.m,packFromTracking));
        Check(!BackpackJournal::OnFilterBeforePage(packFromTracking,freeHand));
        Check(!BackpackJournal::DirectFilterContact(packFromTracking,freeHand));
        const float atRim[12]={1,0,0,0,0,1,0,RadioBackpackGeometry::FilterRadius,
            0,0,1,RadioBackpackGeometry::FilterHalfDepth};
        float packFromRim[12],rimInTracking[12];
        MountMultiply(RadioBackpackGeometry::FilterPose,atRim,packFromRim);
        MountMultiply(carried.m,packFromRim,rimInTracking);
        Check(BackpackJournal::OnFilterBeforePage(packFromTracking,rimInTracking));
        Check(BackpackJournal::DirectFilterContact(packFromTracking,rimInTracking));
        hands[1-h]={freeHand,9,false,true,h?-1:1,freeHand};
        BackpackJournal::Hold book;
        Check(!book.Update(body.epoch,sample,hands,true));
        hands[1-h].down=true;
        Check(book.Update(body.epoch,sample,hands,true) && book.Owner()==int(1-h));
        hands[1-h]={};

        hands[h].down=false;sample=carry.Update(body,hands,210);
        Check(sample.owner<0);
        sample=carry.Update(body,hands,360);
        Check(h?sample.pose.m[3]>.4f:sample.pose.m[3]<-.4f);
        sample=carry.Update(body,hands,510);
        Near(sample.pose.m,dock.m);
        hands[h].empty=true;hands[h].palm=nullptr;
        hand=Rotate(0,0,.28f);
        hand.m[7]=1.43f;
        carry.Update(body,hands,520);
        hands[h].down=true;
        Check(carry.Update(body,hands,530).owner==int(h));
        ++body.epoch;
        Check(carry.Update(body,hands,540).owner<0);
        Check(carry.Update(body,hands,550).owner<0);
    }
    for(unsigned first=0;first<2;++first){
        const unsigned second=1-first;
        BackpackCarry::Carry carry;
        EquipmentBody::Frame body={{0,1.6f,0},1,0,1,true};
        auto primary=HandFingerPose::Identity();
        primary.m[7]=1.43f;primary.m[11]=.28f;
        BackpackCarry::Hand hands[2]={};
        hands[first]={primary.m,8,false,true,first?1:-1};
        carry.Update(body,hands,100);
        hands[first].down=true;
        Check(carry.Update(body,hands,110).owner==int(first));
        primary.m[11]=-.48f;
        const auto pack=carry.Update(body,hands,180).pose;
        // Pick up the lower side with either hand, away from the top handle.
        const float onSide[12]={1,0,0,first?-.27f:.27f,0,1,0,-.4f,0,0,1,-.04f};
        float contact[12]; MountMultiply(pack.m,onSide,contact);
        auto support=HandFingerPose::Identity();
        for(unsigned r=0;r<3;++r)support.m[4*r+3]=contact[4*r+3];
        hands[second]={support.m,8,false,true,second?1:-1};
        carry.Update(body,hands,185);
        hands[second].down=true;
        Check(carry.Update(body,hands,186).consumed==(1u<<first));
        hands[second]={support.m,9,false,true,second?1:-1};
        carry.Update(body,hands,190);
        hands[second].down=true;
        hands[second].deferClaim=true;
        Check(carry.Update(body,hands,199).consumed==(1u<<first));
        hands[second].deferClaim=false;
        auto both=carry.Update(body,hands,200);
        Check(both.owner==int(first)&&both.consumed==3&&both.twoHanded);
        Near(both.pose.m,pack.m);
        support.m[7]+=.16f;
        const auto tilted=carry.Update(body,hands,205);
        Check(tilted.consumed==3&&tilted.twoHanded);
        const auto center=WorldContact::Mul(WorldContact::Add(tilted.grips[0],tilted.grips[1]),.5f);
        Check(std::abs(center.y-(primary.m[7]+support.m[7])*.5f)<.0001f);
        Check(std::abs(tilted.pose.m[1]-pack.m[1])>.01f);
        hands[first].down=false;
        auto transferred=carry.Update(body,hands,210);
        Check(transferred.owner==int(second)&&transferred.consumed==(1u<<second));
        Near(transferred.pose.m,tilted.pose.m);
        support.m[11]-=.15f;
        auto moved=carry.Update(body,hands,220);
        Check(moved.owner==int(second)&&std::abs(moved.pose.m[11]-tilted.pose.m[11]+.15f)<.0001f);
        hands[second].down=false;
        Check(carry.Update(body,hands,230).owner<0);
    }
    {
        auto transform=HandFingerPose::Identity();
        RigidTwoHandCarry::GripPair pair;
        Check(pair.Begin(transform,{-.15f,0,0},{.15f,0,0}));
        pair.Update(transform,{.4f,.1f,-.2f},{-.4f,.1f,-.2f});
        const auto first=pair.Grip(transform,0),second=pair.Grip(transform,1);
        Check(std::fabs(first.x-.15f)<.00001f&&std::fabs(second.x+.15f)<.00001f);
        Check(std::fabs(first.y-.1f)<.00001f&&std::fabs(second.y-.1f)<.00001f);
        Check(!NativeVisualReplay::ReversesWinding(transform.m));
        pair.Update(transform,{0,.1f,-.2f},{0,.1f,-.2f});
        Check(NativeVisualReplay::MountFinite(transform.m,12));
        Check(std::fabs(WorldContact::Length(WorldContact::Sub(pair.Grip(transform,1),pair.Grip(transform,0)))-.3f)<.00001f);
    }
    {
        const auto context=MakeContext(.53f);
        BackpackCarry::Sample pack;
        std::memcpy(pack.pose.m,context.backpack,sizeof(pack.pose.m));
        auto hand=HandFingerPose::Identity();
        const auto center=BackpackJournal::Center;
        hand.m[3]=center.x;hand.m[7]=center.y;hand.m[11]=center.z;
        MountMultiply(pack.pose.m,hand.m,hand.m);
        for(int role=0;role<2;++role){
            BackpackJournal::Hold hold;
            BackpackCarry::Hand hands[2]={};
            hands[role]={hand.m,8,true,true,role?1:-1,hand.m};
            pack.owner=1-role;
            pack.consumed=3;
            Check(!hold.Update(1,pack,hands,true));
            hands[role].down=false;
            Check(!hold.Update(1,pack,hands,true));
            pack.consumed=1u<<(1-role);
            Check(!hold.Update(1,pack,hands,true));
            hands[role].down=true;
            Check(hold.Update(1,pack,hands,true)&&hold.Owner()==role);
            float savedBook[12],heldBook[12];
            BackpackJournal::Mount(pack.pose.m,savedBook);
            Check(hold.Pose(hand.m,1,heldBook));
            Near(heldBook,savedBook);
            auto moved=Rotate(.6f,.12f,-.18f);
            float wrist[12],expectedBook[12];
            Check(MountInverse(hand.m,wrist));
            MountMultiply(moved.m,wrist,wrist);
            MountMultiply(wrist,savedBook,expectedBook);
            Check(hold.Pose(moved.m,1,heldBook));
            Near(heldBook,expectedBook);
            Check(!hold.Pose(moved.m,2,heldBook));
            pack.owner=-1;
            Check(!hold.Update(1,pack,hands,false)&&hold.Owner()==role);
            hands[role].device=9;
            Check(!hold.Update(1,pack,hands,false)&&hold.Owner()<0);
            Check(!hold.Pose(moved.m,1,heldBook));

            JournalButtonPulse pulse;
            Check(pulse.Update(true,true,false));
            for(int frame=1;frame<JournalButtonPulse::kOpenFrames;++frame)
                Check(pulse.Update(true,true,true));
            Check(!pulse.Update(true,true,true));
            Check(!pulse.Update(false,false,true));
            Check(pulse.Update(true,true,true));
            for(int frame=1;frame<JournalButtonPulse::kCloseFrames;++frame)
                Check(pulse.Update(false,false,false));
            Check(!pulse.Update(false,false,false));
            Check(pulse.Update(true,true,false));  // Native chord is independent of the backpack.

            for(bool mirrored : {false,true}){
                const auto grip=Rotate(.7f,mirrored?-.26f:.26f,-.48f);
                float nativePalm[12],parent[12],mounted[12];
                std::memcpy(nativePalm,ControllerHandMount::BindFromGrip(false),sizeof(nativePalm));
                Check(ControllerHandMount::HeadParent(grip.m,nativePalm,1.f,1.f,parent,mirrored));
                Check(NativeVisualReplay::ReversesWinding(parent)==mirrored);
                MountMultiply(parent,nativePalm,mounted);
                Check(std::fabs(mounted[3]-grip.m[3])<.00003f&&std::fabs(mounted[7]-grip.m[7])<.00003f
                    &&std::fabs(mounted[11]+grip.m[11])<.00003f);
                float page[16]={.2f,0,0,.5f,0,.1f,0,-.2f,.007f,0,1,0,0,0,0,1};
                const float pageCenter=.2f*496.14f+.5f;
                KeepJournalPrintReadable(page,496.14f,mirrored);
                Check((page[0]<0)==mirrored&&std::fabs(page[0]*496.14f+page[3]-pageCenter)<.00003f);
            }
        }
        Check(BackpackJournal::BlocksSlot(EquipmentTransfer::Slots[1],EquipmentTransfer::Footprint[Mask]));
        Check(!BackpackJournal::BlocksSlot(EquipmentTransfer::Slots[8],EquipmentTransfer::Footprint[Mask]));
        Check(!BackpackJournal::BlocksSlot(EquipmentTransfer::Slots[11],EquipmentTransfer::Footprint[Charger]));

        auto stored=HandFingerPose::Identity();
        const auto original=stored;
        EquipmentAttachment::HangFromPack(Mask,stored.m);
        const float strap[]={1,0,0,24.f*3/8192-.00018310546875f,0,1,0,507.f*3/8192-.00787353515625f,
            0,0,1,-331.f*3/8192+.02783203125f};
        float hungStrap[12];MountMultiply(stored.m,strap,hungStrap);
        Check(std::abs(hungStrap[3])<.00001f&&std::abs(hungStrap[7])<.00001f&&std::abs(hungStrap[11])<.00001f);
        Check(stored.m[7]<-.19f);
        Check(stored.m[0]<-.95f&&stored.m[10]<-.85f);
        EquipmentAttachment::HangFromPack(Mask,stored.m,true);
        Near(stored.m,original.m);
        const auto maskSeam=EquipmentAttachment::PackSuspensionPoint(Mask,EquipmentTransfer::Slots[8]);
        const auto chargerSeam=EquipmentAttachment::PackSuspensionPoint(Charger,EquipmentTransfer::Slots[11]);
        Check(maskSeam.x==RadioBackpackGeometry::Mask.x&&chargerSeam.x==RadioBackpackGeometry::Charger.x);
        const auto previousCharger=EquipmentAttachment::PackSuspensionPoint(Charger,{.268f,-.305f,-.151f});
        Check(previousCharger.x==chargerSeam.x&&previousCharger.z==chargerSeam.z);
        stored=original;
        EquipmentAttachment::HangFromPack(Charger,stored.m);
        Check(stored.m[3]==original.m[3]&&stored.m[7]==original.m[7]&&stored.m[11]==original.m[11]);
        EquipmentAttachment::HangFromPack(Charger,stored.m,true);
        Near(stored.m,original.m);
    }
    {
        Layout radio,custom;
        custom.backpackMounts[Grenade][3]=.1f;
        custom.backpackMounts[Filter][0]=custom.backpackMounts[Filter][10]=-1;
        ApplyRadioBackpackDefaults(custom);
        Check(custom.targets[Grenade]==Body&&custom.targets[Filter]==Body&&Valid(custom));
        Check(custom.backpackMounts[Grenade][3]==RadioBackpackGeometry::Grenade.x);
        Check(custom.backpackMounts[Filter][11]==RadioBackpackGeometry::Filter.z);
        ApplyRadioBackpackDefaults(radio);
        Check(Valid(radio)&&radio.targets[Filter]==Backpack&&radio.backpackMounts[Filter][10]==-1);
        const auto context=MakeContext();
        const float formerStock[12]={0.496973991f, 0.284015775f, -0.819969416f, -0.206819087f,
            -0.481086493f, 0.876590133f, 0.0120487213f, -0.304220796f,
            0.72219944f, 0.388488233f, 0.572278738f, -.0819346756f};
        const float savedFit[12]={0.876204133f, 0.419760376f, -0.236782253f, -0.18628113f,
            -0.429922462f, 0.902814627f, 0.00957620144f, -0.340395808f,
            0.217789724f, 0.0934081003f, 0.971514463f, 0.0130661093f};
        Near(radio.mounts[Filter],savedFit);
        float chest[12];
        Check(EquipmentLayout::Pose(radio,Filter,context.body,Anchor(Filter),chest));
        const auto chestCenter=EquipmentTransfer::Translation(chest);
        for(bool left:{false,true}){
            float expectedFilter[12];std::memcpy(expectedFilter,savedFit,sizeof(expectedFilter));
            if(left)MirrorBodyMount(expectedFilter);
            for(float depth:{formerStock[11],.10f}){
                Layout oldFilter=radio;
                auto& filterMount=oldFilter.mounts[Filter];
                std::memcpy(filterMount,formerStock,sizeof(filterMount));
                if(left)MirrorBodyMount(filterMount);
                filterMount[11]=depth;
                ApplyRadioBackpackDefaults(oldFilter,left);
                Near(filterMount,expectedFilter);
                Check(oldFilter.targets[Filter]==Backpack);
            }
            Layout customFilter=radio;
            auto& filterMount=customFilter.mounts[Filter];
            std::memcpy(filterMount,formerStock,sizeof(filterMount));
            if(left)MirrorBodyMount(filterMount);
            filterMount[3]+=.01f;
            float customPose[12];std::memcpy(customPose,filterMount,sizeof(customPose));
            ApplyRadioBackpackDefaults(customFilter,left);
            Near(filterMount,customPose);
        }
        Check(EquipmentTransfer::Find(radio,Filter,context,chestCenter).target==Body);
        for(unsigned item:{Charger,Mask,Filter,Grenade,StickyGrenade,Incendiary}){
            Check(radio.targets[item]==Backpack);
            float body[12],pack[12];
            bool stock=false;
            Check(EquipmentLayout::Pose(radio,item,context.body,Anchor(item),body));
            Check(Pose(radio,item,context,Anchor(item),true,pack,true,&stock)&&stock);
            const auto local=EquipmentTransfer::Translation(radio.backpackMounts[item]);
            const auto* fitted=StockPackPose(item,local);
            Check(fitted&&ValidMount(fitted));
            float fittedTracking[12];
            MountMultiply(context.backpack,fitted,fittedTracking);
            Near(pack,fittedTracking);
            Check(EquipmentTransfer::SlotFree(radio,item,local));
            auto destination=EquipmentTransfer::Find(radio,item,context,EquipmentTransfer::Translation(body));
            Check(destination.target==Body&&EquipmentTransfer::Place(radio,item,context,destination));
            FILE* save=nullptr;Check(!tmpfile_s(&save)&&Write(save,radio));rewind(save);
            Layout reopened;Check(Read(save,reopened));fclose(save);
            ApplyRadioBackpackDefaults(reopened);
            Check(reopened.targets[item]==Body); // Keep a player's transfer through save and reload.
            const float seam[12]={1,0,0,local.x,0,1,0,local.y,0,0,1,local.z};
            float target[12];
            MountMultiply(context.backpack,seam,target);
            destination=EquipmentTransfer::Find(reopened,item,context,EquipmentTransfer::Translation(target),-1,true);
            Check(destination.target==Backpack&&destination.fittedSlot
                &&EquipmentTransfer::Place(reopened,item,context,destination));
            Near(reopened.backpackMounts[item],radio.backpackMounts[item]);
            radio=reopened;
        }
    }
    for(unsigned hand=0;hand<2;++hand)for(unsigned item=Grenade;item<=Incendiary;++item){
        const auto context=MakeContext();
        Layout saved,preview;
        ApplyRadioBackpackDefaults(saved);
        EquipmentAttachment::Drag drag;
        bool grips[2]={},tracked[2]={true,true};
        int hits[2]={int(item),int(item)};
        auto controller=Rotate(.1f,.2f,-.4f);
        const float* poses[2]={controller.m,controller.m};
        drag.Update(grips,tracked,hits,true,context,poses,RightArm,saved,preview,true);
        grips[hand]=true;
        Check(drag.Update(grips,tracked,hits,true,context,poses,RightArm,saved,preview,true)==Event::Acquired);
        float carried[12],body[12];
        Check(drag.Carried(item,carried));
        Check(EquipmentLayout::Pose(saved,item,context.body,Anchor(item),body));
        Near(carried,body);
        controller.m[3]+=.08f;
        grips[hand]=false;
        drag.Update(grips,tracked,hits,true,context,poses,RightArm,saved,preview,true);
        grips[hand]=true;
        Check(drag.Update(grips,tracked,hits,true,context,poses,RightArm,saved,preview,true)==Event::Placed);
        Check(preview.targets[item]==Backpack);
        Near(preview.backpackMounts[item],saved.backpackMounts[item]);
        Check(EquipmentLayout::Pose(preview,item,context.body,Anchor(item),carried));
        Check(std::fabs(carried[3]-body[3]-.08f)<.00003f);
    }
    for(unsigned item=0;item<AmmoPouch;++item){
        auto context=MakeContext(.41f);
        Layout layout;
        // Always start at the accepted body pose, including the arm knife's
        // saved fallback when IK is off.
        layout.targets[item]=Body;
        const auto* fixed=FittedBackpackPoint(item);
        const auto mark=fixed?*fixed:EquipmentTransfer::Slots[5];
        const float offset[12]={1,0,0,mark.x,0,1,0,mark.y,0,0,1,mark.z};
        float point[12];MountMultiply(context.backpack,offset,point);
        const auto dst=EquipmentTransfer::Find(layout,item,context,EquipmentTransfer::Translation(point));
        Check(dst.target==Backpack&&(fixed?dst.fittedSlot!=nullptr:dst.index==5));
        float preservedBody[12];
        std::memcpy(preservedBody,layout.mounts[item],48);
        Check(EquipmentTransfer::Place(layout,item,context,dst));
        Near(layout.mounts[item],preservedBody);
        float body[12];
        Check(EquipmentLayout::Pose(layout,item,context.body,Anchor(item),body));
        const auto back=EquipmentTransfer::Find(layout,item,context,EquipmentTransfer::Translation(body));
        Check(back.target==Body&&back.index==0);
        Check(Place(layout,item,Body,context,back.pose));
        Near(layout.mounts[item],preservedBody);
        context.backpackValid=false;
        Check(!EquipmentTransfer::Find(layout,item,context,EquipmentTransfer::Translation(point)));
    }
    auto transferContext=MakeContext();
    {
        Layout mask;
        mask.targets[Mask]=Body;
        float body[12];
        Check(EquipmentLayout::Pose(mask,Mask,transferContext.body,Anchor(Mask),body));
        const auto maskHip=EquipmentTransfer::Translation(body);
        auto nearPack=transferContext;
        const auto seam=RadioBackpackGeometry::Mask;
        const float besideHip[12]={1,0,0,maskHip.x+.10f-seam.x,0,1,0,maskHip.y-seam.y,0,0,1,maskHip.z-seam.z};
        std::memcpy(nearPack.backpack,besideHip,sizeof(besideHip));
        const EquipmentBody::Point handAtPack{maskHip.x+.10f,maskHip.y,maskHip.z};
        Check(EquipmentTransfer::Find(mask,Mask,nearPack,handAtPack).target==Backpack);
        Check(!EquipmentTransfer::Find(mask,Mask,nearPack,maskHip));
    }
    Layout occupied;
    occupied.targets[Mask]=Backpack;
    const auto full=EquipmentTransfer::Slots[5];
    occupied.backpackMounts[Mask][3]=full.x;
    occupied.backpackMounts[Mask][7]=full.y;
    occupied.backpackMounts[Mask][11]=full.z;
    Check(!EquipmentTransfer::SlotFree(occupied,Filter,full));
    Check(EquipmentTransfer::SlotFree(occupied,Filter,EquipmentTransfer::Slots[11]));
    Check(!EquipmentTransfer::Find(occupied,AmmoPouch,transferContext,{}));
    EquipmentTransfer::Destination target;target.target=Backpack;target.index=4;
    for(unsigned h=0;h<2;++h){
        EquipmentTransfer::Release transfer;
        bool entered=false;
        Check(!transfer.Update(Filter,h,8,1,true,target,100,entered)&&entered);
        Check(!transfer.Update(Filter,h,8,1,false,target,101,entered));
        Check(!transfer.Update(Filter,h,8,1,true,target,110,entered)&&entered);
        Check(!transfer.Update(Filter,h,8,1,true,target,145,entered)&&!entered);
        Check(transfer.Update(Filter,h,8,1,false,target,150,entered));
        Check(!transfer.Update(Filter,h,8,1,false,target,151,entered));
        transfer.Update(Filter,h,8,1,true,target,200,entered);
        Check(!transfer.Update(Filter,h,10,1,false,target,260,entered));
        transfer.Update(Filter,h,8,1,true,target,270,entered);
        Check(!transfer.Update(Filter,h,8,2,false,target,330,entered));
        transfer.Update(Filter,h,8,2,true,target,350,entered);
        Check(!transfer.Update(Filter,h,8,2,false,{},410,entered));
    }
    std::printf("Equipment attachment: %u checks passed\n",checks);
}
