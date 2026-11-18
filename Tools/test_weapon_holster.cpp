#include "../ThirdParty/3Dmigoto/DirectX11/WeaponHolster.h"
#include <cassert>
#include <cstdio>
using namespace WeaponHolster;
int main(){
    Shoulder zone;Press p;
    const EquipmentBody::Point away{.2f,-.5f,.4f};
    const auto near=zone.centre;
    const EquipmentBody::Point inFront{.22f,-.20f,.065f};
    assert(zone.Contains(inFront,zone.radius)&&!DroppedWeaponShoulder(inFront));
    assert(DroppedWeaponShoulder(near)&&DroppedWeaponShoulder({-.22f,-.18f,-.08f}));
    assert(!DroppedWeaponShoulder({0,-.18f,-.08f})&&!DroppedWeaponShoulder({.22f,.10f,-.08f}));
    DroppedWeaponApproach approach;
    approach.Track(true,true);assert(!approach.CanStow(true));
    approach.Track(true,false);assert(!approach.CanStow(true));
    approach.Track(true,true);assert(approach.CanStow(true)&&!approach.CanStow(false));
    approach.Track(false,false);assert(!approach.CanStow(true));
    // Continuous head-to-shoulder reach with the same horizontal boundary.
    for(float y=-.18f;y<=.02f;y+=.02f)assert(zone.Contains({.22f,y,-.08f},zone.radius));
    assert(zone.Contains({.22f,.02f,-.08f},zone.radius));
    assert(zone.Contains({.22f,0,-.08f},zone.radius));
    assert(!zone.Contains({-.22f,0,-.08f},zone.radius));
    assert(!zone.Contains({.22f,.21f,-.08f},zone.radius));
    assert(!zone.Contains({.22f,-.37f,-.08f},zone.radius));
    assert(!zone.Contains({.22f,0,.11f},zone.radius));
    assert(zone.Contains({.22f,0,.11f},zone.releaseRadius));
    auto invalidZone=zone;invalidZone.headHeight=-.19f;assert(!invalidZone.Contains(near,zone.radius));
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
    // Cue follows a neutral, armed reach; held entry and unavailable contexts
    // cannot advertise a press that the actual gesture would refuse.
    Press cuePress;EntryFeedback feedback;
    assert(!cuePress.Update(true,false,2,1,false,away,zone));
    assert(!cuePress.Ready(away,zone));
    assert(!cuePress.Update(true,false,2,1,false,near,zone));
    assert(cuePress.Ready(near,zone));assert(feedback.Update(cuePress.Ready(near,zone),100));
    for(unsigned t=101;t<1000;++t)assert(!feedback.Update(cuePress.Ready(near,zone),t));
    assert(cuePress.Update(true,false,2,1,true,near,zone));
    assert(!cuePress.Ready(near,zone));assert(!feedback.Update(false,1000));
    assert(!cuePress.Update(true,false,2,1,false,near,zone));assert(!cuePress.Ready(near,zone));
    assert(!cuePress.Update(true,false,2,1,false,away,zone));
    assert(!cuePress.Update(true,false,2,1,false,near,zone));assert(cuePress.Ready(near,zone));
    assert(feedback.Update(true,1100));assert(!feedback.Update(false,1110));
    assert(!feedback.Update(true,1120));assert(!feedback.Update(false,1130));assert(feedback.Update(true,1500));
    assert(!cuePress.Update(true,true,2,1,false,near,zone));assert(!cuePress.Ready(near,zone));
    assert(!cuePress.Update(true,false,2,1,true,near,zone));assert(!cuePress.Ready(near,zone));
    assert(!cuePress.Update(true,false,2,1,false,away,zone));
    assert(!cuePress.Update(true,false,2,2,false,near,zone));assert(!cuePress.Ready(near,zone));
    EntryFeedback wrap;assert(wrap.Update(true,0xfffffff0u));assert(!wrap.Update(false,0xfffffff5u));
    assert(!wrap.Update(true,10));assert(!wrap.Update(false,11));assert(wrap.Update(true,400));
    assert(ToggleAllowed(false,0xffff,1,1,1,1));assert(ToggleAllowed(true,1,0xffff,0xff,0xffff,0xff));
    assert(!ToggleAllowed(false,0xffff,3,1,3,1));assert(!ToggleAllowed(false,0xffff,1,5,1,1));
    assert(!ToggleAllowed(false,0xffff,1,1,2,1));assert(!ToggleAllowed(true,0xffff,0xffff,0xff,0xffff,0xff));
    std::puts("PASS: shoulder press ownership, rearm, tracking, controller and recenter boundaries");
}
