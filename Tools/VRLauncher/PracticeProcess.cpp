#include "LegacyLaunch.h"
#include "PracticeProfile.h"
#include "RuntimeChoice.h"

#include <NktHookLib.h>
#include <shlobj.h>
#include "RunningProcess.h"

#include <filesystem>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using namespace MetroVR;

bool WaitForPreviousGame(const wchar_t* argument, const fs::path& game, bool* committed = nullptr)
{
    wchar_t* end = nullptr;
    const unsigned long pid = wcstoul(argument, &end, 10);
    if (!pid || !end || *end)
        return false;
    const HANDLE prior = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!prior)
        return !committed && GetLastError() == ERROR_INVALID_PARAMETER;
    if (WaitForSingleObject(prior, 0) == WAIT_OBJECT_0) {
        CloseHandle(prior);
        return !committed;
    }
    wchar_t exe[MAX_PATH];
    DWORD length = MAX_PATH;
    const bool imageAvailable = QueryFullProcessImageNameW(prior, 0, exe, &length) != FALSE;
    // The image can disappear during shutdown before the process is signaled.
    // Require the exit either way. Run still rejects any active Metro process.
    const bool mayWait = !imageAvailable ||
        CompareStringOrdinal(exe, static_cast<int>(length), game.c_str(), -1, TRUE) == CSTR_EQUAL;
    if (committed && mayWait && imageAvailable) {
        wchar_t name[96];
        swprintf_s(name, practiceReadyEvent, pid);
        HANDLE ready = OpenEventW(EVENT_MODIFY_STATE, FALSE, name);
        swprintf_s(name, practiceQuitEvent, pid);
        HANDLE quit = OpenEventW(SYNCHRONIZE, FALSE, name);
        HANDLE events[] = {quit, prior};
        *committed = ready && quit && SetEvent(ready) &&
            WaitForMultipleObjects(2, events, FALSE, 15000) == WAIT_OBJECT_0;
        if (ready) CloseHandle(ready);
        if (quit) CloseHandle(quit);
    }
    const bool exited = mayWait && (!committed || *committed) &&
        WaitForSingleObject(prior, 25000) == WAIT_OBJECT_0;
    CloseHandle(prior);
    return exited;
}

bool OrdinaryDirectory(const fs::path& directory)
{
    const DWORD attributes = GetFileAttributesW(directory.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
        (attributes & FILE_ATTRIBUTE_DIRECTORY) && !(attributes & FILE_ATTRIBUTE_REPARSE_POINT);
}

bool OrdinaryFile(const fs::path& file)
{
    const DWORD attributes = GetFileAttributesW(file.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
        !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

void SeedDisplaySettings(const fs::path& local)
{
    wchar_t sourceRoot[MAX_PATH];
    if (!SHGetSpecialFolderPathW(nullptr, sourceRoot, CSIDL_LOCAL_APPDATA, FALSE))
        return;
    const fs::path original = fs::path(sourceRoot) / L"4A Games" / L"Metro 2033";
    const auto destination = local / L"4A Games" / L"Metro 2033";
    std::error_code error;
    const auto copy = [&](const fs::path& from, const fs::path& to) {
        std::error_code ignored;
        if (OrdinaryDirectory(from) && fs::is_regular_file(from / L"user.cfg", ignored) &&
                fs::create_directories(to, ignored))
            fs::copy_file(from / L"user.cfg", to / L"user.cfg", fs::copy_options::none, ignored);
    };
    copy(original, destination);
    for (fs::directory_iterator it(original, error), end; !error && it != end; it.increment(error)) {
        if (OrdinaryDirectory(it->path()))
            copy(it->path(), destination / it->path().filename());
    }
}

bool Run(const fs::path& directory, const fs::path& game, const wchar_t* previous, bool& committed)
{
    constexpr std::array<UCHAR, 32> stockIndex{
        0x5e,0x8e,0x80,0x28,0xeb,0x2e,0x50,0x26,0xf6,0x65,0x93,0x20,0xe3,0x50,0x93,0xbd,
        0x99,0x7a,0x7d,0xe3,0x7c,0x29,0xaf,0xac,0xa7,0xdb,0x20,0x0a,0x86,0xc9,0xa9,0x91
    };
    // An older combined index can be the same size but address different
    // compressed records. Metro otherwise loops at EOF during startup.
    struct Asset { const wchar_t* name; std::streamoff size; std::array<UCHAR, 32> digest; };
    constexpr Asset assets[] = {
#include "PracticeAssets.inc"
    };
    static_assert(std::size(assets) == 3);
    for (const auto& asset : assets) {
        const auto path = directory / asset.name;
        if (!OrdinaryFile(path) || !MatchesLegacyFile(path.wstring(), asset.size, asset.digest))
            return false;
    }
    const auto install = CheckLegacyInstall(directory.wstring());
    if (install.status != LegacyLaunchStatus::Ready || (!previous && ProcessRunning(L"metro.exe", true)) ||
            !MatchesLegacyFile((directory / L"content.vfx").wstring(), 3612952, stockIndex) ||
            (install.store == LegacyStore::Steam && !ProcessRunning(L"steam.exe")))
        return false;
    const auto guard = directory / practiceGuardModule;
    const auto guardImage = LoadLibraryExW(guard.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (!guardImage)
        return false;
    const bool hasInitializer = GetProcAddress(guardImage, practiceGuardInitializer) &&
        GetProcAddress(guardImage, practiceGuardStatus) && GetProcAddress(guardImage, "ReturnFromPracticeRange");
    FreeLibrary(guardImage);
    if (!hasInitializer)
        return false;

    wchar_t work[MAX_PATH], unique[MAX_PATH];
    const DWORD count = GetTempPathW(MAX_PATH, work);
    if (!count || count >= MAX_PATH || !OrdinaryDirectory(work) ||
            !GetTempFileNameW(work, L"MVR", 0, unique) || !DeleteFileW(unique))
        return false;
    const fs::path profile(unique);
    if (profile.native().size() + 111 >= MAX_PATH)
        return false;
    if (!CreateDirectoryW(profile.c_str(), nullptr))
        return false;
    struct PrivateDirectory {
        fs::path root;
        fs::path parent;
        ~PrivateDirectory() {
            std::error_code error;
            if (!OrdinaryDirectory(root) || !OrdinaryDirectory(parent))
                return;
            const auto canonicalParent = fs::canonical(parent, error);
            if (error)
                return;
            const auto canonicalRoot = fs::canonical(root, error);
            if (!error && canonicalRoot.is_absolute() && canonicalRoot.parent_path() == canonicalParent &&
                    canonicalRoot.filename() == root.filename())
                fs::remove_all(canonicalRoot, error);
        }
    } cleanup{profile, fs::path(work)};
    const auto documents = profile / L"documents";
    const auto local = profile / L"local";
    if (!CreateDirectoryW(documents.c_str(), nullptr) || !CreateDirectoryW(local.c_str(), nullptr) ||
            !SetEnvironmentVariableW(practiceRootVariable, profile.c_str()))
        return false;
    SeedDisplaySettings(local);
    if (install.store == LegacyStore::Steam) {
        if (!SetEnvironmentVariableW(L"SteamAppId", L"286690") ||
                !SetEnvironmentVariableW(L"SteamGameId", L"286690"))
            return false;
    }
    // Keep the original game alive until both the install and private
    // profile have passed preflight. Never start on a cancelled request.
    if (previous && (!WaitForPreviousGame(previous, game, &committed) || ProcessRunning(L"metro.exe", true)))
        return false;
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    const DWORD started = NktHookLibHelpers::CreateProcessWithDllW(game.c_str(), nullptr, nullptr,
        nullptr, FALSE, 0, nullptr, directory.c_str(), &startup, &process, guard.c_str(),
        nullptr, practiceGuardInitializer);
    if (started != ERROR_SUCCESS)
        return false;
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit = 0;
    GetExitCodeProcess(process.hProcess, &exit);
    CloseHandle(process.hProcess);
    if (exit != ERROR_SUCCESS)
        return false;
    if (!OrdinaryFile(profile / practiceReturnFile))
        return true;
    if (!SetEnvironmentVariableW(practiceRootVariable, nullptr) || ProcessRunning(L"metro.exe", true))
        return false;
    // This is a continuation of an existing session. Only this helper
    // and the returning child inherit the marker.
    SetEnvironmentVariableW(practiceReturnVariable, L"1");
    PROCESS_INFORMATION normal{};
    if (!CreateProcessW(game.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr,
            directory.c_str(), &startup, &normal))
        return false;
    CloseHandle(normal.hThread);
    CloseHandle(normal.hProcess);
    return true;
}

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    int count = 0;
    auto arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!arguments)
        return 1;
    bool success = false;
    const bool restart = count == 3 && !wcscmp(arguments[1], L"--restart");
    bool committed = false;
    try {
        const auto directory = ModuleDirectory(nullptr);
        const auto game = directory / L"metro.exe";
        if (restart || count == 1 || (count == 2 && WaitForPreviousGame(arguments[1], game)))
            success = Run(directory, game, restart ? arguments[2] : nullptr, committed);
    } catch (...) {
        success = false;
    }
    LocalFree(arguments);
    if (!success && (!restart || committed))
        MessageBoxW(nullptr, L"The isolated firing range could not start or closed with an error.",
            L"Metro 2033 Redux VR", MB_OK | MB_ICONERROR);
    return success ? 0 : 1;
}
