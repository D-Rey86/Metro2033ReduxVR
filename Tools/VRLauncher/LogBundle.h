#pragma once

// Collects the VR mod's logs and settings into one ZIP for a bug report.
// Text files have the Windows user name, profile path and PC name removed
// before they are stored. Everything stays local until the player sends it.

#include "CrashReport.h"
#include <windows.h>
#include <bcrypt.h>
#include <winevt.h>
#include <shlobj.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "wevtapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

namespace MetroVR {

inline constexpr wchar_t logReportFolder[] = L"vr_reports";
inline constexpr std::size_t logBundleFileLimit = 16u << 20;
inline constexpr std::size_t logBundleTotalLimit = 48u << 20;
inline constexpr std::size_t logBundleNameLimit = 64;
inline constexpr std::size_t logIssueLimit = 2000;

struct LogBundleResult {
    bool ok = false;
    std::filesystem::path zip;
    std::string uploadBytes, textOnly;
    std::size_t files = 0;
    std::uint64_t bytes = 0;
    std::wstring error;
};

namespace LogBundleDetail {

inline std::string Utf8(const std::wstring& text, UINT codePage = CP_UTF8)
{
    if (text.empty())
        return {};
    const int size = WideCharToMultiByte(codePage, 0, text.data(), static_cast<int>(text.size()),
        nullptr, 0, nullptr, nullptr);
    std::string result(size > 0 ? size : 0, '\0');
    if (size > 0)
        WideCharToMultiByte(codePage, 0, text.data(), static_cast<int>(text.size()),
            result.data(), size, nullptr, nullptr);
    return result;
}

inline std::wstring Environment(const wchar_t* name)
{
    wchar_t value[32768]{};
    const DWORD length = GetEnvironmentVariableW(name, value, static_cast<DWORD>(std::size(value)));
    return length && length < std::size(value) ? std::wstring(value, length) : std::wstring{};
}

inline char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }
inline bool WordChar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'
        || static_cast<unsigned char>(c) >= 0x80;
}

// ASCII case-insensitive replacement. wholeWord keeps short names from
// matching inside longer words.
inline void Replace(std::string& text, const std::string& needle, const std::string& replacement, bool wholeWord)
{
    if (needle.empty() || text.size() < needle.size())
        return;
    std::string out;
    out.reserve(text.size());
    std::size_t start = 0;
    for (std::size_t i = 0; i + needle.size() <= text.size();) {
        bool match = true;
        for (std::size_t n = 0; n < needle.size() && match; ++n)
            match = Lower(text[i + n]) == Lower(needle[n]);
        if (match && wholeWord)
            match = (i == 0 || !WordChar(text[i - 1])) &&
                (i + needle.size() == text.size() || !WordChar(text[i + needle.size()]));
        if (!match) {
            ++i;
            continue;
        }
        out.append(text, start, i - start);
        out += replacement;
        i += needle.size();
        start = i;
    }
    if (start == 0)
        return;
    out.append(text, start, std::string::npos);
    text.swap(out);
}

// Any "...\Users\<name>\" left after the specific replacements, in any
// slash style, including paths for other accounts on the PC.
inline void ScrubUserFolders(std::string& text)
{
    static const std::string users = "users";
    std::string out;
    out.reserve(text.size());
    std::size_t start = 0;
    for (std::size_t i = 1; i + users.size() < text.size(); ++i) {
        const char before = text[i - 1];
        if (before != '\\' && before != '/')
            continue;
        bool match = true;
        for (std::size_t n = 0; n < users.size() && match; ++n)
            match = Lower(text[i + n]) == users[n];
        if (!match)
            continue;
        std::size_t name = i + users.size();
        if (text[name] != '\\' && text[name] != '/')
            continue;
        while (name < text.size() && (text[name] == '\\' || text[name] == '/'))
            ++name;
        std::size_t end = name;
        while (end < text.size() && text[end] != '\\' && text[end] != '/' && text[end] != '"' &&
                text[end] != '\'' && text[end] != '\r' && text[end] != '\n' && text[end] != ',' &&
                text[end] != ';' && text[end] != '\0')
            ++end;
        if (end == name)
            continue;
        const std::string folder = text.substr(name, end - name);
        std::string lower;
        for (const char c : folder)
            lower += Lower(c);
        if (lower == "public" || lower == "default" || lower == "<user>" || lower == "all users")
            continue;
        out.append(text, start, name - start);
        out += "<user>";
        start = end;
        i = end;
    }
    if (start == 0)
        return;
    out.append(text, start, std::string::npos);
    text.swap(out);
}

struct Scrubber {
    std::vector<std::pair<std::string, std::string>> paths;
    std::vector<std::pair<std::string, std::string>> words;

    void AddPath(const std::wstring& path, const char* replacement)
    {
        if (path.size() < 4)
            return;
        for (const UINT codePage : {static_cast<UINT>(CP_UTF8), static_cast<UINT>(CP_ACP)}) {
            const auto narrow = Utf8(path, codePage);
            std::string forward = narrow, escaped;
            std::replace(forward.begin(), forward.end(), '\\', '/');
            for (const char c : narrow) {
                escaped += c;
                if (c == '\\')
                    escaped += '\\';
            }
            paths.emplace_back(escaped, replacement);
            paths.emplace_back(narrow, replacement);
            paths.emplace_back(forward, replacement);
        }
    }

    void AddWord(const std::wstring& word, const char* replacement)
    {
        if (word.size() < 3)
            return;
        for (const UINT codePage : {static_cast<UINT>(CP_UTF8), static_cast<UINT>(CP_ACP)})
            words.emplace_back(Utf8(word, codePage), replacement);
    }

    void Apply(std::string& text) const
    {
        for (const auto& [needle, replacement] : paths)
            Replace(text, needle, replacement, false);
        ScrubUserFolders(text);
        for (const auto& [needle, replacement] : words)
            Replace(text, needle, replacement, true);
    }
};

inline const std::array<std::uint32_t, 256>& CrcTable()
{
    static const auto table = [] {
        std::array<std::uint32_t, 256> values{};
        for (std::uint32_t n = 0; n < 256; ++n) {
            std::uint32_t c = n;
            for (int k = 0; k < 8; ++k)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            values[n] = c;
        }
        return values;
    }();
    return table;
}

inline std::uint32_t Crc32(const std::string& data)
{
    const auto& table = CrcTable();
    std::uint32_t crc = 0xFFFFFFFFu;
    for (const unsigned char c : data)
        crc = table[(crc ^ c) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

// Stored (uncompressed) ZIP. Logs are small, and Windows Explorer and every
// upload service read this format.
class ZipWriter {
public:
    void Add(std::string name, const std::string& data, const SYSTEMTIME& local)
    {
        std::replace(name.begin(), name.end(), '\\', '/');
        Entry entry{name, Crc32(data), static_cast<std::uint32_t>(data.size()),
            static_cast<std::uint32_t>(body.size()), DosTime(local), DosDate(local)};
        Header(body, 0x04034b50u, entry, false);
        body += data;
        entries.push_back(std::move(entry));
    }

    std::string Finish() const
    {
        std::string directory;
        for (const auto& entry : entries)
            Header(directory, 0x02014b50u, entry, true);
        std::string result = body + directory;
        Put32(result, 0x06054b50u);
        Put16(result, 0);
        Put16(result, 0);
        Put16(result, static_cast<std::uint16_t>(entries.size()));
        Put16(result, static_cast<std::uint16_t>(entries.size()));
        Put32(result, static_cast<std::uint32_t>(directory.size()));
        Put32(result, static_cast<std::uint32_t>(body.size()));
        Put16(result, 0);
        return result;
    }

    std::size_t Size() const { return body.size(); }
    std::size_t Count() const { return entries.size(); }

private:
    struct Entry {
        std::string name;
        std::uint32_t crc, size, offset;
        std::uint16_t time, date;
    };

    static void Put16(std::string& out, std::uint16_t value)
    {
        out += static_cast<char>(value & 0xFF);
        out += static_cast<char>(value >> 8);
    }
    static void Put32(std::string& out, std::uint32_t value)
    {
        Put16(out, static_cast<std::uint16_t>(value & 0xFFFF));
        Put16(out, static_cast<std::uint16_t>(value >> 16));
    }
    static std::uint16_t DosTime(const SYSTEMTIME& t)
    {
        return static_cast<std::uint16_t>((t.wHour << 11) | (t.wMinute << 5) | (t.wSecond / 2));
    }
    static std::uint16_t DosDate(const SYSTEMTIME& t)
    {
        const int year = std::max(1980, static_cast<int>(t.wYear));
        return static_cast<std::uint16_t>(((year - 1980) << 9) | (t.wMonth << 5) | t.wDay);
    }
    static void Header(std::string& out, std::uint32_t signature, const Entry& entry, bool central)
    {
        Put32(out, signature);
        if (central)
            Put16(out, 20);                  // made by: version 2.0, MS-DOS attributes
        Put16(out, 20);                      // version needed
        Put16(out, 0x0800);                  // UTF-8 names
        Put16(out, 0);                       // stored
        Put16(out, entry.time);
        Put16(out, entry.date);
        Put32(out, entry.crc);
        Put32(out, entry.size);
        Put32(out, entry.size);
        Put16(out, static_cast<std::uint16_t>(entry.name.size()));
        Put16(out, 0);                       // extra
        if (central) {
            Put16(out, 0);                   // comment
            Put16(out, 0);                   // disk
            Put16(out, 0);                   // internal attributes
            Put32(out, 0);                   // external attributes
            Put32(out, entry.offset);
        }
        out += entry.name;
    }

    std::string body;
    std::vector<Entry> entries;
};

inline bool ReadFile(const std::filesystem::path& path, std::string& data, std::uint64_t& size)
{
    // Share delete/write so a log the game still holds open can be read.
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER length{};
    BY_HANDLE_FILE_INFORMATION info{};
    bool ok = GetFileSizeEx(file, &length) && GetFileInformationByHandle(file, &info) &&
        !(info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY));
    size = ok ? static_cast<std::uint64_t>(length.QuadPart) : 0;
    if (ok && size <= logBundleFileLimit) {
        data.resize(static_cast<std::size_t>(size));
        DWORD read = 0;
        ok = size == 0 || (::ReadFile(file, data.data(), static_cast<DWORD>(size), &read, nullptr) && read == size);
    }
    CloseHandle(file);
    return ok;
}

inline std::string Sha256(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return "unreadable";
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        return "unavailable";
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    std::vector<char> bytes(1 << 16);
    while (ok && file) {
        file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (const auto count = static_cast<ULONG>(file.gcount()))
            ok = BCryptHashData(hash, reinterpret_cast<PUCHAR>(bytes.data()), count, 0) >= 0;
    }
    std::array<UCHAR, 32> digest{};
    ok = ok && !file.bad() && BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
    if (hash) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (!ok)
        return "unreadable";
    std::string hex;
    char pair[3];
    for (const auto b : digest) {
        sprintf_s(pair, "%02X", b);
        hex += pair;
    }
    return hex;
}

inline std::string Stamp(const FILETIME& time)
{
    SYSTEMTIME utc{};
    FileTimeToSystemTime(&time, &utc);
    char text[32];
    sprintf_s(text, "%04u-%02u-%02u %02u:%02u:%02u UTC", utc.wYear, utc.wMonth, utc.wDay,
        utc.wHour, utc.wMinute, utc.wSecond);
    return text;
}

inline bool FileInfo(const std::filesystem::path& path, std::uint64_t& size, FILETIME& written)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) ||
            (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return false;
    size = (static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
    written = data.ftLastWriteTime;
    return true;
}

// Newest files first, text only, not recursive.
inline bool CaptureFile(const std::filesystem::path& path)
{
    auto ext = path.extension().wstring();
    for (auto& c : ext)
        c = static_cast<wchar_t>(towlower(c));
    const auto name = path.filename().wstring();
    if (name.size() > 84 || (ext != L".txt" && ext != L".csv"))
        return false;
    for (const wchar_t c : name)
        if (!((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') ||
                c == L'_' || c == L'.' || c == L'-'))
            return false;
    return true;
}

inline std::vector<std::filesystem::path> FolderFiles(const std::filesystem::path& folder, std::size_t limit)
{
    std::vector<std::pair<ULONGLONG, std::filesystem::path>> found;
    std::error_code error;
    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        std::error_code entryError;
        if (!it->is_regular_file(entryError) || it->is_symlink(entryError) || !CaptureFile(it->path()))
            continue;
        std::uint64_t size = 0;
        FILETIME written{};
        if (!FileInfo(it->path(), size, written))
            continue;
        found.emplace_back((static_cast<ULONGLONG>(written.dwHighDateTime) << 32) | written.dwLowDateTime, it->path());
    }
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<std::filesystem::path> result;
    for (std::size_t n = 0; n < found.size() && n < limit; ++n)
        result.push_back(found[n].second);
    return result;
}

// Metro's own graphics config lives in %LOCALAPPDATA%\4A Games\Metro 2033\<account id>\user.cfg.
inline std::vector<std::pair<std::filesystem::path, std::wstring>> MetroConfigs()
{
    std::vector<std::pair<std::filesystem::path, std::wstring>> result;
    PWSTR local = nullptr;
    if (SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local) != S_OK) {
        CoTaskMemFree(local);
        return result;
    }
    const std::filesystem::path root = std::filesystem::path(local) / L"4A Games" / L"Metro 2033";
    CoTaskMemFree(local);
    std::error_code error;
    for (std::filesystem::directory_iterator it(root, error), end; !error && it != end; it.increment(error)) {
        std::error_code entryError;
        if (it->is_directory(entryError) && !it->is_symlink(entryError) &&
                std::filesystem::is_regular_file(it->path() / L"user.cfg", entryError))
            result.emplace_back(it->path() / L"user.cfg", it->path().filename().wstring());
    }
    return result;
}

inline std::string WindowsVersion()
{
    using RtlGetVersionFn = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);
    RTL_OSVERSIONINFOW info{sizeof(info)};
    const auto ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto get = ntdll ? reinterpret_cast<RtlGetVersionFn>(GetProcAddress(ntdll, "RtlGetVersion")) : nullptr;
    if (!get || get(&info) != 0)
        return "unknown";
    char text[64];
    sprintf_s(text, "%lu.%lu build %lu", info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber);
    return text;
}

inline std::wstring SafeFileName(const std::wstring& name)
{
    std::wstring result;
    for (const wchar_t c : name) {
        if (result.size() >= 32)
            break;
        const bool keep = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') ||
            c == L'-' || c == L'_';
        if (keep)
            result += c;
        else if (!result.empty() && result.back() != L'_')
            result += L'_';
    }
    while (!result.empty() && result.back() == L'_')
        result.pop_back();
    return result.empty() ? L"player" : result;
}

inline std::string CleanLine(std::wstring text, std::size_t limit)
{
    if (text.size() > limit)
        text.resize(limit);
    return Utf8(text);
}

// Query only on explicit report creation. No game-side handler, dump or polling.
struct EventHandle {
    EVT_HANDLE value;
    explicit EventHandle(EVT_HANDLE handle) : value(handle) {}
    EventHandle(const EventHandle&) = delete;
    EventHandle& operator=(const EventHandle&) = delete;
    ~EventHandle() { if (value) EvtClose(value); }
};

inline std::string RecentCrashes(const std::filesystem::path& game)
{
    constexpr auto unavailable = "Windows application crash history unavailable.\r\n";
    EventHandle query(EvtQuery(nullptr, L"Application",
        L"*[System[Provider[@Name='Application Error'] and EventID=1000 and "
        L"TimeCreated[timediff(@SystemTime) <= 1209600000]]]",
        EvtQueryChannelPath | EvtQueryReverseDirection));
    if (!query.value) return unavailable;
    const wchar_t* paths[] = {
        L"Event/System/TimeCreated/@SystemTime", L"Event/EventData/Data[@Name='AppPath']",
        L"Event/EventData/Data[@Name='AppVersion']", L"Event/EventData/Data[@Name='ModuleName']",
        L"Event/EventData/Data[@Name='ModuleVersion']", L"Event/EventData/Data[@Name='ExceptionCode']",
        L"Event/EventData/Data[@Name='FaultingOffset']",
    };
    EventHandle context(EvtCreateRenderContext(ARRAYSIZE(paths), paths, EvtRenderContextValues));
    if (!context.value) return unavailable;
    const auto exe = (game / L"metro.exe").lexically_normal();
    std::string report = "\r\nRecent Metro crashes for this installation (Windows, last 14 days, UTC)\r\n";
    unsigned matches = 0;
    const auto start = GetTickCount64();
    for (unsigned i = 0; matches < 3; ++i) {
        if (i == 256 || GetTickCount64() - start > 500)
            return report + "Search stopped at the report limit.\r\n";
        EVT_HANDLE handle = nullptr;
        DWORD count = 0;
        if (!EvtNext(query.value, 1, &handle, 100, 0, &count)) {
            if (GetLastError() != ERROR_NO_MORE_ITEMS) return report + unavailable;
            break;
        }
        EventHandle event(handle);
        alignas(EVT_VARIANT) BYTE buffer[8192];
        DWORD used = 0, fields = 0;
        if (!EvtRender(context.value, handle, EvtRenderEventValues, sizeof(buffer), buffer,
                &used, &fields) || fields != ARRAYSIZE(paths)) continue;
        const auto* data = reinterpret_cast<const EVT_VARIANT*>(buffer);
        if (data[0].Type != EvtVarTypeFileTime || data[1].Type != EvtVarTypeString ||
            !data[1].StringVal || _wcsicmp(data[1].StringVal, exe.c_str())) continue;
        FILETIME fileTime{};
        static_assert(sizeof(fileTime) == sizeof(data[0].FileTimeVal));
        std::memcpy(&fileTime, &data[0].FileTimeVal, sizeof(fileTime));
        SYSTEMTIME utc{};
        if (!FileTimeToSystemTime(&fileTime, &utc)) continue;
        char stamp[32];
        sprintf_s(stamp, "%04u-%02u-%02uT%02u:%02u:%02uZ", utc.wYear, utc.wMonth, utc.wDay,
            utc.wHour, utc.wMinute, utc.wSecond);
        auto field = [&](unsigned index) -> std::string {
            if (data[index].Type != EvtVarTypeString || !data[index].StringVal) return "?";
            std::wstring value(data[index].StringVal);
            if (value.empty() || value.size() > 128 ||
                value.find_first_of(L"\\/:") != std::wstring::npos) return "?";
            for (auto c : value) if (c < 32) return "?";
            return Utf8(value);
        };
        report += std::string(stamp) + " Metro " + field(2) + " module " + field(3) + " " +
            field(4) + " exception " + field(5) + " offset " + field(6) + "\r\n";
        ++matches;
    }
    if (!matches) report += "No matching Application Error events found. Windows can miss crashes.\r\n";
    return report;
}

} // namespace LogBundleDetail

// extraInfo is appended to report-info.txt (runtime choice, store check, ...).
inline LogBundleResult CreateLogBundle(const std::filesystem::path& gameDirectory,
    const std::wstring& playerName, const std::string& extraInfo = {},
    const std::wstring& issue = {}, const CrashReport& crash = {},
    bool attachDump = false, bool upload = false)
{
    namespace D = LogBundleDetail;
    LogBundleResult result;

    D::Scrubber scrub;
    const auto profile = D::Environment(L"USERPROFILE");
    const auto userName = D::Environment(L"USERNAME");
    scrub.AddPath(profile, "%USERPROFILE%");
    scrub.AddWord(userName, "<user>");
    scrub.AddWord(D::Environment(L"COMPUTERNAME"), "<pc>");
    const auto configs = D::MetroConfigs();
    for (const auto& config : configs)
        scrub.AddWord(config.second, "<account>");

    SYSTEMTIME local{};
    GetLocalTime(&local);
    FILETIME nowFile{};
    GetSystemTimeAsFileTime(&nowFile);

    D::ZipWriter zip;
    const bool includeDump = attachDump && !crash.bytes.empty();
    // Leave room for the report, inventories and ZIP directory in the
    // receiver's 25 MiB allowance. Keep the existing local-only limit.
    const size_t reserved = includeDump ? crash.bytes.size() + 64 : 0;
    const size_t limit = (upload ? (24u << 20) : logBundleTotalLimit) - reserved;
    std::string inventory = "file,size_bytes,modified,sha256\r\n";
    std::string skipped;

    const auto add = [&](const std::filesystem::path& source, const std::string& zipName) {
        std::string data;
        std::uint64_t size = 0;
        if (!D::ReadFile(source, data, size))
            return;
        if (size > logBundleFileLimit || zip.Size() + size > limit) {
            skipped += zipName + " (" + std::to_string(size) + " bytes, over the size limit)\r\n";
            return;
        }
        if (data.find('\0') != std::string::npos) {
            skipped += zipName + " (not a text file)\r\n";
            return;
        }
        scrub.Apply(data);
        zip.Add("logs/" + zipName, data, local);
    };

    const auto& game = gameDirectory;
    for (const auto* name : {L"vr_compatibility_log.txt", L"vr_compatibility_previous.txt",
            L"vr_menu_settings.txt", L"metro2033vr-runtime.ini", L"vr_equipment_layout.txt",
            L"vr_weapon_aim_v1.txt", L"Metro2033ReduxVR.install.json", L"d3dx.ini", L"d3d11_log.txt"}) {
        std::error_code error;
        if (std::filesystem::is_regular_file(game / name, error))
            add(game / name, D::Utf8(name));
    }
    {
        std::error_code error;
        if (std::filesystem::is_regular_file(game / L"MetroOFXR" / L"ofxr_bridge.ini", error))
            add(game / L"MetroOFXR" / L"ofxr_bridge.ini", "MetroOFXR/ofxr_bridge.ini");
    }
    for (const auto& file : D::FolderFiles(game / L"vr_diagnostics", 20))
        add(file, "vr_diagnostics/" + D::Utf8(file.filename().wstring()));
    for (const auto& file : D::FolderFiles(game / L"vr_perf", 10))
        add(file, "vr_perf/" + D::Utf8(file.filename().wstring()));
    for (std::size_t n = 0; n < configs.size(); ++n)
        add(configs[n].first, configs.size() == 1 ? "metro-config/user.cfg"
            : "metro-config/user-" + std::to_string(n + 1) + ".cfg");

    // Versions of the mod files, so a report can be matched to a build.
    std::string listing = "name,size_bytes,modified\r\n";
    {
        std::vector<std::filesystem::path> top;
        std::error_code error;
        for (std::filesystem::directory_iterator it(game, error), end; !error && it != end; it.increment(error))
            top.push_back(it->path());
        std::sort(top.begin(), top.end());
        for (const auto& path : top) {
            std::uint64_t size = 0;
            FILETIME written{};
            std::string name = D::Utf8(path.filename().wstring());
            scrub.Apply(name);
            if (!D::FileInfo(path, size, written)) {
                listing += name + "\\,dir,\r\n";
                continue;
            }
            listing += name + "," + std::to_string(size) + "," + D::Stamp(written) + "\r\n";
        }
    }
    for (const auto* name : {L"d3d11.dll", L"openvr_api.dll", L"metrovr_openxr.dll", L"metrovr_steamvr.dll",
            L"Metro 2033 Redux VR.exe", L"MetroVRPracticeProfile.dll", L"MetroVRPractice.exe",
            L"nvapi64.dll", L"dxgi.dll", L"metro.exe"}) {
        std::uint64_t size = 0;
        FILETIME written{};
        if (D::FileInfo(game / name, size, written))
            inventory += D::Utf8(name) + "," + std::to_string(size) + "," + D::Stamp(written) + "," +
                D::Sha256(game / name) + "\r\n";
    }

    std::string info = "Metro 2033 Redux VR log report\r\n";
    info += "Player: " + D::CleanLine(playerName, logBundleNameLimit) + "\r\n";
    info += "Created: " + D::Stamp(nowFile) + "\r\n";
    // Keep the description in the required, allowlisted report entry.
    // Prefix each line so pasted log text cannot masquerade as report fields.
    if (issue.find_first_not_of(L" \t\r\n") != std::wstring::npos) {
        std::string description = D::Utf8(issue.substr(0, logIssueLimit));
        scrub.Apply(description);
        info += "\r\nIssue description:\r\n  ";
        for (std::size_t i = 0; i < description.size(); ++i) {
            const char c = description[i];
            if (c == '\r' || c == '\n') {
                if (c == '\r' && i + 1 < description.size() && description[i + 1] == '\n')
                    ++i;
                info += "\r\n  ";
            } else {
                info += static_cast<unsigned char>(c) < 32 ? ' ' : c;
            }
        }
        info += "\r\n\r\n";
    }
    info += "Windows: " + D::WindowsVersion() + "\r\n";
    std::string gamePath = D::Utf8(game.wstring());
    scrub.Apply(gamePath);
    info += "Game folder: " + gamePath + "\r\n";
    if (!extraInfo.empty()) {
        std::string extra = extraInfo;
        scrub.Apply(extra);
        info += extra;
        if (info.back() != '\n')
            info += "\r\n";
    }
    if (!crash.bytes.empty()) {
        auto summary = crash.summary;
        scrub.Apply(summary);
        info += "\r\nLast Metro VR crash captured here (may be from a previous session)\r\n";
        info += D::Stamp(crash.when) + " " + summary + "\r\n";
    }
    auto crashes = D::RecentCrashes(game);
    scrub.Apply(crashes);
    info += crashes;
    if (!skipped.empty())
        info += "\r\nSkipped files:\r\n" + skipped;
    info += "\r\nThe Windows user name, profile folder and PC name were filtered in text files.\r\n";

    zip.Add("report-info.txt", info, local);
    zip.Add("mod-files.csv", inventory, local);
    zip.Add("game-folder.csv", listing, local);
    if (includeDump) {
        if (upload) result.textOnly = zip.Finish();
        zip.Add("crash/MetroVR.dmp", crash.bytes, local);
    }

    const auto folder = game / logReportFolder;
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) {
        result.error = L"Couldn't create the vr_reports folder in the game folder.";
        return result;
    }
    wchar_t stamp[32];
    swprintf_s(stamp, L"%04u%02u%02u-%02u%02u%02u", local.wYear, local.wMonth, local.wDay,
        local.wHour, local.wMinute, local.wSecond);
    result.zip = folder / (L"MetroVR-logs-" + D::SafeFileName(playerName) + L"-" + stamp +
        (includeDump ? L"-private.zip" : L".zip"));
    const auto temporary = std::filesystem::path(result.zip).concat(L".tmp");
    std::string bytes = zip.Finish();
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (!out.good()) {
            out.close();
            DeleteFileW(temporary.c_str());
            result.error = L"Couldn't write the log report. Check free space and access to the game folder.";
            return result;
        }
    }
    if (!MoveFileExW(temporary.c_str(), result.zip.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(temporary.c_str());
        result.error = L"Couldn't save the log report in the game folder.";
        return result;
    }
    result.ok = true;
    result.files = zip.Count();
    result.bytes = bytes.size();
    // Send this exact snapshot, even if a report at the same path is replaced.
    if (upload) result.uploadBytes = std::move(bytes);
    return result;
}

} // namespace MetroVR
