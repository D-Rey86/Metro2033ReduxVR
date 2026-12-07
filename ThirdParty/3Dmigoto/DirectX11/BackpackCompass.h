#pragma once

#include <cmath>
#include <cstdint>
#include <cstddef>

namespace BackpackCompass {
constexpr unsigned PaletteBytes = 3856;
constexpr unsigned CompassRowOffset = 16 + 48;
// The native kompas joint after the approved journal export transform.
constexpr float Axis[] = { .000007301f, -.465803621f, .884887811f };
constexpr float Down[] = { -.004149890f, -.884880335f, -.465799729f };
constexpr float Right[] = { .999991081f, -.003668813f, -.001939443f };
constexpr float Pivot[] = { -.09576783f, -.06018637f, -.02414369f };

inline bool BindNeedle(unsigned char* vertices, std::size_t size)
{
    if (size != 1281 * 32)
        return false;
    // The approved backpack journal mesh retains the native compass dial.
    // Match that export before assigning its isolated 23 vertices a joint.
    std::uint64_t hash = 14695981039346656037ull;
    for (std::size_t index = 0; index < size; ++index)
        hash = (hash ^ vertices[index]) * 1099511628211ull;
    if (hash != 0x6200bc83276ddf4full)
        return false;
    constexpr unsigned dial[] = {
        3, 4, 5, 189, 190, 191, 192, 193, 194, 195, 196, 197,
        198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208
    };
    for (const unsigned index : dial)
        vertices[index * 32 + 22] = 3;
    return true;
}

inline bool DialTransform(const float direction[3], float out[12])
{
    float right = 0.f, down = 0.f;
    for (unsigned axis = 0; axis < 3; ++axis) {
        right += direction[axis] * Right[axis];
        down += direction[axis] * Down[axis];
    }
    const float length = std::hypot(right, down);
    if (!std::isfinite(length) || length < .001f)
        return false;

    const float c = down / length;
    const float s = right / length;
    const float cross[][3] = {
        {0.f, -Axis[2], Axis[1]},
        {Axis[2], 0.f, -Axis[0]},
        {-Axis[1], Axis[0], 0.f}
    };
    for (unsigned row = 0; row < 3; ++row) {
        float translation = Pivot[row];
        for (unsigned column = 0; column < 3; ++column) {
            const float entry = (row == column ? c : 0.f)
                + (1.f - c) * Axis[row] * Axis[column] + s * cross[row][column];
            out[row * 4 + column] = entry;
            translation -= entry * Pivot[column];
        }
        out[row * 4 + 3] = translation;
    }
    return true;
}
}
