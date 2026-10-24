#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace DxbcResourceSlots {

// Read declarations from SM4/SM5 executable tokens, including stripped DXBC.
// Reflection succeeds on Next-Gen's stripped shaders but reports zero resources.
// Failure means unknown; callers must keep the conservative sampled-slot mask.
inline bool Read(const void *bytecode, size_t length, uint32_t *slots)
{
    if (!bytecode || !slots || length < 32) return false;
    const auto bytes = static_cast<const unsigned char *>(bytecode);
    const auto word = [bytes](size_t offset) {
        uint32_t value;
        std::memcpy(&value, bytes + offset, sizeof(value));
        return value;
    };
    if (word(0) != 0x43425844 || word(24) != length) return false; // DXBC
    const uint32_t chunks = word(28);
    if (chunks > (length - 32) / 4) return false;
    bool found = false;
    uint32_t mask = 0;
    for (uint32_t chunk = 0; chunk < chunks; ++chunk) {
        const size_t offset = word(32 + chunk * 4);
        if (offset > length - 8) return false;
        const uint32_t size = word(offset + 4);
        if (size > length - offset - 8) return false;
        const uint32_t tag = word(offset);
        if (tag != 0x52444853 && tag != 0x58454853) continue; // SHDR / SHEX
        if (found || size < 8 || size % 4) return false;
        found = true;
        const size_t begin = offset + 8, end = begin + size;
        const uint32_t version = word(begin);
        const unsigned major = (version >> 4) & 15, minor = version & 15;
        if ((version >> 16) != 0 || major < 4 || major > 5 || minor > (major == 4 ? 1u : 0u))
            return false; // Pixel shader, SM4.0/4.1/5.0. SM5.1 uses range operands.
        if (word(begin + 4) != size / 4) return false;
        for (size_t cursor = begin + 8; cursor < end;) {
            const uint32_t opcodeToken = word(cursor), opcode = opcodeToken & 0x7ff;
            uint32_t words = (opcodeToken >> 24) & 0x7f;
            if (opcode == 53) { // customdata has a separate length DWORD
                if (end - cursor < 8) return false;
                words = word(cursor + 4);
            }
            if (!words || words > (end - cursor) / 4) return false;
            const size_t next = cursor + words * 4;
            if (opcode == 88 || opcode == 161 || opcode == 162) {
                // dcl_resource / dcl_resource_raw / dcl_resource_structured
                size_t operand = cursor;
                uint32_t extended = opcodeToken;
                do {
                    operand += 4;
                    if (operand >= next) return false;
                    if (!(extended & 0x80000000)) break;
                    extended = word(operand);
                } while (true);
                const uint32_t token = word(operand);
                if (((token >> 12) & 0xff) != 7 || ((token >> 20) & 3) != 1
                    || ((token >> 22) & 7) != 0) return false; // tN, immediate32
                extended = token;
                do {
                    operand += 4;
                    if (operand >= next) return false;
                    if (!(extended & 0x80000000)) break;
                    extended = word(operand);
                } while (true);
                const uint32_t slot = word(operand);
                if (slot >= 32) return false;
                mask |= uint32_t(1) << slot;
            }
            cursor = next;
        }
    }
    if (!found) return false;
    *slots = mask;
    return true;
}

}
