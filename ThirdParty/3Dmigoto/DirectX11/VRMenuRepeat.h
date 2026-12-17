#pragma once
#include <cstdint>

namespace VRMenuRepeat {
constexpr unsigned ScrollDelay = 450, ScrollInterval = 140;
constexpr unsigned AdjustDelay = 300, AdjustInterval = 60;

// Metro acts on D-pad edges. Only release a held direction between steps
// after the actual focused VR row has acknowledged that direction. Keep
// the next press visible until Metro handles it, even on a slow frame.
struct Native {
    unsigned held = 0;
    uint64_t next = 0;
    bool blocked = false;

    unsigned Filter(unsigned direction, unsigned accepted, bool leaving, uint64_t now) {
        if (direction != held || !direction) {
            held = direction;
            next = 0;
            blocked = false;
            return direction;
        }
        if (leaving && (next || accepted == direction)) blocked = true;
        if (blocked) return 0;
        if (accepted == direction) {
            const bool vertical = (direction & 3u) != 0; // XInput up/down
            next = now + (vertical ? (next ? ScrollInterval : ScrollDelay)
                                   : (next ? AdjustInterval : AdjustDelay));
        }
        return now < next ? 0 : direction;
    }
};
}
