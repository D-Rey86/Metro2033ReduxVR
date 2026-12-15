#pragma once

namespace BackpackAmmo {
// Input-thread only. Follow the book when it leaves the pack, without
// treating a trigger already held during a hand change as a new press.
struct PageTurn {
    int owner = -1;
    bool ammo = false, armed = false, pressed = false;
    // Stowing or pausing ends the gesture. Keep the selected page for
    // this session, even if the other hand picks up the pack next.
    void Release() {
        owner = -1;
        armed = pressed = false;
    }
    bool Update(int role, float trigger, bool shortcut) {
        if (role < 0) {
            Release();
            return ammo;
        }
        if (role != owner || shortcut) {
            owner = role;
            armed = pressed = false;
        }
        if (!shortcut && trigger < .25f) {
            if (pressed) ammo = !ammo;
            armed = true;
            pressed = false;
        } else if (armed && trigger > .55f) {
            pressed = true;
            armed = false;
        }
        return ammo;
    }
};

// Legacy section IDs, independent of instance names, language and loadout.
// Each row represents one shared inventory pool, excluding loaded rounds.
enum Icon { Rifle, Star, Short, Shell, Arrow, Pellets, Flame };
struct Pool {
    unsigned section;
    const wchar_t* label;
    Icon icon;
    const wchar_t* name;
};
constexpr Pool pools[] = {
    {0xbc62ab9b, L"5.45", Rifle, L"5.45 mm"}, {0x4c6bd212, L"MGR", Star, L"Military grade"},
    {0xf2c05bb2, L".44", Short, L".44"},  {0x172a1e1e, L"12G", Shell, L"12 gauge"},
    {0xe8690f4b, L"Bolts", Arrow, L"Bolts"},{0xc8aefcf3, L"15mm", Pellets, L"15 mm"},
    {0xbdeb3a72, L"Fuel", Flame, L"Fuel"}, {0x5ab4373b, L"Fire", Shell, L"Incendiary"},
    {0x81767601, L"AP", Short, L".44 AP"},   {0x9ca45a39, L"7.62", Rifle, L"7.62 mm"},
    {0xd47ea361, L"DShK", Rifle, L"DShK"}, {0x564ccb2b, L"Fire", Flame, L"Fire"},
    {0xa117d05d, L"MG", Rifle, L"MG"}
};
constexpr unsigned total = sizeof(pools) / sizeof(pools[0]);
struct Reserves {
    unsigned rounds[total]{};
    unsigned visible = 0;
    unsigned active = total;

    void Record(unsigned section, unsigned amount, bool selected) {
        if (amount > 0x7fffffff) return;
        for (unsigned i = 0; i < total; ++i) {
            if (pools[i].section != section) continue;
            if (i < 4 || amount || selected) {
                visible |= 1u << i;
                rounds[i] = amount;
                if (selected) active = i;
            }
            return;
        }
    }
    bool Shows(unsigned i) const { return (visible & (1u << i)) != 0; }
    unsigned Lines() const {
        unsigned n = 0;
        for (unsigned i = 0; i < total; ++i) if (Shows(i)) ++n;
        return (n + 1) / 2;
    }
    bool operator==(const Reserves& rhs) const {
        if (active != rhs.active || visible != rhs.visible) return false;
        for (unsigned i = 0; i < total; ++i)
            if (rounds[i] != rhs.rounds[i]) return false;
        return true;
    }
};
}
