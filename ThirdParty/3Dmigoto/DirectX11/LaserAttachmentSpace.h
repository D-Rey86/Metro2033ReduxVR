#pragma once
#include <cmath>

// Convert the gun's native-view affine into the eye-view space used by a
// world-space laser. Gun rendering is P*C*W*native; raw laser is C*native.
// Therefore the matching attachment is C*W*inverse(C)*raw, not W*raw.
namespace LaserAttachmentSpace {
// Shared att_lazer.model LOD0 selflight part, measured in the native draw and
// matched byte-for-byte (packed positions/indices) against the shipped asset.
// All six laser attachment definitions reference this same model. Its mount
// belongs to the current rendered instance, independently of the weapon type.
inline void Emitter(const float instance[12], float out[3]) {
    const float p[3]={-.005089008377259036f,.004425416509789157f,.098876953125f};
    for(unsigned r=0;r<3;++r)
        out[r]=instance[r*4]*p[0]+instance[r*4+1]*p[1]
            +instance[r*4+2]*p[2]+instance[r*4+3];
}

inline void Multiply(const float a[12], const float b[12], float out[12]) {
    float result[12];
    for (unsigned r = 0; r < 3; ++r) {
        for (unsigned c = 0; c < 4; ++c)
            result[r*4+c] = a[r*4] * b[c] + a[r*4+1] * b[4+c]
                + a[r*4+2] * b[8+c] + (c == 3 ? a[r*4+3] : 0.0f);
    }
    for (unsigned i = 0; i < 12; ++i) out[i] = result[i];
}

inline bool Rebuild(const float correction[12], const float weapon[12],
                    const float raw[12], float out[12]) {
    for (unsigned i = 0; i < 12; ++i)
        if (!std::isfinite(correction[i]) || !std::isfinite(weapon[i])
            || !std::isfinite(raw[i])) return false;
    const float *m = correction;
    const float det = m[0]*(m[5]*m[10]-m[6]*m[9])
        - m[1]*(m[4]*m[10]-m[6]*m[8]) + m[2]*(m[4]*m[9]-m[5]*m[8]);
    if (!std::isfinite(det) || std::fabs(det) < 1.0e-8f) return false;
    const float d = 1.0f / det;
    float inverse[12] = {
        (m[5]*m[10]-m[6]*m[9])*d, (m[2]*m[9]-m[1]*m[10])*d,
        (m[1]*m[6]-m[2]*m[5])*d, 0,
        (m[6]*m[8]-m[4]*m[10])*d, (m[0]*m[10]-m[2]*m[8])*d,
        (m[2]*m[4]-m[0]*m[6])*d, 0,
        (m[4]*m[9]-m[5]*m[8])*d, (m[1]*m[8]-m[0]*m[9])*d,
        (m[0]*m[5]-m[1]*m[4])*d, 0
    };
    for (unsigned r = 0; r < 3; ++r)
        inverse[r*4+3] = -(inverse[r*4]*m[3] + inverse[r*4+1]*m[7]
            + inverse[r*4+2]*m[11]);
    float native[12], attached[12], result[12];
    Multiply(inverse, raw, native);
    Multiply(weapon, native, attached);
    Multiply(correction, attached, result);
    for (unsigned i = 0; i < 12; ++i)
        if (!std::isfinite(result[i])) return false;
    for (unsigned i = 0; i < 12; ++i) out[i] = result[i];
    return true;
}
}
