#pragma once
#include <cstddef>
#include <cstring>

namespace VRGameplayPrompt {
enum class Controller { Generic, Touch, Index };

inline Controller FromRenderModel(const char* model) {
    if (std::strncmp(model, "oculus_", 7) == 0) return Controller::Touch;
    if (std::strncmp(model, "valve_controller_knu", 20) == 0) return Controller::Index;
    return Controller::Generic;
}

struct Controls {
    Controller support = Controller::Generic;
    Controller weapon = Controller::Generic;
    bool leftDominant = false;
    bool swapSticks = false;
    bool trolley = false;
    bool weaponWheel = false;
    bool rightGameplayFaces = false;
    bool stickJumpCrouch = false;
};

inline const wchar_t* Face(Controller controller, bool left, bool secondary) {
    if (controller == Controller::Touch && left) return secondary ? L"[L Y]" : L"[L X]";
    if (controller == Controller::Touch || controller == Controller::Index) {
        if (left) return secondary ? L"[L B]" : L"[L A]";
        return secondary ? L"[R B]" : L"[R A]";
    }
    if (left) return secondary ? L"[L Secondary]" : L"[L Primary]";
    return secondary ? L"[R Secondary]" : L"[R Primary]";
}

inline bool Token(const wchar_t* text, std::size_t size, const char* expected) {
    for (std::size_t i = 0; i < size; ++i) {
        if (!expected[i]) return false;
        wchar_t ch = text[i];
        if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
        if (ch != expected[i]) return false;
    }
    return expected[size] == '\0';
}

inline const wchar_t* GripLabel(const wchar_t* text, std::size_t size) {
    if (Token(text, size, "use") || Token(text, size, "xpad_x"))
        return L"[Grip]";
    return nullptr;
}

// Use the action token, since the same stock icon can represent different
// interactions. Leave unqualified and physical equipment actions to Metro.
inline const wchar_t* Label(const wchar_t* text, std::size_t size, const Controls& controls) {
    const auto is = [&](const char* name) { return Token(text, size, name); };
    const bool weaponLeft = controls.leftDominant;
    const bool supportLeft = !weaponLeft;
    const bool moveLeft = !controls.swapSticks;

    if (const auto* grip = GripLabel(text, size))
        return grip;
    if (is("wpn_reload") || is("popup_weapons")) {
        const bool secondary = is("popup_weapons");
        return controls.rightGameplayFaces ? Face(controls.weapon, weaponLeft, secondary)
                                          : Face(controls.support, supportLeft, secondary);
    }
    if (is("jump") || is("crouch_toggle")) {
        const bool crouch = is("crouch_toggle");
        if (controls.stickJumpCrouch && controls.swapSticks)
            return crouch ? L"[L Stick Down]" : L"[L Stick Up]";
        if (controls.stickJumpCrouch)
            return crouch ? L"[R Stick Down]" : L"[R Stick Up]";
        return controls.rightGameplayFaces ? Face(controls.support, false, crouch)
                                          : Face(controls.weapon, weaponLeft, crouch);
    }
    if (is("menu_ok") || is("xpad_a"))
        return Face(controls.weapon, weaponLeft, false);
    if (is("menu_back") || is("xpad_b"))
        return Face(controls.weapon, weaponLeft, true);
    if (is("xpad_y")) return Face(controls.support, supportLeft, true);
    if (is("wpn_fire") || is("xpad_right_trigger")) return weaponLeft ? L"[L Trigger]" : L"[R Trigger]";
    if (is("popup_devices") || is("xpad_left_trigger")) return supportLeft ? L"[L Trigger]" : L"[R Trigger]";
    if (is("sprint")) return supportLeft ? L"[L Stick Click]" : L"[R Stick Click]";
    if (is("map")) return supportLeft ? L"[L Trigger + L Stick Click]" : L"[R Trigger + R Stick Click]";
    if (is("xpad_right_thumb")) return moveLeft ? L"[Head / R Stick]" : L"[Head / L Stick]";
    if (is("xpad_left_thumb")) {
        const bool left = controls.trolley ? !moveLeft : controls.weaponWheel ? weaponLeft : moveLeft;
        return left ? L"[L Stick]" : L"[R Stick]";
    }
    return nullptr;
}
}
