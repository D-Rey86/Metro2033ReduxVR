#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>

// Metro reuses a shader across unrelated emitters. Match the immutable atlas
// and effect parameters in cb_particles, then verify ownership separately.
namespace MuzzleParticleProfile {
enum Kind { None, Local, Burst, Ejection, Smoke };

constexpr uint64_t softVS = 0xE1FDE311D1E35018ull;
constexpr uint64_t softPS = 0x252FCE3C8790BFBCull;
constexpr uint64_t glowPS = 0xFB0FCA1B2C641F6Eull;
constexpr uint64_t heatPS = 0xC7170B0AB238E3ECull;
constexpr uint64_t flashVS = 0x1443E4A0E9F03AD4ull;
constexpr uint64_t flashPS = 0xFBB33C62C13B8556ull;
constexpr uint64_t smokeVS = 0xC2C5A41658A61FBAull;
constexpr uint64_t smokePS = 0xCC6B75435B2C136Eull;
constexpr uint64_t surfaceVS = 0x2403427473C35A13ull;
constexpr uint64_t surfacePS = 0x37A83048AA387121ull;

inline bool Candidate(uint64_t vs, uint64_t ps) {
    return (vs == softVS && (ps == glowPS || ps == softPS || ps == heatPS))
        || (vs == flashVS && ps == flashPS) || (vs == smokeVS && ps == smokePS)
        || (vs == surfaceVS && (ps == surfacePS || ps == 0x74E951E588F5E7C3ull));
}
inline Kind Identify(uint64_t vs, uint64_t ps, const float *cb, bool local) {
    if (!cb) return None;
    const auto match = [cb](float x, float y, float columns, float cells, float mode,
        float scale, float opacity, float stretch=0, float drift=0) {
        const float expected[] = {x,y,columns,cells, mode,scale,opacity,stretch, 0,drift,0,0};
        for (unsigned i=0; i<12; ++i)
            if (!(std::fabs(cb[12+i]-expected[i]) < .0001f)) return false;
        return true;
    };
    if (!local) {
        // The cooling plume is two world-space batches. Their lifetimes are
        // independent of the trigger and the short-lived flash.
        if ((vs == flashVS && ps == flashPS && match(.5f,1.f/3,2,6,0,2,1)) ||
            (vs == softVS && ps == heatPS && match(.125f,.5f,8,16,0,1,0))) return Smoke;
        if (vs == softVS && ((ps == softPS && match(.25f,.25f,4,16,1,1,1,1,.01f)) ||
            (ps == glowPS && match(.25f,.125f,4,32,0,1,1)))) return Ejection;
        if ((vs == softVS && ps == glowPS && match(.125f,.5f,8,16,0,.8f,0))
            || (vs == surfaceVS && ps == surfacePS && match(.125f,.5f,8,16,0,1,0)) ||
            (vs == smokeVS && ps == smokePS && (match(.5f,1.f/3,2,6,0,1.5f,1)
            || match(.25f,.25f,4,8,0,1.5f,1)))) return Burst;
        return None;
    }
    if (vs == softVS && ps == glowPS &&
        (match(.125f,.5f,8,16,0,.8f,0) || match(.125f,.5f,8,16,0,1,0)
        || match(.25f,.25f,4,16,0,1,0) || match(.25f,.25f,4,16,0,2,1)
        || match(.25f,.25f,4,12,0,1,1) || match(.25f,.25f,4,16,0,1,1))) return Local;
    if (vs == softVS && ps == softPS &&
        (match(.25f,.25f,4,16,1,1,1,1,.02f) || match(.25f,.25f,4,16,1,1,1,1,.005f)
        || match(.25f,.25f,4,16,1,1,1,1,.01f) || match(.25f,.25f,4,16,1,2,1)
        || match(.125f,.25f,8,32,1,3,1) || match(.25f,.25f,4,12,0,1,1)
        || match(.25f,.25f,4,8,1,1,1,1,.02f))) return Local;
    if (vs == flashVS && ps == flashPS &&
        (match(.25f,.25f,4,16,0,1,1) || match(.25f,.25f,4,16,0,3,1)
        || match(.25f,.25f,4,16,0,3,1,0,.02f))) return Local;
    if (vs == smokeVS && ps == smokePS &&
        (match(.25f,.25f,4,16,0,1.5f,1) || match(.125f,.5f,8,16,0,3,0))) return Local;
    if (vs == surfaceVS && ps == 0x74E951E588F5E7C3ull && match(.125f,.5f,8,16,0,1,0)) return Local;
    return None;
}

// Local coordinates are tested at the emitter. World-space batches must be
// checked at every centre, as the engine also batches remote particles.
inline bool InViewmodel(Kind kind, float x, float y, float z) {
    switch (kind) {
    case Local: return std::fabs(x)<.5f && std::fabs(y)<.6f && z>.3f && z<2.5f;
    case Smoke: return std::fabs(x)<.5f && std::fabs(y)<.6f && z>.1f && z<1.5f;
    case Ejection: return std::fabs(x)<1.6f && std::fabs(y)<.8f && z>0 && z<1.5f;
    case Burst: return std::fabs(x)<.6f && std::fabs(y)<.6f && z>.3f && z<3.25f;
    default: return false;
    }
}

// Require every centre in a world-space draw to belong to the same region.
// A local emitter owns its own transform, even as individual sparks disperse.
inline bool OwnsBatch(Kind kind, const float *wv, const unsigned char *stream, unsigned count) {
    if (!wv || !count || count > 32 || kind == None) return false;
    if (kind == Local) return InViewmodel(kind, wv[3], wv[7], wv[11]);
    if (!stream) return false;
    for (unsigned i=0; i<count; ++i) {
        float p[3];
        std::memcpy(p, stream+i*64, sizeof p);
        if (!InViewmodel(kind,
            wv[0]*p[0]+wv[1]*p[1]+wv[2]*p[2]+wv[3],
            wv[4]*p[0]+wv[5]*p[1]+wv[6]*p[2]+wv[7],
            wv[8]*p[0]+wv[9]*p[1]+wv[10]*p[2]+wv[11]))
            return false;
    }
    return true;
}

// The Bastard's cooling plume and its short side puff share the lit atlas.
// Metro stores the two animated sprite dimensions in the w lanes of each
// instance. The plume has 16 aspect samples (0.61 to 0.70). Side puffs
// have four different samples (0.71 to 1.00). Never shift a mixed batch.
inline bool CoolingLayer(uint64_t vs, uint64_t ps, const unsigned char *stream, unsigned count) {
    if (!stream || !count || count > 32) return false;
    if (vs == softVS && ps == heatPS) return true;
    if (vs != flashVS || ps != flashPS) return false;
    for (unsigned i=0; i<count; ++i) {
        float x,y;
        std::memcpy(&x, stream+i*64+12, sizeof x);
        std::memcpy(&y, stream+i*64+28, sizeof y);
        if (!(x > 0 && x < .112f && y >= .60f*x && y <= .701f*x)) return false;
    }
    return true;
}

// Centroid of 252 distinct first-size particles in the 42-bone HUD
// model's bind space. The target is the live, animated front mesh anchor.
// Translate the batch as a unit so Metro retains the original drift.
inline void CoolingTranslation(const float root[12], const float front[3], float delta[3]) {
    constexpr float source[] = {.03200441f, .03261440f, .22328869f};
    for (unsigned i=0; i<3; ++i) {
        const float *row = root+4*i;
        delta[i] = front[i] - (row[0]*source[0] + row[1]*source[1] + row[2]*source[2] + row[3]);
    }
}

// Short puffs may fade over more than 30 frames at high refresh rates.
// Continue only a previously accepted, uninterrupted atlas in this context.
struct PuffHistory {
    unsigned last[2] = {};
    bool active[2] = {};
    bool Accept(unsigned frame, bool eightCells, bool triggered) {
        const unsigned i = eightCells ? 1 : 0;
        if (!triggered && (!active[i] || frame-last[i] > 1u)) return false;
        active[i] = true;
        last[i] = frame;
        return true;
    }
};
}
