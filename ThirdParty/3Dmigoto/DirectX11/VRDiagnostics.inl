// Included by VRPose.cpp. The render/input producer owns the history until
// it publishes it to a single background writer.
#include <dxgi1_4.h>
#include <psapi.h>
#include <winternl.h>
#include <d3dkmthk.h>
#include "VRFrameProbes.h"
namespace VRDiagnostics {
Counter probes[ProbeCount];
std::atomic<unsigned> draws{0};
std::atomic<bool> collecting{false};
#include "VRFrameResources.inl"
namespace {

enum class State { Armed, Requested, Recording, StopRequested, Saving, Saved, NoGameplay, Failed };
constexpr ULONGLONG frameCaptureMs = 10000;
constexpr ULONGLONG inputCaptureMs = 25000;
constexpr ULONGLONG giveUpWaitingMs = 25000;
constexpr unsigned capacity = 4096;
std::atomic<State> state{State::Armed};

struct FrameSample {
    unsigned scene{}, calls[ProbeCount]{}, draws{}, baseW{}, baseH{}, width{}, height{}, eyeW{}, eyeH{};
    double at{}, interval{-1}, cpu{-1}, span{-1}, submit{-1}, present{-1}, ms[ProbeCount]{};
    float scale{};
    bool expanded{}, background{}, dof{};
    ULONGLONG time{};
    unsigned frame{}, mode{}, eye{}, dropped{}, presents{}, reprojection{};
    int submitLeft{}, submitRight{}, waitResult{};
    float waitMs{}, compositorGpuMs{}, totalGpuMs{}, predictedPeriodMs{};
    int xrShouldRender{-1};
    bool hasCompositorTiming{}, poseValid{}, paused{};
};

struct HandSample {
    unsigned device{}, packet{};
    unsigned long long pressed{}, touched{};
    float stickX{}, stickY{}, trigger{}, grip{};
    bool inputValid{}, poseValid{};
};

struct InputSample {
    ULONGLONG time{};
    unsigned frame{};
    HandSample left{}, right{};
    bool headValid{}, yieldsCamera{}, nativeScript{}, roomscaleBlocked{}, paused{};
    float headX{}, headY{}, headZ{};
    float blockedX{}, blockedZ{};
};

template<class Sample> struct History {
    Sample samples[capacity]{};
    unsigned next{}, count{}, gameplayCount{};
    ULONGLONG last{}, marker{}, resumed{};
};

const wchar_t* reportPath(const wchar_t* name)
{
    if (!CreateDirectoryW(reportFolder, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return nullptr;
    return name;
}

} // namespace
#include "VRGpuSpan.inl"
namespace {
#include "VRFrameReport.inl"

const char* SampleHeader(InputSample)
{
    return "relative_ms,frame,paused,"
        "left_device,left_packet,left_input_valid,left_pose_valid,left_pressed,left_touched,left_stick_x,left_stick_y,left_trigger,left_grip,"
        "right_device,right_packet,right_input_valid,right_pose_valid,right_pressed,right_touched,right_stick_x,right_stick_y,right_trigger,right_grip,"
        "head_valid,head_x,head_y,head_z,scriptCameraYield,script_camera,roomscale_blocked,blocked_x,blocked_z";
}

void WriteHand(FILE* file, const HandSample& h)
{
    fprintf(file, "%u,%u,%d,%d,%016llx,%016llx,%.4f,%.4f,%.4f,%.4f,", h.device, h.packet,
        h.inputValid, h.poseValid, h.pressed, h.touched, h.stickX, h.stickY, h.trigger, h.grip);
}

void WriteSample(FILE* file, const InputSample& s)
{
    fprintf(file, "%u,%d,", s.frame, s.paused);
    WriteHand(file, s.left);
    WriteHand(file, s.right);
    fprintf(file, "%d,%.4f,%.4f,%.4f,%d,%d,%d,%.4f,%.4f\n", s.headValid, s.headX, s.headY,
        s.headZ, s.yieldsCamera, s.nativeScript, s.roomscaleBlocked, s.blockedX, s.blockedZ);
}

template<class Sample>
DWORD WINAPI SaveHistory(void* data)
{
    const auto& history = *static_cast<History<Sample>*>(data);
    constexpr bool isFrameReport = std::is_same<Sample, FrameSample>::value;
    const wchar_t* path = reportPath(isFrameReport ? L"vr_diagnostics\\frame-pacing.csv"
        : L"vr_diagnostics\\input-tracking.csv");
    const wchar_t* temp = isFrameReport ? L"vr_diagnostics\\frame-pacing.csv.tmp"
        : L"vr_diagnostics\\input-tracking.csv.tmp";
    FILE* file = path ? _wfsopen(temp, L"wb", _SH_DENYRW) : nullptr;
    bool saved = false;
    if (file) {
        fputs(SampleHeader(Sample{}), file);
        fputc('\n', file);
        const unsigned start = (history.next + capacity - history.count) % capacity;
        for (unsigned n = 0; n < history.count; ++n) {
            const auto& sample = history.samples[(start + n) % capacity];
            if (!history.resumed || sample.time < history.resumed || (!isFrameReport && sample.paused))
                continue;
            fprintf(file, "%lld,", static_cast<long long>(sample.time) - static_cast<long long>(history.resumed));
            WriteSample(file, sample);
        }
        const bool written = ferror(file) == 0;
        if (fclose(file) == 0 && written)
            saved = MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING) != FALSE;
        if (!saved)
            DeleteFileW(temp);
    }
    if (saved && isFrameReport) saved = Summary();
    state.store(saved ? State::Saved : State::Failed, std::memory_order_release);
    return 0;
}

ULONGLONG SampleTime()
{
    static const double millisecondsPerTick = [] {
        LARGE_INTEGER frequency{};
        return QueryPerformanceFrequency(&frequency) ? 1000.0 / frequency.QuadPart : 0.0;
    }();
    LARGE_INTEGER ticks{};
    if (millisecondsPerTick && QueryPerformanceCounter(&ticks))
        return static_cast<ULONGLONG>(ticks.QuadPart * millisecondsPerTick);
    return GetTickCount64();
}

static std::atomic<bool> started{false};
History<FrameSample>& Buffer(FrameSample&) { return frames; }
History<InputSample>& Buffer(InputSample&) { static History<InputSample> input; return input; }

bool Ready(const InputSample& s) { return !s.paused; }
bool Ready(const FrameSample& s) { return !s.paused || s.scene == 1; }
bool Pending()
{
    const auto value = state.load(std::memory_order_acquire);
    return value == State::Requested || value == State::Recording;
}
void ConsumePresentation(FrameSample& s, unsigned index)
{
    // The preceding Present may have ended a different recording.
    if (index) {
        s.submit = submitMs;
        s.present = presentMs;
    } else {
        s.eyeW = s.eyeH = 0;
    }
    submitMs = presentMs = -1;
}

void Measure(InputSample&, unsigned) {}
void Measure(FrameSample& s, unsigned index)
{
    s.at = ClockMs();
    if (index) s.interval = s.at - frames.samples[index-1].at;
    FILETIME a,b,k,u;
    if (GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u)) {
        auto t = [](FILETIME f) { return (LONGLONG(f.dwHighDateTime)<<32) + f.dwLowDateTime; };
        auto total = t(k)+t(u);
        if (index && threadCpu && total >= threadCpu) s.cpu = (total-threadCpu)/10000.0;
        threadCpu = total;
    } else threadCpu = 0;
    ConsumePresentation(s, index);
    s.draws = draws.exchange(0);
    for (unsigned i=0; i<ProbeCount; ++i) {
        s.calls[i] = probes[i].calls.exchange(0);
        s.ms[i] = probes[i].ticks.exchange(0) * ticksToMs();
    }
    if (!index) {
        collecting.store(true);
        started.store(true);
        activeCapture.store(frames.marker);
        QueueUserWorkItem(Monitor,reinterpret_cast<void*>(frames.marker),WT_EXECUTEDEFAULT);
    }
}

template<class Sample>
void Record(Sample& sample)
{
    auto& history = Buffer(sample);
    constexpr bool pacing = std::is_same<Sample, FrameSample>::value;
    auto current = state.load(std::memory_order_acquire);
    if (current != State::Requested && current != State::Recording && current != State::StopRequested)
        return;
    const auto now = SampleTime();
    if (current == State::Requested) {
        history.count = history.next = 0;
        history.last = 0;
        history.marker = now;
        history.resumed = 0;
        history.gameplayCount = 0;
        if (!state.compare_exchange_strong(current, State::Recording, std::memory_order_acq_rel))
            return;
        current = State::Recording;
    }
    if (current == State::Recording || current == State::StopRequested) {
        if (Ready(sample) && !history.resumed)
            history.resumed = now;
        constexpr auto duration = pacing ? frameCaptureMs : inputCaptureMs;
        const bool waitExpired = !history.resumed && now - history.marker >= giveUpWaitingMs;
        const bool expired = waitExpired || (history.resumed && now - history.resumed >= duration)
            || history.gameplayCount == capacity;
        if (current == State::StopRequested || expired) {
            const auto next = history.gameplayCount ? State::Saving : State::NoGameplay;
            if (!state.compare_exchange_strong(current, next, std::memory_order_acq_rel))
                return;
            if (pacing) {
                collecting.store(false);
                started.store(false);
                activeCapture.store(0);
                for (auto& span : ring) span.clear();
                unavailable = false;
            }
            if (next != State::Saving) return;
            if (!QueueUserWorkItem(SaveHistory<Sample>, &history, WT_EXECUTEDEFAULT))
                state.store(State::Failed, std::memory_order_release);
            return;
        }
        if (!history.resumed || (!pacing && sample.paused))
            return;
    }
    if (!pacing && now - history.last < 4)
        return;
    Measure(sample, history.next);
    history.last = sample.time = now;
    history.samples[history.next] = sample;
    history.next = (history.next + 1) % capacity;
    if (history.count < capacity)
        ++history.count;
    if (current == State::Recording)
        ++history.gameplayCount;
}

FILE* OpenCompatibilityCapture()
{
    const auto path = reportPath(L"vr_diagnostics\\compatibility-detail.txt");
    return path ? _wfsopen(path, L"wb", _SH_DENYWR) : nullptr;
}

void CompatibilityLine(const char* line, size_t size)
{
    if (SessionMode() != Mode::Compatibility)
        return;
    // Share the normal logger's byte cap and serialization.
    static FILE* file = OpenCompatibilityCapture();
    if (file) {
        fwrite(line, 1, size, file);
        fflush(file);
    }
}

} // namespace

Mode SessionMode()
{
    static const auto mode = [] {
        const auto requested = ConsumeRequest();
        // The bridge caches this at instance creation. Include its bounded
        // runtime and headset properties in a requested pacing session.
        const bool detail = requested == Mode::Compatibility || requested == Mode::FramePacing;
        if (detail) CreateDirectoryW(reportFolder, nullptr);
        SetEnvironmentVariableW(compatibilityVariable, detail ? L"1" : nullptr);
        SetEnvironmentVariableW(L"METRO_VR_FRAME_CAPTURE", requested == Mode::FramePacing ? L"1" : nullptr);
        return requested;
    }();
    return mode;
}

bool CaptureAvailable()
{
    const auto mode = SessionMode();
    return mode == Mode::FramePacing || mode == Mode::InputTracking;
}

bool RequestCapture()
{
    if (!CaptureAvailable())
        return false;
    auto current = state.load(std::memory_order_relaxed);
    while (true) {
        State next;
        switch (current) {
        case State::Armed:
        case State::Saved:
        case State::NoGameplay:
        case State::Failed: next = State::Requested; break;
        case State::Requested:
        case State::Recording:
            if (SessionMode() != Mode::InputTracking) return false;
            next = current == State::Requested ? State::NoGameplay : State::StopRequested;
            break;
        default: return false;
        }
        if (state.compare_exchange_weak(current, next, std::memory_order_release,
                std::memory_order_relaxed))
            return true;
    }
}

const char* CaptureAction()
{
    if (SessionMode() != Mode::InputTracking) return "CAPTURE NOW";
    const auto current = state.load(std::memory_order_relaxed);
    return current == State::Requested || current == State::Recording ? "STOP CAPTURE" : "START CAPTURE";
}

const char* CaptureStatus()
{
    switch (state.load(std::memory_order_relaxed)) {
    case State::Requested: return "RESUME PLAY";
    case State::Recording: return started.load() || SessionMode() == Mode::InputTracking ? "CAPTURING" : "RESUME PLAY";
    case State::StopRequested:
    case State::Saving: return "SAVING";
    case State::Saved: return "SAVED";
    case State::NoGameplay: return "NO GAMEPLAY CAPTURED";
    case State::Failed: return "COULD NOT SAVE";
    default: return "ARMED";
    }
}
} // namespace VRDiagnostics
