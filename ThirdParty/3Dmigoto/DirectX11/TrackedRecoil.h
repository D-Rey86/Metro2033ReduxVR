#pragma once
#include <cmath>
#include <cstring>

namespace TrackedRecoil {
enum class Pattern { Original, Bullet, Pellets };
inline Pattern Shot(unsigned type) {
    switch(type) {
    case 0xa454a0: case 0xa41b90: case 0xa4ff50: case 0xa5d970:
    case 0xa7a460: case 0xa64450: case 0xa81990: return Pattern::Bullet;
    case 0xa769f0: case 0xa72fe0: case 0xa7dd60: return Pattern::Pellets;
    default: return Pattern::Original;
    }
}

// Metro's interned track names have explicit lengths. Landing, step and
// idle tracks also use this matrix callback, sometimes with identical flags.
template<unsigned N>
inline bool Variant(const char* name,unsigned size,const char (&stem)[N]) {
    return size==N && name[N-1]>='0' && name[N-1]<='9' && !std::memcmp(name,stem,N-1);
}
inline bool FireTrack(const char* name,unsigned size) {
    // Helsing begins its attack before bolt release. Never steer that bolt
    // with its own anticipation animation. Flame spin is not a firing kick.
    return name && (Variant(name,size,"weapons\\ak_one_shoot_")
        || Variant(name,size,"weapons\\ak_short_burst_")
        || Variant(name,size,"weapons\\ak_long_burst_")
        || Variant(name,size,"weapons\\revolver_attack_")
        || Variant(name,size,"weapons\\duplet_attack_left_")
        || Variant(name,size,"weapons\\duplet_attack_right_")
        || Variant(name,size,"weapons\\uboynicheg_attack_")
        || Variant(name,size,"weapons\\z_dlc3_bigun_attack_")
        || Variant(name,size,"weapons\\hellbreath_attack_"));
}
inline float BracedPitch(float pitch,bool supported) {
    return supported ? pitch*.5f : pitch;
}
struct Sample {
    unsigned frame;
    float pitch;
    float Current(unsigned now) const {
        return now-frame<=1 && std::isfinite(pitch) ? pitch : 0.f;
    }
};

// Runtime grip space looks down -Z. Rotate local Y and Z about the
// calibrated palm before the support constraint, mirroring and collision.
inline void Raise(float pose[12],float pitch) {
    if(!pitch)return;
    const float c=std::cos(pitch),s=std::sin(pitch);
    for(unsigned i=0;i<12;i+=4) {
        const float y=pose[i+1],z=pose[i+2];
        pose[i+1]=c*y+s*z;
        pose[i+2]=c*z-s*y;
    }
}
}
