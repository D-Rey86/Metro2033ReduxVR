#pragma once
#include <cmath>
#include <limits>

namespace HandArmEligibility {
// The menu adds/subtracts float 0.05 steps. A displayed default can therefore
// differ from 1 by a few representable floats. This only admits that arithmetic
// residue; the actual tracking scale and all submitted transforms stay intact.
inline bool DefaultTrackingScale(float value) {
    constexpr float residue = 8.f * std::numeric_limits<float>::epsilon();
    return std::isfinite(value) && std::fabs(value - 1.f) <= residue;
}
}
