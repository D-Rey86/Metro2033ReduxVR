// Called by the shared once-per-frame snapshot, independently guarded so an
// unreadable camera never invalidates the accepted hand/inventory observation.
static BYTE *sNativeScriptedCameraModule = NULL;
static bool ReadNativeScriptedCameraState(void *player)
{
    if (!sNativeScriptedCameraModule)
        sNativeScriptedCameraModule = (BYTE *)GetModuleHandleA(NULL);
    __try {
        BYTE *base = sNativeScriptedCameraModule;
        static int supported = -1;
        if (!base || !player)
            return false;
        if (supported < 0) {
            static const BYTE setterSignature[] = {
                0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,
                0x48,0x89,0x7c,0x24,0x18,0x41,0x56,0x48,0x83,0xec,0x30
            };
            supported = memcmp(base + 0x3AA130, setterSignature,
                sizeof(setterSignature)) == 0;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
            if (NativeGameBuild::ExperimentalNextGen()) {
                static const BYTE nextSetter[] = {
                    0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,
                    0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xEC,0x30
                };
                supported = memcmp(base + 0x393EB0, nextSetter, sizeof(nextSetter)) == 0;
            }
#endif
        }
        if (!supported)
            return false;
        BYTE *p = (BYTE *)player;
        BYTE *camera = *(BYTE *volatile *)(p + 0x640);
        if (!camera || *(void **)(camera + 0x30) != player)
            return false;
        const LONG stateIndex = *(volatile LONG *)(camera + 0x68);
        if (stateIndex != 5)
            return false;
        BYTE *state = *(BYTE *volatile *)(camera + 0x60); // +38 + 5*8
        DWORD_PTR stateVtable = 0xB44E40;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if (NativeGameBuild::ExperimentalNextGen()) stateVtable = 0xB909C0;
#endif
        if (!state || *(void **)state != base + stateVtable
            || !*(void **)(state + 0x108))
            return false;
        MemoryBarrier();
        const bool coherent = camera == *(BYTE *volatile *)(p + 0x640)
            && *(void **)(camera + 0x30) == player
            && stateIndex == *(volatile LONG *)(camera + 0x68)
            && state == *(BYTE *volatile *)(camera + 0x60);
        return NativeScriptedAssembly::OwnsCameraState(coherent, stateIndex);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
