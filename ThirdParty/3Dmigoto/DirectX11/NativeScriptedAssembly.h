#pragma once

namespace NativeScriptedAssembly {
    inline bool IdleHandEffect(unsigned short flags)
    {
        return flags == 0x040C || flags == 0x060C;
    }

    inline bool FootstepTrack(const void *track, const void *const *configuredTracks)
    {
        if (!track || !configuredTracks)
            return false;
        for (unsigned i = 0; i < 8; ++i)
            if (track == configuredTracks[i])
                return true;
        return false;
    }

    // +2878B0 selects native camera state 5; +287A70 resets it to state 0.
    // This controls the source camera independently of the actor's forced-look
    // bit and of inventory restrictions. States 0..4 keep their existing routes.
    inline bool OwnsCameraState(bool coherentState, int stateIndex)
    {
        return coherentState && stateIndex == 5;
    }

    // The native full first-person animation can pitch the source camera while
    // its ordinary camera state (0) remains selected. Require both the validated
    // authored hand assembly and its native animation effector; effects during
    // ordinary weapons/town play do not gain ownership through this route.
    inline bool OwnsPerformanceCamera(bool authoredHands, bool animationEffector)
    {
        return authoredHands && animationEffector;
    }

    // Native inventory restrictions, not vector capacity/size or mouse-device
    // eligibility, distinguish the captured authored assemblies from town play.
    inline bool PreserveHands(bool coherentInventoryLayer,
        bool inventoryUiAllowed, bool weaponSlotAllowed)
    {
        return coherentInventoryLayer && !inventoryUiAllowed && !weaponSlotAllowed;
    }

    // +F78 is a shared look-target handle. Only +F92 bit 1 (mask 2) bypasses
    // the native timed/nonforced look checks; an expired target may remain set.
    inline bool ForceLook(bool liveTarget, unsigned char targetFlags)
    {
        return liveTarget && (targetFlags & 2) != 0;
    }
}
