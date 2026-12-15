#pragma once

#include <windows.h>
#include <dbghelp.h>
#include <cstring>
#include <cstdint>
#include <filesystem>
#include <string>

namespace MetroVR {

// Snapshot the exact file offered in the dialog. A second crash while the
// dialog is open must never substitute a different attachment.
struct CrashReport {
    std::string bytes;
    std::string summary;
    FILETIME when{};
};

namespace CrashDetail {

inline bool Range(const std::string& data, size_t offset, size_t length)
{
    return offset <= data.size() && length <= data.size() - offset;
}

template<class T>
bool Read(const std::string& data, size_t offset, T& value)
{
    if (!Range(data, offset, sizeof(T))) return false;
    std::memcpy(&value, data.data() + offset, sizeof(T));
    return true;
}

inline bool Inspect(CrashReport& report, ULONGLONG now)
{
    const auto& data = report.bytes;
    MINIDUMP_HEADER header{};
    if (!Read(data, 0, header) || header.Signature != MINIDUMP_SIGNATURE ||
        (header.Version & 0xffff) != MINIDUMP_VERSION || header.NumberOfStreams > 64 ||
        (header.Flags & ~ULONG64(MiniDumpWithAvxXStateContext)) != (MiniDumpFilterModulePaths | MiniDumpWithoutOptionalData))
        return false;

    ULARGE_INTEGER stamp{};
    stamp.QuadPart = (11644473600ULL + header.TimeDateStamp) * 10000000ULL;
    if (stamp.QuadPart > now || now - stamp.QuadPart > 14ULL * 86400 * 10000000)
        return false;
    report.when = {stamp.LowPart, stamp.HighPart};

    MINIDUMP_EXCEPTION_STREAM fault{};
    MINIDUMP_THREAD thread{};
    MINIDUMP_LOCATION_DESCRIPTOR modules{};
    bool marked = false;
    for (size_t i = 0; i < header.NumberOfStreams; ++i) {
        MINIDUMP_DIRECTORY entry{};
        if (!Read(data, header.StreamDirectoryRva + i * sizeof(entry), entry)) return false;
        const auto& loc = entry.Location;
        if (!Range(data, loc.Rva, loc.DataSize)) return false;
        switch (entry.StreamType) {
        case 0x4D565201: {
            constexpr char tag[] = "MetroVR-1";
            if (marked || loc.DataSize != sizeof(tag) ||
                std::memcmp(data.data() + loc.Rva, tag, sizeof(tag))) return false;
            marked = true;
            break;
        }
        case ThreadListStream: {
            ULONG count = 0;
            if (thread.ThreadId || loc.DataSize != sizeof(count) + sizeof(thread) ||
                !Read(data, loc.Rva, count) || count != 1 ||
                !Read(data, loc.Rva + sizeof(count), thread)) return false;
            break;
        }
        case ExceptionStream:
            if (fault.ThreadId || loc.DataSize != sizeof(fault) || !Read(data, loc.Rva, fault))
                return false;
            break;
        case ModuleListStream:
            if (modules.DataSize) return false;
            modules = loc;
            break;
        case Memory64ListStream:
        case HandleDataStream:
            return false;
        }
    }
    ULONG count = 0;
    if (!marked || !fault.ThreadId || thread.ThreadId != fault.ThreadId ||
        !thread.Stack.Memory.DataSize || !Range(data, thread.Stack.Memory.Rva, thread.Stack.Memory.DataSize) ||
        !fault.ThreadContext.DataSize || !Range(data, fault.ThreadContext.Rva, fault.ThreadContext.DataSize) ||
        !Read(data, modules.Rva, count) || !count || count > 4096 ||
        modules.DataSize != sizeof(count) + count * sizeof(MINIDUMP_MODULE))
        return false;

    const auto& ex = fault.ExceptionRecord;
    char code[64];
    sprintf_s(code, "exception 0x%08lX", ex.ExceptionCode);
    report.summary = code;
    for (size_t i = 0; i < count; ++i) {
        MINIDUMP_MODULE module{};
        if (!Read(data, modules.Rva + sizeof(count) + i * sizeof(module), module)) return false;
        const auto offset = ex.ExceptionAddress - module.BaseOfImage;
        if (i && offset >= module.SizeOfImage) continue;
        ULONG len = 0;
        if (!Read(data, module.ModuleNameRva, len) || !len || len % 2 || len > 512 ||
            !Range(data, module.ModuleNameRva + sizeof(len), len)) return false;
        std::wstring name(len / 2, L'\0');
        std::memcpy(name.data(), data.data() + module.ModuleNameRva + sizeof(len), len);
        if (!i && (name.size() != 9 || _wcsicmp(name.c_str(), L"metro.exe"))) return false;
        if (offset >= module.SizeOfImage) continue;
        // Never extract a path, command line or arbitrary stack text.
        if (name.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._- ") ==
                std::wstring::npos) {
            sprintf_s(code, " + 0x%llX (image stamp %08lX)", offset, module.TimeDateStamp);
            report.summary += " in ";
            for (auto c : name) report.summary += static_cast<char>(c);
            report.summary += code;
        }
        break;
    }
    return true;
}
} // namespace CrashDetail

inline CrashReport RecentDump(const std::filesystem::path& game)
{
    HANDLE file = CreateFileW((game / L"MetroVR-last.dmp").c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    CrashReport report;
    BY_HANDLE_FILE_INFORMATION info{};
    if (GetFileInformationByHandle(file, &info) && info.nNumberOfLinks == 1 &&
        !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) &&
        !info.nFileSizeHigh && info.nFileSizeLow && info.nFileSizeLow <= (4u << 20)) {
        report.bytes.resize(info.nFileSizeLow);
        DWORD read = 0;
        if (!ReadFile(file, report.bytes.data(), info.nFileSizeLow, &read, nullptr) ||
            read != info.nFileSizeLow) report.bytes.clear();
    }
    CloseHandle(file);
    FILETIME time{};
    GetSystemTimeAsFileTime(&time);
    ULARGE_INTEGER now{};
    now.LowPart = time.dwLowDateTime;
    now.HighPart = time.dwHighDateTime;
    if (!CrashDetail::Inspect(report, now.QuadPart)) return {};
    return report;
}
}
