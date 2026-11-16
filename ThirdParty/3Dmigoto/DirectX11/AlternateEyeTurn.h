#pragma once

#include <cmath>

namespace AlternateEyeTurn {

// Thirty native units originally arrived on every rendered frame. Allow
// that full step at 30 Hz and scale it by real elapsed time at faster rates.
inline float SmoothUnits(float stick, float deadZone, double seconds)
{
    const float magnitude = std::fabs(stick);
    if (!(magnitude > deadZone) || !(seconds > 0.0) || !std::isfinite(magnitude)) return 0.0f;
    const float travel = ((magnitude > 1.0f ? 1.0f : magnitude) - deadZone) / (1.0f - deadZone);
    const double bounded = seconds < 1.0 / 30.0 ? seconds : 1.0 / 30.0;
    return std::copysign(travel * static_cast<float>(900.0 * bounded), stick);
}

struct Heading {
    float x, z;
};

inline bool GetHeading(const float view[9], Heading *heading)
{
    const float x = view[6], z = view[8];
    const float length = std::sqrt(x * x + z * z);
    if (!(length > 0.0001f) || !std::isfinite(length)) return false;
    *heading = {x / length, z / length};
    return true;
}

// Rotate the current view about world up, preserving its pitch and roll.
inline void MatchHeading(float view[9], const Heading &target)
{
    Heading current;
    if (!GetHeading(view, &current)) return;
    const float sine = current.x * target.z - current.z * target.x;
    const float cosine = current.x * target.x + current.z * target.z;
    for (int row = 0; row < 9; row += 3) {
        const float x = view[row], z = view[row + 2];
        view[row] = cosine * x - sine * z;
        view[row + 2] = sine * x + cosine * z;
    }
}

} // namespace AlternateEyeTurn
