#pragma once
#include <math.h>
#include "NativeCameraCommandCredits.h"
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

struct GameplayView {
    bool valid;
    float yaw, pitch;
};

// Only the world-list side planes can get tighter. Keep the roll-independent
// fallback for invalid inputs, authored views and unsupported eye transforms.
inline bool Orthonormal(const float* m, int stride)
{
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            float dot = 0;
            for (int k = 0; k < 3; ++k)
                dot += m[k * stride + i] * m[k * stride + j];
            if (!isfinite(dot) || fabsf(dot - (i == j ? 1.f : 0.f)) > .00001f) return false;
        }
    return m[0] * (m[stride + 1] * m[2 * stride + 2] - m[stride + 2] * m[2 * stride + 1]) +
               m[1] * (m[stride + 2] * m[2 * stride] - m[stride] * m[2 * stride + 2]) +
               m[2] * (m[stride] * m[2 * stride + 1] - m[stride + 1] * m[2 * stride]) >
           0;
}

// A yaw-only body and a tracked head give the renderer's additive gameplay
// view. The buffered camera has already turned by creditYaw. Express each
// corner back in that camera's horizontal frame, including actual head roll.
inline bool FitSides(const float* view, const float* p, const float eyes[2][16], const float offsets[2][3],
                     const float* head, float creditYaw, float creditPitch, float travel, float* wide)
{
    if (!isfinite(creditYaw) || !isfinite(creditPitch) || !isfinite(travel) || travel < 0 ||
        !Orthonormal(view, 4) || !Orthonormal(head, 3) || fabsf(view[4]) > .00001f || view[5] < .5f ||
        fabsf(head[5]) > .99f || p[10] <= 1 || p[14] >= 0)
        return false;
    const float up = view[6], level = sqrtf(1 - up * up);
    if (!(level * cosf(creditPitch) + up * sinf(creditPitch) > .5f)) return false;
    const float c = cosf(creditYaw), s = sinf(creditYaw);
    float tangent = 0, separation = 0;
    // The renderer clamps shake separately on both axes. Its pitch correction
    // cannot change heading on a level camera. Bound yaw for the entire interval
    // with |sin(a)| <= |a| and 1-cos(a) <= a*a/2, plus basis roundoff.
    const float turn = NativeCameraCredits::MaxShake + .001f;
    for (int e = 0; e < 2; ++e) {
        const float *eye = eyes[e], *o = offsets[e];
        const float length = sqrtf(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
        if (!isfinite(length) || !(eye[0] > 0 && eye[5] > 0)) return false;
        if (length > separation) separation = length;
        for (int i = -1; i <= 1; i += 2)
            for (int j = -1; j <= 1; j += 2) {
                const float u = (i - eye[2]) / eye[0], v = (j - eye[6]) / eye[5];
                const float hx = head[0] * u + head[1] * v + head[2];
                const float hy = head[3] * u + head[4] * v + head[5];
                const float hz = head[6] * u + head[7] * v + head[8];
                const float x = fabsf(c * hx - s * hz), z = s * hx + c * hz;
                const float maxX = x + turn * fabsf(z);
                const float minZ = up * hy + level * (z - turn * (x + .5f * turn * fabsf(z)));
                if (!(minZ > .01f) || !isfinite(maxX)) return false;
                const float slope = (maxX + .001f) / (minZ - .001f);
                if (slope > tangent) tangent = slope;
            }
    }
    // The two half-spaces are +/-x * scale <= z. Translate their apex back
    // far enough to contain the eye origins and all permitted head travel,
    // including near objects. The angular test above covers their entire rays.
    const float scale = 1 / tangent;
    if (!isfinite(scale) || scale <= wide[0] * view[0] + wide[4] * view[4] + wide[8] * view[8]) return false;
    const float pad = (travel + separation) * sqrtf(1 + scale * scale) + .001f;
    // Metro builds four sides and the far plane Z-W for mask 0x1f.
    // Equal offsets in Z and W leave the latter intact. Never tighten Y.
    const float w = wide[15] + pad, farTerm = wide[14] - wide[15], z = w + farTerm;
    if (!isfinite(w) || !isfinite(z) || z - w != farTerm || w - wide[15] < pad - .0005f) return false;
    for (int i = 0; i < 4; ++i)
        wide[4 * i] = view[4 * i] * scale;
    wide[14] = z;
    wide[15] = w;
    return true;
}
}
