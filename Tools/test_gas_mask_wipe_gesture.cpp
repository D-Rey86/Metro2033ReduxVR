#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskWipeGesture.h"

#include <cassert>

int main()
{
    float head[12] = {1,0,0,0, 0,1,0,0, 0,0,1,0};
    GasMaskWipe::Swipe swipe;
    const auto sample = [&](float x, float y, float z, unsigned time) {
        return swipe.Update(head, {x, y, z}, time);
    };

    assert(!sample(-.14f, -.04f, -.14f, 100));
    assert(!sample(-.03f, -.03f, -.15f, 170));
    assert(sample(.10f, -.04f, -.14f, 245));
    assert(!sample(-.12f, -.04f, -.14f, 335));
    assert(!sample(.15f, -.04f, -.38f, 390));
    assert(!sample(.15f, -.04f, -.14f, 440));
    assert(sample(-.12f, -.04f, -.14f, 570));

    swipe.Reset();
    assert(!sample(-.14f, -.04f, -.40f, 600));
    assert(!sample(.14f, -.04f, -.40f, 725));
    assert(!sample(-.14f, -.31f, -.13f, 750));
    assert(!sample(.14f, -.31f, -.13f, 850));
    assert(!sample(.14f, .02f, -.14f, 900));
    assert(!sample(.14f, -.09f, -.13f, 1000));
    assert(!sample(-.14f, -.06f, -.14f, 1300));

    swipe.Reset();
    assert(!sample(-.14f, -.04f, -.16f, 1500));
    head[3] = -.25f;
    assert(!sample(-.14f, -.04f, -.16f, 1630));
    head[3] = 0;

    // A 90-degree headset yaw rotates the swipe into tracking-space Z.
    const float turned[12] = {0,0,1,0, 0,1,0,0, -1,0,0,0};
    swipe.Reset();
    assert(!swipe.Update(turned, {-.15f, -.03f, .15f}, 2000));
    assert(swipe.Update(turned, {-.15f, -.04f, -.11f}, 2120));
}
