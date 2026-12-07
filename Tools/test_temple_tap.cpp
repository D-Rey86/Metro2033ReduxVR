#include "../ThirdParty/3Dmigoto/DirectX11/TempleTapGesture.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using TempleTap::Action;

int main()
{
    assert(!TempleTap::TriggerHeld(.45f, false));
    assert(TempleTap::TriggerHeld(.55f, false));
    assert(TempleTap::TriggerHeld(.45f, true));
    assert(!TempleTap::TriggerHeld(.29f, true));

    const float brow[]{-.09f, .13f, -.24f};
    const float eyes[]{-.09f, .03f, -.25f};
    const float nose[]{-.07f, -.085f, -.24f};
    const float away[]{-.36f, -.085f, -.24f};
    for (unsigned hz : {30u, 72u, 90u, 120u, 144u}) {
        TempleTap::Gesture tap;
        tap.Update(false, true, false, nullptr, 0);
        assert(tap.Update(true, true, true, nullptr, 10) == Action::None);
        assert(tap.OwnsPress());
        unsigned lights = 0;
        for (unsigned time=20; time<500; time+=1000/hz) {
            const auto result = tap.Update(time<95, true, false, nullptr, time);
            assert(result != Action::NightVision);
            lights += result == Action::Flashlight;
        }
        assert(lights == 1 && !tap.OwnsPress());
    }

    TempleTap::Gesture g;
    assert(g.Update(true, true, true, brow, 0) == Action::None && !g.OwnsPress());
    g.Update(false, true, false, nullptr, 10);
    assert(g.Update(true, true, true, brow, 15) == Action::None && g.TrackingPull());
    assert(g.Update(true, true, false, eyes, 100) == Action::None);
    assert(g.Update(true, true, false, nose, 180) == Action::NightVision);
    assert(g.OwnsPress() && !g.TrackingPull());
    assert(g.Update(true, true, false, nose, 200) == Action::None);
    assert(g.Update(false, true, false, nullptr, 230) == Action::None);

    g.Update(true, true, false, brow, 250);
    assert(g.Update(true, true, false, away, 280) == Action::None);
    assert(g.Update(true, true, false, nose, 320) == Action::None);
    g.Update(false, true, false, nullptr, 380);
    g.Update(true, true, false, brow, 400);
    assert(g.Update(true, false, false, nose, 450) == Action::None && !g.OwnsPress());
    assert(g.Update(true, true, false, nose, 500) == Action::None && !g.TrackingPull());
    g.Update(false, true, false, nullptr, 550);
    g.Update(true, true, false, brow, 600);
    assert(g.Update(true, true, false, nose, 1601) == Action::None);
    g.Update(false, true, false, nullptr, 1650);
    g.Update(true, true, true, brow, 1670);
    assert(g.Update(false, true, false, nullptr, 1720) == Action::Flashlight);

    const float farBrow[]{-.21f, .13f, -.55f};
    const float farNose[]{-.21f, -.10f, -.58f};
    g.Update(true, true, false, farBrow, 1800, false);
    assert(g.Update(true, true, false, farNose, 1930, false) == Action::NightVision);
    g.Update(false, true, false, nullptr, 1970);
    g.Update(true, true, false, farNose, 2000, true);
    assert(g.Update(true, true, false, farBrow, 2120, true) == Action::NightVision);
    g.Update(false, true, false, nullptr, 2200);
    g.Update(true, true, false, eyes, 2250, true);
    assert(g.Update(true, true, false, nose, 2360, true) == Action::None);
    std::puts("PASS flashlight tap, frontal goggle pull and trigger arbitration");
}
