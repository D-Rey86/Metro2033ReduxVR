#pragma once

#include <windows.h>
#include <filesystem>

namespace MetroVR {

enum class Backend { SteamVR, OpenXR };

constexpr wchar_t settingsName[] = L"metro2033vr-runtime.ini";
constexpr wchar_t settingsSection[] = L"Metro2033ReduxVR";
constexpr wchar_t runtimeKey[] = L"Runtime";
constexpr wchar_t bundledOfxrKey[] = L"EnableMetroOFXR";
constexpr wchar_t bundledOfxrDirectory[] = L"MetroOFXR";
constexpr wchar_t ofxrManifest[] = L"ofxr.json";
constexpr wchar_t ofxrLibrary[] = L"XR_APILAYER_XRFrameBridge_diagnostic.dll";
constexpr wchar_t ofxrSettings[] = L"ofxr_bridge.ini";

inline bool HasOfxrLayer(const std::filesystem::path& directory)
{
    std::error_code error;
    return std::filesystem::is_regular_file(directory / ofxrManifest, error) &&
        std::filesystem::is_regular_file(directory / ofxrLibrary, error);
}

inline bool HasBundledOfxr(const std::filesystem::path& gameDirectory)
{
    const auto directory = gameDirectory / bundledOfxrDirectory;
    std::error_code error;
    return HasOfxrLayer(directory) &&
        std::filesystem::is_regular_file(directory / ofxrSettings, error);
}

inline bool ReadBundledOfxr(const std::filesystem::path& settings)
{
    return GetPrivateProfileIntW(settingsSection, bundledOfxrKey, 0, settings.c_str()) == 1;
}

inline std::filesystem::path ModuleDirectory(HMODULE module)
{
    wchar_t file[32768];
    const DWORD length = GetModuleFileNameW(module, file, static_cast<DWORD>(std::size(file)));
    if (length == 0 || length >= std::size(file))
        return {};
    return std::filesystem::path(file).parent_path();
}

inline Backend ReadBackend(const std::filesystem::path& settings)
{
    wchar_t value[32]{};
    GetPrivateProfileStringW(settingsSection, runtimeKey, L"SteamVR", value,
        static_cast<DWORD>(std::size(value)), settings.c_str());
    return _wcsicmp(value, L"OpenXR") == 0 ? Backend::OpenXR : Backend::SteamVR;
}

inline const wchar_t* BackendLibrary(Backend backend)
{
    return backend == Backend::OpenXR ? L"metrovr_openxr.dll" : L"metrovr_steamvr.dll";
}

}
