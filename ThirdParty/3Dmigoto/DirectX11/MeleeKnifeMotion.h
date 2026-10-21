#pragma once
#include <cmath>
#include <cstdint>
namespace MeleeKnife {
constexpr unsigned Samples=5;
struct Point {float v[3]={};};
inline float Length(const Point& p){return std::sqrt(p.v[0]*p.v[0]+p.v[1]*p.v[1]+p.v[2]*p.v[2]);}
inline Point Difference(const Point& a,const Point& b){Point p;for(unsigned r=0;r<3;++r)p.v[r]=a.v[r]-b.v[r];return p;}
struct Sample {Point blade[Samples],head;std::uint64_t time=0;unsigned frame=~0u;};
struct Sweep {Point delta[Samples];std::uint64_t stroke=0;};
// Physical tracking metres only. Game movement never enters this estimator.
// Both absolute and head-relative movement must qualify: moving only the head,
// walking with a stationary hand, menus and recenter cannot create a stroke.
class Motion {
    Sample previous_,onset_;
    bool valid_=false,active_=false,starting_=false;
    std::uint64_t serial_=0,started_=0,slowSince_=0;
    float onsetDistance_=0;
public:
    void Reset(){valid_=active_=starting_=false;onsetDistance_=0;slowSince_=0;}
    std::uint64_t Stroke()const{return active_?serial_:0;}
    bool Update(const Sample& s,Sweep& out){
        out={};
        for(const auto& p:s.blade)for(float v:p.v)if(!std::isfinite(v)){Reset();return false;}
        for(float v:s.head.v)if(!std::isfinite(v)){Reset();return false;}
        if(valid_&&s.frame==previous_.frame)return false;
        if(!valid_||s.time<=previous_.time||s.time-previous_.time>50||s.frame-previous_.frame>3){
            Reset();previous_=s;valid_=true;return false;
        }
        const float dt=float(s.time-previous_.time)*.001f;
        const auto head=Difference(s.head,previous_.head);
        float absolute=0,relative=0;
        for(unsigned i=0;i<Samples;++i){const auto d=Difference(s.blade[i],previous_.blade[i]);
            absolute=std::fmax(absolute,Length(d));relative=std::fmax(relative,Length(Difference(d,head)));}
        const float movement=std::fmin(absolute,relative),speed=movement/dt;
        if(absolute/dt>12.f||relative/dt>12.f){Reset();previous_=s;valid_=true;return false;}
        if(speed<.25f){if(!slowSince_)slowSince_=s.time;
            if(s.time-slowSince_>=120){active_=false;starting_=false;onsetDistance_=0;}}
        else slowSince_=0;
        if(active_&&s.time-started_>650){active_=false;starting_=false;onsetDistance_=-1;}
        bool emit=false;const Sample* from=&previous_;
        if(active_)emit=speed>=.35f;
        else if(onsetDistance_>=0&&speed>=.75f){
            if(!starting_){onset_=previous_;onsetDistance_=0;starting_=true;}
            onsetDistance_+=movement;
            if(onsetDistance_>=.025f){active_=true;starting_=false;started_=s.time;++serial_;from=&onset_;emit=true;}
        }else if(onsetDistance_>=0){starting_=false;onsetDistance_=0;}
        if(emit){out.stroke=serial_;for(unsigned i=0;i<Samples;++i)out.delta[i]=Difference(s.blade[i],from->blade[i]);}
        previous_=s;return emit;
    }
};
}
