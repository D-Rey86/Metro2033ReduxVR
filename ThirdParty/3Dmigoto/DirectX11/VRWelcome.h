#pragma once

// One sign per ordinary VR launch. The runtime owns the poses and handles
// the input. This latch only consumes a fresh, visible press and release.
namespace VRWelcome {
struct Confirm {
    bool armed = false, pressed = false;
    bool Update(bool visible, bool down) {
        if (!visible) { armed = pressed = false; return false; }
        if (!down && pressed) return true;
        if (!down) armed = true;
        if (armed && down) pressed = true;
        return false;
    }
};
}
