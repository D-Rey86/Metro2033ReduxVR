#pragma once
#include "NativeVisualMount.h"
#include <cstdint>

namespace ControllerGripPose {
// Keep named runtime charts distinct. An OpenVR handgrip component is not an
// OpenXR grip or a pointing ray, even when a device supplies all three.
enum class Space : unsigned { None, HandGrip, OpenXRGrip, HandModel, Aim };
inline bool Orthogonal(const float m[12], bool allowReflection = false) {
    if (!NativeVisualReplay::MountFinite(m, 12)) return false;
    for (unsigned a = 0; a < 3; ++a) for (unsigned b = 0; b < 3; ++b) {
        float dot = 0;
        for (unsigned r = 0; r < 3; ++r) dot += m[r * 4 + a] * m[r * 4 + b];
        if (std::fabs(dot - (a == b ? 1.f : 0.f)) > .002f) return false;
    }
    const float determinant = m[0] * (m[5] * m[10] - m[6] * m[9])
        - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    return allowReflection ? std::fabs(determinant) > .998f : determinant > .998f;
}
inline bool Rigid(const float m[12]) { return Orthogonal(m); }
struct Component {
    float deviceFromSpace[12] = {};
    Space space = Space::None;
    bool ready = false;
    bool Store(Space kind, const float transform[12], bool isStatic) {
        ready = false; space = Space::None;
        if (kind == Space::None || !isStatic || !Rigid(transform)) return false;
        std::memcpy(deviceFromSpace, transform, sizeof(deviceFromSpace));
        space = kind; return ready = true;
    }
};
struct Sample {
    float trackingFromSpace[12] = {};
    unsigned device = ~0u, frame = ~0u, origin = 0;
    Space space = Space::None;
    bool valid = false;
    bool Store(const Component& component, const float trackingFromDevice[12],
        bool connected, bool tracked, unsigned index, unsigned currentFrame, unsigned generation) {
        valid = false; space = Space::None;
        device = index; frame = currentFrame; origin = generation;
        if (!component.ready || !connected || !tracked || index == ~0u || !Rigid(trackingFromDevice)) return false;
        NativeVisualReplay::MountMultiply(trackingFromDevice, component.deviceFromSpace, trackingFromSpace);
        space = component.space; return valid = Rigid(trackingFromSpace);
    }
    bool Get(unsigned currentFrame, unsigned generation, Space expected, float out[12]) const {
        if (!out || !valid || frame > currentFrame || currentFrame - frame > 1
            || origin != generation || space != expected) return false;
        std::memcpy(out, trackingFromSpace, sizeof(trackingFromSpace)); return true;
    }
};
// One absolute attachment equation for both hands and every held mesh. A model
// mount must be measured in the same named runtime chart as the pose sample.
// No startup/controller-orientation capture participates in this composition.
inline bool Attach(const Sample& pose, Space mountSpace, const float spaceFromModel[12], float out[12]) {
    // Native model axes and tracking axes have opposite handedness. Admit that
    // measured model-chart reflection here, while runtime pose samples remain
    // strictly proper rigid transforms. Never mirror a runtime controller pose.
    if (!out || !pose.valid || pose.space != mountSpace || !Orthogonal(spaceFromModel, true)) return false;
    NativeVisualReplay::MountMultiply(pose.trackingFromSpace, spaceFromModel, out);
    return Orthogonal(out, true);
}
}
