#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "../ThirdParty/3Dmigoto/DirectX11/MeleeKnifeInteraction.h"
#include "../ThirdParty/3Dmigoto/DirectX11/MeleeKnifeContact.h"
#include "../ThirdParty/3Dmigoto/DirectX11/PhysicalThrowableSpace.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayoutFile.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabSettingsFile.h"
using namespace MeleeKnife;
static unsigned checks=0;
static void Check(bool b){++checks;assert(b);}
static Sample Pose(unsigned frame,unsigned time,float x,float head=0){Sample s;s.frame=frame;s.time=time;(void)head;
    for(unsigned i=0;i<Samples;++i){s.blade[i].v[0]=x;s.blade[i].v[2]=float(i)*.05f;}return s;}
int main(){
    for(int hand:{0,1}){
        GripFlip flip;Check(!flip.Update(-1,true,0));
        Check(!flip.Update(hand,true,1));Check(!flip.Reverse()); // RT held on pickup.
        Check(!flip.Update(hand,true,0));Check(flip.Update(hand,true,.8f));Check(flip.Reverse());
        for(unsigned i=0;i<200;++i)Check(!flip.Update(hand,true,i%2?.8f:.4f));
        Check(flip.Reverse()&&flip.ConsumesTrigger());
        Check(!flip.Update(hand,true,.2f));Check(flip.Update(hand,true,1));Check(!flip.Reverse());
        Check(!flip.Update(hand,false,0));Check(!flip.Update(hand,true,1)); // Lost input is not a release.
        Check(!flip.Update(hand,true,NAN));Check(!flip.Update(hand,true,1));
        Check(!flip.Update(hand,true,0));Check(flip.Update(hand,true,1));Check(flip.Reverse());
        Check(!flip.Update(-1,true,1));Check(!flip.Reverse()&&flip.ConsumesTrigger());
        Check(!flip.Update(-1,true,0));Check(!flip.ConsumesTrigger());
        Check(!flip.Update(1-hand,true,0));Check(!flip.Reverse());
    }
    for(unsigned hand=0;hand<2;++hand){Holding h;Identity id;id.player=1;id.epoch=7;id.generation=9;id.devices[0]=1;id.devices[1]=2;
        bool grip[2]={},usable[2]={true,true},contact[2]={true,true};
        h.Update(true,id,grip,usable,contact);Check(h.Owner()==-1);
        grip[hand]=true;h.Update(true,id,grip,usable,contact);Check(h.Owner()==int(hand));
        grip[1-hand]=true;h.Update(true,id,grip,usable,contact);Check(h.Owner()==int(hand));
        h.Update(false,id,grip,usable,contact);Check(h.Owner()==-1);
        h.Update(true,id,grip,usable,contact);Check(h.Owner()==-1); // Held grip cannot reacquire.
        grip[0]=grip[1]=false;h.Update(true,id,grip,usable,contact);
        grip[hand]=true;h.Update(true,id,grip,usable,contact);Check(h.Owner()==int(hand));
        ++id.recenter;h.Update(true,id,grip,usable,contact);Check(h.Owner()==-1);
    }
    for(unsigned hz:{60u,72u,90u,120u,144u})for(float speed:{0.f,.001f,.01f,.05f,.25f,.74f,.75f,1.f,6.f}){
        Contact contact;ContactRays rays;unsigned beamFrames=0,travelFrames=0;
        for(unsigned i=0;i<hz*3;++i){const float t=float(i)/float(hz);
            const auto sample=Pose(i,1000+unsigned(std::lround(t*1000)),t*speed);
            Check(contact.Update(sample,rays));Check(rays.count>=1&&rays.count<=Samples+1);++beamFrames;
            Check(rays.rays[0].length>.19999f&&rays.rays[0].length<.20001f);
            for(unsigned r=0;r<3;++r)Check(rays.rays[0].origin.v[r]==sample.blade[0].v[r]);
            if(rays.count>1)++travelFrames;
            Check(!contact.Update(sample,rays));Check(rays.count==0); // Shared completed frame, both eyes.
        }
        Check(beamFrames==hz*3);if(speed==0)Check(travelFrames==0);else if(speed>=.05f)Check(travelFrames==hz*3-1);
        // No elapsed attack window: stationary contact continues after seconds.
        Check(contact.Update(Pose(hz*3,50000,0),rays));Check(rays.count==1);
        contact.Reset();Check(contact.Update(Pose(hz*3+1,50010,0),rays));Check(rays.count==1);
        auto invalid=Pose(hz*3+2,50020,0);invalid.blade[0].v[1]=NAN;
        Check(!contact.Update(invalid,rays));Check(contact.Update(Pose(hz*3+3,50030,0),rays));Check(rays.count==1);
    }
    Contact moved;ContactRays rays;
    Check(moved.Update(Pose(0,1000,0),rays));Check(moved.Update(Pose(1,1010,10),rays));Check(rays.count==1); // No teleport travel.
    Contacts contacts;
    auto begin=[&](unsigned long long serial,unsigned rays){contacts.Begin(serial,rays,{serial,{{1,0,0}},true});};
    auto complete=[&](unsigned long long serial,unsigned rays=Samples+1){for(unsigned i=0;i<rays;++i)contacts.Complete(serial,i);};
    begin(1,Samples+1);Check(contacts.Touch(100,1));Check(!contacts.Touch(100,1));complete(1);
    begin(2,Samples+1);Check(!contacts.Touch(100,2));Check(contacts.Touch(200,2));complete(2);
    // A skipped callback/frame is not a completed clear blade query set.
    begin(3,Samples+1);contacts.Complete(3,0);
    begin(4,Samples+1);Check(!contacts.Touch(100,4));complete(4);
    begin(5,Samples+1);complete(5); // One complete miss, e.g. animation jitter.
    begin(6,Samples+1);Check(!contacts.Touch(100,6));complete(6);
    // Full-blade withdrawal: every blade and travel ray must finish.
    begin(7,Samples+1);complete(7);
    begin(8,Samples+1);for(unsigned i=0;i<Samples;++i)contacts.Complete(8,i);
    Check(!contacts.Touch(100,6));contacts.Complete(8,Samples);
    begin(9,Samples+1);Check(contacts.Touch(100,9));Check(!contacts.Touch(100,9));complete(9);
    // Late callbacks cannot create another impact after a confirmed withdrawal.
    Check(!contacts.Touch(100,7));Check(!contacts.Touch(100,8));
    begin(10,Samples+1);complete(10);
    begin(11,Samples+1);contacts.Cancel(11);complete(11);
    begin(12,Samples+1);complete(12);
    begin(13,Samples+1);Check(!contacts.Touch(100,13));complete(13);
    // A different enemy/scenery contact does not consume this one's eligibility.
    begin(14,1);Check(contacts.Touch(300,14));Check(contacts.Touch(1,14));complete(14,1);
    begin(15,1);Check(!contacts.Touch(300,15));complete(15,1);
    begin(16,1);Check(contacts.Touch(100,16));complete(16,1);
    Check(!contacts.Touch(0,17));Check(!contacts.Touch(100,0));
    // Newer contact observed before an older query finishes stays latched.
    contacts.Reset();begin(1,2);Check(contacts.Touch(100,1));complete(1,2);
    begin(2,2);begin(3,2);Check(!contacts.Touch(100,3));complete(2,2);complete(3,2);
    begin(4,2);Check(!contacts.Touch(100,4));complete(4,2);
    // Saturation must not evict a target that remains in contact.
    contacts.Reset();begin(1,1);
    for(unsigned i=0;i<32;++i)Check(contacts.Touch(1000+i,1));
    Check(!contacts.Touch(2000,1));Check(!contacts.Touch(1000,2));complete(1,1);
    contacts.Reset();begin(1,1);Check(contacts.Touch(100,1));
    // Sustained contact at every supported refresh rate, including intermittent
    // missing hits, yields one impact; an independent withdrawal permits two.
    for(unsigned hz:{60u,72u,90u,120u,144u}){
        contacts.Reset();unsigned hits=0;unsigned long long serial=0;
        for(unsigned i=0;i<hz*3;++i){begin(++serial,Samples+1);if(i%11!=5)hits+=contacts.Touch(100,serial);complete(serial);}
        Check(hits==1);
        for(unsigned i=0;i<2;++i){begin(++serial,Samples+1);complete(serial);}
        begin(++serial,Samples+1);Check(contacts.Touch(100,serial));complete(serial);
    }
    // Minor physical movement qualifies independently of speed and refresh rate.
    for(unsigned hz:{60u,72u,90u,120u,144u})for(float speed:{.001f,.01f,.05f,1.f,6.f}){
        Gesture gesture;Attack attack;unsigned qualified=0;
        const unsigned frames=unsigned(std::ceil(.03f/speed*hz));
        for(unsigned i=0;i<=frames;++i){Point h{{speed*float(i)/hz,0,0}};
            attack=gesture.Update(h,h,1000+unsigned(std::lround(1000.f*i/hz)),i);
            qualified+=attack.eligible;
            if(h.v[0]<.00999f)Check(!attack.eligible);
        }
        Check(qualified>0);Check(attack.swing==1);
        const Point held{{speed*float(frames)/hz,0,0}};
        attack=gesture.Update(held,held,1000+unsigned(std::lround(1000.f*(frames+1)/hz)),frames+1);
        Check(!attack.eligible);
    }
    {
        Gesture gesture;Attack a;
        for(unsigned i=0;i<1000;++i){Point jitter{{.0005f*std::sin(i*.3f),0,0}};
            a=gesture.Update(jitter,jitter,1000+i*10,i);Check(!a.eligible);}
        gesture.Reset();
        for(unsigned i=0;i<100;++i){Point absolute{{i*.001f,0,0}},relative{};
            a=gesture.Update(absolute,relative,20000+i*10,i);Check(!a.eligible);} // Walking only.
        gesture.Reset();Point p{};gesture.Update(p,p,30000,0);p.v[0]=.5f;
        Check(!gesture.Update(p,p,31000,100).eligible); // Tracking gap/teleport.
    }
    // One stab, missed interior samples, withdrawal, then a new stab. The return
    // direction cannot cause damage even if the interior briefly reported clear.
    contacts.Reset();
    auto intent=[&](unsigned long long serial,unsigned long long swing,float direction,bool eligible=true){
        contacts.Begin(serial,1,{swing,{{direction,0,0}},eligible});};
    intent(1,1,1);Check(contacts.Touch(100,1));complete(1,1);
    intent(2,1,1,false);complete(2,1);intent(3,1,1,false);complete(3,1);
    intent(4,2,-1);Check(!contacts.Touch(100,4));complete(4,1); // Pulling out.
    intent(5,2,-1);Check(!contacts.Touch(100,5));complete(5,1);
    intent(6,2,-1);complete(6,1);intent(7,2,-1);complete(7,1);
    intent(8,2,-1);Check(!contacts.Touch(100,8));complete(8,1); // Same return gesture.
    intent(9,2,-1);complete(9,1);intent(10,2,-1);complete(10,1);
    intent(11,3,1);Check(contacts.Touch(100,11));complete(11,1); // New stab.
    // Stationary contact cannot damage before a small arm gesture qualifies.
    contacts.Reset();intent(1,0,0,false);Check(!contacts.Touch(100,1));complete(1,1);
    intent(2,1,1);Check(contacts.Touch(100,2));complete(2,1);
    // Version-3 files must retain all nine accepted body/arm poses; only the
    // newly introduced melee knife receives a default. Save is version 4.
    EquipmentLayout::Layout layout,restored;FILE* f=nullptr;Check(!tmpfile_s(&f));fputs("METRO_BODY_LAYOUT 3\n",f);
    for(unsigned i=0;i<EquipmentLayout::ThrowableLayoutCount;++i){layout.targets[i]=i%3;
        layout.mounts[i][3]+=.01f;layout.arms[i].local.m[3]+=.02f;
        fprintf(f,"%u",i);for(float v:layout.mounts[i])fprintf(f," %.9g",double(v));
        fprintf(f," %u %u",layout.targets[i],layout.arms[i].segment);for(float v:layout.arms[i].local.m)fprintf(f," %.9g",double(v));fputs("\n",f);}
    rewind(f);unsigned version=0;Check(EquipmentLayout::Read(f,restored,&version)&&version==3);fclose(f);
    for(unsigned i=0;i<EquipmentLayout::Count;++i){Check(!memcmp(layout.mounts[i],restored.mounts[i],48));
        Check(layout.targets[i]==restored.targets[i]);Check(!memcmp(layout.arms[i].local.m,restored.arms[i].local.m,48));}
    Check(!tmpfile_s(&f));Check(EquipmentLayout::Write(f,restored));rewind(f);Check(EquipmentLayout::Read(f,restored,&version)&&version==5);fclose(f);
    Check(!tmpfile_s(&f));fputs("METRO_GRAB_SIZES 2\n",f);
    for(unsigned i=0;i<EquipmentLayout::ThrowableLayoutCount;++i)fprintf(f,"%u .5 .75 1.25\n",i);
    rewind(f);EquipmentGrab::Settings sizes;Check(EquipmentGrab::ReadSettings(f,sizes));fclose(f);
    for(unsigned i=0;i<EquipmentLayout::ThrowableLayoutCount;++i)Check(sizes.scale[i][0]==.5f);
    for(float v:sizes.scale[EquipmentLayout::MeleeKnife])Check(v==1);
    const auto b=EquipmentGrab::Base(EquipmentLayout::MeleeKnife,1);
    // Asset registration must keep the accepted palm and saved holder contact
    // in place when switching from the simple world knife to the trench knife.
    const float wood[3]={206.5f*MeleeKnifeGeometry::Unit,-.5f*MeleeKnifeGeometry::Unit,5.5f*MeleeKnifeGeometry::Unit};
    const float accepted[3]={-.5f*MeleeKnifeGeometry::Unit,-9.5f*MeleeKnifeGeometry::Unit,-173.5f*MeleeKnifeGeometry::Unit};
    auto point=[](const float* m,const float* p,unsigned r){float v=m[r*4+3];for(unsigned c=0;c<3;++c)v+=m[r*4+c]*p[c];return v;};
    for(unsigned hand=0;hand<2;++hand){float grip[12];MeleeKnifeGeometry::ReferenceFromItem(hand,grip);
        for(unsigned r=0;r<3;++r)Check(std::abs(point(grip,wood,r)-point(BodyThrowableHeldGeometry::ReferenceFromItem(hand,0),accepted,r))<1e-7f);}
    for(unsigned hand=0;hand<2;++hand){
        float normal[12],reverse[12];MeleeKnifeGeometry::ReferenceFromItem(hand,normal);
        MeleeKnifeGeometry::ReferenceFromItem(hand,reverse,true);
        Check(PhysicalThrowables::RigidAffine(normal)&&PhysicalThrowables::RigidAffine(reverse));
        for(unsigned r=0;r<3;++r){
            Check(std::abs(point(normal,wood,r)-point(reverse,wood,r))<1e-7f);
            Check(std::abs(normal[r*4]+reverse[r*4])<1e-7f); // Blade's long axis reverses.
            Check(std::abs(normal[r*4+2]-reverse[r*4+2])<1e-7f); // Guard stays finger-side.
        }
        // The flip must not create a swept hit spanning both blade ends.
        Contact contact;ContactRays flipRays;Sample sample;sample.frame=10;sample.time=1000;
        float base[3],tip[3];MeleeKnifeGeometry::BladePoints(base,tip);
        for(unsigned i=0;i<Samples;++i)for(unsigned r=0;r<3;++r){float p[3];
            for(unsigned c=0;c<3;++c)p[c]=base[c]+(tip[c]-base[c])*float(i)/(Samples-1);
            sample.blade[i].v[r]=point(normal,p,r);}
        Check(contact.Update(sample,flipRays));contact.Reset();++sample.frame;sample.time+=11;
        for(unsigned i=0;i<Samples;++i)for(unsigned r=0;r<3;++r){float p[3];
            for(unsigned c=0;c<3;++c)p[c]=base[c]+(tip[c]-base[c])*float(i)/(Samples-1);
            sample.blade[i].v[r]=point(reverse,p,r);}
        Check(contact.Update(sample,flipRays)&&flipRays.count==1);
    }
    float mount[12];MeleeKnifeGeometry::MeshToMount(mount);
    const float stored[3]={0,299.5f*MeleeKnifeGeometry::Unit,4.5f*MeleeKnifeGeometry::Unit};
    for(unsigned r=0;r<3;++r){Check(std::abs(point(mount,wood,r)-stored[r])<1e-7f);
        Check(std::abs((b.low[r]+b.high[r])*.5f-stored[r])<1e-7f);}
    const float woodLow[3]={58*MeleeKnifeGeometry::Unit,-26*MeleeKnifeGeometry::Unit,-42*MeleeKnifeGeometry::Unit};
    const float woodHigh[3]={355*MeleeKnifeGeometry::Unit,25*MeleeKnifeGeometry::Unit,53*MeleeKnifeGeometry::Unit};
    for(unsigned corner=0;corner<8;++corner){float p[3];for(unsigned r=0;r<3;++r)p[r]=(corner&(1u<<r))?woodHigh[r]:woodLow[r];
        for(unsigned r=0;r<3;++r){const float q=point(mount,p,r);Check(q>=b.low[r]-1e-7f&&q<=b.high[r]+1e-7f);}}
    float centre[12]={1,0,0,(b.low[0]+b.high[0])*.5f,0,1,0,(b.low[1]+b.high[1])*.5f,0,0,1,(b.low[2]+b.high[2])*.5f};
    Check(EquipmentGrab::Hit(EquipmentLayout::MeleeKnife,centre,{.01f,.01f,.01f},1,sizes));
    centre[7]=-.1f;Check(!EquipmentGrab::Hit(EquipmentLayout::MeleeKnife,centre,{.01f,.01f,.01f},1,sizes));
    std::printf("Melee knife: %u checks passed\n",checks);
}
