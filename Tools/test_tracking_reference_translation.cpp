#include "../ThirdParty/3Dmigoto/DirectX11/TrackingReferenceTranslation.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace TrackingReferenceTranslation;

void Check(const float actual[3], const float expected[3])
{
    constexpr float tolerance = 1e-5f;
    for (unsigned axis = 0; axis < 3; ++axis) {
        if (!(std::fabs(actual[axis] - expected[axis]) <= tolerance)) {
            std::fprintf(stderr, "axis %u: got %g, expected %g\n",
                axis, actual[axis], expected[axis]);
            std::exit(1);
        }
    }
}
} // namespace

int main()
{
    constexpr float pi = 3.14159265358979323846f;
    const float local[3] = {.25f, -.14f, -.17f};
    float actual[3];
    const float headings[] = {0.f, 45.f, 96.f, -114.f, 179.f, 260.f};
    for (float degrees : headings) {
        const float radians = degrees * pi / 180.f;
        const float c = std::cos(radians);
        const float s = std::sin(radians);
        const float reference[] = {c, 0.f, s, 0.f, 1.f, 0.f, -s, 0.f, c};
        const float tracking[] = {c*local[0]+s*local[2], local[1], -s*local[0]+c*local[2]};
        const float expected[] = {local[0], local[1], -local[2]};
        ToGame(ReferenceYaw(reference), tracking, 1.f, actual);
        Check(actual, expected);

        // Capturing at the vertical pole still keeps the horizontal right
        // axis and preserves crouching and running translation at world scale.
        const float vertical[] = {c, s, 0.f, 0.f, 0.f, -1.f, -s, c, 0.f};
        const float scaled[] = {2.f*expected[0], 2.f*expected[1], 2.f*expected[2]};
        ToGame(ReferenceYaw(vertical), tracking, 2.f, actual);
        Check(actual, scaled);
    }
    std::puts("PASS reference yaw, tracked displacement, vertical capture, and world scale");
}
