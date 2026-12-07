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
    using namespace NativeChargerInput;
    if (!ShouldDispatch(Draw, true, false) || ShouldDispatch(Draw, true, true)
        || !ShouldDispatch(Stow, true, true) || ShouldDispatch(Stow, true, false)
        || ShouldDispatch(Draw, false, false) || ShouldDispatch(Stow, false, true)) return 7;
    if (!Released(1, 3, 0) || !Released(2, 3, 0) || !Released(3, 3, 0)) return 8;
    if (Released(3, 3, 1) || Released(3, 3, 2) || Released(3, 3, 3)) return 9;
    if (Released(2, 1, 0) || Released(1, 2, 0) || Released(3, 0, 0)) return 10;
    if (!Released(2, 3, 1) || !Released(1, 3, 2)) return 11;
    // Right draws first. Left takes over. Merely returning the right hand,
    // or entering the lever area with Grip already down, must not reattach.
    PumpGripPress press;
    unsigned held=0;
    const unsigned session=7;
    auto step=[&](bool leftOwner,bool down,bool near){
        const bool edge=press.Update(down);
        held=PumpGripSession(held,session,leftOwner,true,down,edge&&near);
        return held!=0;
    };
    if(step(false,true,true)||step(true,false,true)||step(true,false,true))return 12;
    if(step(true,true,false)||step(true,true,true)||step(true,false,true))return 13;
    if(!step(true,true,true)||!step(true,true,false))return 14;
    // Both hold, then left releases. Continue counting the right hand even
    // if ownership transfer needs another poll for a current tracking pose.
    if(Released(3,3,3)||Released(3,3,2)||Released(2,3,2))return 15;
    if(step(false,true,true)||!Released(2,3,0))return 16;
    if(PumpGripSession(session,session+1,true,true,true,false)
        ||PumpGripSession(session,session,true,false,true,false)
        ||PumpGripSession(session,session,true,true,false,false))return 17;
    std::printf("PASS: %u native charger input policy checks plus repeat/unknown cases (offline).\n", checks);
    return 0;
}
