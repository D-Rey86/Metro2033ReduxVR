#include "../ThirdParty/3Dmigoto/DirectX11/NativeScriptedAssembly.h"
#include <cstdio>

int main()
{
    struct Case { const char *name; bool layer, ui, weapon, expected; };
    const Case cases[] = {
        {"Riga opening", true, false, false, true},
        {"Front Line opening", true, false, false, true},
        {"Black Station opening", true, false, false, true},
        {"Church ride and walk", true, false, false, true},
        {"Riga town (two nested layers)", true, true, false, false},
        {"Church normal play (two nested layers)", true, true, false, false},
        {"D6 gameplay with camera effect", false, false, false, false},
        {"Black Station after animation", false, false, false, false},
        {"Published layer allows a weapon", true, false, true, false},
        {"Unpublished or unknown native layer", false, false, false, false}
    };
    unsigned checks = 0;
    for (const Case &c : cases) {
        if (NativeScriptedAssembly::PreserveHands(c.layer, c.ui, c.weapon) != c.expected) {
            std::printf("FAIL: %s\n", c.name); return 1;
        }
        ++checks;
    }
    // Native look update: targetFlags=1 persisted with delay=0 after its forced
    // segments. Neither that retained handle nor a destroyed forced target owns
    // the camera; flags=3/2 and a live target do (bone/root selection is separate).
    if (NativeScriptedAssembly::ForceLook(true, 1)
        || NativeScriptedAssembly::ForceLook(false, 2)
        || NativeScriptedAssembly::ForceLook(false, 3)
        || !NativeScriptedAssembly::ForceLook(true, 2)
        || !NativeScriptedAssembly::ForceLook(true, 3)) return 2;
    using NativeScriptedAssembly::CameraOwner;
    using NativeScriptedAssembly::CameraOwnership;
    for (int state = -1; state <= 6; ++state) {
        if (CameraOwnership(true, state, true, true) != (state == 5 ? CameraOwner::Replacement
            : state == 0 ? CameraOwner::CreatureAttachment : CameraOwner::None)) return 3;
        if (CameraOwnership(false, state, true, true) != CameraOwner::None) return 4;
    }
    if (CameraOwnership(true, 0, false, true) != CameraOwner::CreatureAttachment
        || CameraOwnership(true, 0, false, false) != CameraOwner::None
        || CameraOwnership(true, 5, false, true) != CameraOwner::None
        || CameraOwnership(true, 5, true, false) != CameraOwner::Replacement) return 8;
    if (CameraOwnership(true, 1, false, false, true) != CameraOwner::Ladder
        || CameraOwnership(false, 1, false, false, true) != CameraOwner::None
        || CameraOwnership(true, 2, false, false, true) != CameraOwner::None) return 9;
    if (!NativeScriptedAssembly::OwnsPerformanceCamera(true, true)
        || NativeScriptedAssembly::OwnsPerformanceCamera(false, true)
        || NativeScriptedAssembly::OwnsPerformanceCamera(true, false)
        || NativeScriptedAssembly::OwnsPerformanceCamera(false, false)) return 5;
    if (!NativeScriptedAssembly::IdleHandEffect(0x040C) || !NativeScriptedAssembly::IdleHandEffect(0x060C)
        || NativeScriptedAssembly::IdleHandEffect(0x1978) || NativeScriptedAssembly::IdleHandEffect(0x0E3C)
        || NativeScriptedAssembly::IdleHandEffect(0x0E08) || NativeScriptedAssembly::IdleHandEffect(0x0F38)
        || NativeScriptedAssembly::IdleHandEffect(0)) return 6;
    // Native footstep camera tracks can coexist with a locked inventory.
    // A track beside the eight slots and a missing track must be rejected.
    int tracks[9] = {};
    const void *configured[9] = {
        &tracks[0], &tracks[1], &tracks[2], &tracks[3],
        &tracks[4], &tracks[5], &tracks[6], &tracks[7], &tracks[8]
    };
    for (unsigned i = 0; i < 8; ++i)
        if (!NativeScriptedAssembly::FootstepTrack(&tracks[i], configured)) return 7;
    if (NativeScriptedAssembly::FootstepTrack(&tracks[8], configured)
        || NativeScriptedAssembly::FootstepTrack(nullptr, configured)
        || NativeScriptedAssembly::FootstepTrack(&tracks[0], nullptr)) return 7;
    std::printf("PASS: %u control/transition cases, 5 look cases, 20 camera ownership cases, 4 performance-camera cases, 11 footstep track cases\n", checks);
    return 0;
}
