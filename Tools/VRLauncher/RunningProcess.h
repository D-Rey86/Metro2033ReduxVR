#pragma once
#include <windows.h>
#include <tlhelp32.h>

namespace MetroVR {
inline bool ProcessMayBeRunning(DWORD pid)
{
    HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!process)
        return GetLastError() != ERROR_INVALID_PARAMETER;
    const DWORD status = WaitForSingleObject(process, 0);
    CloseHandle(process);
    return status != WAIT_OBJECT_0;
}

inline bool ProcessRunning(const wchar_t* name, bool fallback = false)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return fallback;
    PROCESSENTRY32W entry{sizeof(entry)};
    BOOL available = Process32FirstW(snapshot, &entry);
    bool found = false;
    while (available) {
        if (_wcsicmp(entry.szExeFile, name) == 0 && ProcessMayBeRunning(entry.th32ProcessID)) {
            found = true;
            break;
        }
        available = Process32NextW(snapshot, &entry);
    }
    if (!found && GetLastError() != ERROR_NO_MORE_FILES)
        found = fallback;
    CloseHandle(snapshot);
    return found;
}
}
