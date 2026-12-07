// Included by PracticeRangeNative. Protect the campaign before queuing
// the map change and retain protection until the native title is back.
enum class PracticeChapterSession { Idle, Active, ExitRequested, Returning };
std::atomic<PracticeChapterSession> sPracticeChapterSession{PracticeChapterSession::Idle};
bool sNativePracticeChapterEnabled = false;
constexpr char kPracticeChapterWorld[] = "2033\\metro_vr_firing_range";
constexpr char kPracticeChapterLoad[] = "change_map 2033\\metro_vr_firing_range";
VRMenu::Settings sPracticeCampaignSettings{};
ULONGLONG sPracticeChapterStarted = 0;
ULONGLONG sPracticeChapterReturn = 0;

using PracticeQueue = void (*)(void*, const char*, ...);
using PracticeSave = void (*)(void*, const char*);
using PracticeSerialize = int (*)(void*, void*, unsigned);
using PracticeCloudWrite = bool (*)(void*, const char*, void*);
using PracticeFileGuardBegin = BOOL (WINAPI*)();
using PracticeFileGuardEnd = void (WINAPI*)();
using PracticeReturnToTitle = void (*)(void*, const void*);
PracticeQueue sPracticeNativeQueue = nullptr;
PracticeSave sPracticeNativeSave = nullptr;
PracticeSerialize sPracticeNativeSerialize = nullptr;
PracticeCloudWrite sPracticeNativeCloudWrite = nullptr;
PracticeFileGuardBegin sPracticeFileGuardBegin = nullptr;
PracticeFileGuardEnd sPracticeFileGuardEnd = nullptr;
PracticeReturnToTitle sPracticeReturnToTitle = nullptr;
PracticeReturnToTitle sPracticeNativeReturnToTitle = nullptr;

bool PracticeChapterActive()
{
    return sPracticeChapterSession.load(std::memory_order_relaxed) != PracticeChapterSession::Idle;
}

bool AllowPracticeConsoleCommand(const char* command)
{
    if (!command)
        return true;
    while (*command == ' ' || *command == '\t') ++command;
    const auto matches = [command](const char* token) {
        const auto size = strlen(token);
        if (_strnicmp(command, token, size) != 0)
            return false;
        const auto next = command[size];
        return !next || next == ' ' || next == '\t';
    };
    if (!_stricmp(command, kPracticeChapterLoad) || !_stricmp(command, "change_map 2033\\000"))
        return true;
    return !matches("gamesave") && !matches("save") && !matches("gameload") &&
        !matches("continue") && !matches("restart") && !matches("new_game") &&
        !matches("change_map") && !matches("map") && !matches("connect") && !matches("disconnect");
}

void PracticeChapterQueue(void* console, const char* format, ...)
{
    if (!format)
        return;
    // Metro formats this virtual call into a 512-byte command before queueing it.
    // Preserve formatted calls, and inspect the resulting command for save requests.
    char command[512]{};
    va_list args;
    va_start(args, format);
    _vsnprintf_s(command, sizeof(command), 511, format, args);
    va_end(args);
    if (!PracticeChapterActive() || AllowPracticeConsoleCommand(command))
        sPracticeNativeQueue(console, "%s", command);
}

void PracticeChapterSave(void* owner, const char* name)
{
    if (!PracticeChapterActive())
        sPracticeNativeSave(owner, name);
}

int PracticeChapterSerialize(void* owner, void* request, unsigned flags)
{
    return PracticeChapterActive() ? 0 : sPracticeNativeSerialize(owner, request, flags);
}

bool PracticeChapterCloudWrite(void* owner, const char* name, void* data)
{
    return !PracticeChapterActive() && sPracticeNativeCloudWrite(owner, name, data);
}

void PracticeChapterTitle(void* owner, const void* selected)
{
    if (PracticeChapterActive()) {
        ResetPracticeWeaponSwitch();
        sPracticeChapterReturn = GetTickCount64();
        sPracticeChapterSession.store(PracticeChapterSession::Returning, std::memory_order_release);
    }
    sPracticeNativeReturnToTitle(owner, selected);
}

template <class Function>
bool InstallPracticeChapterHook(BYTE* address, Function hook, Function& original)
{
    SIZE_T id = 0;
    return cHookMgr.Hook(&id, reinterpret_cast<LPVOID*>(&original), address,
        reinterpret_cast<LPVOID>(hook)) == ERROR_SUCCESS && original;
}

bool PreparePracticeChapterProtection()
{
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    constexpr BYTE queue[] = {0x48,0x8b,0xc4,0x48,0x89,0x50,0x10,0x4c,0x89,0x40,0x18};
    constexpr BYTE save[] = {0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
    constexpr BYTE serialize[] = {0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x48,0x8b,0xec,0x48,0x83,0xec,0x70};
    constexpr BYTE cloud[] = {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x80,0x3d};
    constexpr BYTE title[] = {0x40,0x53,0x56,0x57,0x48,0x83,0xec,0x60,0x33,0xdb};
    if (!base || memcmp(base + 0x64af50, queue, sizeof(queue)) ||
            memcmp(base + 0x6548d0, save, sizeof(save)) ||
            memcmp(base + 0x6579f0, serialize, sizeof(serialize)) ||
            memcmp(base + 0x64ec70, cloud, sizeof(cloud)) ||
            memcmp(base + 0x666b70, title, sizeof(title)))
        return false;

    wchar_t path[MAX_PATH];
    const auto size = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!size || size >= MAX_PATH)
        return false;
    auto* name = wcsrchr(path, L'\\');
    if (!name || wcscpy_s(name + 1, MAX_PATH - (name + 1 - path), L"MetroVRPracticeProfile.dll"))
        return false;
    const auto guard = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!guard)
        return false;
    sPracticeFileGuardBegin = reinterpret_cast<PracticeFileGuardBegin>(GetProcAddress(guard, "BeginPracticeChapter"));
    sPracticeFileGuardEnd = reinterpret_cast<PracticeFileGuardEnd>(GetProcAddress(guard, "EndPracticeChapter"));
    if (!sPracticeFileGuardBegin || !sPracticeFileGuardEnd)
        return false;
    sPracticeReturnToTitle = reinterpret_cast<PracticeReturnToTitle>(base + 0x666b70);

    // The Legacy game's SteamRemoteStorage export is consumed by the local
    // read and write routines. The write wrapper obtains the SDK object only
    // after this guard, covering both Steam and GOG's matching game code.
    return InstallPracticeChapterHook(base + 0x64af50, PracticeChapterQueue, sPracticeNativeQueue) &&
        InstallPracticeChapterHook(base + 0x6548d0, PracticeChapterSave, sPracticeNativeSave) &&
        InstallPracticeChapterHook(base + 0x6579f0, PracticeChapterSerialize, sPracticeNativeSerialize) &&
        InstallPracticeChapterHook(base + 0x64ec70, PracticeChapterCloudWrite, sPracticeNativeCloudWrite) &&
        InstallPracticeChapterHook(base + 0x666b70, PracticeChapterTitle, sPracticeNativeReturnToTitle);
}
