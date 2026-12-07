#pragma once
#include "WorldContact.h"

namespace WorldPickupAim {
using namespace WorldContact;

constexpr float Range = 2.f;
constexpr float GazeScoreLimit = .65f;

inline Vec Forward(const float worldFromHead[9], const float headFromAim[12]) {
    // Runtime aim points down -Z. The native head chart reflects Z.
    const Vec head = {-headFromAim[2], -headFromAim[6], headFromAim[10]};
    return {
        worldFromHead[0]*head.x+worldFromHead[1]*head.y+worldFromHead[2]*head.z,
        worldFromHead[3]*head.x+worldFromHead[4]*head.y+worldFromHead[5]*head.z,
        worldFromHead[6]*head.x+worldFromHead[7]*head.y+worldFromHead[8]*head.z
    };
}

inline float Score(Vec offset, Vec direction, float scale) {
    const float depth = Dot(offset,direction)/scale;
    if(depth<=0.f||depth>Range)return FLT_MAX;
    const Vec lateral = Sub(Mul(offset,1.f/scale),Mul(direction,depth));
    const float radius = .07f+.15f*depth;
    const float miss = Dot(lateral,lateral)/(radius*radius);
    if(miss>1.f)return FLT_MAX;
    // Prefer the better-aligned item, then the nearer of two similar hits.
    return miss+.08f*depth;
}

inline bool AtTorso(Vec position,float forward=.38f) {
    return std::fabs(position.x)<=.38f&&position.y>=-.78f&&position.y<=-.15f
        &&position.z>=-.06f&&position.z<=forward;
}
}
