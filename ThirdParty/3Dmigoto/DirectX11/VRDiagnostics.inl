// Included by VRPose.cpp. The render/input producer owns the history until
// it publishes it to a single background writer.
namespace VRDiagnostics {
namespace {

enum class State { Armed, Requested, Recording, Saving, Saved, Failed };
constexpr ULONGLONG historyMs = 10000;
constexpr ULONGLONG afterResumeMs = 5000;
constexpr ULONGLONG giveUpWaitingMs = 25000;
constexpr unsigned capacity = 4096;
std::atomic<State> state{State::Armed};

struct FrameSample {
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
    unsigned next{}, count{};
    ULONGLONG last{}, marker{}, resumed{};
};

const wchar_t* reportPath(const wchar_t* name)
{
    if (!CreateDirectoryW(reportFolder, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return nullptr;
    return name;
}

const char* SampleHeader(FrameSample)
{
    return "relative_ms,frame,render_mode,render_eye,paused,pose_valid,submit_left,submit_right,"
        "wait_result,wait_ms,runtime_timing_valid,runtime_presents,runtime_dropped,"
        "runtime_reprojection_flags,compositor_gpu_ms,total_gpu_ms,xr_period_ms,xr_should_render";
}

const char* SampleHeader(InputSample)
{
    return "relative_ms,frame,paused,"
        "left_device,left_packet,left_input_valid,left_pose_valid,left_pressed,left_touched,left_stick_x,left_stick_y,left_trigger,left_grip,"
        "right_device,right_packet,right_input_valid,right_pose_valid,right_pressed,right_touched,right_stick_x,right_stick_y,right_trigger,right_grip,"
        "head_valid,head_x,head_y,head_z,scriptCameraYield,script_camera,roomscale_blocked,blocked_x,blocked_z";
}

void WriteSample(FILE* file, const FrameSample& s)
{
    fprintf(file, "%u,%u,%u,%d,%d,%d,%d,%d,%.3f,%d,%u,%u,%u,%.3f,%.3f,%.3f,%d\n", s.frame, s.mode, s.eye,
        s.paused, s.poseValid, s.submitLeft, s.submitRight, s.waitResult, s.waitMs,
        s.hasCompositorTiming, s.presents, s.dropped, s.reprojection, s.compositorGpuMs, s.totalGpuMs,
        s.predictedPeriodMs, s.xrShouldRender);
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
    constexpr bool frames = std::is_same<Sample, FrameSample>::value;
    const wchar_t* path = reportPath(frames ? L"vr_diagnostics\\frame-pacing.csv"
        : L"vr_diagnostics\\input-tracking.csv");
    const wchar_t* temp = frames ? L"vr_diagnostics\\frame-pacing.csv.tmp"
        : L"vr_diagnostics\\input-tracking.csv.tmp";
    FILE* file = path ? _wfsopen(temp, L"wb", _SH_DENYRW) : nullptr;
    bool saved = false;
    if (file) {
        fputs(SampleHeader(Sample{}), file);
        fputc('\n', file);
        const unsigned start = (history.next + capacity - history.count) % capacity;
        for (unsigned n = 0; n < history.count; ++n) {
            const auto& sample = history.samples[(start + n) % capacity];
            if (sample.time + historyMs < history.marker)
                continue;
            fprintf(file, "%lld,", static_cast<long long>(sample.time) - static_cast<long long>(history.marker));
            WriteSample(file, sample);
        }
        const bool written = ferror(file) == 0;
        if (fclose(file) == 0 && written)
            saved = MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING) != FALSE;
        if (!saved)
            DeleteFileW(temp);
    }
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

template<class Sample>
void Record(Sample& sample)
{
    static History<Sample> history;
    auto current = state.load(std::memory_order_acquire);
    if (current == State::Saving)
        return;
    const auto now = SampleTime();
    if (current == State::Requested) {
        history.marker = now;
        history.resumed = 0;
        current = State::Recording;
        state.store(current, std::memory_order_release);
    }
    if (current == State::Recording) {
        if (!sample.paused && !history.resumed)
            history.resumed = now;
        if (now - history.marker >= giveUpWaitingMs ||
                (history.resumed && now - history.resumed >= afterResumeMs)) {
            state.store(State::Saving, std::memory_order_release);
            if (!QueueUserWorkItem(SaveHistory<Sample>, &history, WT_EXECUTEDEFAULT))
                state.store(State::Failed, std::memory_order_release);
            return;
        }
        if (sample.paused)
            return;
    }
    if (now - history.last < 4)
        return;
    history.last = sample.time = now;
    history.samples[history.next] = sample;
    history.next = (history.next + 1) % capacity;
    if (history.count < capacity)
        ++history.count;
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
        SetEnvironmentVariableW(compatibilityVariable, requested == Mode::Compatibility ? L"1" : nullptr);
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
    while (current == State::Armed || current == State::Saved || current == State::Failed) {
        if (state.compare_exchange_weak(current, State::Requested, std::memory_order_release,
                std::memory_order_relaxed))
            return true;
    }
    return false;
}

const char* CaptureStatus()
{
    switch (state.load(std::memory_order_relaxed)) {
    case State::Requested:
    case State::Recording: return "RESUME PLAY";
    case State::Saving: return "SAVING";
    case State::Saved: return "SAVED";
    case State::Failed: return "COULD NOT SAVE";
    default: return "ARMED";
    }
}
} // namespace VRDiagnostics
