// Called by the shared once-per-frame snapshot, independently guarded so an
// unreadable camera never invalidates the accepted hand/inventory observation.
static BYTE *sNativeScriptedCameraModule = NULL;
static NativeScriptedAssembly::CameraOwner ReadNativeScriptedCameraOwner(void *player,
    bool *separatePerformanceHands, bool restrictedHands)
{
    using NativeScriptedAssembly::CameraOwner;
    if (separatePerformanceHands) *separatePerformanceHands = false;
    if (!sNativeScriptedCameraModule)
        sNativeScriptedCameraModule = (BYTE *)GetModuleHandleA(NULL);
    __try {
        BYTE *base = sNativeScriptedCameraModule;
        static int supported = -1;
        static bool creatureAttachmentSupported = false;
        if (!base || !player)
            return CameraOwner::None;
        if (supported < 0) {
            static const BYTE setterSignature[] = {
                0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,
                0x48,0x89,0x7c,0x24,0x18,0x41,0x56,0x48,0x83,0xec,0x30
            };
            supported = memcmp(base + 0x3AA130, setterSignature,
                sizeof(setterSignature)) == 0;
            static const BYTE attachmentSignature[] = {
                0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,
                0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x02,0x48,0x8b,0xd9,
                0x48,0x8b,0x89,0xf0,0x00,0x00,0x00
            };
            creatureAttachmentSupported = supported
                && memcmp(base + 0x208EC0, attachmentSignature,
                    sizeof(attachmentSignature)) == 0;
        }
        if (!supported)
            return CameraOwner::None;
        BYTE *p = (BYTE *)player;
        BYTE *camera = *(BYTE *volatile *)(p + 0x640);
        if (!camera || *(void **)(camera + 0x30) != player)
            return CameraOwner::None;
        const LONG stateIndex = *(volatile LONG *)(camera + 0x68);
        if (stateIndex != 5 && stateIndex != 1 && (stateIndex != 0 || !creatureAttachmentSupported))
            return CameraOwner::None;
        BYTE *volatile *slot = (BYTE *volatile *)(camera + 0x38 + stateIndex * sizeof(void *));
        BYTE *state = *slot;
        if (!state || *(void **)state != base + (stateIndex==1 ? 0xC1DE70 : 0xB44E40))
            return CameraOwner::None;

        bool replacementDescriptor = false;
        using ManagedTarget = BYTE *volatile *;
        ManagedTarget attachmentRef = nullptr;
        ManagedTarget ladderRef = nullptr;
        BYTE *attached = nullptr;
        BYTE *ladder = nullptr;
        bool handPerformanceDummy = false;
        WORD joint = 0xFFFF;
        if (stateIndex == 5) {
            replacementDescriptor = *(void **)(state + 0x108) != nullptr;
        } else if (stateIndex == 1) {
            // Metro selects its dedicated ladder camera with this live
            // ladder target. The target uses the ordinary non-forced flag.
            ladderRef = *reinterpret_cast<ManagedTarget volatile *>(p + 0xF78);
            ladder = ladderRef ? *ladderRef : nullptr;
            if (!ladder || *reinterpret_cast<ManagedTarget *>(ladder) != ladderRef
                || *reinterpret_cast<const BYTE **>(ladder - 0xA0) != base + 0xA1EFD0)
                return CameraOwner::None;
        } else {
            // The attach action at +3A9520 sets the active controller's
            // managed target and joint through +208EC0. Detach clears both.
            attachmentRef = *reinterpret_cast<ManagedTarget volatile *>(state + 0xF0);
            joint = *(volatile WORD *)(state + 0xF8);
            attached = attachmentRef ? *attachmentRef : nullptr;
            if (!attached || joint == 0xFFFF || attached == p + 0xA0
                || *reinterpret_cast<ManagedTarget *>(attached) != attachmentRef)
                return CameraOwner::None;
            const BYTE *actor = attached - 0xA0;
            // The Depository Librarian uses this actor type. Other creature
            // models can use the same native bone attachment.
            if (*(const void *const *)actor != base + 0xA2B520) {
                const auto *visual = *(const BYTE *const *)(actor + 0x100);
                if (!visual || *(const void *const *)visual != base + 0xC0C310)
                    return CameraOwner::None;
                const auto *model = *(const BYTE *const *)(visual + 0x70);
                // These performances bind a separate animated rig to an ordinary
                // camera. Its hands can leave the frame before the camera detaches.
                const auto *name = *(const BYTE *const *)(actor + 0x1B0);
                // In Archives, dumm joint 1 carries the D6 search camera.
                // Its animated Stealth sleeves replace the player's Ranger
                // sleeves even when the two suit names cannot match.
                handPerformanceDummy = separatePerformanceHands && (joint == 0 || joint == 1)
                    && *(const void *const *)actor == base + 0xA102C0
                    && NativeEntityNameEquals(model, "dynamic\\objects\\box\\dummy_01")
                    && (joint == 1
                        ? (NativeEntityNameEquals(name, "dumm") && IsConnectedCampaignWorld("2033\\l27_archives"))
                            // eff_playerhands_new grabs the elevator frame while the
                            // ordinary controller idle effect is still running.
                            || (restrictedHands && NativeEntityNameEquals(name, "dummy_cutscene")
                                && IsFinalTowerWorld())
                        : (NativeEntityNameEquals(name, "cut_dummy") && IsConnectedCampaignWorld("2033\\l11_dry"))
                            // The grate and rescue rigs detach before the camera.
                            // Dead City also keeps that camera through weapon draw.
                            || (restrictedHands && NativeEntityNameEquals(name, "camera_0001")
                                && IsConnectedCampaignWorld("2033\\l00_intro"))
                            // The hood catch attaches eff_fake_hand to camera_dummy
                            // during no_move_rot, before the water inventory lock.
                            // The effect itself also exists during ordinary play.
                            || (NativeEntityNameEquals(name, "camera_dummy")
                                && IsDeadCityWorld() && NativeDeadCityHandTrackActive())
                            || (restrictedHands && NativeEntityNameEquals(name, "dummy_water_death")
                                && IsDeadCityWorld())
                            || (NativeEntityNameEquals(name, "dummy_first_scene") && IsConnectedCampaignWorld("2033\\l19_defence")));
                const auto* server = *reinterpret_cast<const BYTE *const *>(base + 0xD01EA8);
                const bool cavePerformanceDummy = server && *(const void *const *)actor == base + 0xA102C0
                    && NativeEntityNameEquals(*(const BYTE *const *)(actor + 0x1B0), "player_camera_dummy")
                    && NativeEntityNameEquals(model, "dynamic\\objects\\box\\dummy_01")
                    && NativeEntityNameEquals(*(const BYTE *const *)(server + 0x130), "2033\\l32_cave");
                if (!handPerformanceDummy && !cavePerformanceDummy
                    && !WorldCollisionNative::ModelPrefix(model, "dynamic\\monsters\\"))
                    return CameraOwner::None;
            }
        }
        MemoryBarrier();
        const bool coherent = camera == *(BYTE *volatile *)(p + 0x640)
            && *(void **)(camera + 0x30) == player
            && stateIndex == *(volatile LONG *)(camera + 0x68)
            && state == *slot;
        const bool creatureJoint = attachmentRef
            && attachmentRef == *reinterpret_cast<ManagedTarget volatile *>(state + 0xF0)
            && attached == *attachmentRef
            && joint == *(volatile WORD *)(state + 0xF8);
        const bool ladderTarget = ladderRef
            && ladderRef == *reinterpret_cast<ManagedTarget volatile *>(p + 0xF78)
            && ladder == *ladderRef;
        // This ladder leaves the Basic suit in a fixed weapon grip in
        // both directions. Keep other climbs (including animated ones)
        // and the ordinary ladder camera and input paths intact.
        if (separatePerformanceHands && coherent && ladderTarget
            && NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(ladder - 0xA0 + 0x1B0), "ladder_0002")
            && IsConnectedCampaignWorld("2033\\l11_dry"))
            *separatePerformanceHands = true;
        if (handPerformanceDummy) {
            *separatePerformanceHands = coherent && creatureJoint;
            return CameraOwner::None;
        }
        return NativeScriptedAssembly::CameraOwnership(coherent, stateIndex,
            replacementDescriptor, creatureJoint, ladderTarget);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return CameraOwner::None;
    }
}
