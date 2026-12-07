#pragma once

namespace PracticeRange {

struct Weapon {
    const char* label;
    const char* entity;
    unsigned table;
};

constexpr Weapon Weapons[] = {
    {"KALASH", "wpn_ak_74_vr_range", 0xa454a0},
    {"AKSU", "wpn_aksu_vr_range", 0xa454a0},
    {"KALASH 2012", "wpn_2012_vr_range", 0xa5d970},
    {"VSV", "wpn_vsv_vr_range", 0xa4ff50},
    {"BASTARD", "wpn_ubludok_fx_vr_range", 0xa41b90},
    {"REVOLVER", "wpn_revolver_vr_range", 0xa7a460},
    {"DUPLET", "wpn_duplet_fx_vr_range", 0xa769f0},
    {"SHAMBLER", "wpn_uboynicheg_fx_vr_range", 0xa72fe0},
    {"BIGUN", "wpn_bigun_vr_range", 0xa72fe0},
    {"ABZATS", "wpn_abzac_vr_range", 0xa7dd60},
    {"TIKHAR", "wpn_tihar_vr_range", 0xa64450},
    {"HELSING", "wpn_helsing_vr_range", 0xa67ec0},
    {"HELLBREATH", "wpn_hellbreath_vr_range", 0xa81990},
    {"FLAMETHROWER", "wpn_flamethrower_vr_range", 0xa6f4b0},
};

constexpr int StarterWeapon = 7;
constexpr int WeaponCount = sizeof(Weapons) / sizeof(*Weapons);
constexpr int FirstWeaponId = 13718;

}
