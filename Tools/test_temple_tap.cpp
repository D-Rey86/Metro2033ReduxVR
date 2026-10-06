#include "../ThirdParty/3Dmigoto/DirectX11/TempleTapGesture.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using TempleTap::Action;
int main(){
    unsigned checks=0;
    for(unsigned hz:{30u,72u,90u,120u,144u}){
        TempleTap::Gesture g;g.Update(false,true,false,0);
        assert(g.Update(true,true,true,10)==Action::None);
        unsigned singles=0,doubles=0;
        for(unsigned t=20;t<1500;t+=1000/hz){auto a=g.Update(t<100,true,false,t);
            singles+=a==Action::Flashlight;doubles+=a==Action::NightVision;++checks;}
        assert(singles==1&&!doubles);
    }
    for(unsigned gap=1;gap<=350;++gap){
        TempleTap::Gesture g;g.Update(false,true,false,0);
        assert(g.Update(true,true,true,10)==Action::None);
        g.Update(false,true,false,10);
        assert(g.Update(true,true,true,10+gap)==Action::NightVision);
        assert(g.Update(true,true,true,1000)==Action::None);++checks;
    }
    for(unsigned reason=0;reason<4;++reason){
        TempleTap::Gesture g;g.Update(false,true,false,0);g.Update(true,true,true,10);
        if(reason<3)g.Update(true,false,true,50);else g.Cancel(true);
        assert(g.Update(true,true,true,1000)==Action::None);
        g.Update(false,true,false,1010);assert(g.Update(true,true,true,1020)==Action::None);
        assert(g.Update(false,true,false,1400)==Action::Flashlight);++checks;
    }
    TempleTap::Gesture g;
    assert(g.Update(true,true,true,0)==Action::None); // held during activation
    g.Update(false,true,false,1);g.Update(true,true,true,10);g.Update(false,true,false,20);
    assert(g.Update(true,true,false,100)==Action::None); // second press elsewhere
    assert(g.Update(false,true,false,400)==Action::Flashlight);
    g.Update(true,true,true,500);g.Update(false,true,false,550);
    assert(g.Update(true,true,true,851)==Action::Flashlight); // late press starts new single
    assert(g.Update(false,true,false,1202)==Action::Flashlight);
    printf("PASS: %u timing cases plus held/outside/late-press checks\n",checks);
}
