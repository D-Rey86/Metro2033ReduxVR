#include "../ThirdParty/3Dmigoto/DirectX11/PlayerHeight.h"
#include <cassert>
#include <limits>
#include <initializer_list>

int main() {
    using namespace PlayerHeight;
    assert(FromFile(0) == 0);
    assert(FromFile(std::numeric_limits<float>::quiet_NaN()) == 0);
    assert(FromFile(std::numeric_limits<float>::infinity()) == 0);
    assert(FromFile(9999) == 30 && FromFile(-9999) == -30);
    assert(Correction(Offset(-20, 1.25f), true, 1.f, 1.25f) == 0.f);
    assert(CrouchFromFile(-41) == -40 && CrouchFromFile(21) == 20);
    assert(CrouchFromFile(std::numeric_limits<float>::quiet_NaN()) == 0);
    for (int cm = -40; cm <= 20; ++cm) {
        assert(CrouchCm(cm, 0) == 0 && CrouchCm(cm, -.2f) == cm);
        assert(std::fabs(CrouchCm(cm, -.09f) - cm * .5f) < 1e-5f);
    }
    int value = 0;
    for (int i = 0; i < 45; ++i) value = Step(value, 1);
    assert(value == 30);
    for (int i = 0; i < 80; ++i) value = Step(value, -1);
    assert(value == -30);
    for (float scale : {.5f, 1.f, 2.f}) {
        for (float height : {1.02f, 1.65f}) {
            const float baseline = height * (scale - 1.f);
            assert(Correction(0, true, height, scale) == baseline);
            for (int cm = -30; cm <= 30; ++cm) {
                const float offset = Offset(float(cm), scale);
                const float target = cm / 100.f * scale;
                assert(std::fabs(Correction(offset, true, height, scale) - baseline - target) < 1e-6f);
                assert(std::fabs(Correction(offset, false, height, scale) - target) < 1e-6f);
            }
        }
    }
}
