#include "../ThirdParty/3Dmigoto/DirectX11/TempleTapGesture.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using TempleTap::Action;
using GripInteract::WorldPressResults;

static void CheckPickupPriority(){
    // Begin at the ammo shoulder and move through the temple while still held.
    TempleTap::Gesture shoulder;
    shoulder.Update(false,true,false,0);
    assert(shoulder.Update(true,true,false,10)==Action::None);
    assert(shoulder.Update(true,true,true,20)==Action::None);
    assert(shoulder.Update(true,true,true,400)==Action::None);
    shoulder.Update(false,true,false,401);
    shoulder.Update(true,true,true,420);
    assert(shoulder.Update(false,true,false,771)==Action::Flashlight);

    // Both taps are valid at their original locations. A delayed world result
    // must preserve the double tap, even if it comes after the first deadline.
    TempleTap::Gesture doubleTap;
    WorldPressResults world;
    doubleTap.Update(false,true,false,0);
    doubleTap.Update(true,true,true,10,1,world);
    doubleTap.Update(false,true,false,20,0,world);
    world=WorldPressResults(world.Finish(1,false));
    assert(doubleTap.Update(true,true,true,345,2,world)==Action::None);
    assert(doubleTap.Update(false,true,false,400,0,world)==Action::None);
    world=WorldPressResults(world.Finish(2,false));
    assert(doubleTap.Update(false,true,false,410,0,world)==Action::NightVision);

    // An instant click pickup can be claimed after the rendering thread first
    // sees release. Its result cancels only that tap and cannot be overwritten.
    TempleTap::Gesture pickup;
    pickup.Update(false,true,false,0);
    pickup.Update(true,true,true,10,3,world);
    assert(pickup.Update(false,true,false,400,0,world)==Action::None);
    world=WorldPressResults(world.Finish(3,true));
    world=WorldPressResults(world.Finish(3,false));
    assert(pickup.Update(false,true,false,410,0,world)==Action::None);
    pickup.Update(true,true,true,420,4,world);
    world=WorldPressResults(world.Finish(5,false)); // next snapshot skips a quick release
    assert(pickup.Update(false,true,false,771,0,world)==Action::Flashlight);

    TempleTap::Gesture mixed;
    mixed.Update(false,true,false,0);
    mixed.Update(true,true,true,10,6,world);
    mixed.Update(false,true,false,20,0,world);
    mixed.Update(true,true,true,100,7,world);
    world=WorldPressResults(world.Finish(6,false));
    world=WorldPressResults(world.Finish(7,true));
    assert(mixed.Update(true,true,true,200,7,world)==Action::None);
    assert(mixed.Update(true,true,true,400,7,world)==Action::Flashlight);
    assert(mixed.Update(true,true,true,800,7,world)==Action::None);
}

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
    CheckPickupPriority();
    printf("PASS: %u timing cases plus held/outside/late-press and pickup priority checks\n",checks);
}
