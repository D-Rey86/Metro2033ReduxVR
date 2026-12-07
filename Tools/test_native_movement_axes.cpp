#include "../ThirdParty/3Dmigoto/DirectX11/NativeMovementAxes.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <limits>

static float Decode(float axis)
{
    const int quantized = static_cast<int>(axis * 32767.f);
    const float value = std::max(0, std::abs(quantized) - 7849) * (100.f / 99.f) / (32767.f - 7849.f);
    return std::copysign(std::min(1.f, value), static_cast<float>(quantized));
}

int main()
{
    using NativeMovementAxes::PreserveDirection;
    NativeMovementAxes::TouchGate joystick{1, true}, touchpad{2};
    assert(joystick.Accept(true) && joystick.Accept(false));
    assert(touchpad.Accept(false) && touchpad.Accept(true) && !touchpad.Accept(false));
    touchpad = {3};
    assert(touchpad.Accept(false));
    for (float magnitude : {.20f, .24f, .38f, .64f, 1.f}) {
        float x = 0.f, y = magnitude;
        PreserveDirection(x, y, magnitude);
        assert(Decode(x) == 0.f && std::abs(Decode(y) - Decode(magnitude)) < .0001f);

        x = -.4f * magnitude;
        y = std::sqrt(.84f) * magnitude;
        PreserveDirection(x, y, magnitude);
        const float decodedX = Decode(x), decodedY = Decode(y);
        assert(std::abs(std::hypot(decodedX, decodedY) - Decode(magnitude)) < .0001f);
        assert(std::abs(decodedX * std::sqrt(.84f) + decodedY * .4f) < .0001f);
        if (magnitude >= .38f) assert(decodedX < 0.f && decodedY > 0.f);
    }
    float x = std::numeric_limits<float>::quiet_NaN(), y = 1.f;
    PreserveDirection(x, y, 1.f);
    assert(x == 0.f && y == 0.f);
    std::puts("Legacy movement retains cardinal speed and diagonal direction through native XInput normalization.");
}
