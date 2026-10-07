#include "../ThirdParty/3Dmigoto/DirectX11/WeaponHolster.h"
#include <cassert>
#include <cstdio>
using namespace WeaponHolster;
int main(){
    Shoulder zone;Press p;
    const EquipmentBody::Point away{.2f,-.5f,.4f};
    const auto near=zone.centre;
    auto tick=[&](bool valid,bool blocked,unsigned device,unsigned long long epoch,bool grip,EquipmentBody::Point pos){
        return p.Update(valid,blocked,device,epoch,grip,pos,zone);
    };
    assert(!tick(true,false,2,1,true,near)); // Startup held cannot toggle.
    assert(!tick(true,false,2,1,false,away));
    assert(tick(true,false,2,1,true,near));
    assert(!tick(true,false,2,1,true,near));
    assert(!tick(true,false,2,1,false,near));
    assert(!tick(true,false,2,1,true,near)); // Release in zone cannot retrigger.
    assert(!tick(true,false,2,1,false,away));
    assert(!tick(true,false,2,1,true,away));
    assert(!tick(true,false,2,1,true,near)); // Entering with grip held is ignored.
    assert(!tick(true,false,2,1,false,away));
    assert(tick(true,false,2,1,true,near));
    assert(!tick(false,false,2,1,false,away));
    assert(!tick(true,false,2,1,true,near)); // Tracking loss requires rearm.
    assert(!tick(true,false,2,1,false,away));
    assert(!tick(true,true,2,1,true,near));
    assert(!tick(true,false,2,1,true,near)); // Menu/calibration cannot leak an edge.
    assert(!tick(true,false,2,1,false,away));
    assert(!tick(true,false,2,2,true,near)); // Recenter while gripping.
    assert(!tick(true,false,2,2,false,away));
    assert(!tick(true,false,3,2,true,near)); // Device replacement while gripping.
    assert(!tick(true,false,3,2,false,away));
    assert(tick(true,false,3,2,true,near));
    assert(!PrimaryWeapon(3)&&!PrimaryWeapon(0xffff));
    assert(PrimaryWeapon(0)&&PrimaryWeapon(1)&&PrimaryWeapon(2));
    assert(EmptyPrimary(0xffff,0xff)&&!EmptyPrimary(0xffff,5)&&!EmptyPrimary(0,0xff));
    assert(FreeHandPrimary(0xffff,0xff,0xffff,0xff,true));
    assert(!FreeHandPrimary(0xffff,0xff,0xffff,0xff,false));
    assert(!FreeHandPrimary(0xffff,0xff,1,1,true));
    assert(!FreeHandPrimary(1,1,0xffff,0xff,true));
    assert(!FreeHandPrimary(1,5,0xffff,0xff,true));
    assert(!FreeHandPrimary(0xffff,5,0xffff,0xff,true));
    assert(GripButton(true,false,false));
    assert(GripButton(false,true,true));
    assert(!GripButton(false,true,false)&&!GripButton(false,false,true));
    std::puts("PASS: shoulder press ownership, rearm, tracking, controller and recenter boundaries");
}
