#pragma once
#include <cmath>
#include <cstdint>

namespace ControllerMenuAxes {
// OpenVR axis types: only trackpads (1) and joysticks (2) are vector controls.
// A trigger/grip scalar (3) must never become horizontal menu navigation.
struct Types {
    unsigned device = ~0u, known = 0, vectors = 0;
    bool dirty = true;
    std::uint64_t retryAfter = 0;
    void Invalidate() { known = vectors = 0; dirty = true; retryAfter = 0; }
    template<class Query>
    unsigned Resolve(unsigned current, std::uint64_t now, Query query) {
        if (device != current) { device = current; Invalidate(); }
        if (!dirty || current == ~0u || (retryAfter && now < retryAfter)) return vectors;
        for (unsigned axis = 2; axis < 5; ++axis) {
            const unsigned bit = 1u << axis;
            if (known & bit) continue;
            int type = 0;
            if (!query(axis, type)) continue;
            known |= bit;
            if (type == 1 || type == 2) vectors |= bit;
        }
        dirty = known != ((1u << 2) | (1u << 3) | (1u << 4));
        retryAfter = dirty ? now + 1000 : 0;
        return vectors;
    }
};
inline float Horizontal(const float axes[5], unsigned vectors) {
    float value = std::isfinite(axes[0]) ? axes[0] : 0.f;
    // Preserve the existing primary-axis authority and fallback threshold.
    if (std::fabs(value) >= .55f) return value;
    for (unsigned axis = 2; axis < 5; ++axis)
        if ((vectors & (1u << axis)) && std::isfinite(axes[axis])
            && std::fabs(axes[axis]) > std::fabs(value)) value = axes[axis];
    return value;
}
}
