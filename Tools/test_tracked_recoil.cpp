#include <initializer_list>
#include "../ThirdParty/3Dmigoto/DirectX11/TrackedRecoil.h"
#include <cassert>
#include <limits>
#include <cstdio>

int main() {
    using namespace TrackedRecoil;
    for (unsigned t : {0xa454a0,0xa41b90,0xa4ff50,0xa5d970,0xa7a460,0xa64450,0xa81990})
        assert(Shot(t)==Pattern::Bullet);
    for (unsigned t : {0xa769f0,0xa72fe0,0xa7dd60})assert(Shot(t)==Pattern::Pellets);
    for (unsigned t : {0,0xa67ec0,0xa6f4b0})assert(Shot(t)==Pattern::Original);
    for(auto n:{"weapons\\ak_one_shoot_0","weapons\\ak_long_burst_0","weapons\\ak_short_burst_3","weapons\\revolver_attack_2",
        "weapons\\uboynicheg_attack_0","weapons\\duplet_attack_left_0","weapons\\duplet_attack_right_0",
        "weapons\\z_dlc3_bigun_attack_3","weapons\\hellbreath_attack_0"}) {
        const unsigned len=unsigned(std::strlen(n));
        assert(FireTrack(n,len)&&!FireTrack(n,len-1)&&!FireTrack(n,len+1));
    }
    for(auto n:{"weapons\\hellbreath_aim_idle_0","weapons\\helsing_attack_1","weapons\\flamethrower_spin_0",
        "weapons\\ak_one_shoot_x","step",""})assert(!FireTrack(n,unsigned(std::strlen(n))));
    const Sample s{~0u,.1f},invalid{3,std::numeric_limits<float>::quiet_NaN()};
    assert(s.Current(~0u)==.1f&&s.Current(0)==.1f&&!s.Current(1)&&!invalid.Current(3));
    for(int i=-100;i<=100;++i) {
        float p[]={1,0,0,.22f,0,1,0,-.25f,0,0,1,-.31f};
        const float a=i*.002f;
        assert(BracedPitch(a,true)==a*.5f&&BracedPitch(a,false)==a);
        Raise(p,a);
        assert(std::fabs(std::atan2(-p[6],p[10])-a)<1e-6f);
        assert(p[3]==.22f&&p[7]==-.25f&&p[11]==-.31f);
        Raise(p,-a);
        assert(std::fabs(p[5]-1)<1e-6f&&std::fabs(p[10]-1)<1e-6f);
    }
    std::puts("PASS recoil tracks, projectile profiles, expiry, local pitch and palm pivot");
}
