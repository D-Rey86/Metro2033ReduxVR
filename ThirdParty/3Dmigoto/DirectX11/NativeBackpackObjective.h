#pragma once
#include <Windows.h>
#include <cstring>
#include "BackpackAmmo.h"
#include "ManualReloadNativeProfile.h"

namespace NativeBackpackObjective {
constexpr unsigned MaxRows = 24;
constexpr unsigned MaxCharacters = 256;

struct Row {
    wchar_t text[MaxCharacters];
    bool heading;
};

struct Page {
    Row rows[MaxRows];
    unsigned count;
    bool present, ammoPage;
    BackpackAmmo::Reserves ammo;
};

// Match the active slot to its actual stock reference, including alternate
// currency ammo. A stowed or unrecognized item has no underline.
inline const BYTE* ActiveStock(const BYTE* image, const BYTE* equipment, bool& bolts)
{
    const unsigned slot = *reinterpret_cast<const WORD*>(equipment + 0x6a0);
    if (!slot || slot > 3) return nullptr;
    const unsigned kind = *reinterpret_cast<const WORD*>(equipment + 0x100 + (slot-1)*0x1e0);
    const unsigned pool = ManualReloadNativeProfile::Pool(kind);
    if (!pool) return nullptr;
    const auto* item = *reinterpret_cast<const BYTE* const*>(equipment + 0x38 + 8*pool);
    if (!item || item[0xaa] != pool) return nullptr;
    const auto* weapon = item - 0x430;
    const auto type = *reinterpret_cast<const std::uintptr_t*>(weapon) - reinterpret_cast<std::uintptr_t>(image);
    bolts = type == 0xa67ec0;
    if (bolts || (!ManualReloadNativeProfile::Find(type,kind).Valid()
        && type != 0xa7a460 && type != 0xa769f0 && type != 0xa72fe0)) return nullptr;
    const auto* ref = *reinterpret_cast<const BYTE* const* const*>(weapon + 0xa50);
    return ref ? *ref : nullptr;
}

// Same qualified inventory and counts as ManualReloadNative, without
// invoking a native lookup or touching the reload state. Fail independently
// of the objectives if equipment changes during the snapshot.
inline BackpackAmmo::Reserves ReadReserves(const BYTE* image, const BYTE* equipment)
{
    BackpackAmmo::Reserves result{};
    __try {
        const auto* const* items = *reinterpret_cast<const BYTE* const* const*>(equipment + 0xf0);
        const unsigned count = *reinterpret_cast<const WORD*>(equipment + 0xfa);
        if (!items || count > 128) return {};
        bool bolts = false;
        const BYTE* active = ActiveStock(image, equipment, bolts);
        for (unsigned i = 0; i < count; ++i) {
            const auto* item = items[i];
            if (!item) continue;
            const auto* type = *reinterpret_cast<const BYTE* const*>(item);
            const bool arrow = type == image + 0xa0fa80;
            if (!arrow && type != image + 0xa0e420) continue;
            const auto* stock = item - 0x430;
            if (*reinterpret_cast<const BYTE* const*>(stock) != image + (arrow ? 0xa0eb60 : 0xa0d4e0)) continue;
            const auto* section = *reinterpret_cast<const BYTE* const*>(stock + 0x1b8);
            if (!section) continue;
            const auto amount = *reinterpret_cast<const unsigned*>(arrow ? item + 0x18c : stock + 0x4f4);
            result.Record(*reinterpret_cast<const unsigned*>(section + 4), amount,
                arrow ? bolts : active == stock + 0xa0);
        }
        if (*reinterpret_cast<const BYTE* const* const*>(equipment + 0xf0) != items
            || *reinterpret_cast<const WORD*>(equipment + 0xfa) != count) return {};
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return {};
    }
    return result;
}

// Type 6 is the journal item. The native task rows are loaded with the
// player and updated by task actions, including while the journal is closed.
inline bool Read(Page& output, bool ammoPage)
{
    const auto* image = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    Page page{};
    if (!image) return false;
    __try {
        const auto* owner = *reinterpret_cast<const BYTE* const*>(image + 0xd01ea8);
        if (!owner) return false;
        const auto* player = *reinterpret_cast<const BYTE* const*>(owner + 0x38);
        if (!player) return false;
        const auto* equipment = *reinterpret_cast<const BYTE* const*>(player + 0xb70);
        if (!equipment || !*reinterpret_cast<const unsigned*>(equipment + 0xe8)) return false;
        const auto* const* equipmentTable = *reinterpret_cast<const BYTE* const* const*>(equipment);
        if (equipmentTable[0xc8 / 8] != image + 0x4f70d0) return false;
        const auto* item = *reinterpret_cast<const BYTE* const*>(equipment + 0x38 + 6 * 8);
        if (!item || item[0xaa] != 6) return false;
        const auto* const* itemTable = *reinterpret_cast<const BYTE* const* const*>(item);
        constexpr BYTE journalCast[] = {0x48,0x8d,0x81,0xd0,0xfb,0xff,0xff,0xc3};
        if (itemTable[0x4a0 / 8] != image + 0x1d656c
            || std::memcmp(itemTable[0x4a0 / 8], journalCast, sizeof(journalCast))) return false;
        page.present = true;
        if (ammoPage) {
            page.ammoPage = true;
            page.ammo = ReadReserves(image, equipment);
            output = page;
            return true;
        }
        const auto* journal = item - 0x430;
        const auto* entries = *reinterpret_cast<const BYTE* const*>(journal + 0x668);
        const auto count = *reinterpret_cast<const unsigned short*>(journal + 0x672);
        if (count > MaxRows || (count && !entries)) return false;

        // Use the same active language dictionary and character table as
        // Redux's journal renderer. Read the buckets without reordering them.
        const auto* locale = *reinterpret_cast<const BYTE* const*>(image + 0xd01e90);
        if (!locale || *reinterpret_cast<const volatile LONG*>(locale)) return false;
        const auto* alphabet = *reinterpret_cast<const wchar_t* const*>(locale + 8);
        if (!alphabet || alphabet[2] != L' ') return false;
        const auto* const* buckets = reinterpret_cast<const BYTE* const*>(locale + 0x18);
        for (unsigned i = 0; i < count; ++i) {
            const auto* row = entries + i * 0xd0;
            const auto* key = *reinterpret_cast<const BYTE* const*>(row + 0xb8);
            if (!key || (row[0xc0] & 7) != 0) return false;
            const auto hash = *reinterpret_cast<const unsigned*>(key + 0x10);
            const auto* node = buckets[hash % 0x3fd];
            const BYTE* translated = nullptr;
            for (unsigned step = 0; node && step < 512; ++step) {
                if (*reinterpret_cast<const BYTE* const*>(node) == key) {
                    translated = *reinterpret_cast<const BYTE* const*>(node + 8);
                    break;
                }
                node = *reinterpret_cast<const BYTE* const*>(node + 0x10);
            }
            if (!translated) return false;
            const auto length = *reinterpret_cast<const unsigned short*>(translated + 0xc);
            if (length >= MaxCharacters) return false;
            auto& line = page.rows[page.count++];
            line.heading = row[0xcc] == 1;
            for (unsigned j = 0, out = 0; j < length; ++j) {
                unsigned code = translated[0x14 + j];
                if (code >= 0xe0) {
                    const auto prefix = code;
                    if (++j >= length) return false;
                    code = 0xdf + (prefix - 0xe0) * 0xff + translated[0x14 + j];
                }
                line.text[out++] = alphabet[code];
            }
        }
        if (*reinterpret_cast<const volatile LONG*>(locale)
            || *reinterpret_cast<const BYTE* const*>(image + 0xd01e90) != locale
            || *reinterpret_cast<const BYTE* const*>(journal + 0x668) != entries
            || *reinterpret_cast<const unsigned short*>(journal + 0x672) != count) return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    output = page;
    return true;
}
}
