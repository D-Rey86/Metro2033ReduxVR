#include "RuntimeChoice.h"
#include "openvr.h"

namespace {

constexpr wchar_t ofxrLayerName[] = L"XR_APILAYER_XRFrameBridge_diagnostic";
constexpr wchar_t ofxrManifestPrefix[] = L"XR_APILAYER_XRFrameBridge_manual-";
constexpr wchar_t ofxrDisableVariable[] = L"XRFG_DISABLE_OFXR_BRIDGE";
constexpr wchar_t ofxrFp16Variable[] = L"METRO2033VR_OFXR_FP16";

std::wstring ReadEnvironment(const wchar_t* name)
{
    const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);
    if (!size)
        return {};
    std::wstring value(size, L'\0');
    const DWORD copied = GetEnvironmentVariableW(name, value.data(), size);
    if (!copied || copied >= size)
        return {};
    value.resize(copied);
    return value;
}

void SelectOfxrLayer(const std::filesystem::path& directory)
{
    if (!directory.is_absolute() || directory.native().find(L';') != std::wstring::npos)
        return;
    const auto oldPath = ReadEnvironment(L"XR_API_LAYER_PATH");
    const auto oldLayers = ReadEnvironment(L"XR_ENABLE_API_LAYERS");
    const auto oldDisable = ReadEnvironment(ofxrDisableVariable);
    const auto oldFp16 = ReadEnvironment(ofxrFp16Variable);
    const auto layerPath = oldPath.empty() ? directory.wstring() : directory.wstring() + L";" + oldPath;
    std::wstring names(ofxrLayerName);
    // Keep other explicit layers, and request OFXR only once if the caller
    // already named it. The package manifest takes precedence for its name.
    for (std::size_t start = 0; start < oldLayers.size();) {
        const auto end = oldLayers.find(L';', start);
        const auto name = oldLayers.substr(start, end == std::wstring::npos ? end : end - start);
        if (!name.empty() && name != ofxrLayerName)
            names += L";" + name;
        if (end == std::wstring::npos)
            break;
        start = end + 1;
    }
    if (SetEnvironmentVariableW(L"XR_API_LAYER_PATH", layerPath.c_str()) &&
        SetEnvironmentVariableW(L"XR_ENABLE_API_LAYERS", names.c_str()) &&
        SetEnvironmentVariableW(ofxrDisableVariable, L"1") &&
        SetEnvironmentVariableW(ofxrFp16Variable, L"1"))
        return;

    SetEnvironmentVariableW(L"XR_API_LAYER_PATH", oldPath.empty() ? nullptr : oldPath.c_str());
    SetEnvironmentVariableW(L"XR_ENABLE_API_LAYERS", oldLayers.empty() ? nullptr : oldLayers.c_str());
    SetEnvironmentVariableW(ofxrDisableVariable, oldDisable.empty() ? nullptr : oldDisable.c_str());
    SetEnvironmentVariableW(ofxrFp16Variable, oldFp16.empty() ? nullptr : oldFp16.c_str());
}

std::filesystem::path ArmedOfxrSettings()
{
    // Use the active V439 tray configuration, including its pause and disarm
    // events. The original layer remains registered for other applications.
    for (HKEY root : { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE }) {
        HKEY key = nullptr;
        if (RegOpenKeyExW(root, L"SOFTWARE\\Khronos\\OpenXR\\1\\ApiLayers\\Implicit", 0,
                KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
            continue;
        std::filesystem::path settings;
        for (DWORD index = 0; ; ++index) {
            wchar_t name[16384];
            DWORD length = static_cast<DWORD>(std::size(name));
            DWORD enabled = 1, bytes = sizeof(enabled), type = 0;
            const LONG status = RegEnumValueW(key, index, name, &length, nullptr, &type,
                reinterpret_cast<BYTE*>(&enabled), &bytes);
            if (status == ERROR_NO_MORE_ITEMS)
                break;
            if (status != ERROR_SUCCESS || type != REG_DWORD || enabled != 0)
                continue;
            const std::filesystem::path manifest(std::wstring(name, length));
            const auto filename = manifest.filename().wstring();
            if (manifest.parent_path().filename() == L"v439" &&
                    _wcsnicmp(filename.c_str(), ofxrManifestPrefix, std::size(ofxrManifestPrefix) - 1) == 0 &&
                    GetFileAttributesW(manifest.c_str()) != INVALID_FILE_ATTRIBUTES) {
                settings = manifest.parent_path() / L"ofxr_bridge.ini";
                break;
            }
        }
        RegCloseKey(key);
        if (!settings.empty())
            return settings;
    }
    return {};
}

void ConfigureOfxrFp16(const std::filesystem::path& gameDirectory, const std::filesystem::path& settings)
{
    if (MetroVR::ReadBundledOfxr(settings)) {
        if (MetroVR::HasBundledOfxr(gameDirectory))
            SelectOfxrLayer(gameDirectory / MetroVR::bundledOfxrDirectory);
        return;
    }

    // Keep the earlier per-machine trial compatible with its tray controls.
    wchar_t path[32768]{};
    const DWORD length = GetPrivateProfileStringW(MetroVR::settingsSection, L"OfxrFp16LayerDirectory",
        L"", path, static_cast<DWORD>(std::size(path)), settings.c_str());
    if (!length || length >= std::size(path) - 1 || !ReadEnvironment(ofxrDisableVariable).empty())
        return;
    const std::filesystem::path directory(path);
    if (!directory.is_absolute() || directory.native().find(L';') != std::wstring::npos)
        return;
    if (!MetroVR::HasOfxrLayer(directory))
        return;
    const auto stockSettings = ArmedOfxrSettings();
    if (stockSettings.empty() || !CopyFileW(stockSettings.c_str(), (directory / MetroVR::ofxrSettings).c_str(), FALSE))
        return;
    SelectOfxrLayer(directory);
}

// This is the ABI imported by Metro VR's d3d11.dll. The game itself uses Steam
// for launch and storage. Bind the chosen provider once outside the loader lock.
struct OpenVR {
    decltype(&vr::VR_GetGenericInterface) GetGenericInterface = nullptr;
    decltype(&vr::VR_GetInitToken) GetInitToken = nullptr;
    decltype(&vr::VR_GetVRInitErrorAsEnglishDescription) DescribeError = nullptr;
    decltype(&vr::VR_InitInternal2) Init = nullptr;
    decltype(&vr::VR_IsHmdPresent) IsHmdPresent = nullptr;
    decltype(&vr::VR_IsInterfaceVersionValid) IsInterfaceVersionValid = nullptr;
    decltype(&vr::VR_ShutdownInternal) Shutdown = nullptr;
};

const OpenVR& Provider()
{
    static const OpenVR provider = []() -> OpenVR {
        static char moduleAnchor;
        HMODULE module = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&moduleAnchor), &module))
            return {};
        const auto directory = MetroVR::ModuleDirectory(module);
        if (directory.empty())
            return {};

        const auto settings = directory / MetroVR::settingsName;
        const auto backend = MetroVR::ReadBackend(settings);
        if (backend == MetroVR::Backend::OpenXR) {
            wchar_t logs[32768]{};
            const DWORD length = GetPrivateProfileStringW(MetroVR::settingsSection,
                L"OpenXRLogDirectory", L"", logs, static_cast<DWORD>(std::size(logs)), settings.c_str());
            if (length && length < std::size(logs) - 1)
                SetEnvironmentVariableW(L"METRO2033VR_OPENCOMPOSITE_LOG_DIRECTORY", logs);
            ConfigureOfxrFp16(directory, settings);
        }

        const auto dll = directory / MetroVR::BackendLibrary(backend);
        const auto handle = LoadLibraryExW(dll.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if (!handle)
            return {};
        OpenVR result;
        result.GetGenericInterface = reinterpret_cast<decltype(result.GetGenericInterface)>(GetProcAddress(handle, "VR_GetGenericInterface"));
        result.GetInitToken = reinterpret_cast<decltype(result.GetInitToken)>(GetProcAddress(handle, "VR_GetInitToken"));
        result.DescribeError = reinterpret_cast<decltype(result.DescribeError)>(GetProcAddress(handle, "VR_GetVRInitErrorAsEnglishDescription"));
        result.Init = reinterpret_cast<decltype(result.Init)>(GetProcAddress(handle, "VR_InitInternal2"));
        result.IsHmdPresent = reinterpret_cast<decltype(result.IsHmdPresent)>(GetProcAddress(handle, "VR_IsHmdPresent"));
        result.IsInterfaceVersionValid = reinterpret_cast<decltype(result.IsInterfaceVersionValid)>(GetProcAddress(handle, "VR_IsInterfaceVersionValid"));
        result.Shutdown = reinterpret_cast<decltype(result.Shutdown)>(GetProcAddress(handle, "VR_ShutdownInternal"));
        if (result.GetGenericInterface && result.GetInitToken && result.DescribeError &&
            result.Init && result.IsHmdPresent && result.IsInterfaceVersionValid && result.Shutdown)
            return result;

        FreeLibrary(handle);
        return {};
    }();
    return provider;
}

void MissingProvider(vr::EVRInitError* error)
{
    if (error)
        *error = vr::VRInitError_Init_VRClientDLLNotFound;
}

}

namespace vr {

void* VR_CALLTYPE VR_GetGenericInterface(const char* name, EVRInitError* error)
{
    const auto& api = Provider();
    if (api.GetGenericInterface)
        return api.GetGenericInterface(name, error);
    MissingProvider(error);
    return nullptr;
}

uint32_t VR_CALLTYPE VR_GetInitToken()
{
    const auto& api = Provider();
    return api.GetInitToken ? api.GetInitToken() : 0;
}

const char* VR_CALLTYPE VR_GetVRInitErrorAsEnglishDescription(EVRInitError error)
{
    const auto& api = Provider();
    return api.DescribeError ? api.DescribeError(error) : "Metro VR runtime library is unavailable";
}

uint32_t VR_CALLTYPE VR_InitInternal2(EVRInitError* error, EVRApplicationType application, const char* startupInfo)
{
    const auto& api = Provider();
    if (api.Init)
        return api.Init(error, application, startupInfo);
    MissingProvider(error);
    return 0;
}

bool VR_CALLTYPE VR_IsHmdPresent()
{
    const auto& api = Provider();
    return api.IsHmdPresent && api.IsHmdPresent();
}

bool VR_CALLTYPE VR_IsInterfaceVersionValid(const char* name)
{
    const auto& api = Provider();
    return api.IsInterfaceVersionValid && api.IsInterfaceVersionValid(name);
}

void VR_CALLTYPE VR_ShutdownInternal()
{
    const auto& api = Provider();
    if (api.Shutdown)
        api.Shutdown();
}

}
