#pragma once
#include <cmath>

namespace PlayerHeight {
    constexpr int LimitCm = 30;

    constexpr int CrouchMinCm = -40, CrouchMaxCm = 20;
    constexpr float ManualDrop = .18f;

    inline int FromFile(float cm, int low = -LimitCm, int high = LimitCm) {
        if (!std::isfinite(cm)) return 0;
        return cm >= high ? high : cm <= low ? low : int(std::round(cm));
    }

    inline int Step(int cm, float direction) {
        return FromFile(float(cm + (direction > 0 ? 1 : -1)));
    }

    inline int CrouchFromFile(float cm) {
        return FromFile(cm, CrouchMinCm, CrouchMaxCm);
    }

    // Manual mode can persist while standing. Follow the animated extra drop.
    inline float CrouchCm(int cm, float extra) {
        if (!(extra < 0.f)) return 0.f;
        return extra <= -ManualDrop ? float(cm) : cm * (-extra / ManualDrop);
    }

    // Use the same units per physical metre as headset and controller travel.
    inline float Offset(float cm, float unitsPerMetre) {
        return float(cm) * .01f * unitsPerMetre;
    }

    // Sweep once for the combined displacement, even with non-default world scale.
    inline float Correction(float offset, bool scaleStanding, float height, float unitsPerMetre) {
        const float delta = scaleStanding ? height * (unitsPerMetre - 1.f) + offset : offset;
        // Opposing offsets can cancel to within float roundoff. Avoid a
        // redundant sweep without changing the original scale-only path.
        return offset != 0.f && std::fabs(delta) < 1e-6f ? 0.f : delta;
    }
}
