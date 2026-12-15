#pragma once

// Sends a log ZIP to the mod author's Google Drive through a Google Apps
// Script web app (Tools/VRLauncher/LogUpload.gs). Players need no account.

#include <windows.h>
#include <wincrypt.h>
#include <winhttp.h>

#include <filesystem>
#include <fstream>
#include <string>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "crypt32.lib")

namespace MetroVR {

// The /exec URL of the deployed Apps Script. LogUploadUrl in
// metro2033vr-runtime.ini overrides it. Empty means save locally only.
inline constexpr wchar_t defaultLogUploadUrl[] =
    L"https://script.google.com/macros/s/AKfycbz4yX99K9TfrSKkYRQtnDhVxpfhwlw0XN8FV1nAZtmcbwNg1OkH7ZDis2OHA4nBhJtKcg/exec";
inline constexpr char logUploadKey[] = "metrovr-logs-v1";
inline constexpr wchar_t logUploadUrlKey[] = L"LogUploadUrl";

struct LogUploadResult {
    bool ok = false;
    bool dumpSent = false;
    std::wstring reference;
    std::wstring error;
};

inline std::wstring LogUploadUrl(const std::filesystem::path& runtimeIni)
{
    wchar_t value[2048]{};
    GetPrivateProfileStringW(L"Metro2033ReduxVR", logUploadUrlKey, defaultLogUploadUrl, value,
        static_cast<DWORD>(std::size(value)), runtimeIni.c_str());
    std::wstring url = value;
    return url.rfind(L"https://", 0) == 0 ? url : std::wstring{};
}

namespace LogUploadDetail {

inline std::string JsonEscape(const std::string& text)
{
    std::string out;
    for (const unsigned char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c < 0x20) {
            char code[8];
            sprintf_s(code, "\\u%04x", c);
            out += code;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}

inline bool Base64(const std::string& data, std::string& out)
{
    DWORD size = 0;
    const auto flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    if (!CryptBinaryToStringA(reinterpret_cast<const BYTE*>(data.data()), static_cast<DWORD>(data.size()),
            flags, nullptr, &size))
        return false;
    out.assign(size, '\0');
    if (!CryptBinaryToStringA(reinterpret_cast<const BYTE*>(data.data()), static_cast<DWORD>(data.size()),
            flags, out.data(), &size))
        return false;
    out.resize(size);
    while (!out.empty() && out.back() == '\0')
        out.pop_back();
    return true;
}

// Reads "key":"value" from the script's small JSON reply.
inline std::string JsonString(const std::string& json, const char* key)
{
    const std::string marker = std::string("\"") + key + "\"";
    auto at = json.find(marker);
    if (at == std::string::npos)
        return {};
    at = json.find('"', json.find(':', at + marker.size()));
    if (at == std::string::npos)
        return {};
    const auto end = json.find('"', at + 1);
    return end == std::string::npos ? std::string{} : json.substr(at + 1, end - at - 1);
}

inline bool JsonTrue(const std::string& json, const char* key)
{
    const std::string marker = std::string("\"") + key + "\"";
    auto at = json.find(marker);
    if (at == std::string::npos)
        return false;
    at = json.find_first_not_of(" \t\r\n:", at + marker.size());
    return at != std::string::npos && json.compare(at, 4, "true") == 0;
}

inline std::string Utf8FileName(const std::filesystem::path& path)
{
    const auto name = path.filename().wstring();
    if (name.empty())
        return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, name.data(), static_cast<int>(name.size()), nullptr, 0, nullptr, nullptr);
    std::string result(size > 0 ? size : 0, '\0');
    if (size > 0)
        WideCharToMultiByte(CP_UTF8, 0, name.data(), static_cast<int>(name.size()), result.data(), size, nullptr, nullptr);
    return result;
}

inline std::wstring Wide(const std::string& text)
{
    if (text.empty())
        return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(size > 0 ? size : 0, L'\0');
    if (size > 0)
        MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
    return result;
}

inline LogUploadResult Request(const std::wstring& url, const std::string& body, std::string& reply)
{
    LogUploadResult result;
    URL_COMPONENTS parts{sizeof(parts)};
    wchar_t host[256]{}, path[2048]{};
    parts.lpszHostName = host;
    parts.dwHostNameLength = static_cast<DWORD>(std::size(host));
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) {
        result.error = L"The upload address isn't a valid HTTPS URL.";
        return result;
    }
    const HINTERNET session = WinHttpOpen(L"MetroVRLauncher/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    const HINTERNET connection = session ? WinHttpConnect(session, host, parts.nPort, 0) : nullptr;
    const HINTERNET request = connection ? WinHttpOpenRequest(connection, body.empty() ? L"GET" : L"POST", path, nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
    if (session)
        WinHttpSetTimeouts(session, 15000, 15000, 120000, 120000);
    DWORD status = 0;
    bool sent = request && WinHttpSendRequest(request, L"Content-Type: text/plain; charset=utf-8\r\n",
            static_cast<DWORD>(-1L), const_cast<char*>(body.data()), static_cast<DWORD>(body.size()),
            static_cast<DWORD>(body.size()), 0) &&
        WinHttpReceiveResponse(request, nullptr);
    if (sent) {
        DWORD size = sizeof(status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
        for (DWORD available = 0; WinHttpQueryDataAvailable(request, &available) && available;) {
            if (available > 65536 || reply.size() + available > 65536) { sent = false; break; }
            std::string chunk(available, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read) || !read)
                break;
            reply.append(chunk, 0, read);
            if (reply.size() > 65536)
                break;
        }
    }
    const DWORD failure = sent ? 0 : GetLastError();
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    if (session) WinHttpCloseHandle(session);

    if (!sent) {
        result.error = failure == ERROR_WINHTTP_TIMEOUT ? L"The upload timed out."
            : L"Couldn't reach the upload server. Check your internet connection.";
        return result;
    }
    result.ok = status == 200 && JsonTrue(reply, "ok");
    if (!result.ok) {
        const auto message = Wide(JsonString(reply, "error"));
        result.error = message.empty() ? L"The upload server rejected the report (HTTP " + std::to_wstring(status) + L")."
            : L"The upload server rejected the report: " + message;
    }
    return result;
}

} // namespace LogUploadDetail

// Only contact the receiver after Send. Older receivers reject binary files.
// Probe without any player data, and post exactly one report.
template<class Transport = decltype(&LogUploadDetail::Request)>
inline LogUploadResult UploadLogBundle(const std::wstring& url, const std::filesystem::path& zip,
    const std::string& playerNameUtf8, const std::string& full, const std::string& textOnly,
    Transport request = LogUploadDetail::Request)
{
    namespace D = LogUploadDetail;
    LogUploadResult result;
    std::string reply;
    const bool attachDump = !textOnly.empty() && request(url, {}, reply).ok &&
        D::JsonTrue(reply, "metroMinidumpV1");
    const auto& bytes = attachDump || textOnly.empty() ? full : textOnly;
    std::string encoded;
    if (bytes.empty() || !D::Base64(bytes, encoded)) {
        result.error = L"Couldn't prepare the log report.";
        return result;
    }
    const std::string body = std::string("{\"key\":\"") + logUploadKey + "\",\"name\":\"" +
        D::JsonEscape(playerNameUtf8) + "\",\"file\":\"" + D::JsonEscape(D::Utf8FileName(zip)) +
        "\",\"includeDump\":" + (attachDump ? "true" : "false") + ",\"zip\":\"" + encoded + "\"}";

    reply.clear();
    result = request(url, body, reply);
    if (result.ok) {
        result.dumpSent = attachDump;
        result.reference = D::Wide(D::JsonString(reply, "ref"));
    }
    return result;
}

} // namespace MetroVR
