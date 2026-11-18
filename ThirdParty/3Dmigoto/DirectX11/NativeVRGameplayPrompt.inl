// Legacy's text token resolver can return a literal UTF-16 expansion instead
// of a font glyph. Both layout and draw call it, sharing the same wrap metrics.
using NativePromptResolver = int (__fastcall*)(const wchar_t**, const wchar_t**, wchar_t*, unsigned*, unsigned*);
static NativePromptResolver sNativePromptResolver = nullptr;

static int __fastcall ResolveVRGameplayPrompt(const wchar_t** text, const wchar_t** next,
    wchar_t* expansion, unsigned* style, unsigned* spaces) {
    const wchar_t* start = *text;
    const int original = sNativePromptResolver(text, next, expansion, style, spaces);
    if (original <= 0 || *start != L'<' || !sVRSystem || IsNativeMenuInputActive()) return original;
    const auto& settings = VRMenu::GetSettings();
    if (settings.gamepadMode) return original;

    const auto extent = *next - start;
    if (extent < 3 || extent > 34 || start[extent - 1] != L'>') return original;
    const wchar_t* token = start + 1;
    const auto size = static_cast<std::size_t>(extent - 2);
#if defined(METRO_VR_GAMEPLAY_PROMPTS)
    VRGameplayPrompt::Controls controls;
    controls.leftDominant = VRMenu::LeftHandedActive();
    controls.swapSticks = settings.swapAnalogSticks;
    controls.support = sPromptControllerStyles[0].load(std::memory_order_relaxed);
    controls.weapon = sPromptControllerStyles[1].load(std::memory_order_relaxed);
    if (VRGameplayPrompt::Token(token, size, "xpad_left_thumb")) {
#if defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
        controls.trolley = MountedTurretTrolleyControlsActive();
#endif
        controls.weaponWheel = IsWeaponInventoryHeld();
    }
    const wchar_t* label = VRGameplayPrompt::Label(token, size, controls);
#else
    const wchar_t* label = VRGameplayPrompt::GripLabel(token, size);
#endif
    if (!label) return original;
    std::memcpy(expansion, label, (std::wcslen(label) + 1) * sizeof(wchar_t));
    return 0x112; // Native literal text, also used by timer and localized action expansions.
}

static void InstallVRGameplayPromptHook() {
    static bool installed = false;
    if (installed) return;
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    constexpr unsigned resolverRva = 0x672c40;
    constexpr BYTE entry[] = {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,
        0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x00,0xfc,0xff,0xff};
    constexpr BYTE literalReturn[] = {0xb8,0x12,0x01,0x00,0x00,0xeb,0x5b,0x41,0x8b,0x41,0x08,0xeb};
    if (!base || std::memcmp(base + resolverRva, entry, sizeof(entry)) != 0
        || std::memcmp(base + 0x6734bd, literalReturn, sizeof(literalReturn)) != 0) return;
    SIZE_T id = 0;
    installed = true;
    const DWORD error = cHookMgr.Hook(&id, reinterpret_cast<LPVOID*>(&sNativePromptResolver),
        base + resolverRva, ResolveVRGameplayPrompt);
    LogInfo("VR prompt resolver: hook result=%lu\n", error);
}
