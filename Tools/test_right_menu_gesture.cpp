#include "../ThirdParty/3Dmigoto/DirectX11/RightMenuGesture.h"
#include <cstdio>
#include <cstdlib>

using Action=RightMenuGesture::Action;
static unsigned checks=0;
static void Check(Action actual,Action expected,const char* message){
    ++checks;
    if(actual!=expected){std::printf("FAIL %s\n",message);std::exit(1);}
}

int main(){
    if (!ApplicationMenuIsFaceButton("oculus_touch") || !ApplicationMenuIsFaceButton("oculus_touch_plus")
        || !ApplicationMenuIsFaceButton("knuckles") || !ApplicationMenuIsFaceButton("hpmotioncontroller")
        || ApplicationMenuIsFaceButton("vive_controller") || ApplicationMenuIsFaceButton("")) {
        std::puts("FAIL legacy controller button classification");
        return 1;
    }
    RightMenuGesture menu;
    Check(menu.Update(true,true,1,8,1000),Action::None,"press does not crouch");
    Check(menu.Update(false,true,2,8,1130),Action::Crouch,"short release crouches");
    Check(menu.Update(false,true,3,8,1140),Action::None,"tap publishes one action");
    Check(menu.Update(true,true,4,8,1200),Action::None,"new press");
    Check(menu.Update(true,true,5,8,1599),Action::None,"hold is pending until threshold");
    Check(menu.Update(true,true,6,8,1600),Action::Recenter,"hold recenters at threshold");
    Check(menu.Update(true,true,7,8,2400),Action::None,"longer hold does not repeat");
    Check(menu.Update(false,true,8,8,2410),Action::None,"hold release does not crouch");
    Check(menu.Update(true,true,9,8,2500),Action::None,"next press");
    Check(menu.Update(true,true,10,9,3000),Action::None,"view rebuild cancels hold");
    Check(menu.Update(false,true,11,9,3020),Action::None,"cancelled release is neutral");
    Check(menu.Update(true,true,12,9,3100),Action::None,"press before input gap");
    Check(menu.Update(true,true,18,9,3550),Action::None,"missing frames cancel hold");
    Check(menu.Update(false,true,19,9,3600),Action::None,"release after gap is neutral");
    Check(menu.Update(true,false,20,9,3700),Action::None,"menu owns the button");
    Check(menu.Update(true,true,21,9,4200),Action::None,"held menu button cannot start gameplay hold");
    Check(menu.Update(false,true,22,9,4230),Action::None,"release after menu is neutral");
    Check(menu.Update(true,true,23,9,4300),Action::None,"new press after interruption");
    Check(menu.Update(false,true,24,9,4720),Action::Recenter,"release after threshold is a hold");
    std::printf("Right menu gesture: %u checks passed.\n",checks);
}
