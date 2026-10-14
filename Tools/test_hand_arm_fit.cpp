#include "../ThirdParty/3Dmigoto/DirectX11/HandArmFit.h"
#include <cstdlib>
#include <limits>
#include <initializer_list>
using namespace HandArmFit;
static unsigned checks=0;
static void Check(bool v) { ++checks;if(!v){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);} }
static void Near(Offset a,Offset b) { Check(std::abs(a.height-b.height)<1e-6f);Check(std::abs(a.depth-b.depth)<1e-6f); }
int main() {
    for(unsigned hand=0;hand<2;++hand)for(float yaw:{0.f,.7f,-1.3f,2.7f}) {
        EquipmentBody::Frame f={{1,1.6f,-2},std::cos(yaw),std::sin(yaw),7,true};
        EquipmentBody::Point p[2]={{.1f,1.4f,-2.3f},{1.3f,1.5f,-2.2f}};
        bool g[2]={},tracked[2]={true,true};Offset saved={-.02f,.03f},preview;Drag d;
        Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::None);
        g[hand]=true;Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::Preview);Check(d.Owner()==int(hand));Near(preview,saved);
        // Body-local down/back displacement, transformed through the captured
        // torso axes. Lateral motion is intentionally not a spacing editor.
        const auto v=f.ToTracking({.12f,-.08f,-.07f}),o=f.ToTracking({});
        p[hand].x+=v.x-o.x;p[hand].y+=v.y-o.y;p[hand].z+=v.z-o.z;
        Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::Preview);Near(preview,{-.10f,-.04f});
        // Subsequent head translation/yaw cannot fabricate controller motion.
        auto changed=f;changed.origin={10,4,-8};changed.rightX=1;changed.rightZ=0;
        Check(d.Update(g,tracked,changed,p,true,saved,preview)==Event::Preview);Near(preview,{-.10f,-.04f});
        g[1-hand]=true;Check(d.Update(g,tracked,changed,p,true,saved,preview)==Event::Preview);Check(d.Owner()==int(hand));
        g[hand]=false;Check(d.Update(g,tracked,changed,p,true,saved,preview)==Event::Placed);Near(preview,{-.10f,-.04f});
        saved=preview;Check(d.Update(g,tracked,changed,p,true,saved,preview)==Event::None);Check(d.Owner()==-1);
        g[0]=g[1]=false;d.Update(g,tracked,f,p,true,saved,preview);
        g[hand]=true;d.Update(g,tracked,f,p,true,saved,preview);
        tracked[hand]=false;Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::Cancelled);Near(preview,saved);
        tracked[hand]=true;Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::None);
        g[hand]=false;d.Update(g,tracked,f,p,true,saved,preview);g[hand]=true;d.Update(g,tracked,f,p,true,saved,preview);
        ++f.epoch;Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::Cancelled);Near(preview,saved);
        g[hand]=false;d.Update(g,tracked,f,p,true,saved,preview);g[hand]=true;d.Update(g,tracked,f,p,true,saved,preview);
        Check(d.Update(g,tracked,f,p,false,saved,preview)==Event::Cancelled);Near(preview,saved);
        Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::None);Check(d.Owner()==-1);
        g[hand]=false;d.Update(g,tracked,f,p,true,saved,preview);g[hand]=true;d.Update(g,tracked,f,p,true,saved,preview);
        p[hand].y+=100;Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::Preview);Check(preview.height==.5f);
        p[hand].y=std::numeric_limits<float>::quiet_NaN();Check(d.Update(g,tracked,f,p,true,saved,preview)==Event::Cancelled);Near(preview,saved);
    }
    unsigned fileCase=0;
    for(const char* text:{"METRO_IK_SHOULDER_FIT 1\n-.08 -.04\n","METRO_IK_SHOULDER_FIT 2\n0 0\n",
        "METRO_IK_SHOULDER_FIT 1\n.6 0\n","METRO_IK_SHOULDER_FIT 1\nnan 0\n",
        "METRO_IK_SHOULDER_FIT 1\n0 0 EXTRA","METRO_IK_SHOULDER_FIT 1\n0"}) {
        FILE* f=nullptr;Check(tmpfile_s(&f)==0&&f);std::fputs(text,f);std::rewind(f);
        Offset v={.1f,.2f};const bool ok=Load(f,v);std::fclose(f);
        if(fileCase++==0) { Check(ok);Near(v,{-.08f,-.04f}); }
        else { Check(!ok);Near(v,{.1f,.2f}); }
    }
    FILE* f=nullptr;Check(tmpfile_s(&f)==0&&f);Check(Save(f,{-.123456f,.025f}));std::rewind(f);
    Offset v;Check(Load(f,v));Near(v,{-.123456f,.025f});std::fclose(f);
    std::printf("PASS %u shoulder-fit checks\n",checks);
}
