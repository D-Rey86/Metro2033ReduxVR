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

// The twin renderer borrows the primary view buffer for the second eye.
// Retain the primary view and its eye offset as a pair, never the scratch view.
struct View {
    float matrix[12], eye[3];
    unsigned frame = ~0u;
    bool Current(unsigned now) const {
        return frame != ~0u && now >= frame && now - frame <= 1;
    }
};

struct Reference {
    float point[3], basis[9];
    bool valid = false;
    bool model = false;
    bool sighted = false;
    bool checkRevolverIrons = false;
    float modelShift[3];
    bool grouped = false;
    View draw;

    bool Resolve(const float local[3], const float current[12], const float view[12], const float eye[3],
        bool fromModel = false) {
        using namespace NativeVisualReplay;
        model = false;
        valid = false;
        float world[12], head[3];
        if (!MountInverse(view,world) || !MountFinite(local,3)
            || !MountFinite(current,12) || !MountFinite(eye,3)) return false;
        Point(current,local,head);
        // The relative displacement between the center of the view and the
        // model is a vector. Eye and camera translation cancel. Keep the full
        // inverse linear transform, including the current world scale.
        if (fromModel) {
            for (unsigned i=0; i<3; ++i)
                modelShift[i] = world[4*i]*head[0] + world[4*i+1]*head[1] + world[4*i+2]*head[2];
            if (!MountFinite(modelShift,3)) return false;
            model = true;
        }
        for (unsigned i=0; i<3; ++i) head[i] -= eye[i];
        Point(world,head,point);
        for (unsigned i=0; i<3; ++i)
            std::memcpy(basis+3*i,view+4*i,3*sizeof(float));
        return valid = MountFinite(point,3);
    }
};

// Keep the existing game depth and spread. Resolve both position and
// rotation from the same mount before the renderer can publish another one.
inline bool AlignReference(const Reference& ref, const float axis[3], float origin[4],
    bool preserveGroup = false, const float* member = nullptr, const float* center = nullptr) {
    using namespace NativeVisualReplay;
    if (!ref.valid || !MountFinite(axis,3) || !MountFinite(origin,3)) return false;
    float point[3];
    // For a model-only player reference, translate the whole native group
    // together. Snapping every member to the same line erases Metro's
    // individual starting offsets. A tracked laser and the separate Helsing
    // release retain their existing absolute alignment.
    if (preserveGroup && ref.model) {
        // The native center may already belong to the next simulation
        // step. Use only the member offset from that step, never its camera.
        if (member && center && MountFinite(member,3) && MountFinite(center,3)) {
            for (unsigned i=0; i<3; ++i) point[i] = ref.point[i] + (member[i]-center[i]);
        } else {
            for (unsigned i=0; i<3; ++i) point[i] = origin[i] + ref.modelShift[i];
        }
    } else {
        std::memcpy(point,ref.point,sizeof(point));
    }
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

inline void RestoreDirection(float world[3], const float submitted[3]) {
    if (!NativeVisualReplay::MountFinite(world,3) || !NativeVisualReplay::MountFinite(submitted,3)) return;
    float length2=0;
    for (unsigned i=0; i<3; ++i) length2+=submitted[i]*submitted[i];
    if (std::fabs(length2-1.f)>0.001f) return;
    // Leave normalization roundoff alone on a stationary conversion.
    for (unsigned i=0; i<3; ++i) {
        if (std::fabs(world[i]-submitted[i])>1.e-6f) {
            std::memcpy(world,submitted,3*sizeof(float));
            return;
        }
    }
}

inline bool AlignLocal(const float local[3], const float current[12], const float view[12],
    const float eye[3], const float axis[3], float origin[4]) {
    Reference ref;
    return ref.Resolve(local,current,view,eye) && AlignReference(ref,axis,origin);
}

inline bool LocalPoint(const Sample& sample, float local[3]) {
    float inverse[12];
    if (!NativeVisualReplay::MountInverse(sample.mount,inverse)) return false;
    Point(inverse,sample.head,local);
    return true;
}

inline bool Align(const Sample& sample, const float current[12], const float view[12],
    const float eye[3], const float axis[3], float origin[4]) {
    float local[3];
    return LocalPoint(sample,local) && AlignLocal(local,current,view,eye,axis,origin);
}
}
