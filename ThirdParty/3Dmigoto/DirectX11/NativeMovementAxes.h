#pragma once

#include <cmath>

namespace NativeMovementAxes {

// Legacy normalizes each XInput axis independently at metro.exe+0x8F9020.
constexpr float Deadzone = 7849.f / 32767.f;
constexpr float NativeScale = 100.f / 99.f;

struct TouchGate {
    unsigned device = ~0u;
    bool joystick = false;
    bool sawTouch = false;

    bool Accept(bool touched)
    {
        if (joystick) return true;
        sawTouch |= touched;
        return !sawTouch || touched;
    }
};

inline float EncodeAxis(float axis)
{
    return axis == 0.f ? 0.f : std::copysign(Deadzone, axis) + axis * (1.f - Deadzone);
}

inline void PreserveDirection(float& x, float& y, float magnitude)
{
    // Preserve the old cardinal speed curve, using the stick's length to
    // calculate speed once. Encode each component for the game's axial decoder.
    if (!std::isfinite(magnitude) || magnitude <= Deadzone ||
        !std::isfinite(x) || !std::isfinite(y)) {
        x = y = 0.f;
        return;
    }
    const float speed = (magnitude - Deadzone) / (1.f - Deadzone);
    const float scale = (speed > 1.f / NativeScale ? 1.f / NativeScale : speed) / magnitude;
    x = EncodeAxis(x * scale);
    y = EncodeAxis(y * scale);
}

} // namespace NativeMovementAxes
