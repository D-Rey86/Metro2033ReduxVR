// Called by the shared once-per-frame snapshot, independently guarded so an
// unreadable camera never invalidates the accepted hand/inventory observation.
static BYTE *sNativeScriptedCameraModule = NULL;
static NativeScriptedAssembly::CameraOwner ReadNativeScriptedCameraOwner(void *player)
{
    using NativeScriptedAssembly::CameraOwner;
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
        if (stateIndex != 5 && (stateIndex != 0 || !creatureAttachmentSupported))
            return CameraOwner::None;
        BYTE *volatile *slot = (BYTE *volatile *)(camera + 0x38 + stateIndex * sizeof(void *));
        BYTE *state = *slot;
        if (!state || *(void **)state != base + 0xB44E40)
            return CameraOwner::None;

        bool replacementDescriptor = false;
        using ManagedTarget = BYTE *volatile *;
        ManagedTarget attachmentRef = nullptr;
        BYTE *attached = nullptr;
        WORD joint = 0xFFFF;
        if (stateIndex == 5) {
            replacementDescriptor = *(void **)(state + 0x108) != nullptr;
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
                if (!visual || *(const void *const *)visual != base + 0xC0C310
                    || !WorldCollisionNative::ModelPrefix(
                        *(const BYTE *const *)(visual + 0x70), "dynamic\\monsters\\"))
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
        return NativeScriptedAssembly::CameraOwnership(coherent, stateIndex,
            replacementDescriptor, creatureJoint);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return CameraOwner::None;
    }
}
