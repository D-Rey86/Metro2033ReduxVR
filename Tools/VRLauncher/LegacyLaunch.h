#pragma once

#include <windows.h>
#include <bcrypt.h>
#include <commctrl.h>
#include <shellapi.h>

#include <array>
#include <cstring>
#include <fstream>
#include <string>

#pragma comment(lib, "bcrypt.lib")

namespace MetroVR {

enum class LegacyLaunchStatus { Ready, MissingGame, UnreadableGame, MissingContent, UnsupportedExecutable };
enum class LegacyStore { Steam, Gog };
struct LegacyLaunchCheck { LegacyLaunchStatus status; LegacyStore store; };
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

// Read the native graphics command used by LegacyGraphicsCompatibility::ReadTarget.
// ACF data describes Steam's requested download and may be stale or unreadable.
// Inspect the file without loading executable code or requiring a particular build.
inline bool HasLegacyGraphicsLayout(std::istream& file)
{
    auto read = [&](std::streamoff offset, void* dst, size_t bytes) {
        return file.seekg(offset) && file.read(static_cast<char*>(dst), bytes);
    };
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    if (!read(0, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < static_cast<LONG>(sizeof dos) ||
        !read(dos.e_lfanew, &nt, sizeof nt) || nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        (nt.FileHeader.Characteristics & IMAGE_FILE_DLL) ||
        nt.FileHeader.SizeOfOptionalHeader < sizeof nt.OptionalHeader ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return false;

    const auto count = nt.FileHeader.NumberOfSections;
    IMAGE_SECTION_HEADER sections[96]{}; // Windows PE loader limit
    const auto table = std::streamoff(dos.e_lfanew) + offsetof(IMAGE_NT_HEADERS64, OptionalHeader)
        + nt.FileHeader.SizeOfOptionalHeader;
    if (!count || count > 96 || !read(table, sections, count * sizeof sections[0]))
        return false;
    auto readRva = [&](ULONGLONG rva, void* dst, size_t bytes) {
        for (unsigned i = 0; i < count; ++i) {
            const auto& section = sections[i];
            if (rva < section.VirtualAddress || bytes > section.SizeOfRawData) continue;
            const auto delta = rva - section.VirtualAddress;
            if (delta <= section.SizeOfRawData - bytes)
                return read(std::streamoff(section.PointerToRawData) + delta, dst, bytes);
        }
        return false;
    };
    const auto base = nt.OptionalHeader.ImageBase;
    ULONGLONG command[2]{};
    char name[sizeof("r_quality_level")]{};
    return readRva(0xcf4188, command, sizeof command) &&
        command[0] - base == 0xc0b470 && command[1] >= base &&
        readRva(command[1] - base, name, sizeof name) &&
        std::memcmp(name, "r_quality_level", sizeof name) == 0;
}

inline LegacyLaunchCheck CheckLegacyInstall(const std::wstring& gameDirectory)
{
    const auto marker = GetFileAttributesW((gameDirectory + L"\\goggame-1436434037.info").c_str());
    const auto store = marker != INVALID_FILE_ATTRIBUTES && !(marker & FILE_ATTRIBUTE_DIRECTORY)
        ? LegacyStore::Gog : LegacyStore::Steam;
    const auto path = gameDirectory + L"\\metro.exe";
    const auto attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        const auto error = GetLastError();
        return {error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND
            ? LegacyLaunchStatus::MissingGame : LegacyLaunchStatus::UnreadableGame, store};
    }
    if (attrs & FILE_ATTRIBUTE_DIRECTORY)
        return {LegacyLaunchStatus::MissingGame, store};
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file) return {LegacyLaunchStatus::UnreadableGame, store};
    if (!HasLegacyGraphicsLayout(file))
        return {LegacyLaunchStatus::UnsupportedExecutable, store};
    WIN32_FILE_ATTRIBUTE_DATA content{};
    if (!GetFileAttributesExW((gameDirectory + L"\\content.vfx").c_str(), GetFileExInfoStandard, &content)
        || (content.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
        (!content.nFileSizeHigh && !content.nFileSizeLow))
        return {LegacyLaunchStatus::MissingContent, store};
    return {LegacyLaunchStatus::Ready, store};
}

inline const wchar_t* LegacyLaunchMessage(LegacyLaunchStatus status)
{
    switch (status) {
    case LegacyLaunchStatus::MissingGame: return L"metro.exe is missing from the launcher folder.";
    case LegacyLaunchStatus::UnreadableGame: return L"Windows could not open metro.exe for reading.";
    case LegacyLaunchStatus::MissingContent: return L"content.vfx is missing, empty or inaccessible.";
    default: return L"metro.exe does not contain the required Legacy graphics layout.";
    }
}

inline void ShowLegacyLaunchBlock(HWND owner, LegacyLaunchCheck check, const std::wstring& directory)
{
    const bool gog = check.store == LegacyStore::Gog;
    constexpr wchar_t title[] = L"Metro 2033 Redux VR";
    const auto header = LegacyLaunchMessage(check.status);
    if (check.status != LegacyLaunchStatus::UnsupportedExecutable) {
        std::wstring text = std::wstring(header) + L"\n\n" + directory + L"\n\n";
        if (check.status == LegacyLaunchStatus::MissingGame)
            text += L"Open the installed game folder through Steam (Manage > Browse local files) "
                    L"or GOG GALAXY (Manage installation > Show folder). Run Metro 2033 Redux VR.exe "
                    L"beside metro.exe. For manual installs, copy the contents of Payload into that folder.";
        else
            text += L"Let any download finish, check file access and verify the game files in your store.";
        MessageBoxW(owner, text.c_str(), title, MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
        return;
    }
    const auto instructions = gog ? std::wstring(
        L"Select Legacy in GOG GALAXY.\n\n"
        L"1. Open Metro 2033 Redux in your GOG GALAXY library.\n"
        L"2. Open the menu beside Play and choose Manage installation > Configure.\n"
        L"3. On the Installation tab, choose metro_2033_redux_legacy from Beta channels.\n"
        L"4. Confirm and let GALAXY finish downloading before launching Metro 2033 Redux VR.") :
        std::wstring(L"Select Legacy in Steam. If already selected, verify the game files.\n\n") + L"1. In your Steam Library, right-click Metro 2033 Redux and choose Properties."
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
        const auto text = std::wstring(L"Follow these steps to select Legacy.\n\n") + instructions;
        MessageBoxW(owner, text.c_str(), title, MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
    }
}

} // namespace MetroVR
