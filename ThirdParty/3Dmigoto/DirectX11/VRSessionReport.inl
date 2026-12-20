// Included after CompatibilityLog. Only fixed, non-identifying hardware fields.
DWORD WINAPI ReportHardware(void*)
{
    auto number = [](HKEY hive, const char* path, const char* key) -> int {
        DWORD value{}, size = sizeof(value);
        return RegGetValueA(hive, path, key, RRF_RT_REG_DWORD, nullptr, &value, &size)
            == ERROR_SUCCESS ? int(value) : -1;
    };
    auto read = [](const char* path, const char* key, char* buffer, DWORD size) {
        const DWORD capacity = size;
        if (RegGetValueA(HKEY_LOCAL_MACHINE, path, key, RRF_RT_REG_SZ, nullptr, buffer, &size))
            strcpy_s(buffer, capacity, "unavailable");
        for (char* p = buffer; *p; ++p)
            if (*p < 32 || strchr("\"/\\", *p)) *p = ' ';
    };
    const char* cpu = "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";
    const char* windows = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
    char model[160]{}, build[32]{}, version[32]{}, plan[64]{};
    read(cpu, "ProcessorNameString", model, sizeof(model));
    read(windows, "CurrentBuildNumber", build, sizeof(build));
    read(windows, "DisplayVersion", version, sizeof(version));
    read("SYSTEM\\CurrentControlSet\\Control\\Power\\User\\PowerSchemes",
        "ActivePowerScheme", plan, sizeof(plan));
    DWORD bytes{};
    int cores = -1;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &bytes);
    if (bytes && bytes <= 1024 * 1024) {
        auto memory = (BYTE*)HeapAlloc(GetProcessHeap(), 0, bytes);
        if (memory && GetLogicalProcessorInformationEx(RelationProcessorCore,
                (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)memory, &bytes)) {
            cores = 0;
            for (DWORD offset = 0; offset < bytes;) {
                auto entry = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)(memory + offset);
                if (!entry->Size || entry->Size > bytes - offset) { cores = -1; break; }
                ++cores;
                offset += entry->Size;
            }
        }
        if (memory) HeapFree(GetProcessHeap(), 0, memory);
    }
    MEMORYSTATUSEX ram{sizeof(ram)};
    GlobalMemoryStatusEx(&ram);
    CompatibilityLog("cpu=\"%s\" physical_cores=%d logical_processors=%u registry_mhz=%d ram_mib=%llu\n",
        model, cores, GetActiveProcessorCount(ALL_PROCESSOR_GROUPS),
        number(HKEY_LOCAL_MACHINE, cpu, "~MHz"), ram.ullTotalPhys >> 20);
    CompatibilityLog("windows_build=%s ubr=%d display_version=%s power_plan=%s "
        "HwSchMode=%d AutoGameModeEnabled=%d (-1=unavailable or system default)\n",
        build, number(HKEY_LOCAL_MACHINE, windows, "UBR"), version,
        !_strnicmp(plan,"381b4222",8) ? "balanced" : !_strnicmp(plan,"8c5e7fda",8) ? "high-performance" :
        !_strnicmp(plan,"a1841308",8) ? "power-saver" : !_strnicmp(plan,"e9a42b02",8) ? "ultimate" : "other-or-unknown",
        number(HKEY_LOCAL_MACHINE,"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers","HwSchMode"),
        number(HKEY_CURRENT_USER,"Software\\Microsoft\\GameBar","AutoGameModeEnabled"));
    WIN32_FIND_DATAW item{};
    HANDLE gog = FindFirstFileW(L"goggame-*.info", &item);
    if (gog != INVALID_HANDLE_VALUE) FindClose(gog);
    CompatibilityLog("store_hint=%s\n", gog != INVALID_HANDLE_VALUE ? "GOG" :
        GetModuleHandleW(L"steam_api64.dll") ? "Steam" : "unknown");
    return 0;
}
