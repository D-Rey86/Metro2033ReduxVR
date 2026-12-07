#pragma once
#include <Windows.h>
#include <cstring>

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
};

// Type 6 is the journal item. The native task rows are loaded with the
// player and updated by task actions, including while the journal is closed.
inline bool Read(Page& output)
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
