#pragma once
#include <cstdint>
#include <cstring>

namespace LegacyGraphicsCompatibility {
struct Target {
    void* quality;
    void* tessellation;
    void* silhouetteTessellation;
    void* execute;
};
inline const char* ProtectedArgument(void* command, const Target& target, const char* argument) {
    if (!command || !argument || !*argument) return argument;
    if (command == target.quality || command == target.tessellation) return "1";
    if (command == target.silhouetteTessellation) return "2";
    return argument;
}

// The first native D3D device probe precedes config parsing. Resolve the
// shared integer-command assignment there. Metro's Tessellation menu sets
// both of its underlying integers, then derives the label from their values.
// Native command identity, UI ranges, initialization and validation stay native.
inline bool ReadTarget(unsigned char* base, Target& out) {
    out = {};
    if (!base) return false;
    __try {
        if (*reinterpret_cast<const unsigned short*>(base) != 0x5a4d)
            return false;
        const unsigned nt = *reinterpret_cast<const unsigned*>(base + 0x3c);
        if (nt > 0x1000 || *reinterpret_cast<const unsigned*>(base + nt) != 0x4550 ||
            *reinterpret_cast<const unsigned short*>(base + nt + 4) != 0x8664 ||
            *reinterpret_cast<const unsigned*>(base + nt + 8) != 0x5411a479)
            return false;
        // The same Legacy layout has a larger image with Steam's wrapper.
        const auto imageSize = *reinterpret_cast<const unsigned*>(base + nt + 80);
        if (imageSize != 0x13ca000 && imageSize != 0x1358000)
            return false;
        auto command = base + 0xcf4188;
        const auto table = base + 0xc0b470;
        if (*reinterpret_cast<void**>(command) != table ||
            *reinterpret_cast<void**>(command + 0x18) != base + 0xd037a8 ||
            *reinterpret_cast<unsigned*>(command + 0x20) != 0 ||
            *reinterpret_cast<unsigned*>(command + 0x24) != 3 ||
            *reinterpret_cast<void**>(command + 0x28) != base + 0xcea5a0)
            return false;
        const auto name = *reinterpret_cast<const char**>(command + 8);
        if (!name || std::memcmp(name, "r_quality_level", 16) != 0)
            return false;
        const unsigned slots[] = {1, 2, 7, 8, 9};
        const unsigned methods[] = {0x5e00, 0x5e70, 0x5dd0, 0x5de0, 0x5df0};
        for (unsigned i = 0; i < 5; ++i)
            if (*reinterpret_cast<void**>(table + slots[i] * 8) != base + methods[i])
                return false;
        const unsigned char setter[] = {0x40,0x53,0x48,0x81,0xec,0x30,0x01,0x00,0x00,0x48,0x8b,0xd9,0x48,0x8b,0xca};
        if (std::memcmp(base + 0x5e00, setter, sizeof(setter))) return false;
        out.quality = command;
        out.execute = base + 0x5e00;
        const auto tessellation = base + 0xcf4218;
        const auto silhouette = base + 0xcf3ea0;
        const auto silhouetteTable = base + 0xbdb7b0;
        if (*reinterpret_cast<void**>(tessellation) == table &&
            *reinterpret_cast<void**>(tessellation + 8) == base + 0xbdd788 &&
            std::memcmp(base + 0xbdd788, "r_dx11_tess", 12) == 0 &&
            *reinterpret_cast<void**>(tessellation + 0x18) == base + 0xd037b4 &&
            *reinterpret_cast<unsigned*>(tessellation + 0x20) == 0 &&
            *reinterpret_cast<unsigned*>(tessellation + 0x24) == 1 &&
            *reinterpret_cast<void**>(silhouette) == silhouetteTable &&
            *reinterpret_cast<void**>(silhouetteTable + 8) == out.execute &&
            *reinterpret_cast<void**>(silhouette + 8) == base + 0xbdd798 &&
            std::memcmp(base + 0xbdd798, "r_tess_ss", 10) == 0 &&
            *reinterpret_cast<void**>(silhouette + 0x18) == base + 0xcf3ec8 &&
            *reinterpret_cast<unsigned*>(silhouette + 0x20) == 0 &&
            *reinterpret_cast<unsigned*>(silhouette + 0x24) == 2) {
            out.tessellation = tessellation;
            out.silhouetteTessellation = silhouette;
        }
        return true;
    } __except (1) { return false; }
}
}
