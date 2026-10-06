#pragma once
#include <cmath>
#include <cstdint>

// Positive evidence from the player's actual native laser attachment. Metro's
// render submission can use a pose from either of the preceding two frames.
// This is an exact pose comparison, not a distance/reach ownership heuristic.
namespace PlayerLaserOwner {
class History {
    struct Pose { float world[16]={}; uint32_t frame=0; bool valid=false; } poses[3];
    uintptr_t player=0;
public:
    void Observe(uint32_t frame,uintptr_t identity,const float* world) {
        if(identity!=player){for(auto& p:poses)p.valid=false;player=identity;}
        for(auto& p:poses)
            if(p.valid&&(frame<p.frame||frame-p.frame>2))p.valid=false;
        if(!identity||!world)return;
        for(unsigned i=0;i<16;++i)if(!std::isfinite(world[i]))return;
        Pose& p=poses[frame%3];p.frame=frame;p.valid=true;
        for(unsigned i=0;i<16;++i)p.world[i]=world[i];
    }
    bool Matches(uint32_t frame,const float beam[12]) const {
        for(unsigned i=0;i<12;++i)if(!std::isfinite(beam[i]))return false;
        for(const auto& p:poses){
            if(!p.valid||frame<p.frame||frame-p.frame>2)continue;
            bool same=true;
            for(unsigned r=0;r<3;++r)
                if(std::fabs(beam[r*4+3]-p.world[12+r])>1.0e-5f)same=false;
            for(unsigned axis=0;same&&axis<3;++axis){
                float length=0;
                for(unsigned r=0;r<3;++r)length+=beam[r*4+axis]*beam[r*4+axis];
                if(!std::isfinite(length)||length<1.0e-12f){same=false;break;}
                length=std::sqrt(length);
                for(unsigned r=0;r<3;++r)
                    if(std::fabs(beam[r*4+axis]/length-p.world[axis*4+r])>1.0e-5f)same=false;
            }
            if(same)return true;
        }
        return false;
    }
};
}
