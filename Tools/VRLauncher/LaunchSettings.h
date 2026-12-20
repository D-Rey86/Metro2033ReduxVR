#pragma once

#include "RuntimeChoice.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>

namespace MetroVR {

inline constexpr wchar_t menuSettingsName[] = L"vr_menu_settings.txt";
inline constexpr float resolutionScales[] = {0.5f, 0.75f, 1.0f, 1.5f, 2.0f};
inline constexpr const char* resolutionValues[] = {"0.5000", "0.7500", "1.0000", "1.5000", "2.0000"};

// Do not treat an extracted package as a manual installation. A real game
// directory may itself be named Payload, so always check for metro.exe first.
inline bool InExtractedPayload(const std::filesystem::path& folder)
{
    if (_wcsicmp(folder.filename().c_str(), L"Payload")) return false;
    std::error_code error;
    return !std::filesystem::exists(folder / L"metro.exe", error) && !error &&
        std::filesystem::is_regular_file(folder.parent_path() / L"Install.cmd", error);
}

struct LaunchOptions {
    Backend backend = Backend::SteamVR;
    bool alternateEye = false;
    int resolution = 2;
    float customResolution = 1.0f;
    bool leftDominant = false;
    bool swapSticks = false;
    bool seated = false;
    bool manualReload = true;
    bool expandedVisibility = true;
    bool gamepadHeadAim = false;
    bool skipIntro = false;
    bool runInBackground = true;
    bool disableDepthOfField = true;
    bool ofxr = false;

    bool OfxrCompatible() const { return backend == Backend::OpenXR && !alternateEye; }
    bool MoveWithLeftStick() const { return !swapSticks; }
};

// Match the game's first valid key and its case-insensitive names. Keeping
// references to the original line lets a write preserve every unrelated byte.
inline std::size_t FindMenuValue(const std::string& file, const char* key, float& value)
{
    for (std::size_t start = 0; start < file.size();) {
        const auto end = file.find('\n', start);
        const auto size = end == std::string::npos ? file.size() - start : end - start;
        if (size < 255) {
            char name[128]{};
            float parsed = 0.f;
            if (sscanf_s(file.substr(start, size).c_str(), "%127[^=]=%f", name,
                    static_cast<unsigned>(std::size(name)), &parsed) == 2 &&
                _stricmp(name, key) == 0 && std::isfinite(parsed)) {
                value = parsed;
                return start;
            }
        }
        if (end == std::string::npos)
            break;
        start = end + 1;
    }
    return std::string::npos;
}

inline bool ReadLaunchFile(const std::filesystem::path& path, std::string& data, bool& exists)
{
    data.clear();
    std::error_code error;
    exists = std::filesystem::exists(path, error);
    if (error || !exists)
        return !error;
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return false;
    data.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    return !input.bad();
}

inline LaunchOptions ReadLaunchOptions(const std::filesystem::path& directory, const std::string& file)
{
    LaunchOptions options;
    const auto ini = directory / settingsName;
    options.backend = ReadBackend(ini);
    options.ofxr = ReadBundledOfxr(ini);
    const auto number = [&](const char* key, float fallback) {
        FindMenuValue(file, key, fallback);
        return fallback;
    };
    const auto toggle = [&](const char* key, bool fallback) {
        return std::abs(number(key, fallback ? 1.f : 0.f)) >= 1.f;
    };
    options.alternateEye = std::trunc(number("render_mode", 0.f)) == 1.f;
    options.customResolution = std::clamp(number("resolution_scale", 1.f), 0.5f, 2.f);
    options.resolution = -1;
    for (int i = 0; i < static_cast<int>(std::size(resolutionScales)); ++i) {
        if (std::abs(options.customResolution - resolutionScales[i]) < .00005f)
            options.resolution = i;
    }
    options.leftDominant = toggle("left_dominant_controls", false);
    options.swapSticks = toggle("swap_analog_sticks", false);
    options.seated = toggle("seated_mode", false);
    options.manualReload = toggle("manual_reload", true);
    options.expandedVisibility = toggle("expanded_visibility", true);
    options.skipIntro = toggle("skip_startup_video", false);
    options.runInBackground = toggle("run_in_background", true);
    options.disableDepthOfField = toggle("disable_depth_of_field", true);
    options.gamepadHeadAim = toggle("gamepad_head_aim", false);
    return options;
}

inline void SetMenuValue(std::string& file, const char* key, const char* value)
{
    float oldValue = 0.f;
    const auto start = FindMenuValue(file, key, oldValue);
    const auto line = std::string(key) + "=" + value;
    if (start != std::string::npos) {
        if (oldValue == std::strtof(value, nullptr))
            return;
        const auto end = file.find_first_of("\r\n", start);
        file.replace(start, end == std::string::npos ? file.size() - start : end - start, line);
        return;
    }
    const char* newline = file.find("\r\n") == std::string::npos ? "\n" : "\r\n";
    if (!file.empty() && file.back() != '\n')
        file += newline;
    file += line;
    file += newline;
}

inline std::string UpdateMenuFile(std::string file, const LaunchOptions& options, bool resolutionSelected)
{
    SetMenuValue(file, "render_mode", options.alternateEye ? "1" : "0");
    if (resolutionSelected) {
        SetMenuValue(file, "resolution_scale", resolutionValues[options.resolution]);
        const char preset[] = {static_cast<char>('0' + options.resolution), 0};
        SetMenuValue(file, "resolution_preset", preset);
    }
    SetMenuValue(file, "left_dominant_controls", options.leftDominant ? "1" : "0");
    SetMenuValue(file, "swap_analog_sticks", options.swapSticks ? "1" : "0");
    SetMenuValue(file, "seated_mode", options.seated ? "1" : "0");
    SetMenuValue(file, "manual_reload", options.manualReload ? "1" : "0");
    SetMenuValue(file, "expanded_visibility", options.expandedVisibility ? "1" : "0");
    SetMenuValue(file, "skip_startup_video", options.skipIntro ? "1" : "0");
    SetMenuValue(file, "run_in_background", options.runInBackground ? "1" : "0");
    SetMenuValue(file, "disable_depth_of_field", options.disableDepthOfField ? "1" : "0");
    SetMenuValue(file, "gamepad_head_aim", options.gamepadHeadAim ? "1" : "0");
    return file;
}

// A sibling temporary keeps the replacement on the destination volume.
struct StagedLaunchFile {
    explicit StagedLaunchFile(std::filesystem::path destination) :
        path(std::move(destination)),
        staged(path.wstring() + L".launcher-" + std::to_wstring(GetCurrentProcessId()) + L".tmp")
    {
    }

    ~StagedLaunchFile() { DeleteFileW(staged.c_str()); }

    bool Load() { return ReadLaunchFile(path, original, existed); }

    bool Stage(const std::string& contents) const
    {
        std::ofstream output(staged, std::ios::binary | std::ios::trunc);
        if (!output)
            return false;
        output.write(contents.data(), contents.size());
        output.close();
        return static_cast<bool>(output);
    }

    bool Commit() const
    {
        // Antivirus and settings readers can briefly hold either file open.
        for (int attempt = 0; attempt < 8; ++attempt) {
            if (MoveFileExW(staged.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                return true;
            const DWORD error = GetLastError();
            if (error != ERROR_SHARING_VIOLATION && error != ERROR_LOCK_VIOLATION && error != ERROR_ACCESS_DENIED)
                break;
            Sleep(15);
        }
        return false;
    }

    bool Restore() const
    {
        return existed ? Stage(original) && Commit() : DeleteFileW(path.c_str()) != FALSE;
    }

    std::filesystem::path path;
    std::filesystem::path staged;
    std::string original;
    bool existed = false;
};

} // namespace MetroVR
