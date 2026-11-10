#pragma once
#include "ControllerGripPose.h"
namespace ControllerHandMount {
// Native bind axes measured from the audited normal hand rigs: +X follows
// the fingers, +/-Y points toward the thumb, and +Z is the palm-facing side
// (verified by the native closed-finger tracks). The runtime's HandModel/palm
// chart points the extended index along -Z and palms inward. Do not pair this
// bind with HandGrip/OpenXRGrip: their forward direction describes a grasp.
// The signed basis carries exactly
// one native-model/tracking-chart reflection. The reference point is the
// existing geometry-audited syringe/throwable grip, mirrored for the left hand.
inline const float* BindFromGrip(bool left) {
    static const float frames[2][12] = {
        {-0.0997517524f, 0.0921319854f, 0.990737733f, -0.89033791f, -0.98043037f, 0.16073929f, -0.113661743f, -0.02331521f, 0.169722345f, 0.982687241f, -0.0742949747f, 0.0180581f},
        {-0.0997514085f, -0.092134887f, -0.990737522f, 0.89033791f, 0.980430234f, 0.16073891f, -0.11366181f, -0.02331521f, -0.169722273f, 0.982686865f, -0.074297914f, 0.0180581f},
    };
    return frames[left ? 0 : 1];
}
inline bool ModelFromGrip(const float* palette, unsigned floats, unsigned palmRow, bool left, float out[12]) {
    const unsigned first = (palmRow + 1) * 4;
    if (!out || !palette || first + 12 > floats || !ControllerGripPose::Rigid(palette + first)) return false;
    NativeVisualReplay::MountMultiply(palette + first, BindFromGrip(left), out);
    return ControllerGripPose::Orthogonal(out, true);
}
// Absolute head-relative tracking grip -> Metro's native game chart. Scale is
// applied about the measured grip point, never about the remote model origin.
inline bool HeadParent(const float headGrip[12], const float modelGrip[12],
    float unitsPerMetre, float meshScale, float out[12], bool mirrored=false) {
    if (!out || !ControllerGripPose::Rigid(headGrip) || !ControllerGripPose::Orthogonal(modelGrip, true)
        || !std::isfinite(unitsPerMetre) || unitsPerMetre <= 0 || !std::isfinite(meshScale) || meshScale <= 0) return false;
    float inverse[12], parent[12];
    if (!NativeVisualReplay::MountInverse(modelGrip, inverse)) return false;
    if(mirrored){
        float reflectedGrip[12];std::memcpy(reflectedGrip,headGrip,48);
        NativeVisualReplay::ReflectLocalX(reflectedGrip);
        NativeVisualReplay::MountMultiply(reflectedGrip,inverse,parent);
    }else NativeVisualReplay::MountMultiply(headGrip, inverse, parent);
    for (unsigned r = 0; r < 3; ++r) {
        const float chart = (r == 2 ? -1.f : 1.f) * unitsPerMetre;
        for (unsigned c = 0; c < 3; ++c) out[r*4+c] = parent[r*4+c] * chart * meshScale;
        out[r*4+3] = chart * headGrip[r*4+3]
            - out[r*4] * modelGrip[3] - out[r*4+1] * modelGrip[7] - out[r*4+2] * modelGrip[11];
    }
    return NativeVisualReplay::MountFinite(out, 12);
}
// The established watch hierarchy uses the same linear parent as the hand,
// but replaces its posed wrist landmark with the bind-space wrist landmark.
// Preserve that exact relationship under the new absolute grip parent. Using
// an unposed palm basis here would rotate the watch in a different chart.
inline bool WristChildParent(const float hand[12], const float posedWrist[3],
    const float bindWrist[3], float out[12]) {
    if (!out || !NativeVisualReplay::MountFinite(hand, 12)
        || !NativeVisualReplay::MountFinite(posedWrist, 3)
        || !NativeVisualReplay::MountFinite(bindWrist, 3)) return false;
    float result[12];
    std::memcpy(result, hand, sizeof(result));
    for (unsigned r = 0; r < 3; ++r)
        for (unsigned c = 0; c < 3; ++c)
            result[r*4+3] += hand[r*4+c] * (posedWrist[c] - bindWrist[c]);
    std::memcpy(out, result, sizeof(result));
    return NativeVisualReplay::MountFinite(out, 12);
}
}
