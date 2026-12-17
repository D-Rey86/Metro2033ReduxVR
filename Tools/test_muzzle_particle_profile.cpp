#include "../ThirdParty/3Dmigoto/DirectX11/MuzzleParticleProfile.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    using namespace MuzzleParticleProfile;
    float cb[28] = {};
    const auto profile = [&](uint64_t vs, uint64_t ps, bool local, Kind expected,
                             float x,float y,float columns,float cells,float mode,
                             float scale,float opacity,float stretch=0,float drift=0) {
        float params[12] = {x,y,columns,cells,mode,scale,opacity,stretch,0,drift,0,0};
        std::memcpy(cb+12,params,sizeof params);
        assert(Candidate(vs, ps));
        assert(Identify(vs,ps,cb,local)==expected);
        cb[23] = std::numeric_limits<float>::quiet_NaN();
        assert(Identify(vs,ps,cb,local)==None);
    };
    profile(flashVS,flashPS,false,Smoke,.5f,1.f/3,2,6,0,2,1);
    profile(softVS,heatPS,false,Smoke,.125f,.5f,8,16,0,1,0);
    profile(softVS,heatPS,true,None,.125f,.5f,8,16,0,1,0);
    profile(softVS,glowPS,true,Local,.125f,.5f,8,16,0,1,0);
    profile(softVS,glowPS,false,None,.125f,.5f,8,16,0,1,0);
    profile(softVS,softPS,false,Ejection,.25f,.25f,4,16,1,1,1,1,.01f);
    profile(softVS,softPS,true,Local,.25f,.25f,4,16,1,1,1,1,.02f);
    profile(softVS,softPS,false,None,.25f,.25f,4,16,1,1,1,1,.02f);
    profile(flashVS,flashPS,true,Local,.25f,.25f,4,16,0,3,1,0,.02f);
    profile(flashVS,flashPS,true,Local,.25f,.25f,4,16,0,3,1);
    profile(smokeVS,smokePS,false,Burst,.25f,.25f,4,8,0,1.5f,1);
    profile(smokeVS,smokePS,false,None,.25f,.25f,4,8,0,1.25f,1);
    profile(surfaceVS,surfacePS,false,Burst,.125f,.5f,8,16,0,1,0);
    assert(!Candidate(softVS,0) && !Candidate(surfaceVS,glowPS));
    assert(Identify(flashVS,flashPS,nullptr,false)==None);

    float native[12] = {0,0,1,-10, 0,1,0,2, -1,0,0,12};
    float points[32] = {11.3f,-2,10};
    auto bytes = reinterpret_cast<const unsigned char *>(points);
    assert(OwnsBatch(Smoke,native,bytes,1));
    assert(!OwnsBatch(Smoke,native,bytes,2));
    std::memcpy(points+16,points,3*sizeof(float));
    assert(OwnsBatch(Smoke,native,bytes,2));
    points[18] = std::numeric_limits<float>::infinity();
    assert(!OwnsBatch(Smoke,native,bytes,2));
    assert(!OwnsBatch(Smoke,native,nullptr,1));
    assert(!OwnsBatch(Burst,native,bytes,200));
    assert(!OwnsBatch(Local,native,bytes,1));
    native[3]=.14f;native[7]=-.08f;native[11]=1.05f;
    assert(OwnsBatch(Local,native,nullptr,4));
    // Stock Bastard captures. The cooling sheet and the separate
    // side puff use exactly the same shader, atlas and opacity settings.
    points[3]=.02002f; points[7]=.01401f;
    points[19]=.11103f; points[23]=.06783f;
    assert(CoolingLayer(flashVS,flashPS,bytes,2));
    assert(CoolingLayer(softVS,heatPS,bytes,2));
    assert(!CoolingLayer(softVS,glowPS,bytes,2));
    points[19]=.02004f; points[23]=.02002f;
    assert(!CoolingLayer(flashVS,flashPS,bytes,2));
    points[19]=.11503f; points[23]=.08533f;
    assert(!CoolingLayer(flashVS,flashPS,bytes,2));
    points[7]=std::numeric_limits<float>::quiet_NaN();
    assert(!CoolingLayer(flashVS,flashPS,bytes,1));
    const float front[3]={.63f,-.14f,.91f};
    float shift[3];
    CoolingTranslation(native,front,shift);
    assert(std::fabs(.14f+.22328869f+shift[0]-front[0]) < 1.e-6f);
    assert(std::fabs(-.08f+.03261440f+shift[1]-front[1]) < 1.e-6f);
    assert(std::fabs(1.05f-.03200441f+shift[2]-front[2]) < 1.e-6f);
    PuffHistory history;
    assert(!history.Accept(1,true,false));
    assert(history.Accept(11,true,true));
    assert(history.Accept(11,true,false));
    assert(!history.Accept(12,false,false));
    for(unsigned i=12;i<200;++i) assert(history.Accept(i,true,false));
    assert(!history.Accept(201,true,false));
    assert(history.Accept(201,false,true));
    assert(!history.Accept(1,false,false));
    std::puts("PASS particle profiles, mixed batches, non-finite inputs and puff lifetime");
}
