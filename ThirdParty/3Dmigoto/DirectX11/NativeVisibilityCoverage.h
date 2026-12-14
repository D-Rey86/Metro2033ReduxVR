#pragma once
#include <math.h>
#include <string.h>

namespace NativeVisibilityCoverage {
// Rotate the buffered world-list frustum about the native camera position.
// Reuse the validated projection, including any stereo widening. Native view
// uses row vectors, while the late render basis stores right/up/forward rows.
inline void Reorient(const float* view, const float* rotation, float* vp)
{
    float position[3];
    for (unsigned i = 0; i < 3; ++i)
        position[i] = -(view[4*i]*view[12] + view[4*i+1]*view[13] + view[4*i+2]*view[14]);
    for (unsigned col = 0; col < 4; ++col) {
        float lens[3];
        for (unsigned k = 0; k < 3; ++k)
            lens[k] = view[k]*vp[col] + view[4+k]*vp[4+col] + view[8+k]*vp[8+col];
        for (unsigned i = 0; i < 3; ++i) {
            const float next = rotation[i]*lens[0] + rotation[3+i]*lens[1] + rotation[6+i]*lens[2];
            vp[12+col] += position[i]*(vp[4*i+col] - next);
            vp[4*i+col] = next;
        }
    }
}

// Row-vector native matrices; headset projections are row-major column-vector.
// Retain the native depth columns and only widen the lateral clip inequalities.
// A roll-independent envelope includes both eyes without a stale roll sample.
inline bool Widen(const float *view, const float *projection, const float *vp,
    const float eyes[2][16], float *output)
{
    if (!view || !projection || !vp || !output) return false;
    for (unsigned i = 0; i < 16; ++i)
        if (!isfinite(view[i]) || !isfinite(projection[i]) || !isfinite(vp[i]))
            return false;
    // Do not reinterpret orthographic, oblique or asymmetric native projections.
    const unsigned zero[] = {1,2,3,4,6,7,8,9,12,13,15};
    for (unsigned i = 0; i < sizeof(zero)/sizeof(zero[0]); ++i)
        if (fabsf(projection[zero[i]]) > 0.00001f) return false;
    if (projection[0] <= 0 || projection[5] <= 0 ||
        fabsf(projection[11] - 1) > 0.00001f) return false;
    // Match the buffered view/projection product, not a live unrelated camera.
    for (unsigned r = 0; r < 4; ++r) for (unsigned c = 0; c < 4; ++c) {
        float value = 0;
        for (unsigned k = 0; k < 4; ++k) value += view[r*4+k]*projection[k*4+c];
        if (fabsf(value-vp[r*4+c]) > 0.0001f*(1+fabsf(value))) return false;
    }
    float radius = 0;
    for (unsigned e = 0; e < 2; ++e) {
        const float *p = eyes[e];
        for (unsigned i = 0; i < 16; ++i) if (!isfinite(p[i])) return false;
        if (p[0] <= 0 || p[5] <= 0) return false;
        for (int x = -1; x <= 1; x += 2) for (int y = -1; y <= 1; y += 2) {
            float tx = (x-p[2])/p[0], ty = (y-p[6])/p[5];
            float distance = sqrtf(tx*tx+ty*ty);
            if (!isfinite(distance) || distance > 8) return false;
            if (distance > radius) radius = distance;
        }
    }
    if (radius <= 0) return false;
    const float target = 1/radius;
    const float sx = target < projection[0] ? target/projection[0] : 1;
    const float sy = target < projection[5] ? target/projection[5] : 1;
    memcpy(output, vp, 16*sizeof(float));
    for (unsigned r = 0; r < 4; ++r) {
        output[r*4] *= sx;
        output[r*4+1] *= sy;
    }
    return true;
}
}
