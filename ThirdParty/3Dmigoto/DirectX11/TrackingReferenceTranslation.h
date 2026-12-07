#pragma once

#include <cmath>

namespace TrackingReferenceTranslation {

struct Yaw {
    float cosine = 1.f;
    float sine = 0.f;
};

inline Yaw ReferenceYaw(const float reference[9])
{
    float cosine = reference[8];
    float sine = reference[2];
    float length = std::hypot(cosine, sine);
    if (length < 1e-4f) {
        // A vertically aimed reference still has a horizontal right axis.
        cosine = reference[0];
        sine = -reference[6];
        length = std::hypot(cosine, sine);
    }
    if (!std::isfinite(length) || length < 1e-4f)
        return {};
    return {cosine / length, sine / length};
}

inline void ToGame(Yaw reference, const float tracking[3], float scale, float out[3])
{
    out[0] = (reference.cosine * tracking[0] - reference.sine * tracking[2]) * scale;
    out[1] = tracking[1] * scale;
    out[2] = -(reference.sine * tracking[0] + reference.cosine * tracking[2]) * scale;
}

} // namespace TrackingReferenceTranslation
