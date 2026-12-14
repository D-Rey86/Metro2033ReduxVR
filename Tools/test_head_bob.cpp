#include "../ThirdParty/3Dmigoto/DirectX11/HeadBob.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    for (int i = -100; i <= 200; ++i) {
        const bool offered = i == 0 || i == 25 || i == 50 || i == 75 || i == 100;
        assert(HeadBob::Validated(i) == (offered ? i : 100));
    }
    for (int i = 0; i <= 100; i += 25) {
        assert(HeadBob::Next(i, true) == (i == 100 ? 0 : i + 25));
        assert(HeadBob::Next(i, false) == (i == 0 ? 100 : i - 25));
    }
    for (int i = -25; i <= 125; i += 25) {
        float pose[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 4, -8, 12, 1};
        const float basis[12] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0};
        HeadBob::ScaleTranslation(pose, i);
        const float scale = i < 0 || i > 100 ? 1.f : float(i) / 100.f;
        for (int j = 0; j < 12; ++j) assert(pose[j] == basis[j]);
        assert(pose[12] == 4 * scale && pose[13] == -8 * scale && pose[14] == 12 * scale);
        assert(pose[15] == 1);
    }
    float bad[16] = {};
    bad[12] = 1.f;
    HeadBob::ScaleTranslation(bad, 0);
    assert(bad[12] == 1.f);
    bad[15] = 1.f;
    bad[14] = std::numeric_limits<float>::quiet_NaN();
    HeadBob::ScaleTranslation(bad, 0);
    assert(bad[12] == 1.f && std::isnan(bad[14]));
    HeadBob::ScaleTranslation(nullptr, 25);
    std::puts("Head Bob checks passed.");
}
