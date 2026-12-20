// One worker per recording. The render thread never waits for a sensor.
struct Resources {
    double at{}, process{-1}, gpu{-1};
    int freeMiB{-1}, workingMiB{-1}, localMiB{-1}, budgetMiB{-1}, gpuMHz{-1}, cpuMHz{-1};
    int cores[128]{};
    unsigned count{};
};
struct ResourceHistory {
    ULONGLONG capture{};
    unsigned count{};
    Resources samples[24]{};
};
static SRWLOCK resourceLock = SRWLOCK_INIT;
static ResourceHistory resources;
static std::atomic<ULONGLONG> activeCapture{0};
static LUID gameLuid{};
static float displayHz{};
static ULONGLONG sessionId{};

double ClockMs()
{
    static const double scale = [] {
        LARGE_INTEGER frequency{};
        QueryPerformanceFrequency(&frequency);
        return 1000.0 / frequency.QuadPart;
    }();
    return Ticks() * scale;
}

DWORD WINAPI Monitor(void* token)
{
    const auto id = reinterpret_cast<ULONG_PTR>(token);
    if (activeCapture.load() != id) return 0;
    IDXGIAdapter3* adapter = nullptr;
    IDXGIFactory4* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        factory->EnumAdapterByLuid(gameLuid, IID_PPV_ARGS(&adapter));
        factory->Release();
    }
    auto stats = reinterpret_cast<decltype(&D3DKMTQueryStatistics)>(
        GetProcAddress(GetModuleHandleW(L"gdi32.dll"), "D3DKMTQueryStatistics"));
    D3DKMT_QUERYSTATISTICS info{};
    info.AdapterLuid = gameLuid;
    info.Type = D3DKMT_QUERYSTATISTICS_ADAPTER;
    unsigned nodes = stats && stats(&info) == 0 ? (std::min)(16u, unsigned(info.QueryResult.AdapterInformation.NodeCount)) : 0;
    LONGLONG running[16]{};
    struct CpuTime { LONGLONG idle, kernel, user, dpc, interrupt; ULONG interrupts; };
    using Query = LONG (WINAPI*)(ULONG, void*, ULONG, ULONG*);
    auto times = reinterpret_cast<Query>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQuerySystemInformation"));
    CpuTime previous[128]{}, current[128]{};
    struct Frequency { ULONG number, maximum, current, limit, maxIdle, idle; } frequency[128]{};
    HMODULE power = LoadLibraryExW(L"powrprof.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    using Power = LONG (WINAPI*)(int, void*, ULONG, void*, ULONG);
    auto readPower = power ? reinterpret_cast<Power>(GetProcAddress(power, "CallNtPowerInformation")) : nullptr;
    ULONGLONG process{};
    double last{};
    for (unsigned i = 0; i < 24 && activeCapture.load() == id; ++i) {
        Resources r;
        r.at = ClockMs();
        double elapsed = r.at - last;
        MEMORYSTATUSEX memory{sizeof(memory)};
        if (GlobalMemoryStatusEx(&memory)) r.freeMiB = int(memory.ullAvailPhys >> 20);
        PROCESS_MEMORY_COUNTERS counters{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)))
            r.workingMiB = int(counters.WorkingSetSize >> 20);
        FILETIME start, end, kernel, user;
        if (GetProcessTimes(GetCurrentProcess(), &start, &end, &kernel, &user)) {
            auto ticks = [](FILETIME t) { return (ULONGLONG(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
            auto total = ticks(kernel) + ticks(user);
            if (process && elapsed > 0) r.process = (total - process) / (100.0 * elapsed);
            process = total;
        } else process = 0;
        ULONG size{};
        if (times && !times(8, current, sizeof(current), &size) && size <= sizeof(current)) {
            for (unsigned j = 0; j < size / sizeof(CpuTime); ++j) {
                auto& a = current[j]; auto& b = previous[j];
                auto delta = a.kernel + a.user - b.kernel - b.user;
                if (b.kernel && delta > 0)
                    r.cores[r.count++] = int(100 - 100 * (a.idle - b.idle) / delta);
                else r.cores[r.count++] = -1;
                b = a;
            }
        }
        if (readPower && !readPower(11, nullptr, 0, frequency, sizeof(frequency)))
            for (const auto& f : frequency)
                if (f.current > 0) r.cpuMHz = (std::max)(r.cpuMHz, int(f.current));
        DXGI_QUERY_VIDEO_MEMORY_INFO video{};
        if (adapter && SUCCEEDED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &video))) {
            r.localMiB = int(video.CurrentUsage >> 20);
            r.budgetMiB = int(video.Budget >> 20);
        }
        for (unsigned n = 0; n < nodes; ++n) {
            info.Type = D3DKMT_QUERYSTATISTICS_NODE;
            info.QueryNode.NodeId = n;
            if (stats(&info) != 0) { running[n] = 0; continue; }
            auto& node = info.QueryResult.NodeInformation;
            auto total = node.GlobalInformation.RunningTime.QuadPart;
            if (running[n] && elapsed > 0 && total >= running[n]) {
                double percent = (total - running[n]) / (100.0 * elapsed);
                if (percent <= 101) r.gpu = (std::max)(r.gpu, percent);
            }
            running[n] = total;
#if DXGKDDI_INTERFACE_VERSION >= DXGKDDI_INTERFACE_VERSION_WDDM2_4
            if (node.NodePerfData.Frequency)
                r.gpuMHz = (std::max)(r.gpuMHz, int(node.NodePerfData.Frequency / 1000000));
#endif
        }
        last = r.at;
        AcquireSRWLockExclusive(&resourceLock);
        if (activeCapture.load() == id) {
            if (resources.capture != id) { resources.capture = id; resources.count = 0; }
            resources.samples[resources.count++] = r;
        }
        ReleaseSRWLockExclusive(&resourceLock);
        Sleep(500);
    }
    if (adapter) adapter->Release();
    if (power) FreeLibrary(power);
    return 0;
}
