// Included in VRPose. The title Reload page can restart into a private profile.
// Chapters can also enter the separately registered practice map in this process.
#include "PracticeRangeWeapons.h"
#include "PracticeRangeParts.h"

namespace {

void ResetPracticeWeaponSwitch();
#include "PracticeChapterProtection.inl"

enum class PracticePhase { Starting, Loading, Arming, Arriving, AtRange, Exiting, Failed };
std::atomic<PracticePhase> sPracticePhase{PracticePhase::Starting};
std::atomic<int> sPracticeAmmoAction{0};
std::atomic<int> sPracticeSelectedWeapon{PracticeRange::StarterWeapon};
std::atomic<int> sPracticeEquippedWeapon{PracticeRange::StarterWeapon};
std::atomic<int> sPracticeSelectedPart{-1};
std::atomic<std::uint64_t> sPracticeFittedParts[(PracticeRange::AttachmentCount + 63) / 64]{};
std::atomic<unsigned> sPracticeFittedRevision{0};
std::atomic<const char*> sPracticeAmmoStatus{nullptr};
std::atomic<bool> sPracticeOpeningFinished{false};
std::atomic<bool> sPracticeArrivalFinished{false};
std::atomic<bool> sPracticeSkippedTitleMenu{false};
float sPracticeBooth[3]{};
bool PreparePracticeWeapon(BYTE* player);
bool PracticeWeaponDrawn(BYTE* player);
bool PreparePracticeReserve(BYTE* player);

constexpr int kEquipPracticeWeapon = 10;
constexpr int kChangePracticeAttachment = 100;

void SetPracticeEquippedWeapon(int weapon)
{
    sPracticeEquippedWeapon.store(weapon, std::memory_order_relaxed);
    int first = -1;
    for (int i = 0; i < PracticeRange::AttachmentCount; ++i) {
        if (PracticeRange::Attachments[i].weapon == weapon) {
            first = i;
            break;
        }
    }
    sPracticeSelectedPart.store(first, std::memory_order_release);
}

bool PracticeProfileReady()
{
    using Ready = BOOL (WINAPI*)();
    static const auto ready = [] {
        const auto guard = GetModuleHandleW(L"MetroVRPracticeProfile.dll");
        return guard ? reinterpret_cast<Ready>(GetProcAddress(guard, "IsPracticeProfileReady")) : nullptr;
    }();
    return ready && ready();
}

bool QueuePracticeCommand(const char* command)
{
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!base)
        return false;
    __try {
        auto* console = *reinterpret_cast<BYTE**>(base + 0xd01e30);
        auto** table = console ? *reinterpret_cast<void***>(console) : nullptr;
        if (table != reinterpret_cast<void**>(base + 0xbdc250) || table[9] != base + 0x64af50)
            return false;
        using Queue = void (*)(void*, const char*);
        reinterpret_cast<Queue>(table[9])(console, command);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

using NativeSoundStart = void (__fastcall *)(void*, void*, const DWORD*);
using NativeSoundVolume = void (__fastcall *)(void*, float);
NativeSoundStart sNativeSoundStart = nullptr;
NativeSoundVolume sNativeSoundVolume = nullptr;
const BYTE* sPracticeSoundImage = nullptr;

bool IsPracticeOpeningDialogue(void* cue)
{
    __try {
        const auto* sound = static_cast<const BYTE*>(cue);
        const auto* binding = *reinterpret_cast<const BYTE* const* const*>(sound + 8);
        const auto* reference = binding ? *binding : nullptr;
        if (!reference)
            return false;
        const auto* name = *reinterpret_cast<const BYTE* const*>(reference - 8 + 0x20);
        return WorldCollisionNative::ModelPrefix(name, "2033\\voices\\l08_market\\");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void __fastcall HookedPracticeLoadingSound(void* sound, void* cue, const DWORD* parameters)
{
    const auto* caller = static_cast<const BYTE*>(_ReturnAddress());
    if (parameters && PracticeLoadingViewActive()) {
        // The loader's chapter voice and its pen effect have their own cues.
        if ((parameters[0] == 0x4aa && (caller == sPracticeSoundImage + 0x3f25cc ||
                caller == sPracticeSoundImage + 0x3f4eba)) ||
            (parameters[0] == 0x4ab && caller == sPracticeSoundImage + 0x3f37d3))
            return;
    }
    sNativeSoundStart(sound, cue, parameters);
}

void __fastcall HookedPracticeLoadingVolume(void* cue, float volume)
{
    const auto* caller = static_cast<const BYTE*>(_ReturnAddress());
    // The authored dialogue path needs its playback object for the rest of
    // the scene. Keep it alive, with zero gain during the hidden arrival.
    if ((caller == sPracticeSoundImage + 0x79e8e2 || caller == sPracticeSoundImage + 0x7174d7) &&
            cue && PracticeLoadingViewActive() && IsPracticeOpeningDialogue(cue))
        volume = 0.f;
    sNativeSoundVolume(cue, volume);
}

void InstallPracticeLoadingNarrationHook()
{
    if (sNativeSoundStart)
        return;
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!base)
        return;
    constexpr BYTE soundStart[] = {
        0x4c, 0x8b, 0xdc, 0x4d, 0x89, 0x43, 0x18, 0x49, 0x89, 0x53, 0x10,
        0x55, 0x56, 0x57, 0x41, 0x55, 0x41, 0x57, 0x49, 0x8d, 0x6b, 0xa1,
    };
    constexpr BYTE firstNarrationCall[] = {
        0xc7, 0x45, 0xb0, 0xaa, 0x04, 0x00, 0x00, 0x48, 0x8b, 0x01,
        0x48, 0x8d, 0x93, 0x48, 0x23, 0x00, 0x00, 0x4c, 0x8d, 0x45, 0xb0, 0xff, 0x50, 0x58,
    };
    constexpr BYTE secondNarrationCall[] = {
        0xc7, 0x44, 0x24, 0x20, 0xaa, 0x04, 0x00, 0x00, 0x48, 0x8b, 0x01,
        0x4c, 0x8d, 0x44, 0x24, 0x20, 0x48, 0x8d, 0x93, 0x00, 0x24, 0x00, 0x00, 0xff, 0x50, 0x58,
    };
    auto* target = base + 0x867990;
    if (memcmp(target, soundStart, sizeof(soundStart)) != 0 ||
            memcmp(base + 0x3f25b4, firstNarrationCall, sizeof(firstNarrationCall)) != 0 ||
            memcmp(base + 0x3f4ea0, secondNarrationCall, sizeof(secondNarrationCall)) != 0)
        return;
    sPracticeSoundImage = base;
    SIZE_T hook = 0;
    cHookMgr.Hook(&hook, reinterpret_cast<LPVOID*>(&sNativeSoundStart), target, HookedPracticeLoadingSound);
    constexpr BYTE setVolume[] = {
        0x48, 0x89, 0x5c, 0x24, 0x10, 0x57, 0x48, 0x83, 0xec, 0x30,
        0x48, 0x8b, 0x51, 0x10, 0x48, 0x8d, 0x59, 0x10,
    };
    if (memcmp(base + 0x510b0, setVolume, sizeof(setVolume)) == 0) {
        SIZE_T volumeHook = 0;
        cHookMgr.Hook(&volumeHook, reinterpret_cast<LPVOID*>(&sNativeSoundVolume),
            base + 0x510b0, HookedPracticeLoadingVolume);
    }
}

bool PracticeTrackActive(const char* expected, size_t length)
{
    const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    if (!base)
        return false;
    __try {
        const auto* manager = *reinterpret_cast<const BYTE* const*>(base + 0xd01e50);
        const auto* table = manager ? *reinterpret_cast<const BYTE* const* const*>(manager) : nullptr;
        if (!table || table[0x128 / sizeof(void*)] != base + 0x21acf0)
            return false;
        const auto* list = *reinterpret_cast<const BYTE* const*>(manager + 0x10);
        const auto count = list ? *reinterpret_cast<const WORD*>(list + 0x22) : 0;
        const auto* tracks = list ? *reinterpret_cast<const BYTE* const* const*>(list + 0x18) : nullptr;
        for (int i = 0; tracks && i < count && i < 24; ++i) {
            const auto* track = tracks[i];
            const auto* owner = track ? *reinterpret_cast<const BYTE* const*>(track + 8) : nullptr;
            const auto* name = owner ? *reinterpret_cast<const BYTE* const*>(owner) : nullptr;
            if (NativeEntityNameEquals(name, expected, length))
                return true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}

bool PracticeTitleLoaded()
{
    constexpr char title[] = "menu_2033_start_idle";
    return PracticeTrackActive(title, sizeof(title) - 1);
}

bool PracticeStartupVideoActive()
{
    const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    if (!base || StampAge(&sFullscreenVideoFrame) > 3)
        return false;
    __try {
        const auto* video = *reinterpret_cast<const BYTE* const*>(base + 0xd01e10);
        const auto* table = video ? *reinterpret_cast<const BYTE* const* const*>(video) : nullptr;
        if (table != reinterpret_cast<const BYTE* const*>(base + 0xc08330) ||
                table[0x1c0 / sizeof(void*)] != base + 0x819090)
            return false;
        // Use the same predicate as Metro's native video-skip input handler.
        using Playing = bool (*)(const void*);
        return reinterpret_cast<Playing>(base + 0x819090)(video);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool PracticeWorldIs(const BYTE* base, const char* name, size_t size)
{
    __try {
        const auto* server = *reinterpret_cast<const BYTE* const*>(base + 0xd01ea8);
        return server && NativeEntityNameEquals(
            *reinterpret_cast<const BYTE* const*>(server + 0x130), name, size);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool PracticeWorldIsMarket(const BYTE* base)
{
    constexpr char market[] = "2033\\l08_market";
    return PracticeChapterActive() ?
        PracticeWorldIs(base, kPracticeChapterWorld, sizeof(kPracticeChapterWorld) - 1) :
        PracticeWorldIs(base, market, sizeof(market) - 1);
}

bool FindPracticeBooth(BYTE* base, float (&point)[3])
{
    auto* registry = *reinterpret_cast<BYTE**>(base + 0xd022d0);
    if (!registry)
        return false;
    auto* lock = reinterpret_cast<volatile LONG*>(registry + 8);
    if (InterlockedCompareExchange(lock, -1, 0))
        return false;
    bool foundBooth = false, foundReset = false;
    float floor[3]{}, reset[3]{};
    __try {
        struct Entry { unsigned short id; BYTE* entity; };
        static_assert(sizeof(Entry) == 16);
        const auto* entries = *reinterpret_cast<const Entry**>(registry + 0x10);
        const auto count = *reinterpret_cast<const unsigned short*>(registry + 0x1a);
        for (unsigned i = 0; entries && i < count; ++i) {
            const auto* entity = entries[i].entity;
            if (!entity || entries[i].id != *reinterpret_cast<const unsigned short*>(entity + 0x108))
                continue;
            const auto* table = *reinterpret_cast<BYTE* const*>(entity);
            const auto* name = *reinterpret_cast<BYTE* const*>(entity + 0x1b0);
            if (table == base + 0xac6eb0 && NativeEntityNameEquals(name, "tir_point")) {
                memcpy(floor, entity + 0xf0, sizeof(floor));
                foundBooth = isfinite(floor[1]);
            } else if (table == base + 0xa102c0 && NativeEntityNameEquals(name, "range_button_reset")) {
                memcpy(reset, entity + 0xf0, sizeof(reset));
                foundReset = isfinite(reset[0]) && isfinite(reset[2]);
            }
            if (foundBooth && foundReset)
                break;
        }
    } __finally {
        InterlockedExchange(lock, 0);
    }
    if (!foundBooth || !foundReset)
        return false;
    // The native tir_point supplies the floor height. The tested central
    // standing position is on the aisle side of the reset control.
    point[0] = reset[0] + 1.4f;
    point[1] = floor[1];
    point[2] = reset[2] - 1.25f;
    return true;
}

bool LocatePracticeBooth()
{
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    __try {
        return base && PracticeWorldIsMarket(base) && FindPracticeBooth(base, sPracticeBooth);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

enum class RestartState { Idle, Requested, Checking, Quitting, Failed };
std::atomic<RestartState> sRestart{RestartState::Idle};

bool CanRestartPractice()
{
    return !VRMenu::GetSettings().gamepadMode && IsNativeMainMenuActive() &&
        !PracticeRangeSessionActive();
}

// Owned by UpdatePracticeStartup. The menu only posts an atomic request.
struct PracticeRestart {
    HANDLE ready = nullptr, quit = nullptr, helper = nullptr;
    ULONGLONG deadline = 0;

    void Finish(RestartState state)
    {
        if (ready) CloseHandle(ready);
        if (quit) CloseHandle(quit);
        if (helper) CloseHandle(helper);
        ready = quit = helper = nullptr;
        sRestart.store(state, std::memory_order_release);
    }

    bool Start()
    {
        wchar_t directory[MAX_PATH], path[MAX_PATH], command[MAX_PATH + 48], name[96];
        const DWORD length = GetModuleFileNameW(nullptr, directory, MAX_PATH);
        if (!length || length >= MAX_PATH) return false;
        auto* file = wcsrchr(directory, L'\\');
        if (!file || _wcsicmp(file + 1, L"metro.exe")) return false;
        *file = 0;
        const DWORD pid = GetCurrentProcessId();
        if (_snwprintf_s(path, _TRUNCATE, L"%s\\%s", directory, MetroVR::practiceProcessName) < 0)
            return false;
        const DWORD attributes = GetFileAttributesW(path);
        if (attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) return false;
        swprintf_s(name, MetroVR::practiceReadyEvent, pid);
        ready = CreateEventW(nullptr, TRUE, FALSE, name);
        if (!ready || GetLastError() == ERROR_ALREADY_EXISTS) return false;
        swprintf_s(name, MetroVR::practiceQuitEvent, pid);
        quit = CreateEventW(nullptr, TRUE, FALSE, name);
        if (!quit || GetLastError() == ERROR_ALREADY_EXISTS) return false;
        swprintf_s(command, L"\"%s\" --restart %lu", path, pid);
        STARTUPINFOW startup{sizeof(startup)};
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(path, command, nullptr, nullptr, FALSE, 0, nullptr, directory, &startup, &process))
            return false;
        CloseHandle(process.hThread);
        helper = process.hProcess;
        deadline = GetTickCount64() + 12000;
        return true;
    }

    void Update(RestartState state)
    {
        if (state == RestartState::Requested) {
            if (CanRestartPractice() && Start()) {
                sRestart.store(RestartState::Checking, std::memory_order_release);
                CompatibilityLog("practice=restart-checking\n");
            } else {
                CompatibilityLog("practice=restart-helper-unavailable error=%lu\n", GetLastError());
                Finish(RestartState::Failed);
            }
            return;
        }
        if (WaitForSingleObject(helper, 0) != WAIT_TIMEOUT || GetTickCount64() >= deadline) {
            CompatibilityLog("practice=restart-preflight-failed\n");
            Finish(RestartState::Failed);
        } else if (!CanRestartPractice()) {
            CompatibilityLog("practice=restart-cancelled\n");
            Finish(RestartState::Idle);
        } else if (WaitForSingleObject(ready, 0) == WAIT_OBJECT_0) {
            if (QueuePracticeCommand("quit") && SetEvent(quit)) {
                CompatibilityLog("practice=restart-quit-queued\n");
                Finish(RestartState::Quitting);
            } else {
                CompatibilityLog("practice=restart-quit-unavailable\n");
                Finish(RestartState::Failed);
            }
        }
    }
};

void UpdatePracticeStartup()
{
    const auto restart = sRestart.load(std::memory_order_acquire);
    if (restart == RestartState::Requested || restart == RestartState::Checking) {
        static PracticeRestart pending;
        pending.Update(restart);
    }
    static const bool privateProfile = PracticeProfileReady();
    const auto session = sPracticeChapterSession.load(std::memory_order_acquire);
    if (!privateProfile && session == PracticeChapterSession::Idle) {
        // The range world loading without its session means the Chapters
        // row bypassed StartPracticeChapter. Report it once per load.
        static ULONGLONG nextCheck = 0;
        static bool reported = false;
        const auto now = GetTickCount64();
        if (now >= nextCheck) {
            nextCheck = now + 1000;
            const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
            const bool rangeWorld = base &&
                PracticeWorldIs(base, kPracticeChapterWorld, sizeof(kPracticeChapterWorld) - 1);
            if (rangeWorld && !reported)
                CompatibilityLog("practice=range-world-without-session\n");
            reported = rangeWorld;
        }
        return;
    }
    if (session == PracticeChapterSession::Returning) {
        constexpr char title[] = "2033\\000";
        const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
        if (GetTickCount64() - sPracticeChapterReturn >= 500 &&
                IsNativeMainMenuActive() && PracticeWorldIs(base, title, sizeof(title) - 1)) {
            VRMenu::MutableSettings() = sPracticeCampaignSettings;
            VRMenu::Save();
            sPracticeFileGuardEnd();
            sPracticePhase.store(PracticePhase::Starting, std::memory_order_relaxed);
            sPracticeChapterSession.store(PracticeChapterSession::Idle, std::memory_order_release);
            CompatibilityLog("practice=chapter-returned-to-title\n");
        }
        return;
    }
    const auto phase = sPracticePhase.load(std::memory_order_acquire);
    if (phase == PracticePhase::AtRange || phase == PracticePhase::Exiting || phase == PracticePhase::Failed)
        return;
    static ULONGLONG nextLookup = 0;
    const auto now = GetTickCount64();
    static const ULONGLONG started = now;
    if (now - (privateProfile ? started : sPracticeChapterStarted) >= 90000) {
        CompatibilityLog("practice=load-timeout phase=%d\n", static_cast<int>(phase));
        sPracticeAmmoStatus.store("FIRING RANGE COULD NOT LOAD", std::memory_order_release);
        sPracticePhase.store(PracticePhase::Failed, std::memory_order_release);
        if (!privateProfile && IsNativeMainMenuActive()) {
            sPracticeChapterReturn = now;
            sPracticeChapterSession.store(PracticeChapterSession::Returning, std::memory_order_release);
        }
        return;
    }
    if (now < nextLookup)
        return;
    nextLookup = now + 1000;
    if (phase == PracticePhase::Starting) {
        const bool titleMenu = IsNativeMainMenuActive();
        if (titleMenu || PracticeTitleLoaded()) {
            InstallPracticeLoadingNarrationHook();
            if (!QueuePracticeCommand("new_game 2033\\l08_market"))
                return;
            // Console launch bypasses the usual Continue button. Arm the
            // existing startup handoff so it activates tracked gameplay.
            InterlockedExchange(&sStartupExitArmed, 1);
            sPracticeSkippedTitleMenu.store(!titleMenu, std::memory_order_relaxed);
            sPracticePhase.store(PracticePhase::Loading, std::memory_order_release);
            CompatibilityLog("practice=market-load-queued title_ready=%d\n", titleMenu ? 1 : 0);
        } else if (PracticeStartupVideoActive()) {
            QueuePracticeCommand("skip_video");
        }
        return;
    }
    if (phase == PracticePhase::Loading && LocatePracticeBooth()) {
        sPracticePhase.store(PracticePhase::Arming, std::memory_order_release);
        CompatibilityLog("practice=booth-located\n");
    }
    if ((phase == PracticePhase::Arming || phase == PracticePhase::Arriving) && StampAge(&sLoadingScreenFrame) > 5) {
        if (NativeSimulationPaused())
            QueuePracticeCommand("pause off");
        else if (phase == PracticePhase::Arming) {
            constexpr char dismount[] = "anims\\object\\drezina\\ztm_0";
            if (!PracticeTrackActive(dismount, sizeof(dismount) - 1))
                sPracticeOpeningFinished.store(true, std::memory_order_release);
        } else {
            constexpr char camera[] = "anims\\object\\drezina\\up_camera_20";
            if (!PracticeTrackActive(camera, sizeof(camera) - 1))
                sPracticeArrivalFinished.store(true, std::memory_order_release);
        }
    }
}

}  // namespace

void EnableNativePracticeChapter()
{
    sNativePracticeChapterEnabled = true;
}

bool PracticeLoadingViewActive()
{
    static const bool privateProfile = PracticeProfileReady();
    if (!privateProfile && !PracticeChapterActive())
        return false;
    const auto phase = sPracticePhase.load(std::memory_order_acquire);
    return phase == PracticePhase::Starting || phase == PracticePhase::Loading ||
        phase == PracticePhase::Arming || phase == PracticePhase::Arriving ||
        (phase == PracticePhase::AtRange && !IsGameplayModeActive());
}

namespace {

WORD PracticeLoadingConfirmation()
{
    const auto phase = sPracticePhase.load(std::memory_order_acquire);
    const bool loadingPhase = phase == PracticePhase::Loading || phase == PracticePhase::Arming;
    if (!loadingPhase && phase != PracticePhase::Arriving)
        return 0;
    static const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    const bool panel = StampAge(&sLoadingScreenFrame) <= 3;
    const bool paused = NativeSimulationPaused();
    const bool market = base && PracticeWorldIsMarket(base);
    // The loading panel's shader stamp is only a hint. While the range is
    // still loading, Metro's paused Market loader is itself the signal, so
    // the confirmation does not depend on recognising that one draw. A pause
    // the player opened is excluded; Arriving still needs the panel.
    const bool confirm = paused && market && !IsPauseMenuExpected() && (panel || loadingPhase);
    // Record each change of the inputs once, for player reports.
    const unsigned gates = static_cast<unsigned>(phase) | (panel ? 0x10u : 0u) | (paused ? 0x20u : 0u)
        | (market ? 0x40u : 0u) | (trampoline_XInputGetState ? 0x80u : 0u);
    static std::atomic<unsigned> sLoggedGates{~0u};
    static std::atomic<int> sGateLogs{0};
    if (sLoggedGates.exchange(gates, std::memory_order_relaxed) != gates && sGateLogs.fetch_add(1) < 48)
        CompatibilityLog("practice=confirm-gates phase=%d panel=%d paused=%d market=%d hook=%d confirm=%d\n",
            static_cast<int>(phase), panel ? 1 : 0, paused ? 1 : 0, market ? 1 : 0,
            trampoline_XInputGetState ? 1 : 0, confirm ? 1 : 0);
    if (!confirm)
        return 0;
    // Match the stock controller confirmation only while the isolated
    // Market loading panel is accepting input.
    static ULONGLONG started = 0;
    const auto now = GetTickCount64();
    if (!started)
        started = now;
    return (now - started) % 500 < 150 ? XINPUT_GAMEPAD_A : 0;
}

void ReleasePracticeTitlePause(BYTE* base)
{
    // The title shortcut skips the native confirmation that releases its
    // loader pause. The Market loader has released its own pause by now.
    // "pause off" clears the flag during arrival but leaves the title entry
    // on the stack, so closing the next pause menu would leave time frozen.
    constexpr BYTE releaseSignature[] = {
        0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20,
        0x48, 0x8b, 0xfa, 0x48, 0x8b, 0x12, 0x48, 0x8b, 0xd9,
    };
    constexpr BYTE loaderCallSignature[] = {
        0x48, 0x8d, 0x0d, 0xd3, 0xf8, 0x90, 0x00, 0x41, 0xb8, 0x01, 0x00,
        0x00, 0x00, 0x48, 0x89, 0x44, 0x24, 0x50, 0xe8, 0x83, 0x44, 0x25, 0x00,
    };
    constexpr auto releaseRva = 0x648fe0;
    auto* engine = base + 0xd04420;
    if (!sPracticeSkippedTitleMenu.load(std::memory_order_relaxed) ||
            memcmp(base + releaseRva, releaseSignature, sizeof(releaseSignature)) != 0 ||
            memcmp(base + 0x3f4b46, loaderCallSignature, sizeof(loaderCallSignature)) != 0 ||
            *reinterpret_cast<const WORD*>(engine + 0x1681a) != 1)
        return;
    const auto* owners = *reinterpret_cast<const BYTE* const* const*>(engine + 0x16810);
    const auto* reason = owners ? owners[0] : nullptr;
    if (!NativeEntityNameEquals(reason, "loader"))
        return;
    using ReleasePause = void (*)(void*, const BYTE* const*, bool);
    reinterpret_cast<ReleasePause>(base + releaseRva)(engine, &reason, true);
}

void ArriveAtPracticeBooth(void* candidate)
{
    if (sPracticeChapterSession.load(std::memory_order_relaxed) == PracticeChapterSession::ExitRequested) {
        void* local = nullptr;
        if (!ResolveMetroPlayer(&local) || local != candidate)
            return;
        sPracticeReturnToTitle(nullptr, nullptr);
        return;
    }
    const auto phase = sPracticePhase.load(std::memory_order_acquire);
    if (phase != PracticePhase::Arming && phase != PracticePhase::Arriving)
        return;
    if (phase == PracticePhase::Arming && !sPracticeOpeningFinished.load(std::memory_order_acquire))
        return;
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    void* local = nullptr;
    if (!base || NativeSimulationPaused() || !PracticeWorldIsMarket(base) || !ResolveMetroPlayer(&local) ||
            local != candidate || IsNativeMainMenuActive())
        return;
    __try {
        auto* player = static_cast<BYTE*>(local);
        if (phase == PracticePhase::Arriving) {
            if (sPracticeArrivalFinished.load(std::memory_order_acquire) && PracticeWeaponDrawn(player)) {
                ReleasePracticeTitlePause(base);
                SetPracticeEquippedWeapon(PracticeRange::StarterWeapon);
                if (!PreparePracticeReserve(player))
                    sPracticeAmmoStatus.store("CHECK RESERVE AMMO IN THE RELOAD MENU", std::memory_order_release);
                sPracticePhase.store(PracticePhase::AtRange, std::memory_order_release);
                CompatibilityLog("practice=ready\n");
                QueueTutorial(VRTutorials::Tip::FiringRange);
            }
            return;
        }
        const auto container = *reinterpret_cast<BYTE**>(player + 0x4f8);
        auto* controller = container ? *reinterpret_cast<BYTE**>(container + 8) : nullptr;
        auto** table = controller ? *reinterpret_cast<void***>(controller) : nullptr;
        if (table != reinterpret_cast<void**>(base + 0xbfde30) ||
                table[0x68 / sizeof(void*)] != base + 0x747aa0 ||
                table[0x70 / sizeof(void*)] != base + 0x75c1e0)
            return;
        if (!PreparePracticeWeapon(player))
            return;
        alignas(16) float position[3];
        memcpy(position, sPracticeBooth, sizeof(position));
        alignas(16) float transform[16];
        memcpy(transform, player + 0xc0, sizeof(transform));
        memcpy(transform + 12, position, sizeof(position));
        using SetPosition = void (*)(void*, const float*);
        reinterpret_cast<SetPosition>(base + 0x7187d0)(player, transform);
        reinterpret_cast<SetPosition>(table[0x68 / sizeof(void*)])(controller, position);
        sPracticePhase.store(PracticePhase::Arriving, std::memory_order_relaxed);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
}

void ApplyPracticeAmmo(void* candidate);

}

bool PracticeRangeAtBooth()
{
    if (sPracticePhase.load(std::memory_order_acquire) != PracticePhase::AtRange ||
            !PracticeRangeSessionActive() || IsNativeMainMenuCached())
        return false;
    static const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    return base && PracticeWorldIsMarket(base);
}

// Metro omits the HUD crosshair when this locker has interaction focus.
// Read the existing focus reference without changing it or tracing another ray.
bool PracticeLockerReticle(float direction[3])
{
    if (!PracticeRangeAtBooth() || !VRMenu::GetSettings().reticleEnabled ||
            VRMenu::IsOpen() || VRMenu::PracticePanelOpen() || IsInventoryMenuHeld() ||
            IsPauseMenuExpected() || IsCinemaFrame() || !IsGameplayModeActive() ||
            !IsWeaponBodyRecentlySeen(1))
        return false;
    void* local = nullptr;
    if (!ResolveMetroPlayer(&local))
        return false;
    __try {
        const auto* ref = *reinterpret_cast<const BYTE* const*>(static_cast<const BYTE*>(local) + 0x10a8);
        const auto* object = ref ? *reinterpret_cast<const BYTE* const*>(ref) : nullptr;
        if (!object)
            return false;
        const auto* entity = object - 0xa0;
        if (*reinterpret_cast<const WORD*>(entity + 0x108) != 9218 ||
                !NativeEntityNameEquals(*reinterpret_cast<const BYTE* const*>(entity + 0x1b0), "metal_locker_0016"))
            return false;
        return GetCanonicalBarrelViewDirection(direction);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const char* PracticeRangeAmmoStatus()
{
    return sPracticeAmmoStatus.load(std::memory_order_acquire);
}

bool QueuePracticeRangeAmmo(bool empty)
{
    if (!PracticeRangeAtBooth())
        return false;
    int idle = 0;
    if (!sPracticeAmmoAction.compare_exchange_strong(idle, empty ? 2 : 1))
        return false;
    sPracticeAmmoStatus.store(nullptr, std::memory_order_release);
    return true;
}

const char* PracticeRangeWeaponLabel()
{
    return PracticeRange::Weapons[sPracticeSelectedWeapon.load(std::memory_order_relaxed)].label;
}

void CyclePracticeRangeWeapon(int direction)
{
    if (!PracticeRangeAtBooth())
        return;
    const int count = PracticeRange::WeaponCount;
    const int selected = sPracticeSelectedWeapon.load(std::memory_order_relaxed);
    sPracticeSelectedWeapon.store((selected + (direction > 0 ? 1 : count - 1)) % count,
        std::memory_order_relaxed);
}

bool QueuePracticeRangeWeapon()
{
    return QueuePracticeRangeWeapon(sPracticeSelectedWeapon.load(std::memory_order_relaxed));
}

int PracticeRangeEquippedWeapon()
{
    return sPracticeEquippedWeapon.load(std::memory_order_acquire);
}

bool QueuePracticeRangeWeapon(int selected)
{
    if (selected < 0 || selected >= PracticeRange::WeaponCount || !PracticeRangeAtBooth())
        return false;
    int idle = 0;
    if (!sPracticeAmmoAction.compare_exchange_strong(idle, kEquipPracticeWeapon + selected))
        return false;
    sPracticeSelectedWeapon.store(selected, std::memory_order_release);
    sPracticeAmmoStatus.store(nullptr, std::memory_order_release);
    return true;
}

const char* PracticeRangeAttachmentLabel()
{
    const int index = sPracticeSelectedPart.load(std::memory_order_acquire);
    return index >= 0 ? PracticeRange::Attachments[index].label : "NO OPTIONAL ATTACHMENTS";
}

void CyclePracticeRangeAttachment(int direction)
{
    const int index = sPracticeSelectedPart.load(std::memory_order_acquire);
    if (!PracticeRangeAtBooth() || index < 0)
        return;
    const int weapon = sPracticeEquippedWeapon.load(std::memory_order_relaxed);
    constexpr int count = PracticeRange::AttachmentCount;
    const int step = direction > 0 ? 1 : count - 1;
    for (int next = (index + step) % count; next != index; next = (next + step) % count) {
        if (PracticeRange::Attachments[next].weapon == weapon) {
            sPracticeSelectedPart.store(next, std::memory_order_release);
            return;
        }
    }
}

bool QueuePracticeRangeAttachment()
{
    return QueuePracticeRangeAttachment(sPracticeSelectedPart.load(std::memory_order_acquire));
}

bool PracticeRangeAttachmentFitted(int index)
{
    return index >= 0 && index < PracticeRange::AttachmentCount &&
        (sPracticeFittedParts[index / 64].load(std::memory_order_acquire) &
            (std::uint64_t(1) << (index % 64))) != 0;
}

unsigned PracticeRangeFittedRevision()
{
    return sPracticeFittedRevision.load(std::memory_order_acquire);
}

bool QueuePracticeRangeAttachment(int index)
{
    if (index < 0 || index >= PracticeRange::AttachmentCount || !PracticeRangeAtBooth() ||
        PracticeRange::Attachments[index].weapon != PracticeRangeEquippedWeapon())
        return false;
    int idle = 0;
    if (!sPracticeAmmoAction.compare_exchange_strong(idle, kChangePracticeAttachment + index))
        return false;
    sPracticeSelectedPart.store(index, std::memory_order_release);
    sPracticeAmmoStatus.store(nullptr, std::memory_order_release);
    return true;
}

void RequestPracticeRestart()
{
    if (!CanRestartPractice()) return;
    auto state = sRestart.load(std::memory_order_acquire);
    if (state == RestartState::Idle || state == RestartState::Failed)
        sRestart.compare_exchange_strong(state, RestartState::Requested);
}

const char* PracticeRestartLabel()
{
    if (!IsNativeMainMenuActive() || PracticeRangeSessionActive()) return "";
    if (VRMenu::GetSettings().gamepadMode) return "MOTION CONTROLLERS ONLY";
    switch (sRestart.load(std::memory_order_acquire)) {
    case RestartState::Idle: return "RESTART";
    case RestartState::Failed: return "RESTART FAILED - RETRY";
    default: return "RESTARTING...";
    }
}

bool PracticeChapterAvailable()
{
    return sNativePracticeChapterEnabled && !VRMenu::GetSettings().gamepadMode && !PracticeRangeSessionActive();
}

bool PracticeRangeSessionActive()
{
    return PracticeProfileReady() || PracticeChapterActive();
}

bool ExitPracticeRange()
{
    if (PracticeChapterActive()) {
        auto expected = PracticeChapterSession::Active;
        if (!sPracticeChapterSession.compare_exchange_strong(expected, PracticeChapterSession::ExitRequested))
            return false;
        sPracticePhase.store(PracticePhase::Exiting, std::memory_order_release);
        return true;
    }
    if (PracticeProfileReady()) {
        using ReturnToTitle = BOOL (WINAPI*)(BOOL);
        const auto guard = GetModuleHandleW(L"MetroVRPracticeProfile.dll");
        const auto returnToTitle = guard ? reinterpret_cast<ReturnToTitle>(
            GetProcAddress(guard, "ReturnFromPracticeRange")) : nullptr;
        if (!returnToTitle || !returnToTitle(TRUE))
            return false;
        if (QueuePracticeCommand("quit")) {
            sPracticePhase.store(PracticePhase::Exiting, std::memory_order_relaxed);
            return true;
        }
        returnToTitle(FALSE);
        return false;
    }
    return false;
}

bool StartPracticeChapter()
{
    if (!PracticeChapterAvailable() || !IsNativeMainMenuActive())
        return false;
    static const bool protectedChapter = PreparePracticeChapterProtection();
    if (!protectedChapter || !sPracticeFileGuardBegin()) {
        CompatibilityLog("practice=chapter-protection-unavailable\n");
        return false;
    }
    sPracticeCampaignSettings = VRMenu::GetSettings();
    auto& settings = VRMenu::MutableSettings();
    settings.manualReload = true;
    settings.reloadHelp = true;
    sPracticeOpeningFinished.store(false, std::memory_order_relaxed);
    sPracticeArrivalFinished.store(false, std::memory_order_relaxed);
    sPracticeSkippedTitleMenu.store(false, std::memory_order_relaxed);
    sPracticeAmmoAction.store(0, std::memory_order_relaxed);
    sPracticeAmmoStatus.store(nullptr, std::memory_order_relaxed);
    sPracticeSelectedWeapon.store(PracticeRange::StarterWeapon, std::memory_order_relaxed);
    sPracticeChapterStarted = GetTickCount64();
    InstallPracticeLoadingNarrationHook();
    InterlockedExchange(&sStartupExitArmed, 1);
    sPracticePhase.store(PracticePhase::Loading, std::memory_order_relaxed);
    sPracticeChapterSession.store(PracticeChapterSession::Active, std::memory_order_release);
    if (QueuePracticeCommand(kPracticeChapterLoad)) {
        CompatibilityLog("practice=chapter-load-queued\n");
        return true;
    }
    settings = sPracticeCampaignSettings;
    sPracticeFileGuardEnd();
    sPracticeChapterSession.store(PracticeChapterSession::Idle, std::memory_order_release);
    return false;
}
