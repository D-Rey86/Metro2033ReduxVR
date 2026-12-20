#pragma once

#include <windows.h>

namespace VRDiagnostics {

enum class Mode : char { Off = 0, Compatibility = 'c', FramePacing = 'f', InputTracking = 'i', StereoAlignment = 's' };
constexpr wchar_t requestFile[] = L"vr_diagnostics_next.txt";
constexpr wchar_t reportFolder[] = L"vr_diagnostics";
constexpr wchar_t compatibilityVariable[] = L"METRO_VR_COMPATIBILITY_CAPTURE";

// An exclusive open claims a request once, including across Steam's own
// launch process. Expiry covers failed launches and abandoned requests.
inline Mode ConsumeRequest()
{
    HANDLE file = CreateFileW(requestFile, GENERIC_READ | DELETE, 0, nullptr, OPEN_EXISTING,
        FILE_FLAG_DELETE_ON_CLOSE | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return Mode::Off;
    FILETIME written{}, now{};
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER current{}, previous{};
    current.LowPart = now.dwLowDateTime;
    current.HighPart = now.dwHighDateTime;
    BY_HANDLE_FILE_INFORMATION info{};
    char value[2]{};
    DWORD count = 0;
    const bool valid = GetFileInformationByHandle(file, &info)
        && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        && GetFileTime(file, nullptr, nullptr, &written)
        && ReadFile(file, value, sizeof(value), &count, nullptr) && count == 1;
    CloseHandle(file);
    previous.LowPart = written.dwLowDateTime;
    previous.HighPart = written.dwHighDateTime;
    if (!valid || current.QuadPart < previous.QuadPart ||
            current.QuadPart - previous.QuadPart > 120ULL * 10000000)
        return Mode::Off;
    switch (value[0]) {
    case 'c': return Mode::Compatibility;
    case 'f': return Mode::FramePacing;
    case 'i': return Mode::InputTracking;
    case 's': return Mode::StereoAlignment;
    default: return Mode::Off;
    }
}

} // namespace VRDiagnostics
