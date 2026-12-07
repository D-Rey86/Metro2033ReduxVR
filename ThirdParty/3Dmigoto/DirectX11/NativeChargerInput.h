#pragma once

namespace NativeChargerInput {
enum Request { Toggle = 1, Draw, Stow };

inline bool ShouldDispatch(Request request, bool known, bool out)
{
    return request == Toggle || (known && out == (request == Stow));
}

// A Grip pressed elsewhere cannot attach later merely by entering contact.
struct PumpGripPress {
    bool previous=false;
    bool Update(bool down){
        const bool pressed=down&&!previous;
        previous=down;
        return pressed;
    }
};
inline unsigned PumpGripSession(unsigned held,unsigned session,bool leftOwner,bool tracked,
    bool down,bool pressedOnPump){
    return session&&leftOwner&&tracked&&down&&(held==session||pressedOnPump)?session:0;
}
inline bool Released(unsigned holding, unsigned tracked, unsigned grips)
{
    return (holding & tracked) && !(holding & grips);
}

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
