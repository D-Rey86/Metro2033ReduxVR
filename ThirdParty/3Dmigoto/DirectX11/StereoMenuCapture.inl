// Included by VRPose.cpp. Only the one-launch Stereo alignment request
// can read back textures. Keep the files local, outside automatic text uploads.
static void CaptureStereoMenuPair(::ID3D11DeviceContext *context,
    ID3D11Texture2D *left, ID3D11Texture2D *right, int leftSource, int rightSource,
    bool explicitPose, const vr::HmdMatrix34_t *sharedPose)
{
    static ULONGLONG menuStart = 0;
    static bool attempted = false;
    if (attempted) return;
    if (!IsNativeMainMenuCached() || IsGameplayModeActive()) {
        menuStart = 0;
        return;
    }
    // The first distinct pairs still contain the title fade. Measure time
    // rather than counting pairs because AER and headset rates differ.
    const ULONGLONG now = GetTickCount64();
    if (!menuStart) menuStart = now;
    if (now - menuStart < 2500 || !left || !right || left == right || !G->vrStereoParamsValid)
        return;
    attempted = true;
    const wchar_t *folder = VRDiagnostics::reportFolder;
    if ((!CreateDirectoryW(folder, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) ||
        (GetFileAttributesW(folder) & FILE_ATTRIBUTE_REPARSE_POINT)) {
        CompatibilityLog("stereo_capture=folder_error\n");
        return;
    }
    const wchar_t *files[] = { L"vr_diagnostics\\stereo-left.jpg",
        L"vr_diagnostics\\stereo-right.jpg", L"vr_diagnostics\\stereo.txt" };
    // A metadata file is the completion marker. Never mix old and new eyes.
    for (int i = 2; i >= 0; --i) {
        if (!DeleteFileW(files[i]) && GetLastError() != ERROR_FILE_NOT_FOUND) {
            CompatibilityLog("stereo_capture=previous_file_locked\n");
            return;
        }
    }
    ID3D11Texture2D *eyes[] = {left, right};
    const int sources[] = {leftSource, rightSource};
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    HRESULT result = com == RPC_E_CHANGED_MODE ? S_OK : com;
    for (int eye = 0; eye < 2 && SUCCEEDED(result); ++eye) {
        result = DirectX::SaveWICTextureToFile(context, eyes[eye], GUID_ContainerFormatJpeg, files[eye]);
    }
    if (SUCCEEDED(com)) CoUninitialize();

    FILE *out = nullptr;
    if (SUCCEEDED(result) && !_wfopen_s(&out, files[2], L"wb")) {
        SYSTEMTIME utc{};
        GetSystemTime(&utc);
        fprintf(out, "utc=%04u-%02u-%02uT%02u:%02u:%02uZ\n", utc.wYear, utc.wMonth, utc.wDay,
            utc.wHour, utc.wMinute, utc.wSecond);
        fprintf(out, "Metro VR main menu, pre-compositor eye textures\nframe=%u openxr=%d render_mode=%d explicit_pose=%d\n",
            G->frame_no, int(sOpenXRBridgeActive), int(VRMenu::GetSettings().renderMode), int(explicitPose));
        auto row = [out](const char *name, const float *v, unsigned n) {
            fprintf(out, "%s", name);
            for (unsigned i = 0; i < n; ++i) fprintf(out, " %.9g", v[i]);
            fputc('\n', out);
        };
        for (int eye = 0; eye < 2; ++eye) {
            D3D11_TEXTURE2D_DESC desc{};
            eyes[eye]->GetDesc(&desc);
            fprintf(out, "eye=%s source=%d width=%u height=%u format=%u\n",
                eye ? "right" : "left", sources[eye], desc.Width, desc.Height, unsigned(desc.Format));
            row("projection_4x4", G->vrEyeProjection4x4[eye], 16);
            row("eye_offset_view", G->vrEyeOffsetView[eye], 3);
            const auto &pose = sharedPose ? *sharedPose : sEyeTexturePose[sources[eye]];
            for (auto &r : pose.m) row("render_head_pose_row", r, 4);
        }
        const bool written = !ferror(out);
        if (fclose(out) == 0 && written) {
            CompatibilityLog("stereo_capture=saved frame=%u\n", G->frame_no);
            return;
        }
    }
    for (auto file : files) DeleteFileW(file);
    CompatibilityLog("stereo_capture=failed image_hr=%08lx\n", result);
}
