#pragma once
#include <cmath>
// Original procedural art: no borrowed texture, particle asset or game timer.
// Local coordinates use the same 3/8192 native mesh scale as the held casing.
namespace ThrowableFuseCue {
struct Sprite {float point[3],radius,intensity,tail[3];};
constexpr unsigned Capacity=27;
inline unsigned Build(unsigned item,bool prepared,double seconds,Sprite (&out)[Capacity]){
    if(!prepared||item<1||item>3||!std::isfinite(seconds)||seconds<0)return 0;
    // Centres of the distal fuse-end vertices in the installed native meshes.
    // Regular: six vertices at Z651; sticky/incendiary: four at Z655/Z656.
    static const float tips[3][3]={{10.f/3.f,-50.f/3.f,651},{180.5f,-14,655},{3,-14,656}};
    constexpr float unit=3.f/8192.f;
    float tip[3];for(unsigned r=0;r<3;++r)tip[r]=tips[item-1][r]*unit;
    const float t=float(std::fmod(seconds,4096.));
    const float flicker=.9f+.17f*std::sin(t*37.f)+.13f*std::sin(t*53.f);
    out[0]={{tip[0],tip[1],tip[2]},.009f,.7f*flicker,{tip[0],tip[1],tip[2]}};
    out[1]={{tip[0],tip[1],tip[2]},.0032f,2.f*flicker,{tip[0],tip[1],tip[2]}};
    // The reference is a dense yellow ignition core with irregular streaks,
    // rather than isolated dots. Bounded analytic trajectories are evaluated
    // once for both eyes. Lifetime/style choices are artwork, not fuse timing.
    for(unsigned i=2;i<Capacity;++i){
        const double phase=seconds*(3.1+double(i%5)*.19)+double(i)*.61803398875;
        const float life=float(phase-std::floor(phase));
        const unsigned cycle=unsigned(std::fmod(std::floor(phase),65536.));
        unsigned seed=(i*747796405u+cycle*2891336453u)^0x9e3779b9u;
        auto random=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return float(seed&65535u)/65535.f;};
        const float angle=random()*6.283185307f;
        const float axial=random()*1.65f-.45f;
        const float speed=.12f+random()*.12f;
        const float velocity[3]={std::cos(angle)*speed,std::sin(angle)*speed,axial*speed};
        const float age=life*.30f;
        const float tailAge=age*(.45f+.25f*random());
        auto position=[&](float a,float out[3]){for(unsigned r=0;r<3;++r)out[r]=tip[r]+velocity[r]*a;
            out[2]-=.035f*a*a;};
        auto& spark=out[i];position(age,spark.point);position(tailAge,spark.tail);
        spark.radius=.00045f+random()*.0004f;
        const float fade=1.f-life;
        spark.intensity=(1.1f+random()*1.2f)*std::sqrt(fade);
    }
    return Capacity;
}
}
