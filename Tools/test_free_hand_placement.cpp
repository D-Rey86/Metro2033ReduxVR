#include "../ThirdParty/3Dmigoto/DirectX11/FreeHandPlacement.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualMount.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>

static void rotation(unsigned axis, float angle, float out[12])
{
    for (unsigned i = 0; i < 12; ++i) out[i] = 0;
    out[0] = out[5] = out[10] = 1;
    const unsigned a = (axis + 1) % 3, b = (axis + 2) % 3;
    out[a * 4 + a] = out[b * 4 + b] = std::cos(angle);
    out[a * 4 + b] = -std::sin(angle);
    out[b * 4 + a] = std::sin(angle);
}

int main()
{
    using namespace NativeVisualReplay;
    // Captured c41 normal free-hand pivot and calibration. Compare the whole
    // rigid mount, rather than asserting only a selected palm's screen position.
    const float saved[3] = {.09f, -.191999f, .002f};
    const float pivot[3] = {0.814615582f, -0.018761897f, 0.014284277f};
    float local[12]; rotation(2, -.519999f, local);
    float rest[12]; rotation(1, -.63f, rest);
    float inverseRest[12]; if (!MountInverse(rest, inverseRest)) return 2;
    unsigned cases = 0; float maxError = 0;
    for (float scale : {1.f, 1.1f, 1.2f, .9f, .8f, 1.25f, 1.5f})
    for (unsigned axis = 0; axis < 3; ++axis)
    for (int step = -30; step <= 30; ++step)
    for (unsigned cameraAxis = 0; cameraAxis < 3; ++cameraAxis) {
        float delta[12], controller[12], camera[12], invCamera[12];
        rotation(axis, step * .1f, delta);
        MountMultiply(delta, rest, controller);
        controller[3] = .25f; controller[7] = -.12f; controller[11] = .6f;
        rotation(cameraAxis, .47f, camera);
        camera[3] = -.0315f; camera[7] = .013f; camera[11] = -.02f;
        if (!MountInverse(camera, invCamera)) return 2;
        float d[9]; for (unsigned r = 0; r < 3; ++r)
            for (unsigned c = 0; c < 3; ++c) d[r * 3 + c] = delta[r * 4 + c];
        float offset[3]; FreeHandPlacement::RotateOffset(d, saved, offset);
        float parent[12]; MountMultiply(delta, local, parent);
        for (unsigned r = 0; r < 3; ++r) {
            float point = 0;
            for (unsigned c = 0; c < 3; ++c) {
                parent[r * 4 + c] *= scale;
                point += parent[r * 4 + c] * pivot[c];
            }
            parent[r * 4 + 3] = controller[r * 4 + 3] + offset[r] - point;
        }
        // The existing pre-cancel/view pair must not alter the physical mount.
        float submitted[12], visible[12], inverseController[12], mount[12];
        MountMultiply(invCamera, parent, submitted);
        MountMultiply(camera, submitted, visible);
        if (!MountInverse(controller, inverseController)) return 2;
        MountMultiply(inverseController, visible, mount);
        float neutral[12]; for (unsigned i = 0; i < 12; ++i) neutral[i] = local[i];
        for (unsigned r = 0; r < 3; ++r) {
            float point = 0;
            for (unsigned c = 0; c < 3; ++c) {
                neutral[r * 4 + c] *= scale;
                point += neutral[r * 4 + c] * pivot[c];
            }
            neutral[r * 4 + 3] = saved[r] - point;
        }
        float expected[12]; MountMultiply(inverseRest, neutral, expected);
        for (unsigned i = 0; i < 12; ++i) {
            const float error = std::fabs(mount[i] - expected[i]);
            if (error > maxError) maxError = error;
            if (error > 2e-6f) return 3;
        }
        if (!step) for (unsigned r = 0; r < 3; ++r)
            if (offset[r] != saved[r]) return 4;
        ++cases;
    }
    std::printf("PASS %u free-hand mounting/camera/scale cases; max error %.9g\n", cases, maxError);
}
