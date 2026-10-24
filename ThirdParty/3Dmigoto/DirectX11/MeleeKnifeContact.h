#pragma once
#include <cmath>
#include <cstdint>
namespace MeleeKnife {
constexpr unsigned Samples=5;
struct Point {float v[3]={};};
inline float Length(const Point& p){return std::sqrt(p.v[0]*p.v[0]+p.v[1]*p.v[1]+p.v[2]*p.v[2]);}
inline Point Difference(const Point& a,const Point& b){Point p;for(unsigned r=0;r<3;++r)p.v[r]=a.v[r]-b.v[r];return p;}
inline float Dot(const Point& a,const Point& b){return a.v[0]*b.v[0]+a.v[1]*b.v[1]+a.v[2]*b.v[2];}
struct Attack {std::uint64_t swing=0;Point direction;bool eligible=false;};
// A centimetre of net physical arm travel qualifies at any speed. Common
// hand/head translation does not qualify. A return stroke gets its own identity
// so contact clearance cannot mistake withdrawal for another stab.
class Gesture {
    Point origin_,relativeOrigin_,peak_,relativePeak_,direction_;
    float progress_=0,relativeProgress_=0;
    std::uint64_t serial_=0,time_=0;unsigned frame_=~0u;bool valid_=false,active_=false;
public:
    void Reset(){valid_=active_=false;progress_=relativeProgress_=0;}
    Attack Update(Point hand,Point relative,std::uint64_t time,unsigned frame){
        Attack out;out.swing=serial_;out.direction=direction_;
        for(float v:hand.v)if(!std::isfinite(v)){Reset();return {};}
        for(float v:relative.v)if(!std::isfinite(v)){Reset();return {};}
        if(valid_&&frame==frame_)return out;
        if(!valid_||time<=time_||time-time_>50||frame-frame_>3){
            Reset();valid_=true;origin_=peak_=hand;relativeOrigin_=relativePeak_=relative;time_=time;frame_=frame;return out;
        }
        time_=time;frame_=frame;
        auto delta=Difference(hand,origin_),relativeDelta=Difference(relative,relativeOrigin_);
        if(active_){
            const auto turn=Difference(hand,peak_),relativeTurn=Difference(relative,relativePeak_);
            if(Dot(turn,direction_)<=0&&Length(turn)>=.01f&&Length(relativeTurn)>=.01f){
                origin_=peak_;relativeOrigin_=relativePeak_;delta=turn;relativeDelta=relativeTurn;active_=false;
            }
        }
        if(!active_){
            const float length=Length(delta);
            if(length<.01f||Length(relativeDelta)<.01f)return out;
            for(unsigned r=0;r<3;++r)direction_.v[r]=delta.v[r]/length;
            active_=true;++serial_;progress_=relativeProgress_=-1;
        }
        const float absolute=Dot(delta,direction_),local=Dot(relativeDelta,direction_);
        out={serial_,direction_,absolute>progress_+1.e-6f&&local>relativeProgress_+1.e-6f};
        if(out.eligible){progress_=absolute;relativeProgress_=local;peak_=hand;relativePeak_=relative;}
        return out;
    }
};
struct Sample {Point blade[Samples];std::uint64_t time=0;unsigned frame=~0u;};
struct Ray {Point origin,direction;float length=0;};
struct ContactRays {Ray rays[Samples+1];unsigned count=0;};
inline bool Segment(Point a,Point b,Ray& out){
    const Point delta=Difference(b,a);const float length=Length(delta);
    if(!std::isfinite(length)||length<.0001f||length>1.5f)return false;
    out.origin=a;out.length=length;for(unsigned r=0;r<3;++r)out.direction.v[r]=delta.v[r]/length;return true;
}
// Query the current full blade even when it is stationary. Travel rays cover
// movement between completed visible poses; speed never enables an attack.
class Contact {
    Sample previous_;bool valid_=false;
public:
    void Reset(){valid_=false;}
    bool Update(const Sample& s,ContactRays& out){
        out={};for(const auto& p:s.blade)for(float v:p.v)if(!std::isfinite(v)){Reset();return false;}
        if(valid_&&s.frame==previous_.frame)return false;
        Ray ray;if(!Segment(s.blade[0],s.blade[Samples-1],ray)){Reset();return false;}
        out.rays[out.count++]=ray;
        if(valid_&&s.time>previous_.time&&s.time-previous_.time<=50&&s.frame-previous_.frame<=3)
            for(unsigned i=0;i<Samples;++i)if(Segment(previous_.blade[i],s.blade[i],ray))out.rays[out.count++]=ray;
        previous_=s;valid_=true;return true;
    }
};
// A missing impact callback is not evidence of separation: native rays finish
// asynchronously. Rearm only after two complete blade/motion query sets miss
// the target. One intermittent miss cannot turn an embedded stab into repeats.
class Contacts {
    struct Entry {std::uintptr_t target=0;std::uint64_t touched=0,rearmed=0,hitSwing=0,clearSwing=0;Point direction;unsigned clear=0;};
    struct Batch {std::uint64_t serial=0;unsigned expected=0,completed=0;bool valid=false;Attack attack;};
    Entry entries_[32]={};Batch batches_[32]={};std::uint64_t finalized_=0;
public:
    void Reset(){for(auto& e:entries_)e={};for(auto& b:batches_)b={};finalized_=0;}
    void Begin(std::uint64_t serial,unsigned rays,Attack attack){
        if(!serial||!rays||rays>Samples+1)return;
        batches_[serial%32]={serial,(1u<<rays)-1,0,true,attack};
    }
    void Cancel(std::uint64_t serial){auto& b=batches_[serial%32];if(b.serial==serial)b.valid=false;}
    bool Touch(std::uintptr_t target,std::uint64_t serial){
        if(!target||!serial)return false;
        const auto& batch=batches_[serial%32];
        if(batch.serial!=serial||!batch.valid)return false;
        const auto& attack=batch.attack;
        Entry* slot=nullptr;
        for(auto& e:entries_){
            if(e.target==target){
                if(serial<=e.touched||serial<=e.rearmed)return false;
                const bool allowed=attack.eligible&&attack.swing&&(!e.hitSwing
                    ||(e.clear>=2&&attack.swing>e.hitSwing&&attack.swing>e.clearSwing
                        &&(e.clearSwing>e.hitSwing||Dot(attack.direction,e.direction)>=0)));
                e.touched=serial;e.clear=0;
                if(allowed){e.hitSwing=attack.swing;e.direction=attack.direction;}
                return allowed;
            }
            if(!e.target){slot=&e;continue;}
            if(e.clear>=2&&(!slot||(slot->target&&e.touched<slot->touched)))slot=&e;
        }
        // Never evict a still-embedded target to admit another contact.
        if(!slot|| (slot->target&&slot->clear<2))return false;
        *slot={};slot->target=target;slot->touched=serial;
        if(!attack.eligible||!attack.swing)return false;
        slot->hitSwing=attack.swing;slot->direction=attack.direction;return true;
    }
    void Complete(std::uint64_t serial,unsigned ray){
        if(ray>Samples)return;auto& b=batches_[serial%32];
        if(!b.valid||b.serial!=serial||!(b.expected&(1u<<ray)))return;
        b.completed|=1u<<ray;if(b.completed!=b.expected||serial<=finalized_)return;
        // A missing/incomplete query set breaks clear-contact continuity.
        const bool consecutive=serial==finalized_+1;
        for(auto& e:entries_)if(e.target){
            if(e.touched>=serial)e.clear=0;
            else {e.clear=consecutive?e.clear+unsigned(e.clear<2):1;if(e.clear>=2){e.rearmed=serial;e.clearSwing=b.attack.swing;}}
        }
        finalized_=serial;
    }
};
}
