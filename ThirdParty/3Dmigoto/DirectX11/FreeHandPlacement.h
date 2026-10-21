#pragma once

namespace FreeHandPlacement {
// Saved free-hand offsets are authored in the settled controller's game-space
// chart. Rotate them by the same physical delta as the hand, before view
// pre-cancellation. Identity delta preserves every existing neutral calibration.
inline void RotateOffset(const float delta[9], const float saved[3], float out[3])
{
    for (unsigned r = 0; r < 3; ++r)
        out[r] = delta[r * 3] * saved[0] + delta[r * 3 + 1] * saved[1]
            + delta[r * 3 + 2] * saved[2];
}
}
