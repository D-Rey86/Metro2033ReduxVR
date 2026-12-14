// Included inside VRPose after the normal submission and input paths.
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
