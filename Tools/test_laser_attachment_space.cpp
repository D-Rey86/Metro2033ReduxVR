#include "../ThirdParty/3Dmigoto/DirectX11/LaserAttachmentSpace.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

static unsigned checks;
static void Check(bool condition) {
    ++checks;
    if (!condition) { std::fprintf(stderr, "FAIL %u\n", checks); std::exit(1); }
}
static void Same(const float *a, const float *b) {
    for (unsigned i=0; i<12; ++i) Check(std::fabs(a[i]-b[i]) < 0.00001f);
}
int main() {
    const float native[12] = {1,0,0,.15f, 0,1,0,-.18f, 0,0,1,.93f};
    const float weapon[12] = {.8f,0,.6f,.1f, 0,1,0,-.3f, -.6f,0,.8f,-.2f};
    for (unsigned pose=0; pose<20; ++pose) {
        const float a = float(pose)*.05f;
        for (unsigned eye=0; eye<2; ++eye) {
            const float c[12] = {std::cos(a),-std::sin(a),0,eye ? .032f : -.032f,
                std::sin(a),std::cos(a),0,-float(pose)*.04f,
                0,0,1,float(pose)*.01f};
            float raw[12], gun[12], expected[12], result[12];
            LaserAttachmentSpace::Multiply(c,native,raw);
            LaserAttachmentSpace::Multiply(weapon,native,gun);
            LaserAttachmentSpace::Multiply(c,gun,expected);
            Check(LaserAttachmentSpace::Rebuild(c,weapon,raw,result));
            Same(result,expected); // matches actual gun chain for each eye
        }
    }
    const float identity[12] = {1,0,0,0, 0,1,0,0, 0,0,1,0};
    float expected[12], result[12];
    LaserAttachmentSpace::Multiply(weapon,native,expected);
    Check(LaserAttachmentSpace::Rebuild(identity,weapon,native,result));
    Same(result,expected); // no correction is an exact unchanged path
    float invalid[12] = {};
    Check(!LaserAttachmentSpace::Rebuild(invalid,weapon,native,result));
    Same(result,expected); // failure never partially mutates output
    invalid[0] = std::numeric_limits<float>::quiet_NaN();
    Check(!LaserAttachmentSpace::Rebuild(invalid,weapon,native,result));
    Same(result,expected);
    std::printf("PASS: %u laser attachment coordinate-space checks\n",checks);
}
