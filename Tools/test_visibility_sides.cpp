#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisibilityCoverage.h"

static unsigned checks;
static void require(bool ok)
{
    if (!ok) {
        std::fprintf(stderr, "coverage check %u failed\n", checks);
        std::exit(1);
    }
    ++checks;
}

// Basis columns are right, up, forward. Derive test rays independently from
// final gameplay yaw, pitch and roll, including the two shake limits.
static void basis(float* v, int stride, float yaw, float pitch, float roll)
{
    const float c = cosf(yaw), s = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    const float r[] = {c, 0, -s}, u[] = {-sp * s, cp, -sp * c}, f[] = {cp * s, sp, cp * c};
    for (int i = 0; i < 3; ++i) {
        v[stride * i] = cosf(roll) * r[i] - sinf(roll) * u[i];
        v[stride * i + 1] = sinf(roll) * r[i] + cosf(roll) * u[i];
        v[stride * i + 2] = f[i];
    }
}
static float clip(const float* matrix, int col, const float* point, bool direction)
{
    return (direction ? 0 : matrix[12 + col]) + point[0] * matrix[col] + point[1] * matrix[4 + col] +
           point[2] * matrix[8 + col];
}
static unsigned seed = 1;
static float pick(float low, float high)
{
    seed = 1664525u * seed + 1013904223u;
    return low + (high - low) * float(seed >> 8) / 16777216.f;
}
int main()
{
    unsigned fits = 0;
    for (int k = 0; k < 30000; ++k) {
        float v[16] = {}, p[16] = {}, vp[16] = {}, h[9] = {}, eyes[2][16] = {}, offsets[2][3] = {}, out[16],
              saved[16];
        const float yaw = pick(-3.14f, 3.14f), pitch = pick(-.9f, .9f);
        const float hy = pick(-3.14f, 3.14f), hp = pitch + pick(-.07f, .07f);
        const float roll = (k % 3) ? pick(-.5f, .5f) : pick(-3.142f, 3.142f);
        const float credit = hy + pick(-.08f, .08f);
        basis(v, 4, yaw, pitch, 0);
        basis(h, 3, hy, hp, roll);
        const float origin[] = {pick(-240, 240), pick(-10, 10), pick(-240, 240)};
        for (int i = 0; i < 3; ++i)
            v[12 + i] = -clip(v, i, origin, true);
        v[15] = p[11] = 1;
        p[0] = pick(.25f, .7f);
        p[5] = pick(.55f, 1.2f);
        p[10] = 1.00008333f;
        p[14] = -.10000833f;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                for (int m = 0; m < 4; ++m)
                    vp[i * 4 + j] += v[i * 4 + m] * p[m * 4 + j];
        for (int e = 0; e < 2; ++e) {
            float* a = eyes[e];
            a[0] = pick(.65f, 1.55f);
            a[5] = pick(.65f, 1.55f);
            a[2] = pick(-.34f, .34f);
            a[6] = pick(-.27f, .27f);
            offsets[e][0] = (e ? 1.f : -1.f) * pick(.015f, .09f);
            offsets[e][1] = pick(-.01f, .01f);
            offsets[e][2] = pick(-.02f, .02f);
        }
        const float travel = pick(0, .8f);
        require(NativeVisibilityCoverage::Widen(v, p, vp, eyes, out));
        memcpy(saved, out, sizeof out);
        auto fit = [&]() {
            return NativeVisibilityCoverage::FitSides(v, p, eyes, offsets, h, credit, pitch, travel, out);
        };
        float old = h[5];
        h[5] = NAN;
        require(!fit() && !memcmp(saved, out, sizeof out));
        h[5] = old;
        if (!fit()) {
            require(!memcmp(saved, out, sizeof out));
            continue;
        }
        ++fits;
        for (int i = 0; i < 4; ++i) {
            require(out[4 * i + 1] == saved[4 * i + 1]);
            require(out[4 * i + 2] - out[4 * i + 3] == saved[4 * i + 2] - saved[4 * i + 3]);
        }
        require(out[15] > saved[15]);
        for (int j = -2; j <= 2; ++j) {
            float rot[9];
            basis(rot, 3, yaw - credit + hy + float(j) * .5f * NativeCameraCredits::MaxShake, hp, roll);
            for (int e = 0; e < 2; ++e)
                for (int x = -1; x <= 1; x += 2)
                    for (int y = -1; y <= 1; y += 2) {
                        const float u = (x - eyes[e][2]) / eyes[e][0], w = (y - eyes[e][6]) / eyes[e][5];
                        float ray[3], pos[3];
                        for (int i = 0; i < 3; ++i) {
                            const float* row = rot + 3 * i;
                            ray[i] = row[0] * u + row[1] * w + row[2];
                            pos[i] = origin[i] + travel * pick(-.57f, .57f);
                            for (int m = 0; m < 3; ++m)
                                pos[i] += row[m] * offsets[e][m];
                        }
                        require(fabsf(clip(out, 0, pos, false)) <= clip(out, 3, pos, false));
                        require(fabsf(clip(out, 0, ray, true)) <= clip(out, 3, ray, true));
                    }
        }
    }
    require(fits > 500);
    printf("PASS: %u side checks, %u fits, %u conservative fallbacks\n", checks, fits, 30000 - fits);
}
