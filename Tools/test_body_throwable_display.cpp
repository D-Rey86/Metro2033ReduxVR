#include "../ThirdParty/3Dmigoto/DirectX11/BodyThrowableDisplay.h"
#include "../ThirdParty/3Dmigoto/DirectX11/BodyThrowableCounter.h"
#include "../ThirdParty/3Dmigoto/DirectX11/BodyThrowableGeometry.h"
#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include <cstring>
static unsigned checks=0;
static void check(bool valid){++checks;if(!valid){std::printf("FAIL %u\n",checks);std::exit(1);}}
int main(){
    using namespace BodyThrowableDisplay;
    Stock stock;
    auto view=Evaluate(stock,All,true);
    check(view.holders==All&&view.items==0&&view.counters==0);
    stock.known=All;stock.counts[Knife]=5;stock.counts[Grenade]=2;
    for(unsigned hover=0;hover<=All;++hover){
        view=Evaluate(stock,hover,true);
        check(view.holders==All&&view.items==3&&view.counters==hover);
        const auto paused=Evaluate(stock,hover,false);
        check(paused.holders==0&&paused.items==0&&paused.counters==0);
    }
    stock.counts[Knife]=0;
    view=Evaluate(stock,1,true);check(view.holders==All&&view.items==2&&view.counters==1);
    stock.known&=~2u;view=Evaluate(stock,All,true);check(view.items==0&&view.counters==(All&~2u));
    stock.known=~0u;view=Evaluate(stock,~0u,true);check(view.holders==All&&view.items==2&&view.counters==All);
    char label[11];check(CountText(0,label)==1&&std::strcmp(label,"0")==0);
    check(CountText(5,label)==1&&std::strcmp(label,"5")==0);
    check(CountText(10,label)==2&&std::strcmp(label,"10")==0);
    check(CountText(4294967295u,label)==10&&std::strcmp(label,"4294967295")==0);
    check(CountText(3,nullptr)==0);
    BodyThrowableCounter::Glyph glyph;glyph.Set(0);check(glyph.Size()==42);
    glyph.Set(8);check(glyph.Size()==48);glyph.Set(888888888u);check(glyph.Size()==384);
    glyph.Set(4294967295u);check(glyph.Size()<=426&&glyph.Size()>6);
    const auto size=glyph.Size();auto first=glyph.Points()[0];glyph.Set(4294967295u);
    check(glyph.Size()==size&&glyph.Points()[0].x==first.x&&glyph.Points()[0].y==first.y);
    for(unsigned i=0;i<glyph.Size();++i)check(std::isfinite(glyph.Points()[i].x)&&std::isfinite(glyph.Points()[i].y));
    check(BodyThrowableGeometry::Near({.15f,0,0},{},false));
    check(!BodyThrowableGeometry::Near({.18f,0,0},{},false));
    check(BodyThrowableGeometry::Near({.18f,0,0},{},true));
    check(!BodyThrowableGeometry::Near({.20f,0,0},{},true));
    check(BodyThrowableGeometry::HolderBacking(0)-75.f*3.f/8192.f>56.5f*3.f/8192.f);
    for(unsigned i=1;i<4;++i)check(BodyThrowableGeometry::HolderBacking(i)-92.5f*3.f/8192.f>71.5f*3.f/8192.f);
    float knife[12];BodyThrowableGeometry::MeshToMount(0,knife);
    check(knife[6]<0&&knife[9]>0); // measured +Z tip down; right-handed basis
    for(float sign : {1.f,-1.f}){
        float m[12]={0,0,sign,0,0,1,0,0,sign,0,0,.4f};
        for(unsigned count : {0u,1u,10u,4294967295u}){
            glyph.Set(count);
            BodyThrowableCounter::Label surface;
            const float holder[12]={sign,0,0,0,0,1,0,0,0,0,1,.4f};
            surface.Place(count?m:holder,count!=0,glyph.Width());
            check(surface.right[0]>0 && surface.up[1]>0);
            for(unsigned i=0;i<glyph.Size();++i){
                float p[3];surface.Transform(glyph.Points()[i],p);
                check(std::abs(p[0]-surface.centre[0])<.014f);
                if(count)check(p[1]>.043f && p[1]<.071f && std::abs(p[2]-(.4f-9.5f*3/8192))<.00001f);
                else check(p[2]>.4f && std::abs(p[1])<.013f);
            }
        }
    }
    BodyThrowableDisplay::Stock empty;
    auto calibration=BodyThrowableDisplay::Evaluate(empty,15,true,true);
    check(calibration.items==15&&calibration.counters==0&&empty.known==0);
    empty.known=15;calibration=BodyThrowableDisplay::Evaluate(empty,3,true,true);
    check(calibration.items==15&&calibration.counters==3&&empty.counts[0]==0);
    check(BodyThrowableDisplay::Evaluate(empty,15,true).items==0);
    check(BodyThrowableDisplay::Evaluate(empty,15,false,true).items==0);
    std::printf("PASS %u body throwable representative/count visibility checks\n",checks);
}
