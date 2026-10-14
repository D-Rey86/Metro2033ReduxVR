#include "../ThirdParty/3Dmigoto/DirectX11/HandArmEligibility.h"
#include <cstdio>
#include <limits>
#include <algorithm>

int main() {
    unsigned checks=0;
    auto check=[&](bool condition) { ++checks; return condition; };
    using HandArmEligibility::DefaultTrackingScale;
    if (!check(DefaultTrackingScale(1.f))
        || !check(DefaultTrackingScale(0.9999999403953552f))
        || !check(!DefaultTrackingScale(1.05f))
        || !check(!DefaultTrackingScale(0.95f))
        || !check(!DefaultTrackingScale(1.00001f))
        || !check(!DefaultTrackingScale(0.99999f))
        || !check(!DefaultTrackingScale(std::numeric_limits<float>::quiet_NaN()))
        || !check(!DefaultTrackingScale(std::numeric_limits<float>::infinity()))
        || !check(!DefaultTrackingScale(-std::numeric_limits<float>::infinity()))) return 1;
    // Exercise every menu step in its supported range from the default and
    // return to default through the same arithmetic, including clamped ends.
    for (int direction : {-1,1}) for (unsigned steps=0;steps<=30;++steps) {
        float value=1.f;
        for (unsigned step=0;step<steps;++step)
            value=std::max(.5f,std::min(2.f,value+float(direction)*.05f));
        // Extra presses beyond a clamped endpoint do not add reverse steps.
        const unsigned reverseSteps=std::min(steps,direction<0?10u:20u);
        for (unsigned step=0;step<reverseSteps;++step) value-=float(direction)*.05f;
        if (!check(DefaultTrackingScale(value))) {
            std::printf("Default roundtrip rejected direction=%d steps=%u value=%.9g\n",direction,steps,double(value));
            return 1;
        }
    }
    std::printf("%u IK default-scale eligibility checks passed\n",checks);
    return 0;
}
