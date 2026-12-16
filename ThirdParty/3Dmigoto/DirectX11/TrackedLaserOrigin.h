#pragma once
#include "NativeVisualMount.h"

namespace TrackedLaserOrigin {
// The laser is submitted in eye space. Keep the point and its matching
// controller transform together, so a later pose never uses a stale world point.
struct Sample {
    float mount[12]{};
    float head[3]{};
    unsigned frame = ~0u;
    unsigned long long generation = 0;

    bool Current(unsigned now, unsigned long long source) const {
        return source && generation == source && now >= frame && now - frame <= 1;
    }
};

inline void Point(const float m[12], const float p[3], float out[3]) {
    for (unsigned i=0; i<3; ++i)
        out[i] = m[4*i]*p[0] + m[4*i+1]*p[1] + m[4*i+2]*p[2] + m[4*i+3];
}

// Move the native start only across the calibrated line of aim. Starting at
// the model tip could bypass nearby geometry. Keep native dispersion separate.
inline bool Align(const Sample& sample, const float current[12], const float view[12],
    const float eye[3], const float axis[3], float origin[4]) {
    using namespace NativeVisualReplay;
    float inverse[12], world[12];
    if (!MountInverse(sample.mount,inverse) || !MountInverse(view,world)
        || !MountFinite(current,12) || !MountFinite(eye,3)
        || !MountFinite(axis,3) || !MountFinite(origin,3)) return false;
    float local[3], head[3], point[3];
    Point(inverse,sample.head,local);
    Point(current,local,head);
    for (unsigned i=0; i<3; ++i) head[i] -= eye[i];
    Point(world,head,point);
    float along=0, length2=0;
    for (unsigned i=0; i<3; ++i) {
        along += (point[i]-origin[i])*axis[i];
        length2 += axis[i]*axis[i];
    }
    if (!(length2>0) || !std::isfinite(length2)) return false;
    for (unsigned i=0; i<3; ++i) point[i] -= axis[i]*(along/length2);
    if (!MountFinite(point,3)) return false;
    std::memcpy(origin,point,sizeof(point));
    return true;
}
}
