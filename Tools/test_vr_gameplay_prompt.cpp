#include "../ThirdParty/3Dmigoto/DirectX11/VRGameplayPrompt.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRTutorials.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRMenu.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <initializer_list>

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
    Expect(L"sprint", c, L"[L Stick Click]");
    c.swapSticks = true;
    Expect(L"sprint", c, L"[R Stick Click]");
    c.swapSticks = false;

    c.leftDominant = true;
    Expect(L"use", c, L"[Grip]");
    Expect(L"wpn_reload", c, L"[R A]");
    Expect(L"jump", c, L"[L X]");
    c.rightGameplayFaces = true;
    Expect(L"jump", c, L"[R A]");
    Expect(L"crouch_toggle", c, L"[R B]");
    Expect(L"wpn_reload", c, L"[L X]");
    Expect(L"popup_weapons", c, L"[L Y]");
    Expect(L"menu_ok", c, L"[L X]");
    c.stickJumpCrouch = true;
    Expect(L"jump", c, L"[R Stick Up]");
    Expect(L"crouch_toggle", c, L"[R Stick Down]");
    Expect(L"wpn_fire", c, L"[L Trigger]");
    Expect(L"sprint", c, L"[L Stick Click]");
    Expect(L"xpad_left_thumb", c, L"[L Stick]");
    c.swapSticks = true;
    Expect(L"sprint", c, L"[R Stick Click]");
    Expect(L"jump", c, L"[L Stick Up]");
    Expect(L"crouch_toggle", c, L"[L Stick Down]");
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

    VRTutorials::Controls tutorial{false, false, true, true, true};
    const auto replacement = [&](const char* id) {
        return VRTutorials::NativeText(id, std::strlen(id), tutorial);
    };
    const auto hasText = [&](const char* id, const char* words) {
        const auto* result = replacement(id);
        return result && std::strstr(result, words);
    };
    assert(hasText("$turret_control_hint", "right thumbstick"));
    assert(hasText("hint_ingame_lantern_2_xbox", "either empty hand"));
    assert(hasText("$nightvision", "Pull down"));
    assert(hasText("$weapon_use_hint", "Look at the gun and tap Grip with an empty hand."));
    assert(hasText("$medkit_easy_hint", "press Trigger"));
    tutorial.leftDominant = true;
    tutorial.swapSticks = true;
    assert(hasText("$turret_control_hint_xbox", "left thumbstick"));
    assert(hasText("$flashlight_xbox", "either empty hand"));
    assert(hasText("$nightvision_popup", "Right Trigger"));
    assert(replacement("$trolley_forward_xbox") == nullptr);
    assert(replacement("$dialog_hint_1") == nullptr);
    assert(hasText("$turret_control_hint", "both hands"));
    assert(hasText("$charger_hint", "right hand"));
    assert(hasText("hint_ingame_charger_popup", "Right Trigger"));
    assert(hasText("$gasmask_fast_hint", "9 cm"));
    tutorial.mountedTrolley = false;
    tutorial.manualReload = false;
    assert(replacement("$turret_control_hint") == nullptr);
    assert(replacement("pheumatics_xbox") == nullptr);

    using VRTutorials::Tip;
    const auto card = [&](const char* key) {
        return VRTutorials::NativeCard(key, std::strlen(key), tutorial);
    };
    assert(card("$medkit_hint_xbox") == Tip::Syringe);
    assert(card("$weapon_use_hint") == Tip::WeaponAmmo);
    const auto immersiveAmmo = VRTutorials::Describe(Tip::WeaponAmmo, false, true);
    const auto clickAmmo = VRTutorials::Describe(Tip::WeaponAmmo, false, false);
    assert(std::strcmp(immersiveAmmo.first, "Look at the gun and tap Grip with an empty hand.") == 0);
    assert(std::strcmp(immersiveAmmo.second, "You can also grab the gun to take its ammo.") == 0);
    assert(std::strcmp(clickAmmo.first, immersiveAmmo.first) == 0);
    assert(!clickAmmo.second);
    using VRMenu::PickupMode;
    static_assert(VRMenu::ReadPickupModeValue(0, PickupMode::Grip) == PickupMode::Immersive);
    static_assert(VRMenu::ReadPickupModeValue(1, PickupMode::Immersive) == PickupMode::Grip);
    static_assert(VRMenu::ReadPickupModeValue(2, PickupMode::Grip) == PickupMode::Immersive);
    static_assert(VRMenu::ReadPickupModeValue(3, PickupMode::Grip) == PickupMode::Grip);
    assert(card("$general_hint_32") == Tip::Aim);
    assert(card("new_gasmask_hint") == Tip::GasMask);
    assert(card("gasmask_small_hint") == Tip::PrologueMask);
    assert(card("$gasmask_small_hint") == Tip::PrologueMask);
    for(bool left : {false,true}) {
        assert(std::strstr(VRTutorials::Describe(Tip::Charger, left).first, "right hand"));
        assert(std::strstr(VRTutorials::Describe(Tip::Charger, left).second, "Right Trigger"));
        assert(std::strstr(VRTutorials::Describe(Tip::GasMask, left).second, "9 cm"));
        assert(std::strstr(VRTutorials::Describe(Tip::TrolleyAim, left).second, "both hands"));
    }
    const auto prologueMask = VRTutorials::Describe(Tip::PrologueMask, false);
    assert(std::strstr(prologueMask.first, "backpack"));
    assert(std::strstr(prologueMask.first, "face"));
    assert(std::strstr(prologueMask.second, "spare"));
    assert(std::strstr(prologueMask.second, "twist"));
    assert(std::strstr(prologueMask.third, "watch"));
    assert(std::strstr(VRTutorials::Describe(Tip::Filter, false).second, "twist"));
    assert(std::strstr(VRTutorials::Describe(Tip::Charger, false).first, "backpack"));
    assert(std::strstr(VRTutorials::Describe(Tip::Charger, false).second, "Release your grips"));
    assert(card("hint_ingame_stealth") == Tip::Stealth);
    assert(card("$turret_control_hint") == Tip::None);
    assert(card("$dialog_hint_1") == Tip::None);
    const auto hideJournalHint = [](const char* key) {
        return VRTutorials::HideNativeJournalHint(key, std::strlen(key));
    };
    assert(hideJournalHint("$map_hint_first"));
    assert(hideJournalHint("$map_hint_first_xbox"));
    assert(hideJournalHint("$map_hint_4"));
    assert(hideJournalHint("$map_hint_4_ps3"));
    assert(hideJournalHint("Copy of $map_hint_1"));
    assert(hideJournalHint("new_general_hint_35"));
    assert(hideJournalHint("general_hint_37"));
    assert(!hideJournalHint("$map_hint_name"));
    assert(!hideJournalHint("$map_hint_6"));
    assert(!hideJournalHint("diary_open_hint_xbox"));
    assert(!hideJournalHint("ingame_menu_story"));
    assert(!hideJournalHint("l02_exhibition_diary_0"));
    assert(std::strstr(VRTutorials::Describe(Tip::Backpack, false).first, "left shoulder"));
    assert(std::strstr(VRTutorials::Describe(Tip::Backpack, true).first, "right shoulder"));
    assert(VRTutorials::Bit(Tip::Holsters) == 16u);
    assert(std::strstr(VRTutorials::Describe(Tip::LoosePickup, false).second, "release Grip"));
    assert(std::strstr(VRTutorials::Describe(Tip::DistancePickup, true).second, "Tap Grip"));
    assert(std::strstr(VRTutorials::Describe(Tip::Container, false).first, "lid or door edge"));
    assert(std::strstr(VRTutorials::Describe(Tip::SupportGrip, true).first, "free hand"));
    const auto standardHolster = VRTutorials::Describe(Tip::Holsters, false);
    assert(std::strstr(standardHolster.first, "Tap Grip") && !standardHolster.third);
    const bool handedness[] = {false, true};
    for (bool leftHanded : handedness) {
        const auto autoHolster = VRTutorials::Describe(Tip::Holsters, leftHanded, true, false, true);
        assert(std::strstr(autoHolster.second, leftHanded ? "left hip" : "right hip"));
        assert(std::strstr(autoHolster.third, "Release your weapon-hand Grip"));
    }
    assert(std::strstr(VRTutorials::Describe(Tip::BackpackJournal, true).first, "current objective"));
    const auto journal = VRTutorials::Describe(Tip::BackpackJournal, false);
    assert(std::strstr(journal.second, "Grip"));
    assert(std::strstr(journal.third, "Trigger") && std::strstr(journal.third, "ammo"));
    const auto firingRange = VRTutorials::Describe(Tip::FiringRange, false);
    assert(std::strstr(firingRange.first, "Grip at LOADOUT"));
    assert(std::strstr(firingRange.second, "ATTACHMENTS"));
    assert(std::strstr(firingRange.third, "Exit under Reload"));
    unsigned bits = 0;
    for (unsigned i = 1; i < static_cast<unsigned>(Tip::Count); ++i) {
        const auto tip = static_cast<Tip>(i);
        assert(VRTutorials::Describe(tip, false).title != nullptr);
        assert(!(bits & VRTutorials::Bit(tip)));
        bits |= VRTutorials::Bit(tip);
    }
    std::puts("PASS VR gameplay prompt bindings, tutorial text, and control variants");
}
