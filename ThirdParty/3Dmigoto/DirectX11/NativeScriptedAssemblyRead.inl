// Included inside VRPose. Bounded native reads are shared once per render frame.
using NativeReparentEntity = void *(__fastcall *)(BYTE *, void *, void *, const BYTE *);
static NativeReparentEntity sNativeReparentEntity = nullptr;
static PVOID volatile sTrolleyBoardingPlayer = nullptr;
static volatile LONG sTrolleyBoardingDetachFrame = -1;
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
namespace ImmersivePickup {static bool BlockStockWeaponPickup(BYTE*,const void*,const void*);}
#endif

static bool NativeEntityNameEquals(const BYTE *name, const char *expected, size_t length)
{
    return name && *reinterpret_cast<const DWORD *>(name + 0xC) == length
        && memcmp(name + 0x14, expected, length) == 0;
}

template<size_t N>
static bool NativeEntityNameEquals(const BYTE *name, const char (&expected)[N])
{
    return NativeEntityNameEquals(name, expected, N - 1);
}

static void * __fastcall ObserveNativeTrolleyBoardingHands(BYTE *child,
    void *result, void *parentRef, const BYTE *flags)
{
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
    if(result&&ImmersivePickup::BlockStockWeaponPickup(child,parentRef,_ReturnAddress())){
        *static_cast<void**>(result)=nullptr;
        return result;
    }
#endif
    void *nativeResult = sNativeReparentEntity(child, result, parentRef, flags);
    __try {
        const BYTE *base = sNativeCameraOwnershipBase;
        if (!child || *reinterpret_cast<const BYTE **>(child) != base + 0xA175B0
            || !NativeEntityNameEquals(*reinterpret_cast<const BYTE **>(child + 0x1B0),
                "players_hands_0012"))
            return nativeResult;
        const BYTE *visual = *reinterpret_cast<const BYTE **>(child + 0x100);
        if (!visual || !NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(visual + 0x70),
                "dynamic\\hud\\hand\\stealth_suit_cs"))
            return nativeResult;

        // Read the parent published by the native attachment operation. The
        // managed reference points at the entity's embedded payload (+0xA0).
        const BYTE *const *ref = *reinterpret_cast<const BYTE *const **>(child + 0x118);
        const BYTE *parent = ref && *ref ? *ref - 0xA0 : nullptr;
        void *player = nullptr;
        if (parent && *reinterpret_cast<const BYTE *const *>(parent) == base + 0xA1B030
            && NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(parent + 0x1B0),
                "actor_drezina")
            && ResolveMetroPlayer(&player) && player) {
            InterlockedExchange(&sTrolleyBoardingDetachFrame, -1);
            InterlockedExchangePointer(&sTrolleyBoardingPlayer, player);
        } else if (G && InterlockedCompareExchangePointer(&sTrolleyBoardingPlayer, nullptr, nullptr)) {
            // The backend can still draw the queued world hands one frame
            // after the native detach. Later reparent operations must not
            // extend this render handoff.
            InterlockedCompareExchange(&sTrolleyBoardingDetachFrame, LONG(G->frame_no), -1);
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    return nativeResult;
}

static void InstallNativeTrolleyBoardingHandsObserver(BYTE *base)
{
    static const BYTE signature[] = {
        0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x57,0x48,0x83,0xEC,0x38
    };
    BYTE *reparent = base + 0x6B1040;
    if (memcmp(reparent, signature, sizeof(signature)) != 0)
        return;
    SIZE_T hookId = 0;
    cHookMgr.Hook(&hookId, reinterpret_cast<LPVOID *>(&sNativeReparentEntity),
        reparent, ObserveNativeTrolleyBoardingHands);
}

struct NativeScriptedAssemblySnapshot {
    bool hands;
    bool forcedLook;
    bool scriptedCamera;
    bool unarmedControllerHands;
    bool trolleyBoardingHands;
    bool scriptedCameraState;
    bool ladderHands;
    bool separatePerformanceHands;
};

static const NativeScriptedAssemblySnapshot &ReadNativeScriptedAssembly()
{
    static NativeScriptedAssemblySnapshot cached = {};
    static unsigned frame = 0xFFFFFFFF;
    static void *lastPlayer = NULL;
    static unsigned quietFrames = 0;
    if (!G) {
        cached = NativeScriptedAssemblySnapshot();
        lastPlayer = NULL;
        quietFrames = 0;
        return cached;
    }
    if (frame == G->frame_no)
        return cached;
    frame = G->frame_no;
    NativeScriptedAssemblySnapshot next = {};
    void *player = NULL;
    if (!IsGameplayModeActive() || !ResolveMetroPlayer(&player) || !player) {
        lastPlayer = NULL;
        quietFrames = 0;
        cached = next;
        InterlockedExchangePointer(&sTrolleyBoardingPlayer, nullptr);
        return cached;
    }
    if (lastPlayer != player) {
        cached.hands = false;
        quietFrames = 0;
        lastPlayer = player;
    }
    bool weaponRestrictionWithoutTarget = false;
    __try {
        BYTE *base = (BYTE *)GetModuleHandleA(NULL);
        static int supported = -1;
        if (supported < 0) {
            static const BYTE pushSignature[] = {0x48,0x89,0x5c,0x24,0x20,0x55,0x48,0x83,0xec,0x40};
            static const BYTE lookSignature[] = {0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x02};
            supported = base
                && memcmp(base + 0x1FCAA0, pushSignature, sizeof(pushSignature)) == 0
                && memcmp(base + 0x28CCE0, lookSignature, sizeof(lookSignature)) == 0;
        }
        if (supported) {
            BYTE *p = (BYTE *)player;
            void **target = *(void **volatile *)(p + 0xF78);
            const BYTE targetFlags = *(volatile BYTE *)(p + 0xF92);
            const bool liveTarget = target && *(void *volatile *)target != NULL;
            MemoryBarrier();
            next.forcedLook = target == *(void **volatile *)(p + 0xF78)
                && NativeScriptedAssembly::ForceLook(liveTarget, targetFlags);

            // +15C8 vector, +15D0 capacity, +15D2 size, +15DC lock.
            // Entries are 24 bytes; +0 is the inventory restriction node, +8
            // allow_inventory_ui, +C torchlight, +10 slot/input restriction.
            const LONG lock = *(volatile LONG *)(p + 0x15DC);
            BYTE *entries = *(BYTE *volatile *)(p + 0x15C8);
            const WORD capacity = *(volatile WORD *)(p + 0x15D0);
            const WORD count = *(volatile WORD *)(p + 0x15D2);
            if (lock == 0 && entries && count > 0 && count <= capacity) {
                BYTE *entry = entries + (count - 1) * 24;
                BYTE *owner = *(BYTE *volatile *)entry;
                const DWORD inventoryUi = *(volatile DWORD *)(entry + 8);
                const DWORD torchlight = *(volatile DWORD *)(entry + 12);
                // Validate the traced native inventory-node type before reading
                // its slots. Native setters publish contents before vector size.
                if (owner && *(void **)owner == base + 0xB5C020
                    && inventoryUi <= 1 && torchlight <= 1) {
                    const BYTE ui = *(volatile BYTE *)(owner + 0x81);
                    const BYTE light = *(volatile BYTE *)(owner + 0x82);
                    const bool weaponSlot = owner[0x68] || owner[0x69]
                        || owner[0x6A] || owner[0x78]; // knife, secondary, primary 1/2
                    MemoryBarrier();
                    const bool coherent = *(volatile LONG *)(p + 0x15DC) == 0
                        && entries == *(BYTE *volatile *)(p + 0x15C8)
                        && capacity == *(volatile WORD *)(p + 0x15D0)
                        && count == *(volatile WORD *)(p + 0x15D2)
                        && owner == *(BYTE *volatile *)entry
                        && inventoryUi == ui && torchlight == light;
                    next.hands = NativeScriptedAssembly::PreserveHands(
                        coherent, ui != 0, weaponSlot);
                    weaponRestrictionWithoutTarget = coherent && !weaponSlot && !liveTarget;
                }
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        next = NativeScriptedAssemblySnapshot();
        weaponRestrictionWithoutTarget = false;
    }
    const auto cameraOwner = ReadNativeScriptedCameraOwner(player, &next.separatePerformanceHands, next.hands);
    next.scriptedCameraState = cameraOwner == NativeScriptedAssembly::CameraOwner::Replacement;
    next.ladderHands = cameraOwner == NativeScriptedAssembly::CameraOwner::Ladder;
    // Match the existing three-frame ownership handoff without carrying it into
    // another player/level. Camera release remains in the existing camera latch.
    if (next.hands)
        quietFrames = 0;
    else if (cached.hands && ++quietFrames < 3)
        next.hands = true;
    next.scriptedCamera = cameraOwner != NativeScriptedAssembly::CameraOwner::None
        || NativeScriptedAssembly::OwnsPerformanceCamera(next.hands,
            InterlockedCompareExchange(&sObservedNativePerformanceCamera, 0, 0) != 0);
#if defined(METRO_WEAPON_HOLSTER)
    // Hunter, Chase and Black Station can retain an inventory restriction
    // after the authored hand effect has gone. An empty primary and only
    // the measured idle/footstep effects let the controller render the free hands.
    const LONG controllerEffects = InterlockedCompareExchange(&sControllerHandEffectsFrame, 0, 0);
    if (weaponRestrictionWithoutTarget && !next.separatePerformanceHands && !next.forcedLook && !next.scriptedCamera
        && controllerEffects != -1 && G->frame_no - unsigned(controllerEffects) <= 2
        && !VRMenu::GetSettings().gamepadMode) {
        WeaponNativeSnapshot weapon = {};
        EquipmentSnapshot equipment = {};
        next.unarmedControllerHands = ReadWeaponNative(player, &weapon, sNativeScriptedCameraModule)
            && WeaponHolster::EmptyPrimary(weapon.kind, weapon.state)
            && !NativeScriptedViewmodelActive()
            // The native viewmodel can ask before this frame's input update.
            && GetEquipmentSnapshot(equipment, 1) && (equipment.leftValid || equipment.rightValid);
    }
#endif
    if (next.hands && InterlockedCompareExchangePointer(&sTrolleyBoardingPlayer, nullptr, nullptr) == player) {
        const LONG detached = InterlockedCompareExchange(&sTrolleyBoardingDetachFrame, 0, 0);
        next.trolleyBoardingHands = detached == -1 || G->frame_no - unsigned(detached) <= 1;
        if (!next.trolleyBoardingHands)
            InterlockedCompareExchangePointer(&sTrolleyBoardingPlayer, nullptr, player);
    }
    cached = next;
    return cached;
}

bool NativeScriptedHandAssemblyActive()
{
    const auto& native = ReadNativeScriptedAssembly();
    return native.hands && !native.unarmedControllerHands;
}

bool NativeUnarmedControllerHands()
{
    return ReadNativeScriptedAssembly().unarmedControllerHands;
}

bool NativeCameraUsesSeparateHands()
{
    return ReadNativeScriptedAssembly().separatePerformanceHands;
}

bool DeadCityRescueCameraActive()
{
    return NativeCameraUsesSeparateHands() && IsDeadCityWorld();
}

bool NativeScriptedSeparateHandsActive()
{
    const LONG trackFrame = sNativeSeparateHandsFrame;
    return G && trackFrame != -1 && G->frame_no - unsigned(trackFrame) <= 1
        && NativeScriptedHandAssemblyActive();
}

bool NativeTrolleyBoardingHandsActive()
{
    return ReadNativeScriptedAssembly().trolleyBoardingHands;
}

bool NativeScriptedReplacementCameraActive()
{
    return ReadNativeScriptedAssembly().scriptedCameraState;
}

bool NativeLadderHandsActive()
{
    return ReadNativeScriptedAssembly().ladderHands;
}
