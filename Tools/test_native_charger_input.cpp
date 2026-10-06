#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerInput.h"
#include <cstdio>

int main()
{
    unsigned checks = 0;
    for (int action = -1; action <= 100; ++action)
        for (int flags = 0; flags < 16; ++flags)
            for (unsigned state = 0; state < 256; ++state)
                for (unsigned mode = 0; mode < 3; ++mode)
                    for (unsigned dismiss = 0; dismiss < 3; ++dismiss) {
                        const bool expected = action == 29 && flags == 2
                            && (state == 3 || state == 4) && mode == 0 && dismiss == 1;
                        if (NativeChargerInput::IsUnintendedPumpReleaseHolster(
                            action, flags, state, mode, dismiss) != expected) return 1;
                        ++checks;
                    }
    // Independent presses remain forwarded after every release; no latched state.
    for (int pump = 0; pump < 10; ++pump) {
        if (NativeChargerInput::IsUnintendedPumpReleaseHolster(29, 1, 3, 0, 1)) return 2;
        if (!NativeChargerInput::IsUnintendedPumpReleaseHolster(29, 2, 4, 0, 1)) return 3;
        if (!NativeChargerInput::IsUnintendedPumpReleaseHolster(29, 2, 3, 0, 1)) return 4;
    }
    if (NativeChargerInput::IsUnintendedPumpReleaseHolster(29, 2, 4, 255, 1)) return 5;
    if (NativeChargerInput::IsUnintendedPumpReleaseHolster(29, 2, 4, 0, 255)) return 6;
    std::printf("PASS: %u native charger input policy checks plus repeat/unknown cases (offline).\n", checks);
    return 0;
}
