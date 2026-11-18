#include "RuntimeChoice.h"
#include "LegacyLaunch.h"

#include <shellapi.h>
#include <tlhelp32.h>
#include <string>

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

constexpr int steamButtonId = 100;
constexpr int openXRButtonId = 101;
constexpr int metroOfxrId = 102;
constexpr UINT_PTR startupTimer = 1;

struct Launcher {
    std::filesystem::path directory;
    HWND steamButton = nullptr;
    HWND openXRButton = nullptr;
    HWND metroOfxr = nullptr;
    HWND activeRuntime = nullptr;
    HWND status = nullptr;
    HFONT font = nullptr;
    ULONGLONG launchStarted = 0;
};

std::filesystem::path ActiveOpenXRManifest()
{
    wchar_t value[32768];
    DWORD bytes = sizeof(value);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime",
            RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, value, &bytes) != ERROR_SUCCESS)
        return {};
    std::filesystem::path path(value);
    std::error_code error;
    return path.is_absolute() && std::filesystem::is_regular_file(path, error) ? path : std::filesystem::path{};
}

std::wstring RuntimeLabel(const std::filesystem::path& manifest)
{
    const auto name = manifest.stem().wstring();
    if (_wcsicmp(name.c_str(), L"steamxr_win64") == 0)
        return L"SteamVR";
    if (_wcsicmp(name.c_str(), L"virtualdesktop-openxr") == 0)
        return L"Virtual Desktop (VDXR)";
    if (_wcsicmp(name.c_str(), L"oculus_openxr_64") == 0)
        return L"Meta Link";
    return name;
}

void RefreshRuntime(Launcher& ui)
{
    const auto manifest = ActiveOpenXRManifest();
    const auto text = manifest.empty() ? L"Set the active OpenXR runtime in your headset software."
        : L"Active OpenXR runtime: " + RuntimeLabel(manifest);
    SetWindowTextW(ui.activeRuntime, text.c_str());
}

void RefreshMetroOfxr(Launcher& ui)
{
    const bool available = MetroVR::HasBundledOfxr(ui.directory);
    const bool enabled = available && MetroVR::ReadBundledOfxr(ui.directory / MetroVR::settingsName);
    EnableWindow(ui.metroOfxr, available && !ui.launchStarted);
    SendMessageW(ui.metroOfxr, BM_SETCHECK, enabled ? BST_CHECKED : BST_UNCHECKED, 0);
}

void SaveMetroOfxr(Launcher& ui)
{
    if (!MetroVR::HasBundledOfxr(ui.directory) || ui.launchStarted)
        return;
    const auto path = ui.directory / MetroVR::settingsName;
    const bool enabled = SendMessageW(ui.metroOfxr, BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (!WritePrivateProfileStringW(MetroVR::settingsSection, MetroVR::bundledOfxrKey,
            enabled ? L"1" : L"0", path.c_str())) {
        RefreshMetroOfxr(ui);
        SetWindowTextW(ui.status, L"Could not save the frame generation setting.");
        return;
    }
    SetWindowTextW(ui.status, enabled ? L"Saved for the next OpenXR launch. Use True Stereo."
                                    : L"Metro OFXR disabled for the next launch.");
}

bool MetroRunning()
{
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;
    PROCESSENTRY32W process{};
    process.dwSize = sizeof(process);
    bool found = false;
    for (BOOL available = Process32FirstW(snapshot, &process); available;
         available = Process32NextW(snapshot, &process)) {
        if (_wcsicmp(process.szExeFile, L"metro.exe") == 0) {
            found = true;
            break;
        }
    }
    CloseHandle(snapshot);
    return found;
}

void Launch(HWND window, Launcher& ui, MetroVR::Backend backend)
{
    if (ui.launchStarted)
        return;
    if (MetroRunning()) {
        SetWindowTextW(ui.status, L"Exit Metro before starting another VR session.");
        return;
    }
    const auto legacy = MetroVR::CheckLegacyInstall(ui.directory.wstring());
    const bool gog = legacy.store == MetroVR::LegacyStore::Gog;
    if (legacy.status != MetroVR::LegacyLaunchStatus::Ready) {
        SetWindowTextW(ui.status, gog ? L"Select the Legacy version in GOG GALAXY to play in VR."
                                     : L"Select the Legacy version in Steam to play in VR.");
        MetroVR::ShowLegacyLaunchBlock(window, legacy);
        return;
    }
    if (backend == MetroVR::Backend::OpenXR && ActiveOpenXRManifest().empty()) {
        RefreshRuntime(ui);
        SetWindowTextW(ui.status, L"Windows could not find an active OpenXR runtime.");
        return;
    }
    std::error_code error;
    if (!std::filesystem::is_regular_file(ui.directory / L"metro.exe", error) ||
        !std::filesystem::is_regular_file(ui.directory / L"openvr_api.dll", error) ||
        !std::filesystem::is_regular_file(ui.directory / MetroVR::BackendLibrary(backend), error)) {
        SetWindowTextW(ui.status, L"Install the launcher and its VR libraries in the game folder.");
        return;
    }
    const auto settings = ui.directory / MetroVR::settingsName;
    const auto previous = MetroVR::ReadBackend(settings);
    const auto name = backend == MetroVR::Backend::OpenXR ? L"OpenXR" : L"SteamVR";
    if (!WritePrivateProfileStringW(MetroVR::settingsSection, MetroVR::runtimeKey, name, settings.c_str())) {
        SetWindowTextW(ui.status, L"Could not save the runtime choice in the game folder.");
        return;
    }

    const auto game = ui.directory / L"metro.exe";
    const auto result = gog
        ? ShellExecuteW(window, L"open", game.c_str(), nullptr, ui.directory.c_str(), SW_SHOWNORMAL)
        : ShellExecuteW(window, L"open", L"steam://run/286690", nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32) {
        const auto previousName = previous == MetroVR::Backend::OpenXR ? L"OpenXR" : L"SteamVR";
        WritePrivateProfileStringW(MetroVR::settingsSection, MetroVR::runtimeKey, previousName, settings.c_str());
        SetWindowTextW(ui.status, gog ? L"Couldn't start Metro. Verify the game files in GOG GALAXY."
                                     : L"Couldn't start Metro through Steam. Open Steam and try again.");
        return;
    }
    SetWindowTextW(ui.status, gog ? L"Starting Metro…" : L"Starting Metro through Steam…");
    EnableWindow(ui.steamButton, FALSE);
    EnableWindow(ui.openXRButton, FALSE);
    ui.launchStarted = GetTickCount64();
    EnableWindow(ui.metroOfxr, FALSE);
    SetTimer(window, startupTimer, 400, nullptr);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    auto* ui = reinterpret_cast<Launcher*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message) {
    case WM_NCCREATE: {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        break;
    }
    case WM_CREATE: {
        const UINT dpi = GetDpiForWindow(window);
        const auto scaled = [dpi](int size) { return MulDiv(size, dpi, 96); };
        NONCLIENTMETRICSW metrics{sizeof(metrics)};
        if (SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, dpi))
            ui->font = CreateFontIndirectW(&metrics.lfMessageFont);
        const auto control = [&](const wchar_t* type, const wchar_t* text, DWORD style,
                                 int id, int x, int y, int width, int height) {
            auto child = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style,
                scaled(x), scaled(y), scaled(width), scaled(height), window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(ui->font ? ui->font : GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            return child;
        };
        ui->steamButton = control(L"BUTTON", L"Play with SteamVR", WS_TABSTOP | BS_PUSHBUTTON, steamButtonId, 20, 18, 200, 46);
        ui->openXRButton = control(L"BUTTON", L"Play with OpenXR", WS_TABSTOP | BS_PUSHBUTTON, openXRButtonId, 232, 18, 200, 46);
        ui->metroOfxr = control(L"BUTTON", L"Metro OFXR frame generation (OpenXR, True Stereo)",
            WS_TABSTOP | BS_AUTOCHECKBOX, metroOfxrId, 20, 77, 412, 23);
        ui->activeRuntime = control(L"STATIC", L"", SS_LEFT, 0, 20, 112, 412, 28);
        ui->status = control(L"STATIC", L"", SS_LEFT, 0, 20, 144, 412, 44);
        RefreshRuntime(*ui);
        RefreshMetroOfxr(*ui);
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wparam) != WA_INACTIVE) {
            RefreshRuntime(*ui);
            RefreshMetroOfxr(*ui);
        }
        return 0;
    case WM_COMMAND:
        if (HIWORD(wparam) == BN_CLICKED && LOWORD(wparam) == steamButtonId)
            Launch(window, *ui, MetroVR::Backend::SteamVR);
        else if (HIWORD(wparam) == BN_CLICKED && LOWORD(wparam) == openXRButtonId)
            Launch(window, *ui, MetroVR::Backend::OpenXR);
        else if (HIWORD(wparam) == BN_CLICKED && LOWORD(wparam) == metroOfxrId)
            SaveMetroOfxr(*ui);
        return 0;
    case WM_TIMER:
        if (wparam == startupTimer) {
            if (MetroRunning()) {
                DestroyWindow(window);
            } else if (GetTickCount64() - ui->launchStarted >= 45000) {
                KillTimer(window, startupTimer);
                ui->launchStarted = 0;
                SetWindowTextW(ui->status, L"Metro hasn't started yet. Check your game installation and try again.");
                EnableWindow(ui->steamButton, TRUE);
                EnableWindow(ui->openXRButton, TRUE);
                RefreshMetroOfxr(*ui);
            }
        }
        return 0;
    case WM_DESTROY:
        if (ui->font)
            DeleteObject(ui->font);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show)
{
    const auto lock = CreateMutexW(nullptr, FALSE, L"Local\\Metro2033ReduxVR.Launcher");
    if (!lock || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (lock)
            CloseHandle(lock);
        return 1;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    Launcher ui{MetroVR::ModuleDirectory(nullptr)};
    WNDCLASSW cls{};
    cls.lpfnWndProc = WindowProc;
    cls.hInstance = instance;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    cls.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    cls.lpszClassName = L"Metro2033ReduxVR.Launcher";
    RegisterClassW(&cls);
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    const UINT dpi = GetDpiForSystem();
    RECT bounds{0, 0, MulDiv(452, dpi, 96), MulDiv(196, dpi, 96)};
    AdjustWindowRectExForDpi(&bounds, style, FALSE, 0, dpi);
    const auto window = CreateWindowExW(0, cls.lpszClassName, L"Metro 2033 Redux VR", style,
        CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left, bounds.bottom - bounds.top,
        nullptr, nullptr, instance, &ui);
    if (!window) {
        CloseHandle(lock);
        return 1;
    }
    ShowWindow(window, show);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    CloseHandle(lock);
    return static_cast<int>(msg.wParam);
}
