#define NOMINMAX
#include "VRLauncher/CrashReport.h"
#include "VRLauncher/LogUpload.h"

#include <cassert>

// Synthetic directory only. Does not read player files, crash a process or
// make any network calls.
static MetroVR::CrashReport Sample()
{
    MINIDUMP_HEADER header{};
    header.Signature = MINIDUMP_SIGNATURE;
    header.Version = MINIDUMP_VERSION;
    header.Flags = MiniDumpFilterModulePaths | MiniDumpWithoutOptionalData;
    header.NumberOfStreams = 4;
    header.StreamDirectoryRva = sizeof(header);
    header.TimeDateStamp = 1000000000;
    MINIDUMP_DIRECTORY entries[4]{};
    MetroVR::CrashReport sample;
    auto& bytes = sample.bytes;
    bytes.resize(sizeof(header) + sizeof(entries));
    auto append = [&](const auto& obj) {
        auto offset = static_cast<ULONG>(bytes.size());
        bytes.append(reinterpret_cast<const char*>(&obj), sizeof(obj));
        return offset;
    };
    auto block = append("sample");
    MINIDUMP_THREAD thread{};
    thread.ThreadId = 7;
    thread.Stack.Memory = {6, block};
    MINIDUMP_EXCEPTION_STREAM fault{};
    fault.ThreadId = thread.ThreadId;
    fault.ThreadContext = thread.Stack.Memory;
    fault.ExceptionRecord.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
    fault.ExceptionRecord.ExceptionAddress = 0x5123;
    MINIDUMP_MODULE module{};
    module.BaseOfImage = 0x5000;
    module.SizeOfImage = 0x1000;
    module.ModuleNameRva = append(18ul);
    append(L"metro.exe");
    entries[0] = {0x4d565201, {10, append("MetroVR-1")}};
    entries[1] = {ThreadListStream, {4 + sizeof(thread), append(1ul)}};
    append(thread);
    entries[2] = {ModuleListStream, {4 + sizeof(module), append(1ul)}};
    append(module);
    entries[3] = {ExceptionStream, {sizeof(fault), append(fault)}};
    std::memcpy(bytes.data(), &header, sizeof(header));
    std::memcpy(bytes.data() + sizeof(header), entries, sizeof(entries));
    return sample;
}

int main()
{
    using namespace MetroVR;
    constexpr auto now = (11644473600ULL + 1000000000) * 10000000;
    auto sample = Sample();
    assert(CrashDetail::Inspect(sample, now));
    assert(sample.summary.find("0xC0000005 in metro.exe + 0x123") != std::string::npos);
    assert(!CrashDetail::Inspect(sample, now - 1));
    assert(!CrashDetail::Inspect(sample, now + 15ULL * 86400 * 10000000));
    auto malformed = sample;
    malformed.bytes[malformed.bytes.find("MetroVR-1")] = '?';
    assert(!CrashDetail::Inspect(malformed, now));
    malformed = sample;
    malformed.bytes.resize(malformed.bytes.size() - 1);
    assert(!CrashDetail::Inspect(malformed, now));
    malformed = sample;
    std::memset(malformed.bytes.data() + offsetof(MINIDUMP_HEADER, StreamDirectoryRva), 255, 4);
    assert(!CrashDetail::Inspect(malformed, now));

    for (bool optIn : {false, true}) {
        for (bool supported : {false, true}) {
            int probes = 0, posts = 0;
            const bool expected = optIn && supported;
            const auto result = UploadLogBundle(L"https://invalid", L"sample.zip", "player",
                optIn ? "private" : "text", optIn ? "text" : "",
                [&](const std::wstring&, const std::string& body, std::string& reply) {
                    LogUploadResult response;
                    response.ok = true;
                    if (body.empty()) {
                        ++probes;
                        reply = supported ? "{\"metroMinidumpV1\":true}" : "{}";
                    } else {
                        ++posts;
                        assert(LogUploadDetail::JsonTrue(body, "includeDump") == expected);
                        std::string encoded;
                        assert(LogUploadDetail::Base64(expected ? "private" : "text", encoded));
                        assert(body.find(encoded) != std::string::npos);
                    }
                    return response;
                });
            assert(result.ok && result.dumpSent == expected);
            assert(posts == 1 && probes == (optIn ? 1 : 0));
        }
    }
}
