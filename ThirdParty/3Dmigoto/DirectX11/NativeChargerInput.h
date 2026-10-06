#pragma once

namespace NativeChargerInput {
// Native charger listener +348B70. Observed fire press: action29/flags1,
// state3->4. Observed release: action29/flags2, mode0, dismiss1, state4->2.
// In the audited callback this release has no pump/button bookkeeping: it
// only falls through to the generic unhandled-input holster at +348C55.
// Never filter the OS button edge or the player's action queue.
inline bool IsUnintendedPumpReleaseHolster(int action, int flags,
    unsigned state, unsigned inputMode, unsigned dismissOnUnhandled)
{
    return action == 29 && flags == 2 && (state == 3 || state == 4)
        && inputMode == 0 && dismissOnUnhandled == 1;
}
}
