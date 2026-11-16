static void ClearNativeGasMaskParticles(void* player)
{
    // The stock mask-clear animation event reaches this thunk via 0x2AA700.
    // HUD selector 0xFE stops only emitters with wipe_particles enabled.
    // Keep the weapon animation state machine out of the tracked gesture.
    static constexpr BYTE entry[] = {
        0x48,0x8b,0x05,0x09,0xc2,0xb0,0x00,0x45,0x33,0xc0,0xb2,0xfe,
        0x48,0x8b,0x48,0x08,0x48,0x8b,0x01,0x48,0xff,0xa0,0x38,0x01,0x00,0x00
    };
    static constexpr BYTE hudThunk[] = {0x48,0x83,0xc1,0x68,0xe9,0xf7,0x1c,0x11,0x00};
    const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    if (!base || !player) return;
    __try {
        if (memcmp(base + 0x1F5C40, entry, sizeof(entry))
            || memcmp(base + 0x2A08D0, hudThunk, sizeof(hudThunk)))
            return;
        const auto* game = *reinterpret_cast<const BYTE* const*>(base + 0xD01E50);
        const auto* hud = game ? *reinterpret_cast<const BYTE* const*>(game + 8) : nullptr;
        const auto* vtable = hud ? *reinterpret_cast<const BYTE* const*>(hud) : nullptr;
        if (!vtable || *reinterpret_cast<const BYTE* const*>(vtable + 0x138) != base + 0x2A08D0)
            return;
        reinterpret_cast<void(*)(void*)>(base + 0x1F5C40)(player);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static void UpdateGasMaskWipe(const EquipmentSnapshot& snapshot, void* player,
    GasMaskWipe::AvailableHands enabled)
{
    static GasMaskWipe::Swipe swipes[2];
    static void* previousPlayer = nullptr;
    static unsigned long long epoch = 0;
    static unsigned recenter = 0;
    static vr::TrackedDeviceIndex_t previousDevices[2] = {
        vr::k_unTrackedDeviceIndexInvalid, vr::k_unTrackedDeviceIndexInvalid
    };
    const bool trackingChanged = player != previousPlayer || snapshot.body.epoch != epoch
        || snapshot.recenter != recenter;
    previousPlayer = player;
    epoch = snapshot.body.epoch;
    recenter = snapshot.recenter;

    const bool tracked[2] = {snapshot.leftValid, snapshot.rightValid};
    const float* poses[2] = {snapshot.left, snapshot.right};
    const vr::TrackedDeviceIndex_t devices[2] = {sChargerInputLeftIndex, sHealingInputRightIndex};
    const auto now = (enabled[0] || enabled[1]) ? GetTickCount64() : 0;
    bool wiped = false;
    for (unsigned i = 0; i < 2; ++i) {
        const bool active = enabled[i] && tracked[i];
        if (!active || trackingChanged || devices[i] != previousDevices[i])
            swipes[i].Reset();
        previousDevices[i] = devices[i];
        if (active) {
            const auto* hand = poses[i];
            wiped |= swipes[i].Update(snapshot.head, {hand[3], hand[7], hand[11]}, now);
        }
    }
    if (wiped
        && !IsPauseMenuExpected() && !IsInventoryMenuHeld() && !IsJournalPresented()
        && (!ScriptedHandPerformanceActive() || NativeUnarmedControllerHands()))
        ClearNativeGasMaskParticles(player);
}
