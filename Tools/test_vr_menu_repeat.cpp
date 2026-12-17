#include "../ThirdParty/3Dmigoto/DirectX11/VRMenuRepeat.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

int main() {
    using namespace VRMenuRepeat;
    for (unsigned d : {1u, 2u, 4u, 8u}) {
        const unsigned delay = d <= 2 ? ScrollDelay : AdjustDelay;
        const unsigned rate = d <= 2 ? ScrollInterval : AdjustInterval;
        Native pad;
        // Other Metro menus, switches and commands never acknowledge repeat.
        assert(pad.Filter(d, 0, false, 1) == d);
        assert(pad.Filter(d, 0, false, 8000) == d);
        assert(pad.Filter(0, d, false, 8001) == 0);
        assert(pad.Filter(d, 0, false, 9000) == d);
        assert(!pad.Filter(d, d, false, 9001));
        assert(!pad.Filter(d, 0, false, 9000+delay));
        assert(pad.Filter(d, 0, false, 9001+delay) == d);
        // No missed press or catch-up burst on a late callback.
        assert(pad.Filter(d, 0, false, 15000) == d);
        assert(!pad.Filter(d, d, false, 15001));
        assert(!pad.Filter(d, 0, false, 15000+rate));
        assert(pad.Filter(d, 0, false, 15001+rate) == d);
        assert(!pad.Filter(d, d, true, 16000));
        assert(!pad.Filter(d, 0, false, 18000));
        assert(!pad.Filter(0, 0, false, 18010));
        assert(pad.Filter(d, d, false, 18011) == d);
        assert(!pad.Filter(d, d, false, 18012));
        unsigned reverse = d <= 2 ? d^3u : d^12u;
        assert(pad.Filter(reverse, d, false, 18013) == reverse);
        assert(!pad.Filter(reverse, reverse, false, 18014));
        assert(!pad.Filter(reverse, 0, false, 18014+delay-1));
        assert(!pad.Filter(0, 0, false, 20000));
    }
    // Simulate polling rates from a slow PC to a high-refresh headset.
    // The engine reports handled presses on the following poll.
    for (unsigned ms : {6u, 9u, 11u, 14u, 17u, 33u, 50u, 110u}) {
        for (unsigned direction : {2u, 8u}) {
            Native pad;
            unsigned previous = 0, accepted = 0, last = 0, steps = 0;
            for (unsigned now = 0; now < 2000; now += ms) {
                const unsigned next = pad.Filter(direction, accepted, false, now);
                accepted = next && !previous ? next : 0;
                if (accepted) {
                    if (steps) {
                        const unsigned elapsed = now - last;
                        const unsigned target = direction == 2
                            ? (steps == 1 ? ScrollDelay : ScrollInterval)
                            : (steps == 1 ? AdjustDelay : AdjustInterval);
                        assert(elapsed >= target && elapsed <= target + 2 * ms);
                    }
                    last = now;
                    ++steps;
                }
                previous = next;
            }
            assert(steps >= 6);
            assert(!pad.Filter(0, accepted, false, 2000));
            assert(!pad.Filter(0, 0, false, 10000));
        }
    }
    std::puts("PASS VR menu hold, release, reversal, late acknowledgement and exit");
}
