#pragma once

#include <windows.h>
#include <bcrypt.h>
#include <commctrl.h>
#include <shellapi.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <string>

#pragma comment(lib, "bcrypt.lib")

namespace MetroVR {

enum class LegacyLaunchStatus { Ready, SteamInstallMissing, SelectLegacy, AwaitLegacy, UnsupportedExecutable };
enum class LegacyStore { Steam, Gog };
struct LegacyLaunchCheck { LegacyLaunchStatus status; LegacyStore store; };
constexpr char legacyBranch[] = "metro_2033_redux_legacy";

inline std::wstring ParentPath(const std::wstring& path)
{
    const auto slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring{} : path.substr(0, slash);
}

inline const wchar_t* FileName(const std::wstring& path)
{
    const auto slash = path.find_last_of(L"\\/");
    return path.c_str() + (slash == std::wstring::npos ? 0 : slash + 1);
}

struct SteamAppState {
    std::string appId, installDir, selectedBeta, mountedBeta, buildId, targetBuildId;
};

// Steam's ACF file uses nested, quoted KeyValues. Only read BetaKey from its
// actual AppState/UserConfig and AppState/MountedConfig objects.
class AppManifestReader {
public:
    explicit AppManifestReader(std::istream& input) : input(input) {}

    bool Read(SteamAppState& state)
    {
        std::string root;
        return Token(root) && _stricmp(root.c_str(), "AppState") == 0 &&
            input >> std::ws && input.get() == '{' && Object(state, Scope::App, 0) &&
            (input >> std::ws).peek() == EOF;
    }

private:
    enum class Scope { App, Selected, Mounted, Other };
    std::istream& input;

    bool Token(std::string& value)
    {
        value.clear();
        input >> std::ws;
        if (input.get() != '"')
            return false;
        for (int ch = input.get(); ch != EOF; ch = input.get()) {
            if (ch == '"')
                return true;
            if (ch == '\\') {
                ch = input.get();
                if (ch != '\\' && ch != '"')
                    return false;
            }
            value.push_back(static_cast<char>(ch));
        }
        return false;
    }

    bool Object(SteamAppState& state, Scope scope, unsigned depth)
    {
        if (depth >= 32)
            return false;
        while (input >> std::ws) {
            if (input.peek() == '}') {
                input.get();
                return true;
            }
            std::string key, value;
            if (!Token(key))
                return false;
            input >> std::ws;
            if (input.peek() == '{') {
                input.get();
                Scope child = Scope::Other;
                if (scope == Scope::App && _stricmp(key.c_str(), "UserConfig") == 0) child = Scope::Selected;
                if (scope == Scope::App && _stricmp(key.c_str(), "MountedConfig") == 0) child = Scope::Mounted;
                if (!Object(state, child, depth + 1))
                    return false;
                continue;
            }
            if (!Token(value))
                return false;
            if (scope == Scope::App) {
                if (_stricmp(key.c_str(), "appid") == 0) state.appId = value;
                if (_stricmp(key.c_str(), "installdir") == 0) state.installDir = value;
                if (_stricmp(key.c_str(), "buildid") == 0) state.buildId = value;
                if (_stricmp(key.c_str(), "TargetBuildID") == 0) state.targetBuildId = value;
            } else if (_stricmp(key.c_str(), "BetaKey") == 0) {
                if (scope == Scope::Selected) state.selectedBeta = value;
                if (scope == Scope::Mounted) state.mountedBeta = value;
            }
        }
        return false;
    }
};

inline bool MatchesLegacyFile(const std::wstring& path, std::streamoff length,
    const std::array<UCHAR, 32>& expected)
{
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != length || !file.seekg(0))
        return false;

    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        return false;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    std::array<UCHAR, 65536> bytes;
    while (ok && file) {
        file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
        const auto count = static_cast<ULONG>(file.gcount());
        if (count)
            ok = BCryptHashData(hash, bytes.data(), count, 0) >= 0;
    }
    std::array<UCHAR, 32> digest{};
    ok = ok && file.eof() && !file.bad() &&
        BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok && digest == expected;
}

inline bool IsVerifiedLegacyExecutable(const std::wstring& path, LegacyStore store = LegacyStore::Steam)
{
    // Both verified Legacy 1.0.0.3 executables use the same native hook layout.
    constexpr std::array<UCHAR, 32> steam{
        0x18,0x3e,0xf6,0x52,0x12,0xe3,0x51,0xc5,0x5a,0x28,0x32,0xc3,0xf3,0xc8,0xb0,0x46,
        0x16,0xb1,0x53,0x69,0x79,0x13,0xd3,0x3b,0x1e,0x27,0x68,0x31,0x63,0xf1,0x4e,0x15
    };
    constexpr std::array<UCHAR, 32> gog{
        0x1c,0x67,0xea,0x9f,0xb9,0xb1,0x3b,0x5a,0x17,0x44,0x05,0x35,0xac,0x54,0x7c,0x36,
        0x3e,0xe9,0xc9,0xa3,0x62,0x9b,0xcc,0x58,0x70,0xac,0xc3,0x82,0x9d,0x2b,0x5a,0x3f
    };
    const bool isGog = store == LegacyStore::Gog;
    return MatchesLegacyFile(path, isGog ? 19956224 : 20425560, isGog ? gog : steam);
}

inline bool PrepareNativeMenuIndexes(const std::filesystem::path& directory)
{
    constexpr std::array<UCHAR, 32> stockDigest{
        0x5e,0x8e,0x80,0x28,0xeb,0x2e,0x50,0x26,0xf6,0x65,0x93,0x20,0xe3,0x50,0x93,0xbd,
        0x99,0x7a,0x7d,0xe3,0x7c,0x29,0xaf,0xac,0xa7,0xdb,0x20,0x0a,0x86,0xc9,0xa9,0x91
    };
    const auto stock = directory / L"content.vfx";
    std::error_code error;
    bool verifiedStock = false;
    for (const auto* name : {L"optsvr.vfx", L"range.vfx"}) {
        const auto index = directory / name;
        const bool exists = std::filesystem::exists(index, error);
        if (error) return false;
        if (!exists) continue;
        const auto stockTime = std::filesystem::last_write_time(stock, error);
        if (error) return false;
        const auto indexTime = std::filesystem::last_write_time(index, error);
        if (error) return false;
        if (stockTime == indexTime) continue;
        // Explorer cannot set the exact timestamp from the player's stock index.
        // Only repair the mod indexes while the supported stock contents match.
        if (!verifiedStock && !MatchesLegacyFile(stock.wstring(), 3612952, stockDigest))
            return false;
        verifiedStock = true;
        std::filesystem::last_write_time(index, stockTime, error);
        if (error) return false;
        const auto updatedTime = std::filesystem::last_write_time(index, error);
        if (error || updatedTime != stockTime) return false;
    }
    return true;
}

inline LegacyLaunchStatus CheckLegacySteamInstall(const std::wstring& gameDirectory)
{
    const auto common = ParentPath(gameDirectory);
    const auto steamapps = ParentPath(common);
    if (_wcsicmp(FileName(common), L"common") || _wcsicmp(FileName(steamapps), L"steamapps"))
        return LegacyLaunchStatus::SteamInstallMissing;
    std::ifstream manifest((steamapps + L"\\appmanifest_286690.acf").c_str(), std::ios::binary | std::ios::ate);
    if (!manifest || manifest.tellg() <= 0 || manifest.tellg() > 1024 * 1024 || !manifest.seekg(0))
        return LegacyLaunchStatus::SteamInstallMissing;
    SteamAppState state;
    wchar_t directory[MAX_PATH]{};
    if (!AppManifestReader(manifest).Read(state) || state.appId != "286690" ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, state.installDir.c_str(), -1, directory, MAX_PATH) ||
        _wcsicmp(FileName(gameDirectory), directory))
        return LegacyLaunchStatus::SteamInstallMissing;
    if (state.selectedBeta != legacyBranch)
        return LegacyLaunchStatus::SelectLegacy;
    if ((!state.mountedBeta.empty() && state.mountedBeta != legacyBranch) ||
        (!state.targetBuildId.empty() && state.targetBuildId != "0" && state.targetBuildId != state.buildId))
        return LegacyLaunchStatus::AwaitLegacy;

    return IsVerifiedLegacyExecutable(gameDirectory + L"\\metro.exe") ?
        LegacyLaunchStatus::Ready : LegacyLaunchStatus::UnsupportedExecutable;
}

inline LegacyLaunchCheck CheckLegacyInstall(const std::wstring& gameDirectory)
{
    const auto steam = CheckLegacySteamInstall(gameDirectory);
    if (steam != LegacyLaunchStatus::SteamInstallMissing)
        return {steam, LegacyStore::Steam};

    // Galaxy and the offline installer both leave this title-specific marker.
    // It selects the instructions. Only the exact executable hash admits GOG.
    const auto marker = GetFileAttributesW((gameDirectory + L"\\goggame-1436434037.info").c_str());
    if (marker == INVALID_FILE_ATTRIBUTES || (marker & FILE_ATTRIBUTE_DIRECTORY))
        return {steam, LegacyStore::Steam};
    return {IsVerifiedLegacyExecutable(gameDirectory + L"\\metro.exe", LegacyStore::Gog)
        ? LegacyLaunchStatus::Ready : LegacyLaunchStatus::UnsupportedExecutable, LegacyStore::Gog};
}

inline void ShowLegacyLaunchBlock(HWND owner, LegacyLaunchCheck check)
{
    const auto status = check.status;
    const bool gog = check.store == LegacyStore::Gog;
    const wchar_t* reason = L"Steam has another game version selected.";
    if (status == LegacyLaunchStatus::SteamInstallMissing)
        reason = L"Steam could not confirm this folder as the Metro 2033 Redux installation.";
    if (status == LegacyLaunchStatus::AwaitLegacy)
        reason = L"Steam is switching game versions. Wait for the Legacy update to finish.";
    if (status == LegacyLaunchStatus::UnsupportedExecutable)
        reason = L"Steam has Legacy selected, but the installed game executable is unsupported. Finish any download and verify the game files in Steam.";

    constexpr wchar_t title[] = L"Metro 2033 Redux VR";
    constexpr wchar_t header[] = L"Only Legacy Metro 2033 Redux is supported.";
    const auto instructions = gog ? std::wstring(
        L"The installed GOG executable is unsupported. Select Legacy in GOG GALAXY.\n\n"
        L"1. Open Metro 2033 Redux in your GOG GALAXY library.\n"
        L"2. Open the menu beside Play and choose Manage installation > Configure.\n"
        L"3. On the Installation tab, choose metro_2033_redux_legacy from Beta channels.\n"
        L"4. Confirm and let GALAXY finish downloading before launching Metro 2033 Redux VR.") :
        std::wstring(reason) + L"\n\n1. In your Steam Library, right-click Metro 2033 Redux and choose Properties."
        L"\n2. Open Game Versions & Betas (called Betas in some Steam clients)."
        L"\n3. Select metro_2033_redux_legacy under Selected Game Version or Beta Participation."
        L"\n4. Wait for Steam to finish the download, then launch Metro 2033 Redux VR again.";
    const HMODULE controls = LoadLibraryExW(L"comctl32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    using TaskDialogFunction = decltype(&TaskDialogIndirect);
    const auto taskDialog = controls ? reinterpret_cast<TaskDialogFunction>(
        GetProcAddress(controls, "TaskDialogIndirect")) : nullptr;
    constexpr int helpButton = 100;
    const auto helpLabel = gog ? L"Open GOG rollback guide" : L"Open Steam Library";
    const auto helpLink = gog
        ? L"https://docs.gog.com/gc-beta-channels/"
        : L"steam://nav/games/details/286690";
    int choice = IDCANCEL;
    bool displayed = false;
    if (taskDialog) {
        const TASKDIALOG_BUTTON button{helpButton, helpLabel};
        TASKDIALOGCONFIG dialog{};
        dialog.cbSize = sizeof(dialog);
        dialog.hwndParent = owner;
        dialog.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW;
        dialog.dwCommonButtons = TDCBF_CLOSE_BUTTON;
        dialog.pszWindowTitle = title;
        dialog.pszMainIcon = TD_WARNING_ICON;
        dialog.pszMainInstruction = header;
        dialog.pszContent = instructions.c_str();
        dialog.cButtons = 1;
        dialog.pButtons = &button;
        dialog.nDefaultButton = IDCLOSE;
        displayed = SUCCEEDED(taskDialog(&dialog, &choice, nullptr, nullptr));
    }
    if (controls)
        FreeLibrary(controls);
    if (!displayed) {
        const auto text = std::wstring(header) + L"\n\n" + instructions + L"\n\n" + helpLabel + L"?";
        if (MessageBoxW(owner, text.c_str(), title, MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING | MB_SETFOREGROUND) == IDYES)
            choice = helpButton;
    }
    if (choice == helpButton && reinterpret_cast<INT_PTR>(
            ShellExecuteW(owner, L"open", helpLink, nullptr, nullptr, SW_SHOWNORMAL)) <= 32) {
        const auto text = L"Follow these steps to select Legacy.\n\n" + instructions;
        MessageBoxW(owner, text.c_str(), title, MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
    }
}

} // namespace MetroVR
