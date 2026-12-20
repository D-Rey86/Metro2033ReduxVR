// Included inside VRPose after the normal submission and input paths.
// Let the map loader finish before requesting the native video thread's
// normal exit. An earlier request can render partially loaded resources.
// Forward the real result until Metro has finished its own shutdown.
static bool (*sStartupMoviePlaying)(const void*) = nullptr;
static BYTE* sStartupImage = nullptr;
static bool StartupMoviePlaying(const void* player)
{
    const bool playing = sStartupMoviePlaying(player);
    BYTE* const base = sStartupImage;
    if (playing && _ReturnAddress() == base + 0x67f26b) {
        volatile BYTE* state = base + 0xd03b3a;
        if (!state[0] && !state[2] && state[3] == 1 && !state[4]
            && *reinterpret_cast<const volatile DWORD*>(base + 0xd366f4) == 1
            && *reinterpret_cast<const volatile WORD*>(base + 0xd278a0) == 0)
            _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(base + 0xd03b3b), 1, 0);
    }
    return playing;
}

// Called once at first present. Keep Windows activation, cursor handling,
// audio and explicit pauses intact. Change only the two focus decisions.
void ConfigureBackgroundPlay()
{
    if (!sVRSystem) return;
    if (!VRMenu::GetSettings().runInBackground) {
        CompatibilityLog("run_in_background=off\n");
        return;
    }
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!base) return;
    // Inactive tick normally skips the renderer dispatch at vtable +0x1a0.
    static constexpr BYTE render[] = {
        0x40,0x38,0xb7,0xb4,0,0,0,0x75,0x1c,0x40,0x38,0x35,0xfb,0xc5,0x6b,0,
        0x75,0x13,0x48,0x8b,0x0d,0x78,0xc0,0x6b,0,0xba,2,0,0,0,0xe8,0xbe,0xff,0x29,0,
        0xeb,0x12,0x48,0x8b,0x0d,0x45,0x9f,0x6b,0,0x33,0xd2,0x48,0x8b,1,0xff,0x90,0xa0,1,0,0
    };
    // Deactivation separately requests "mainmenu". Jump past just that request.
    static constexpr BYTE pause[] = {
        0x84,0xc9,0x74,0x25,0x48,0x8b,0x0d,0xb3,0x8a,0x6a,0,0x48,0x85,0xc9,0x75,0x0c,
        0xe8,0x99,0x34,0xff,0xff,0x48,0x8b,0x0d,0xa2,0x8a,0x6a,0,0x48,0x8b,1,
        0x48,0x8d,0x15,0x68,0x30,0x58,0,0xff,0x50,0x48,0x48,0x8b,0x0d,0x56,0x8a,0x6a,0,
        0xb2,1,0x48,0x8b,1,0xff,0x50,0x30
    };
    const auto matches = [base](DWORD offset, const void* expected, SIZE_T size) {
        BYTE bytes[64];
        return size <= sizeof(bytes) && ReadProcessMemory(GetCurrentProcess(), base + offset,
            bytes, size, nullptr) && !memcmp(bytes, expected, size);
    };
    if (!matches(0x647e9f, render, sizeof(render)) || !matches(0x659372, pause, sizeof(pause))
        || !matches(0xbdc400, "mainmenu", sizeof("mainmenu"))) {
        CompatibilityLog("run_in_background=unavailable focus layout mismatch\n");
        return;
    }
    BYTE* draw = base + 0x647ea6;
    BYTE* menu = base + 0x659374;
    DWORD oldDraw, oldMenu, ignored;
    if (!VirtualProtect(draw, 1, PAGE_EXECUTE_READWRITE, &oldDraw)) {
        CompatibilityLog("run_in_background=unavailable renderer protection\n");
        return;
    }
    const bool ready = VirtualProtect(menu, 1, PAGE_EXECUTE_READWRITE, &oldMenu) != FALSE;
    if (ready) {
        *draw = *menu = 0xeb; // same relative targets, unconditional short jumps
        FlushInstructionCache(GetCurrentProcess(), draw, 1);
        FlushInstructionCache(GetCurrentProcess(), menu, 1);
        VirtualProtect(menu, 1, oldMenu, &ignored);
    }
    VirtualProtect(draw, 1, oldDraw, &ignored);
    CompatibilityLog("run_in_background=%s\n", ready ? "on" : "unavailable menu protection");
}

void SkipStartupVideoIfRequested()
{
    if (!sVRSystem || !IsStartupIntro() || !VRMenu::GetSettings().skipStartupVideo) return;
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!base) return;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const auto size = nt->OptionalHeader.SizeOfImage;
    if (size != 0x013ca000 && size != 0x01358000) return;
    // Both Legacy builds use the same stop request, polling loop and
    // initial 2033\legal selector. Do not touch other videos or builds.
    static constexpr BYTE stop[] = {0xc6,0x05,0x15,0xb9,0x4e,0,1,0x0f,0xb6,5,0x10,0xb9,0x4e,0};
    static constexpr BYTE poll[] = {0x0f,0xb6,0x0d,0x57,0xb0,0x4e,0,0x84,0xc9,0x0f,0x84,0x44};
    static constexpr BYTE legal[] = {0x4c,0x8d,5,0x6a,0x34,0x3f,0,0x48,0x8d,0x8d,0x90,3};
    if (memcmp(base+0x81821f,stop,sizeof(stop)) || memcmp(base+0x818add,poll,sizeof(poll))
        || memcmp(base+0x818337,legal,sizeof(legal))) return;
    // Only the startup wait loop calls this site, after maploader_resources.
    static constexpr BYTE wait[] = {0x48,0x8b,0x0d,0xae,0x2b,0x68,0,0x48,0x8b,0x01,
        0xff,0x90,0xc0,0x01,0,0,0x84,0xc0,0x75,0x91};
    static constexpr BYTE predicate[] = {0x83,0x3d,0x49,0x8d,0x4e,0,0,0x75,0x27,0x80,0x3d,0x0a,0xb4,0x4e,0,0};
    if (memcmp(base + 0x67f25b, wait, sizeof(wait)) ||
        memcmp(base + 0x819090, predicate, sizeof(predicate)) ||
        *reinterpret_cast<BYTE* const*>(base + 0xc084f0) != base + 0x819090 ||
        base[0xd03b3d] != 1 || base[0xd03b3e] || sStartupImage) return;
    sStartupImage = base;
    SIZE_T hook = 0;
    cHookMgr.Hook(&hook, reinterpret_cast<LPVOID*>(&sStartupMoviePlaying),
        base + 0x819090, StartupMoviePlaying);
}

bool WelcomeAvailable()
{
    if (!sVRSystem || !IsStartupIntro() || IsOpenXRSelected() || sCompositorGivenUp ||
        !vr::VRCompositor() || !vr::VROverlay()) return false;
    wchar_t marker[2]{};
    if (GetEnvironmentVariableW(MetroVR::practiceReturnVariable,marker,2) ||
        GetEnvironmentVariableW(MetroVR::practiceRootVariable,marker,2) ||
        PracticeRangeSessionActive()) {
        CompatibilityLog("welcome=practice-bypass\n");
        return false;
    }
    return true;
}

static bool WelcomePump()
{
    // Service the window when Present runs on the message thread. Leave quit,
    // close and swap-chain resize to Metro after we release the borrowed panel.
    MSG msg{};
    for (int i=0;i<64 && PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);++i) {
        if (msg.message==WM_QUIT || msg.message==WM_CLOSE ||
            (msg.message==WM_SYSCOMMAND && (msg.wParam&0xfff0)==SC_CLOSE) ||
            (msg.message==WM_SIZE && msg.wParam!=SIZE_RESTORED)) return false;
        if (!PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) break;
        if (msg.message==WM_QUIT) { PostQuitMessage((int)msg.wParam); return false; }
        if ((msg.message==WM_KEYDOWN || msg.message==WM_KEYUP || msg.message==WM_CHAR)
                && msg.wParam==VK_RETURN) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

void WaitAtWelcome(IDXGISwapChain* chain,ID3D11Device* device,ID3D11DeviceContext* context,
    ID3D11Texture2D* panel)
{
    auto* compositor=vr::VRCompositor();
    if (!compositor || !chain || !panel || !device || !context) return;

    // Allocate the standard cinema backing through the normal startup path.
    // Reuse only that opaque-black texture below. Never advance the movie,
    // synthetic gamepad or stereo history while the sign is on screen.
    SubmitFrameToCompositor(chain,device,context,true);
    if (!sCompositorFramePacingEnabled || !sCompositorBlackView || !sCompositorTexture[1]) return;
    WaitForCompositorFrame();
    vr::Texture_t black{sCompositorTexture[1],vr::TextureType_DirectX,vr::ColorSpace_Auto};
    VRWelcome::Confirm confirm;
    const auto start=GetTickCount64();
    ULONGLONG lastGood=start, lastInput=start, nextPad=0, nextRight=0;
    bool shown=false, waiting=false;
    vr::TrackedDeviceIndex_t right=vr::k_unTrackedDeviceIndexInvalid;
    const char* reason="runtime-unavailable";
    while (WelcomePump()) {
        const auto now=GetTickCount64();
        if (!sCompositorBlackView || black.handle!=sCompositorTexture[1]) break;
        if (now-lastGood>8000 || now-lastInput>30000) break;
        // The OpenXR bridge can recreate the session while binding input.
        // Re-submit the cached texture like the regular menu. Its swapchain
        // belongs to the old session, even though the overlay handle survives.
        if ((!shown || sOpenXRBridgeActive) && sFrameRenderPosesValid) {
            if (!ShowMenuOverlay(panel,false,false,false,true)) break;
            shown=true;
        }
        const auto l=compositor->Submit(vr::Eye_Left,&black);
        const auto r=compositor->Submit(vr::Eye_Right,&black);
        WaitForCompositorFrame();
        if (!shown || l!=vr::VRCompositorError_None || r!=vr::VRCompositorError_None ||
                !sFrameRenderPosesValid) {
            confirm.Update(false,false);
            Sleep(10);
            continue;
        }
        if (!waiting) { CompatibilityLog("welcome=waiting\n"); waiting=true; }
        lastGood=now;
        if (right==vr::k_unTrackedDeviceIndexInvalid && now>=nextRight) {
            // Physical right A is independent of hand dominance.
            right=sVRSystem->GetTrackedDeviceIndexForControllerRole(vr::TrackedControllerRole_RightHand);
            nextRight=now+300;
        }
        vr::VRControllerState_t state{};
        const bool controller=right<vr::k_unMaxTrackedDeviceCount &&
            sVRSystem->GetControllerState(right,&state,sizeof(state));
        if (!controller) right=vr::k_unTrackedDeviceIndexInvalid;
        const bool a=controller && (state.ulButtonPressed&vr::ButtonMaskFromId(vr::k_EButton_A));
        XINPUT_STATE pad{};
        const bool padReady=trampoline_XInputGetState && now>=nextPad &&
            trampoline_XInputGetState(0,&pad)==ERROR_SUCCESS;
        if (!padReady && now>=nextPad) nextPad=now+500;
        DWORD foreground=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
        const bool enter=foreground==GetCurrentProcessId() && (GetAsyncKeyState(VK_RETURN)&0x8000);
        if (controller || padReady || enter) lastInput=now;
        if (confirm.Update(true,a || enter || (pad.Gamepad.wButtons&XINPUT_GAMEPAD_A))) {
            reason="continued";
            break;
        }
    }
    HideMenuOverlay();
    CompatibilityLog("welcome=%s duration_ms=%llu\n",reason,GetTickCount64()-start);
}
