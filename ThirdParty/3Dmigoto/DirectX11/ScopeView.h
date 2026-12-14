#pragma once
#include <cmath>

namespace ScopeView {
    // Distance from either eye to the eyepiece axis, in lens radii. The
    // projection of the eye onto the local XY plane is independent of the
    // local Z of the glass. Use the actual rendered basis, including scale
    // and any reflection. A missing measurement preserves the legacy view.
    inline float Miss(const float m[12], const float eyes[2][3], unsigned primary,
                      float x, float y, float radius)
    {
        float axis[3] = {m[2], m[6], m[10]};
        float scale2 = 0;
        for (float a : axis) scale2 += a*a;
        if (!(scale2 > 1e-8f) || !(radius > 0) || primary > 1) return -1;
        float best = -1;
        for (unsigned i = 0; i < 2; ++i) {
            float p[3], dot = 0;
            for (unsigned r = 0; r < 3; ++r) {
                const float *row = m + 4*r;
                p[r] = row[3] + x*row[0] + y*row[1] + (eyes[primary][r] - eyes[i][r]);
                dot += p[r]*axis[r];
            }
            float d2 = 0;
            for (unsigned r = 0; r < 3; ++r) {
                const float offset = p[r] - axis[r]*(dot / scale2);
                d2 += offset*offset;
            }
            if (!std::isfinite(d2)) return -1;
            if (best < 0 || d2 < best) best = d2;
        }
        return std::sqrt(best / scale2) / radius;
    }

    // Keep full quality through the aperture plus one radius for motion.
    // Both thresholds lie beyond the complete fade, so crossing either
    // only changes GPU work. The outer band absorbs hand tremor.
    inline bool Needed(float miss, bool active)
    {
        return !(miss > (active ? 5.5f : 4.5f));
    }

    inline float Weight(float miss)
    {
        if (!(miss > 2)) return 1;
        if (miss >= 4) return 0;
        const float t = (4 - miss) * 0.5f;
        return t*t*(3 - 2*t);
    }

    // A fast pose change can skip the spatial blend entirely. Limit the
    // change per submitted frame, including at the old grip reach boundary.
    // Both True Stereo eyes use this same value.
    inline float Advance(float current, float target)
    {
        constexpr float step = 0.2f;
        if (target > current + step) return current + step;
        if (target < current - step) return current - step;
        return target;
    }
}
