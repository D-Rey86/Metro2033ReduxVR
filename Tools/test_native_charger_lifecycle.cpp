#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerLifecycle.h"
#include <cstdio>
#include <cstdlib>
static unsigned checks = 0;
static void Check(bool value) { ++checks; if (!value) std::abort(); }
int main()
{
    NativeChargerLifecycle::Pickup pickup;
    for (unsigned current=0; current<256; ++current)
        for (unsigned requested=0; requested<256; ++requested) {
            Check(!pickup.ShouldRelease(true, 1, current, requested));
        }
    pickup.Dispatched(1);
    for (unsigned current=0; current<256; ++current)
        for (unsigned requested=0; requested<256; ++requested) {
            Check(pickup.ShouldRelease(true, 1, current, requested)
                == (current==255 && (requested==255 || requested==5)));
            Check(!pickup.ShouldRelease(false, 2, current, requested));
            Check(pickup.ShouldRelease(true, 2, current, requested));
        }
    // Arbitrarily long legitimate draw and repeated native pumps are retained.
    for (unsigned i=0; i<100000; ++i) {
        Check(!pickup.ShouldRelease(true, 1, 255, 1));
        Check(!pickup.ShouldRelease(true, 1, 0, 1));
        Check(!pickup.ShouldRelease(true, 1, 1, 1));
        Check(!pickup.ShouldRelease(true, 1, 5, 5));
    }
    Check(pickup.ShouldRelease(true, 1, 255, 255));
    pickup.Reset();
    Check(!pickup.Armed());
    Check(!pickup.ShouldRelease(true, 2, 255, 255));
    pickup.Dispatched(0);
    Check(!pickup.Armed());
    std::printf("Charger lifecycle: %u checks passed.\n", checks);
}
