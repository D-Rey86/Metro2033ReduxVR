#pragma once

#include <cstddef>
#include <cstring>

namespace VRTutorials {

constexpr unsigned VisibleMs = 12000;

enum class Tip : unsigned {
    None, Backpack, Grenades, NightVision, MoveBody, Holsters,
    LoosePickup, DistancePickup, Container, SupportGrip, BackpackJournal, FiringRange,
    BackpackIntro, GasMask, Syringe, WeaponAmmo, CorpseAmmo, Flashlight, Filter, Charger, Pump, TrolleyAim,
    Stealth, Aim, PrologueMask, Count
};

constexpr unsigned Bit(Tip tip)
{
    return tip == Tip::None ? 0u : 1u << (static_cast<unsigned>(tip) - 1);
}

struct Card {
    const char* title;
    const char* first;
    const char* second;
    const char* third = nullptr;
};

inline Card Describe(Tip tip, bool leftDominant, bool immersiveWeaponAmmo = true, bool leftStick = false,
                     bool autoHolster = false)
{
    switch (tip) {
    case Tip::Backpack:
    case Tip::BackpackIntro:
        return {"Backpack", leftDominant ? "Reach over your right shoulder with an empty hand." :
                                          "Reach over your left shoulder with an empty hand.",
                "Hold Grip and pull the backpack forward.",
                "It stores your gas mask, filters, grenades and journal."};
    case Tip::Grenades:
        return {"Move a grenade", "With the backpack out, grip a grenade with your free hand.",
                "Bring it to a body slot and release Grip.",
                "To move it back, release it at a backpack slot."};
    case Tip::NightVision:
        return {"Night vision", leftDominant ? "Hold Right Trigger in front of your face." :
                                               "Hold Left Trigger in front of your face.",
                "Pull down to put on the goggles. Pull up to take them off."};
    case Tip::MoveBody:
        return {"Hide a body", "Hold Grip on a body to drag or lift it.",
                "Move it out of sight to help avoid detection."};
    case Tip::Holsters:
        if (autoHolster)
            return {"Draw and holster", "Hold Grip at a shoulder holster to draw.",
                    leftDominant ? "Use your left hip for a holstered revolver." :
                                   "Use your right hip for a holstered revolver.",
                    "Release your weapon-hand Grip to holster."};
        return {"Draw and holster", "Tap Grip at the gun's holster or an empty shoulder to stow.",
                leftDominant ? "Reach to your left hip for a holstered revolver." :
                               "Reach to your right hip for a holstered revolver."};
    case Tip::LoosePickup:
        return {"Pick up an item", "Reach for the item and hold Grip.",
                "Bring it to your chest and release Grip to store it."};
    case Tip::DistancePickup:
        return {"Pick up at a distance", "Look or point at a supply until you see the pickup prompt.",
                "Tap Grip with an empty hand to pick it up."};
    case Tip::Container:
        return {"Open a container", "Hold Grip anywhere along the lid or door edge.",
                "Pull with your hand to open it. Push to close it."};
    case Tip::SupportGrip:
        return {"Steady a long gun", "Place your free hand under the front of the gun.",
                "Hold Grip there to steady it while aiming."};
    case Tip::BackpackJournal:
        return {"Read the journal", "Read your current objective on the pack.",
                "Grip the journal with either free hand to lift it.",
                "Press Trigger to switch to ammo on page 2 and back."};
    case Tip::FiringRange:
        return {"Firing Range", "Tap Grip at LOADOUT on the bench with an empty hand.",
                "Choose a weapon, then select ATTACHMENTS to customize it.",
                "To leave, open VR Menu and choose Exit under Reload."};
    case Tip::GasMask:
        return {"Gas mask", "Hold Grip on the backpack mask and bring it to your face.",
                "To remove it, grip at your face and pull about 9 cm.",
                "Bring it back to wear it again or release Grip to stow."};
    case Tip::PrologueMask:
        return {"Gas mask and filters", "Grip the mask on your backpack and bring it to your face.",
                "Grip a spare on your pack or chest, bring it to the mask and twist.",
                "Check your watch for the new filter time."};
    case Tip::Syringe:
        return {"Use a syringe", "Grip a syringe from your chest.",
                "Touch it to your body or other arm and press Trigger."};
    case Tip::WeaponAmmo:
        return {"Take ammo from a dropped gun",
                "Look at the gun and tap Grip with an empty hand.",
                immersiveWeaponAmmo ? "You can also grab the gun to take its ammo." : nullptr};
    case Tip::CorpseAmmo:
        return {"Loot a body", "Look at a body and tap Grip with an empty hand.",
                "If it carries ammo, the ammo goes into your inventory."};
    case Tip::Flashlight:
        return {"Flashlight", "Raise either empty hand beside your temple.",
                "Tap that hand's Trigger to switch the light on or off."};
    case Tip::Filter:
        return {"Replace a gas mask filter", "Hold Grip on a spare filter on your pack or chest.",
                "Bring it to your worn mask and twist. Check the time on your watch.",
                "With the pack out, release a spare at the chest or pack cue to move it."};
    case Tip::Charger:
        return {"Charge your gear", "Grip the charger on your backpack with your right hand.",
                "Squeeze Right Trigger to pump. Release your grips to stow."};
    case Tip::Pump:
        return {"Pump your weapon", "Hold the free-hand Trigger on the pump handle and move it.",
                "On the Hellbreath, hold Trigger at the bars and squeeze Grip."};
    case Tip::TrolleyAim:
        return {"Aim the mounted gun", leftStick ? "Turn the seat with the left thumbstick." :
                                                   "Turn the seat with the right thumbstick.",
                "With Trolley Body Turn on, turn both hands together.",
                "Adjust hand response and stick speed under Controls."};
    case Tip::Stealth:
        return {"Stay out of sight", "Switch off your flashlight.",
                "Move through the shadows to avoid being spotted."};
    case Tip::Aim:
        return {"Aim down sights", "Raise the gun and line up its sights to aim.", nullptr};
    default:
        return {};
    }
}

struct Controls {
    bool leftDominant;
    bool swapSticks;
    bool mountedTrolley;
    bool immersiveItems;
    bool manualReload;
};

static_assert(static_cast<unsigned>(Tip::Count) <= 32, "Tutorial flags must fit in settings");

// These keys are checked in native tutorial and world-hint presentations.
// Keep unrelated action labels valid when another screen uses the same token.
template<std::size_t N>
inline bool KeyMatches(const char* key, std::size_t size, const char (&name)[N])
{
    constexpr auto length = N - 1;
    return (size == length || size == length + 5) && !std::memcmp(key, name, length) &&
        (size == length || !std::memcmp(key + length, "_xbox", 5));
}

inline bool HideNativeJournalHint(const char* key, std::size_t size)
{
    constexpr char copied[] = "Copy of ";
    constexpr auto prefix = sizeof(copied) - 1;
    if (size >= prefix && !std::memcmp(key, copied, prefix)) {
        key += prefix;
        size -= prefix;
    }
    constexpr char playstation[] = "_ps3";
    constexpr auto suffix = sizeof(playstation) - 1;
    if (size >= suffix && !std::memcmp(key + size - suffix, playstation, suffix))
        size -= suffix;

    const auto is = [key, size](const auto& name) { return KeyMatches(key, size, name); };
    return is("$map_hint_first") || is("$map_hint_1") || is("$map_hint_2") || is("$map_hint_4")
        || is("$map_hint_5") || is("$general_hint_3") || is("$general_hint_35")
        || is("new_general_hint_35") || is("general_hint_37");
}

inline Tip NativeCard(const char* key, std::size_t size, const Controls& controls)
{
    const auto is = [key, size](const auto& name) { return KeyMatches(key, size, name); };
    if (is("$turret_control_hint") && controls.mountedTrolley) return Tip::TrolleyAim;
    if (is("hint_ingame_lantern") || is("hint_ingame_lantern_2") || is("$flashlight")) return Tip::Flashlight;
    if (is("$nightvision") || is("$nightvision_popup")) return Tip::NightVision;
    if (is("gasmask_small_hint") || is("$gasmask_small_hint")) return Tip::PrologueMask;
    if (is("$gasmask_hint") || is("$gasmask_fast_hint") || is("new_gasmask_hint")
        || is("hint_ingame_gasmask") || is("hint_ingame_mask"))
        return Tip::GasMask;
    if (is("hint_ingame_gasmask_filter") || is("hint_ingame_filter_popup") || is("$gas_hint_2")) return Tip::Filter;
    if (is("$npc_hint_6") || is("$medkit_hint") || is("$medkit_easy_hint"))
        return Tip::Syringe;
    if (is("$general_hint_32") || is("general_hint_32")) return Tip::Aim;
    if (is("hint_ingame_stealth")) return Tip::Stealth;
    if (is("hint_ingame_equipment")) return Tip::BackpackIntro;
    if (is("$charger_hint") || is("$charger_hint_2") || is("$charger_hint_2_popup") || is("hint_ingame_charger_popup"))
        return Tip::Charger;
    if (is("$weapon_use_hint") && controls.immersiveItems) return Tip::WeaponAmmo;
    if ((is("pheumatics") || is("$pheumatics") || is("$npc_hint_4") || is("hint_ingame_pnevmo_popup"))
        && controls.manualReload) return Tip::Pump;
    return Tip::None;
}

inline const char* NativeText(const char* key, std::size_t size, const Controls& controls)
{
    const auto is = [key, size](const auto& name) {
        return KeyMatches(key, size, name);
    };
    if (is("$turret_control_hint") && controls.mountedTrolley)
        return controls.swapSticks ? "Use the left thumbstick or turn both hands together with Trolley Body Turn on." :
                                     "Use the right thumbstick or turn both hands together with Trolley Body Turn on.";
    if (is("hint_ingame_lantern") || is("hint_ingame_lantern_2") || is("$flashlight"))
        return "Raise either empty hand beside your temple and tap Trigger to toggle the flashlight.";
    if (is("$nightvision") || is("$nightvision_popup"))
        return controls.leftDominant ? "Hold Right Trigger in front of your face. Pull down to put on night vision or up to remove it." :
                                       "Hold Left Trigger in front of your face. Pull down to put on night vision or up to remove it.";
    if (is("$gasmask_hint") || is("$gasmask_fast_hint") || is("hint_ingame_gasmask") || is("hint_ingame_mask"))
        return "Grip the backpack mask and bring it to your face. Grip at your face and pull about 9 cm to remove it.";
    if (is("hint_ingame_gasmask_filter") || is("$gas_hint_2"))
        return "Hold Grip on a fresh filter, bring it to your worn mask, and twist to replace it.";
    if (is("$npc_hint_6") || is("$medkit_hint") || is("$medkit_easy_hint"))
        return "Grip a syringe from your chest. Hold it against your body or other arm and press Trigger to heal.";
    if (is("hint_ingame_equipment"))
        return controls.leftDominant ? "Reach over your right shoulder and hold Grip to bring out your backpack." :
                                       "Reach over your left shoulder and hold Grip to bring out your backpack.";
    if (is("$charger_hint") || is("$charger_hint_2") || is("$charger_hint_2_popup"))
        return "Grip the charger on your backpack with your right hand.";
    if (is("hint_ingame_charger_popup"))
        return "Squeeze Right Trigger to pump. Release your grips to stow.";
    if (is("$weapon_use_hint") && controls.immersiveItems)
        return Describe(Tip::WeaponAmmo, controls.leftDominant).first;
    if ((is("pheumatics") || is("$pheumatics") || is("$npc_hint_4")) && controls.manualReload)
        return "Hold the support-hand Trigger on the pump handle and move it. On the Hellbreath, hold Trigger at the bars and squeeze Grip.";
    return nullptr;
}

}
