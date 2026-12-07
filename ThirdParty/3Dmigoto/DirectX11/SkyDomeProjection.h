#pragma once

#include <cmath>
#include <cstdint>

namespace SkyDomeProjection {

inline bool IsSkyDraw(std::uint64_t vertex, std::uint64_t pixel, unsigned indices)
{
    // The same vertex shader is also used with water reflection pixel shaders.
    return indices == 60 && vertex == 0x85F6741920989B53ull && pixel == 0x649FB04A0E5C679Dull;
}

inline bool CenteredColumn(const float nativeWorldView[12], const float eyeProjection[16], float out[4])
{
    for (unsigned i = 0; i < 3; ++i)
        if (!(std::fabs(nativeWorldView[4*i+3]) <= .001f))
            return false;
    for (unsigned i = 0; i < 4; ++i)
        if (!std::isfinite(eyeProjection[4*i+3]))
            return false;
    // P * WV with zero translation in WV. Keep the projection's clip depth term.
    for (unsigned i = 0; i < 4; ++i)
        out[i] = eyeProjection[4*i+3];
    return true;
}

}
