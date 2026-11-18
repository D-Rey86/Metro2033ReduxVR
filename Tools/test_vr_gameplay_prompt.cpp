#include "../ThirdParty/3Dmigoto/DirectX11/VRGameplayPrompt.h"
#include <cstdio>
#include <cstdlib>
#include <cwchar>

using namespace VRGameplayPrompt;

static void Expect(const wchar_t* token, const Controls& controls, const wchar_t* expected) {
    const auto* result = Label(token, std::wcslen(token), controls);
    if ((result == nullptr) != (expected == nullptr) || (result && std::wcscmp(result, expected) != 0)) {
        std::fwprintf(stderr, L"Wrong binding for %ls\n", token);
        std::exit(1);
    }
}

int main() {
    Controls c;
    c.support = FromRenderModel("oculus_quest2_controller_left");
    c.weapon = FromRenderModel("oculus_quest2_controller_right");
    Expect(L"USE", c, L"[Grip]");
    Expect(L"xpad_x", c, L"[Grip]");
    Expect(L"xpad_a", c, L"[R A]");
    Expect(L"wpn_fire", c, L"[R Trigger]");
    Expect(L"popup_weapons", c, L"[L Y]");
    Expect(L"map", c, L"[L Trigger + L Stick Click]");
    Expect(L"wpn_reload", c, L"[L X]");

    c.leftDominant = true;
    Expect(L"use", c, L"[Grip]");
    Expect(L"wpn_reload", c, L"[R A]");
    Expect(L"jump", c, L"[L X]");
    Expect(L"wpn_fire", c, L"[L Trigger]");
    Expect(L"sprint", c, L"[R Stick Click]");
    Expect(L"xpad_left_thumb", c, L"[L Stick]");
    c.swapSticks = true;
    Expect(L"xpad_left_thumb", c, L"[R Stick]");
    Expect(L"xpad_right_thumb", c, L"[Head / L Stick]");
    c.trolley = true;
    Expect(L"xpad_left_thumb", c, L"[L Stick]");
    c.trolley = false;
    c.weaponWheel = true;
    Expect(L"xpad_left_thumb", c, L"[L Stick]");

    c.weapon = FromRenderModel("valve_controller_knu_1_0_left");
    Expect(L"xpad_a", c, L"[L A]");
    c.support = FromRenderModel("unclassified_model");
    Expect(L"use", c, L"[Grip]");
    Expect(L"use_item", c, nullptr);
    Expect(L"money", c, nullptr);
    Expect(L"br", c, nullptr);
    std::puts("PASS VR gameplay prompt role, model, and action mappings");
}
