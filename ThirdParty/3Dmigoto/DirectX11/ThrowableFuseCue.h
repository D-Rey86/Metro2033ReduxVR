#pragma once
#include <cmath>
// Original procedural art: no borrowed texture, particle asset or game timer.
// Local coordinates use the same 3/8192 native mesh scale as the held casing.
namespace ThrowableFuseCue {
struct Sprite {float point[3],radius,intensity;};
constexpr unsigned Capacity=6;
inline unsigned Build(unsigned item,bool prepared,double seconds,Sprite (&out)[Capacity]){
    if(!prepared||item<1||item>3||!std::isfinite(seconds)||seconds<0)return 0;
    // Centres of the distal fuse-end vertices in the installed native meshes.
    // Regular: six vertices at Z651; sticky/incendiary: four at Z655/Z656.
    static const float tips[3][3]={{10.f/3.f,-50.f/3.f,651},{180.5f,-14,655},{3,-14,656}};
    constexpr float unit=3.f/8192.f;
    float tip[3];for(unsigned r=0;r<3;++r)tip[r]=tips[item-1][r]*unit;
    const float t=float(std::fmod(seconds,60.));
    const float flicker=.83f+.10f*std::sin(t*37.f)+.07f*std::sin(t*53.f);
    out[0]={{tip[0],tip[1],tip[2]},.005f,flicker};
    // Five short-lived sparks; bounded analytic motion, shared by both eyes.
    // They travel along the fuse's local +Z and sideways, without simulation,
    // device queries, scene collisions, random allocations or frame-rate ties.
    for(unsigned i=1;i<Capacity;++i){
        const float life=std::fmod(t*2.4f+float(i)*.193f,1.f);
        const float angle=float(i)*2.399963f;
        const float spread=.008f*life;
        out[i]={{tip[0]+std::cos(angle)*spread,tip[1]+std::sin(angle)*spread,
            tip[2]+.024f*life},.0011f*(1.f-.4f*life),.85f*(1.f-life)*(1.f-life)};
    }
    return Capacity;
}
}
