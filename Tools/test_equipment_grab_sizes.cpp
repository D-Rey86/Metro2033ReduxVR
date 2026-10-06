#include "../ThirdParty/3Dmigoto/DirectX11/EquipmentGrabGeometry.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static unsigned checks=0;
static void check(bool b){++checks;if(!b){printf("FAIL %u\n",checks);exit(1);}}
int main(){
    EquipmentGrab::Settings s;check(EquipmentGrab::Valid(s));
    // Preserve the original unit-scale geometry regression comparison.
    for(auto& item:s.scale)for(float& axis:item)axis=1.f;
    unsigned random=1234;
    auto value=[&](){random=random*1664525u+1013904223u;return float(random%100000)/100000.f;};
    for(unsigned k=0;k<30000;++k){
        const float a=value()*6.28f;float m[12]={cosf(a),-sinf(a),0,value()-.5f,sinf(a),cosf(a),0,value()-.5f,0,0,1,value()-.5f};
        const auto h=ChargerHandleGrab::ContactHalfSize(k%2!=0);
        check(EquipmentGrab::Hit(0,m,h,1,s)==ChargerHandleGrab::CanGrab(m,h));
        check(EquipmentGrab::Hit(3,m,h,1,s)==HealingVisual::PickupOverlap(m,h));
        const float scale=.5f+value()*1.5f;
        check(EquipmentGrab::Hit(1,m,h,scale,s)==(fabsf(m[3])<=.1012573242f+.025f&&fabsf(m[7])<=.1777954102f+.025f&&fabsf(m[11])<=.1948242188f+.025f));
        check(EquipmentGrab::Hit(2,m,h,scale,s)==(fabsf(m[3])<=.08660888671875f+.025f&&fabsf(m[7])<=.08660888671875f+.025f&&m[11]>=-(.05181884765625f+.025f)&&m[11]<=.05181884765625f+.025f+.05f*scale));
        check(EquipmentGrab::Hit(4,m,h,scale,s)==(fabsf(m[3])<=44.5f*3/8192+.025f&&fabsf(m[7])<=233.f*3/8192+.025f&&m[11]>=-(60.f*3/8192+.025f)&&m[11]<=60.f*3/8192+.075f));
    }
    for(unsigned id=0;id<5;++id)for(unsigned axis=0;axis<3;++axis){
        auto changed=s;changed.scale[id][axis]=2;
        auto base=EquipmentGrab::Bounds(id,1,s),b=EquipmentGrab::Bounds(id,1,changed);
        for(unsigned a=0;a<3;++a){check(fabsf((b.low[a]+b.high[a])-(base.low[a]+base.high[a]))<1e-6f);
            check(fabsf((b.high[a]-b.low[a])-(base.high[a]-base.low[a])*(a==axis?2:1))<1e-6f);}
        if(id==1||id==2||id==4){float m[12]={1,0,0,0,0,1,0,0,0,0,1,0};
            for(unsigned a=0;a<3;++a)m[a*4+3]=(b.low[a]+b.high[a])*.5f;
            m[axis*4+3]=b.high[axis];check(EquipmentGrab::Hit(id,m,{},1,changed));
            m[axis*4+3]+=.001f;check(!EquipmentGrab::Hit(id,m,{},1,changed));
        }
    }
    s.scale[0][0]=std::numeric_limits<float>::quiet_NaN();check(!EquipmentGrab::Valid(s));
    s=EquipmentGrab::Settings{};s.scale[4][2]=0;check(!EquipmentGrab::Valid(s));
    EquipmentGrab::Repeat r;check(r.Step(1,0)==1);check(r.Step(1,100)==0);check(r.Step(1,350)==1);check(r.Step(1,351)==0);
    check(r.Step(0,400)==0);check(r.Step(-1,401)==-1);
    printf("PASS %u checks\n",checks);
}
