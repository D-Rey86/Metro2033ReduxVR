#pragma once

#include "LaunchSettings.h"

#include <vector>

namespace MetroVR {

inline void ShowOfxrSettings(HWND window, HWND button, HWND status, const std::filesystem::path& directory)
{
    StagedLaunchFile settings(directory / bundledOfxrDirectory / ofxrSettings);
    if (!settings.Load() || !settings.existed) {
        SetWindowTextW(status, L"Could not read OFXR settings.");
        return;
    }

    struct Choice { const wchar_t* label; const wchar_t* value; };
    constexpr Choice backends[] = {{L"NVIDIA Optical Flow", L"nvidia"}, {L"AMD FidelityFX", L"fidelityfx"}};
    constexpr Choice frames[] = {{L"2×", L"0"}, {L"3×", L"1"}, {L"Auto (2× or 3×)", L"2"}};
    constexpr Choice presets[] = {{L"Slow", L"slow"}, {L"Medium", L"medium"}, {L"Fast", L"fast"}};
    constexpr Choice scales[] = {{L"100%", L"100"}, {L"75%", L"75"}, {L"50%", L"50"}};
    constexpr Choice extrapolation[] = {{L"Off", L"0"}, {L"Fallback", L"1"}, {L"Always", L"2"}};
    constexpr Choice poses[] = {{L"Interpolated", L"interpolated"}, {L"Real", L"real"}};
    constexpr Choice counters[] = {{L"Off", L"off"}, {L"Upper left", L"upper_left"}, {L"Upper right", L"upper_right"},
        {L"Lower left", L"lower_left"}, {L"Lower right", L"lower_right"}};
    struct Setting { const wchar_t* section; const wchar_t* key; const wchar_t* value; };
    std::vector<Setting> selections;
    const auto path = settings.path.c_str();
    const auto readSwitch = [&](const wchar_t* key, bool fallback = false) {
        return GetPrivateProfileIntW(L"ofxr", key, fallback ? 1 : 0, path) != 0;
    };
    const auto read = [&](const wchar_t* section, const wchar_t* key, const wchar_t* fallback, wchar_t (&value)[32]) {
        GetPrivateProfileStringW(section, key, fallback, value, static_cast<DWORD>(std::size(value)), path);
    };

    const HMENU menu = CreatePopupMenu();
    if (!menu)
        return;
    const auto group = [&](const wchar_t* title, const wchar_t* section, const wchar_t* key,
                           const wchar_t* current, const auto& choices, bool enabled = true) {
        const HMENU submenu = CreatePopupMenu();
        if (!submenu)
            return;
        for (const auto& choice : choices) {
            selections.push_back({section, key, choice.value});
            AppendMenuW(submenu, MF_STRING | (_wcsicmp(current, choice.value) == 0 ? MF_CHECKED : 0),
                selections.size(), choice.label);
        }
        if (!AppendMenuW(menu, MF_POPUP | (enabled ? MF_ENABLED : MF_GRAYED),
                reinterpret_cast<UINT_PTR>(submenu), title))
            DestroyMenu(submenu);
    };
    const auto toggle = [&](const wchar_t* label, const wchar_t* key, bool current, bool enabled = true) {
        selections.push_back({L"ofxr", key, current ? L"0" : L"1"});
        AppendMenuW(menu, MF_STRING | (current ? MF_CHECKED : 0) | (enabled ? MF_ENABLED : MF_GRAYED),
            selections.size(), label);
    };

    wchar_t backend[32]{}, value[32]{};
    read(L"ofxr", L"backend", L"nvidia", backend);
    const bool nvidia = _wcsicmp(backend, L"fidelityfx") != 0;
    group(L"Optical flow backend", L"ofxr", L"backend", nvidia ? L"nvidia" : L"fidelityfx", backends);
    group(L"Frame generation rate", L"ofxr", nullptr,
        readSwitch(L"frames_auto") ? L"2" : readSwitch(L"triple_frame_gen") ? L"1" : L"0", frames);
    toggle(L"Deep pipeline", L"deep_pipeline", readSwitch(L"deep_pipeline", true));
    read(L"ofxr", L"extrapolate", L"0", value);
    group(L"Frame extrapolation", L"ofxr", L"extrapolate", value, extrapolation);
    read(L"ofxr", L"synthetic_pose", L"interpolated", value);
    group(L"Generated frame head pose", L"ofxr", L"synthetic_pose", value, poses);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    read(L"ofxr", L"nvidia_preset", L"medium", value);
    group(L"NVIDIA flow preset", L"ofxr", L"nvidia_preset", value, presets, nvidia);
    read(L"ofxr", L"nvidia_input_scale", L"100", value);
    group(L"NVIDIA flow resolution", L"ofxr", L"nvidia_input_scale", value, scales, nvidia);
    toggle(L"NVIDIA bidirectional flow", L"nvidia_bidirectional", readSwitch(L"nvidia_bidirectional"), nvidia);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    read(L"overlay", L"position", L"upper_right", value);
    group(L"FPS counter", L"overlay", L"position", value, counters);

    RECT anchor{};
    GetWindowRect(button, &anchor);
    const auto selected = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN,
        anchor.left, anchor.bottom, 0, window, nullptr);
    DestroyMenu(menu);
    if (selected <= 0 || static_cast<std::size_t>(selected) > selections.size())
        return;
    const auto& option = selections[selected - 1];
    const auto write = [&](const wchar_t* key, const wchar_t* value) {
        return WritePrivateProfileStringW(option.section, key, value, settings.staged.c_str()) != FALSE;
    };
    const bool saved = settings.Stage(settings.original)
        && (option.key ? write(option.key, option.value)
            : write(L"frames_auto", *option.value == L'2' ? L"1" : L"0")
            && write(L"triple_frame_gen", *option.value == L'1' ? L"1" : L"0"))
        && settings.Commit();
    SetWindowTextW(status, saved ? L"OFXR setting saved for the next launch." : L"Could not save the OFXR setting.");
}

} // namespace MetroVR
