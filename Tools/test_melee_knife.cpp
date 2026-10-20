#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "../ThirdParty/3Dmigoto/DirectX11/MeleeKnifeInteraction.h"
#include "../ThirdParty/3Dmigoto/DirectX11/MeleeKnifeMotion.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentLayoutFile.h"
#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabSettingsFile.h"
using namespace MeleeKnife;
static unsigned checks=0;
static void Check(bool b){++checks;assert(b);}
static Sample Pose(unsigned frame,unsigned time,float x,float head=0){Sample s;s.frame=frame;s.time=time;s.head.v[0]=head;
    for(unsigned i=0;i<Samples;++i){s.blade[i].v[0]=x;s.blade[i].v[2]=float(i)*.05f;}return s;}
int main(){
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
    for(unsigned hz:{72u,90u,120u,144u}){
        Motion m;Sweep sweep;unsigned emitted=0;std::uint64_t stroke=0;
        for(unsigned i=0;i<hz/2;++i){const float t=float(i)/float(hz);
            const bool hit=m.Update(Pose(i,1000+unsigned(std::lround(t*1000)),t),sweep);
            if(hit){Check(sweep.stroke!=0);if(!stroke)stroke=sweep.stroke;Check(stroke==sweep.stroke);++emitted;}}
        Check(emitted>hz/3); // A sustained swing, one stroke identity at every rate.
        const unsigned start=hz/2;
        for(unsigned i=start;i<start+hz/3;++i){const auto time=1000+unsigned(std::lround(double(i)*1000/hz));
            Check(!m.Update(Pose(i,time,float(hz/2-1)/float(hz)),sweep));}
        Check(m.Stroke()==0);
        const unsigned next=start+hz/3;
        for(unsigned i=next;i<next+hz/4;++i){const float dt=float(i-next)/hz;
            if(m.Update(Pose(i,1000+unsigned(std::lround(double(i)*1000/hz)),.5f-dt),sweep))Check(sweep.stroke>stroke);}
        // Walking both head and hand, or head movement alone, cannot qualify.
        for(unsigned mode=0;mode<2;++mode){Motion walk;
            for(unsigned i=0;i<hz;++i){const float p=float(i)/hz;
                Check(!walk.Update(Pose(i,1000+unsigned(std::lround(double(i)*1000/hz)),mode?0:p,p),sweep));}}
        Motion jump;Check(!jump.Update(Pose(0,1000,0),sweep));Check(!jump.Update(Pose(1,1010,10),sweep));
        Check(!jump.Update(Pose(1,1011,10),sweep));Check(!jump.Update(Pose(3,1300,11),sweep));
    }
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
    Check(!tmpfile_s(&f));Check(EquipmentLayout::Write(f,restored));rewind(f);Check(EquipmentLayout::Read(f,restored,&version)&&version==4);fclose(f);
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
