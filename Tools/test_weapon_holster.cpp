#include "../ThirdParty/3Dmigoto/DirectX11/WeaponHolster.h"
#include "../ThirdParty/3Dmigoto/DirectX11/HolsteredWeaponAssets.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace WeaponHolster;
int main(){
    using HolsteredWeaponAssets::AllowsOriginalLeftHandOrientation;
    using HolsteredWeaponAssets::Model;
    static_assert(AllowsOriginalLeftHandOrientation(Model::Kalash));
    static_assert(AllowsOriginalLeftHandOrientation(Model::Kalash2012));
    static_assert(!AllowsOriginalLeftHandOrientation(Model::Revolver));
    static_assert(AllowsOriginalLeftHandOrientation(Model::AKSU));
    static_assert(AllowsOriginalLeftHandOrientation(Model::VSV));
    static_assert(!AllowsOriginalLeftHandOrientation(Model::RPK));
    unsigned originalModels = 0;
    for (unsigned model = 0; model < static_cast<unsigned>(Model::Count); ++model)
        if (AllowsOriginalLeftHandOrientation(static_cast<Model>(model))) ++originalModels;
    assert(originalModels == 4 && !AllowsOriginalLeftHandOrientation(Model::Count));
    {
        const auto twoLongGuns=PlaceWeapons({0b011,0});
        assert(twoLongGuns[Mount::Shoulder]==0&&twoLongGuns[Mount::CrossBodyShoulder]==1);
        assert(twoLongGuns[Mount::Hip]==NoWeapon&&twoLongGuns[Mount::Backpack]==NoWeapon);
        const auto survivalWithRevolver=PlaceWeapons({0b011,0b001});
        assert(survivalWithRevolver[Mount::Shoulder]==1&&survivalWithRevolver[Mount::Hip]==0);
        assert(survivalWithRevolver[Mount::CrossBodyShoulder]==NoWeapon);
        const auto spartanWithRevolver=PlaceWeapons({0b111,0b010});
        assert(spartanWithRevolver[Mount::Shoulder]==0&&spartanWithRevolver[Mount::CrossBodyShoulder]==2);
        assert(spartanWithRevolver[Mount::Hip]==1&&spartanWithRevolver[Mount::Backpack]==NoWeapon);
        const auto threeLongGuns=PlaceWeapons({0b111,0});
        assert(threeLongGuns[Mount::Shoulder]==0&&threeLongGuns[Mount::CrossBodyShoulder]==1);
        assert(threeLongGuns[Mount::Backpack]==2&&threeLongGuns[Mount::Hip]==NoWeapon);
        for(const auto mount:{Mount::Shoulder,Mount::CrossBodyShoulder,Mount::Hip}){
            const auto centre=BodyGrip(mount);
            assert(AtBodyMount(mount,centre));
            for(const auto other:{Mount::Shoulder,Mount::CrossBodyShoulder,Mount::Hip})
                if(mount!=other)assert(!AtBodyMount(other,centre,true));
        }
        assert(AtBackpackMount(BackpackGrip,BackpackGrip));
        assert(!AtBackpackMount({},BackpackGrip,true));
    }
    {
        auto layout=PlaceWeapons({0b111,0});
        const BackpackSwap swap{0,2};
        assert(swap.CarriedMount(layout)==Mount::Shoulder);
        assert(swap.Apply(layout));
        assert(layout[Mount::Shoulder]==2&&layout[Mount::CrossBodyShoulder]==1
            &&layout[Mount::Backpack]==0&&layout[Mount::Hip]==NoWeapon);
        assert(!swap.Apply(layout)); // A repeated completion has no effect.
        const BackpackSwap crossSwap{1,0};
        assert(crossSwap.Apply(layout));
        assert(layout[Mount::Shoulder]==2&&layout[Mount::CrossBodyShoulder]==0
            &&layout[Mount::Backpack]==1);
        const BackpackSwap emptyHand{NoWeapon,1}, alreadyHeld{1,1};
        assert(!emptyHand.Apply(layout)&&!alreadyHeld.Apply(layout));
        auto withRevolver=PlaceWeapons({0b111,0b001});
        assert(!swap.Apply(withRevolver)&&withRevolver[Mount::Hip]==0);
    }
    Shoulder zone;Press p;
    const EquipmentBody::Point away{.2f,-.5f,.4f};
    const auto near=zone.centre;
    const EquipmentBody::Point inFront{.22f,-.20f,.065f};
    assert(zone.Contains(inFront,zone.radius)&&!DroppedWeaponShoulder(inFront));
    assert(DroppedWeaponShoulder(near)&&DroppedWeaponShoulder({-.22f,-.18f,-.08f}));
    assert(!DroppedWeaponShoulder({0,-.18f,-.08f})&&!DroppedWeaponShoulder({.22f,.23f,-.08f}));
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
    const EquipmentBody::Point rearReach{.28f,.025f,-.275f};
    const EquipmentBody::Point higherCrossReach{-.315f,-.01f,.19f};
    assert(!AtBodyMount(Mount::Shoulder,rearReach)&&AtShoulderReach(Mount::Shoulder,rearReach));
    assert(!AtBodyMount(Mount::CrossBodyShoulder,higherCrossReach)
        &&AtShoulderReach(Mount::CrossBodyShoulder,higherCrossReach));
    assert(!AtShoulderReach(Mount::Shoulder,{.34f,-.065f,.15f})); // Dominant backpack strap.
    assert(!AtShoulderReach(Mount::CrossBodyShoulder,{.22f,-.07f,.13f}));
    assert(AtShoulderReach(Mount::CrossBodyShoulder,{-.17f,-.06f,.25f}));
    assert(!AtBodyMount(Mount::CrossBodyShoulder,{-.17f,-.06f,.25f}));
    assert(!AtShoulderReach(Mount::CrossBodyShoulder,{-.10f,-.07f,.15f}));
    assert(!AtShoulderReach(Mount::CrossBodyShoulder,{-.40f,-.03f,.13f})); // Outside strap.
    assert(AtShoulderReach(Mount::CrossBodyShoulder,{-.18f,-.06f,-.12f}));
    const auto hipOnly=PlaceWeapons({1u,1u});
    assert(hipOnly[Mount::Hip]==0 && AtShoulderForStow(hipOnly,0,near));
    assert(AtShoulderForStow(hipOnly,0,BodyGrip(Mount::CrossBodyShoulder)));
    assert(!AtShoulderForStow(hipOnly,0,{.34f,-.065f,.15f})); // Backpack strap.
    const auto twoLongGuns=PlaceWeapons({3u,0u});
    assert(AtShoulderForStow(twoLongGuns,0,near));
    const EquipmentBody::Point outside{.43f,-.16f,-.08f}, farBack{.22f,-.16f,-.41f};
    const EquipmentBody::Point cross{-.43f,-.16f,-.08f}, front{.42f,-.10f,.04f};
    assert(!AtShoulderReach(Mount::Shoulder,outside)&&AtShoulderForStow(twoLongGuns,0,outside));
    assert(!AtShoulderReach(Mount::Shoulder,farBack)&&AtShoulderForStow(twoLongGuns,0,farBack));
    assert(!AtShoulderReach(Mount::CrossBodyShoulder,cross)&&AtShoulderForStow(twoLongGuns,1,cross));
    assert(!AtShoulderForStow(twoLongGuns,1,outside)&&!AtShoulderForStow(twoLongGuns,0,cross));
    assert(AtShoulderForStow(PlaceWeapons({1u,0u}),0,cross));
    assert(!AtShoulderForStow(twoLongGuns,NoWeapon,outside));
    assert(!AtShoulderForStow(twoLongGuns,0,front));
    assert(!AtShoulderForStow(twoLongGuns,0,{.4f,-.63f,-.055f}));
    assert(!AtShoulderForStow(twoLongGuns,0,{.06f,-.08f,-.08f}));
    assert(!AtShoulderForStow(twoLongGuns,0,{.22f,-.16f,-.46f}));
    assert(!AtShoulderForStow(twoLongGuns,0,{.49f,-.16f,-.08f}));
    assert(DroppedWeaponMount({.28f,-.02f,-.26f})==Mount::Shoulder);
    assert(DroppedWeaponMount({-.28f,-.02f,-.26f})==Mount::CrossBodyShoulder);
    assert(DroppedWeaponMount({-.10f,-.02f,-.26f})==Mount::Count);
    auto hip=BodyGrip(Mount::Hip);
    hip.x+=.13f;hip.y+=.075f;
    assert(AtBodyMount(Mount::Hip,hip)&&!AtBodyGrip(Mount::Hip,hip));
    Press retry;
    assert(!retry.UpdateVolume(true,false,2,1,true,true,true,true));
    assert(!retry.UpdateVolume(true,false,2,1,false,true,true,true));
    assert(retry.Ready(true,true)&&!retry.Ready(true));
    assert(retry.UpdateVolume(true,false,2,1,true,true,true,true));
    assert(!retry.UpdateVolume(true,false,2,1,true,true,true,true));
    assert(!retry.UpdateVolume(true,false,2,1,false,true,true,true));
    assert(retry.UpdateVolume(true,false,2,1,true,true,true,true));
    assert(!retry.UpdateVolume(true,true,2,1,false,true,true,true));
    assert(!retry.UpdateVolume(true,false,2,1,true,true,true,true));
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
    {
        int gun = 0, otherGun = 0;
        GripRelease grip;
        assert(!grip.Update(&gun, 2, 1, 1, false) && !grip.Holding());
        assert(!grip.Update(&gun, 2, 1, 1, true) && grip.Holding());
        assert(!grip.Update(&gun, 2, 1, 1, true));
        assert(grip.Update(&gun, 2, 1, 1, false) && !grip.Holding());
        assert(!grip.Update(&gun, 2, 1, 1, false));

        assert(!grip.Update(&gun, 2, 1, 1, true));
        assert(!grip.Update(nullptr, 2, 1, 1, false)); // Lost tracking or other ownership.
        assert(!grip.Update(&gun, 2, 1, 1, false));
        assert(!grip.Update(&gun, 2, 1, 1, true));
        assert(!grip.Update(&gun, 3, 1, 1, false)); // Different controller.
        assert(!grip.Update(&gun, 2, 1, 1, true));
        assert(!grip.Update(&gun, 2, 2, 1, false)); // Different body epoch.
        assert(!grip.Update(&gun, 2, 1, 1, true));
        assert(!grip.Update(&gun, 2, 1, 2, false)); // Recenter.
        assert(!grip.Update(&gun, 2, 1, 1, true));
        assert(!grip.Update(&otherGun, 2, 1, 1, false)); // Native replacement.
        assert(!grip.Update(&otherGun, 2, 1, 1, true));
        assert(grip.Update(&otherGun, 2, 1, 1, false));
    }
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
