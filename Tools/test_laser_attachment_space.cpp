#include "../ThirdParty/3Dmigoto/DirectX11/LaserAttachmentSpace.h"
#include "../ThirdParty/3Dmigoto/DirectX11/TrackedLaserOrigin.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>

static unsigned checks;
static void Check(bool condition) {
    ++checks;
    if (!condition) { std::fprintf(stderr, "FAIL %u\n", checks); std::exit(1); }
}
static void Same(const float *a, const float *b) {
    for (unsigned i=0; i<12; ++i) Check(std::fabs(a[i]-b[i]) < 0.00001f);
}
static void CheckTrackedOrigin() {
    TrackedLaserOrigin::Sample sample;
    Check(!sample.Current(0,0));
    sample.generation=17;
    sample.frame=309;
    Check(sample.Current(309,17) && sample.Current(310,17));
    Check(!sample.Current(308,17) && !sample.Current(311,17) && !sample.Current(310,18));
    const float axis[]={.6f,0,.8f};
    const float emitter[]={.04f,.07f,.31f};
    for (float side : {-1.f,1.f}) for (float scale : {.8f,1.f,1.4f}) {
        const float oldPose[]={side*scale,0,0,side*.16f, 0,scale,0,-.4f, 0,0,scale,.39f};
        std::memcpy(sample.mount,oldPose,sizeof(oldPose));
        TrackedLaserOrigin::Point(oldPose,emitter,sample.head);
        for (float height : {-.40f,.18f}) for (float offset : {-.032f,.032f}) {
            const float current[]={side*scale,0,0,side*.12f, 0,scale,0,height, 0,0,scale,.48f};
            const float eye[]={offset,0,0};
            const float view[]={.8f,0,-.6f,-offset, 0,1,0,-1.5f, .6f,0,.8f,0};
            float origin[]={0,1.5f,0,42};
            Check(TrackedLaserOrigin::Align(sample,current,view,eye,axis,origin));
            float p[3];
            TrackedLaserOrigin::Point(view,origin,p);
            Check(std::fabs(p[0]+offset-side*(.12f+.04f*scale))<1.e-5f);
            Check(std::fabs(p[1]-height-.07f*scale)<1.e-5f);
            Check(std::fabs(p[2])<1.e-5f && origin[3]==42);
        }
    }
    // The Helsing starts at a tracked point, already pushed back by contact.
    // Changing its lateral offset must preserve that depth, including on the
    // second (physics) evaluation and for mirrored controller poses.
    const float identity[]={1,0,0,0, 0,1,0,0, 0,0,1,0};
    const float zeroEye[3]={};
    const float tilted[]={0,.6f,.8f};
    for (float side : {-1.f,1.f}) {
        const float mount[]={side,0,0,side*.2f, 0,.8f,.6f,-.3f, 0,-.6f,.8f,.5f};
        std::memcpy(sample.mount,mount,sizeof(mount));
        TrackedLaserOrigin::Point(mount,emitter,sample.head);
        for (float contact : {0.f,.23f}) {
            float current[12];
            std::memcpy(current,mount,sizeof(current));
            current[7]-=contact*tilted[1];
            current[11]-=contact*tilted[2];
            float bolt[]={current[3],current[7],current[11],7};
            for (int pass=0;pass<2;++pass) {
                Check(TrackedLaserOrigin::Align(sample,current,identity,zeroEye,tilted,bolt));
                Check(std::fabs(bolt[0]-current[3]-side*emitter[0])<1.e-5f);
                Check(std::fabs(bolt[1]-current[7]-.8f*emitter[1])<1.e-5f);
                Check(std::fabs(bolt[2]-current[11]+.6f*emitter[1])<1.e-5f);
                Check(bolt[3]==7);
            }
        }
    }
    float zero[12]={}, origin[]={1,2,3,4};
    Check(!TrackedLaserOrigin::Align(sample,sample.mount,zero,zero,axis,origin));
    Check(!TrackedLaserOrigin::Align(sample,sample.mount,sample.mount,zero,zero,origin));
    sample.head[0]=std::numeric_limits<float>::quiet_NaN();
    Check(!TrackedLaserOrigin::Align(sample,sample.mount,sample.mount,zero,axis,origin));
    Check(origin[0]==1 && origin[1]==2 && origin[2]==3 && origin[3]==4);
}
int main() {
    CheckTrackedOrigin();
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
