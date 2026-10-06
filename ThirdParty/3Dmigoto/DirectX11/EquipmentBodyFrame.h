#pragma once
#include <cmath>

// Pure tracking-space policy. No camera/game-body writes, device queries,
// allocation, clocks or diagnostics. The adapter must publish one frame to all
// equipment consumers. This is an inferred torso, not measured body tracking.
namespace EquipmentBody {
constexpr float Pi = 3.14159265358979323846f;
struct Point { float x=0, y=0, z=0; };
inline bool Finite(Point p) {
    return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
inline float Wrap(float a) { return std::remainder(a,2.f*Pi); }
// Use horizontal forward, not the right axis: combined pitch and roll must
// not manufacture yaw. Within ~6 degrees of vertical there is no stable yaw;
// the adapter holds its previous equipment heading until projection recovers.
inline bool HeadYaw(const float h[12],float* yaw) {
    if(!h||!yaw)return false;
    for(unsigned i=0;i<12;++i)if(!std::isfinite(h[i]))return false;
    if(h[2]*h[2]+h[10]*h[10]<.01f)return false;
    *yaw=std::atan2(-h[2],h[10]);return true;
}
struct Frame {
    Point origin;
    float rightX=1, rightZ=0;
    unsigned long long epoch=0;
    bool valid=false;
    Point VectorToLocal(Point p) const {
        return {p.x*rightX+p.z*rightZ,p.y,p.x*rightZ-p.z*rightX};
    }
    Point ToLocal(Point p) const {
        return VectorToLocal({p.x-origin.x,p.y-origin.y,p.z-origin.z});
    }
    Point ToTracking(Point p) const {
        return {origin.x+p.x*rightX+p.z*rightZ,origin.y+p.y,
            origin.z+p.x*rightZ-p.z*rightX};
    }
    bool ItemTransform(Point local,float out[12]) const {
        if(!valid||!out||!Finite(local))return false;
        const Point p=ToTracking(local);
        if(!Finite(p))return false;
        const float item[12]={rightX,0,rightZ,p.x,0,1,0,p.y,rightZ,0,-rightX,p.z};
        for(unsigned i=0;i<12;++i)out[i]=item[i];
        return true;
    }
};
class Orientation {
    Frame frame_;
    float yaw_=0;
public:
    void Reset() { frame_=Frame{};yaw_=0; }
    const Frame& Snapshot() const { return frame_; }
    // Explicit UX parameter: no magic/default angle. A continuous angular
    // deadband keeps small turns still; excess turn carries the equipment.
    // No dt-dependent smoothing or lag timer. Angle is that of tracking right
    // axis (cos(yaw),0,sin(yaw)), not the game's world-body heading.
    bool Update(float headYaw,Point origin,unsigned long long epoch,
        bool active,float deadband) {
        if(!active||!epoch||!Finite(origin)||!std::isfinite(headYaw)
            ||!std::isfinite(deadband)||deadband<0||deadband>=Pi/2.f) {
            Reset();return false;
        }
        headYaw=Wrap(headYaw);
        if(!frame_.valid||frame_.epoch!=epoch)yaw_=headYaw;
        else {
            const float gap=Wrap(headYaw-yaw_);
            if(gap>deadband)yaw_=Wrap(headYaw-deadband);
            else if(gap<-deadband)yaw_=Wrap(headYaw+deadband);
        }
        frame_.origin=origin;frame_.epoch=epoch;frame_.valid=true;
        frame_.rightX=std::cos(yaw_);frame_.rightZ=std::sin(yaw_);
        return true;
    }
};

enum class GripEvent { None, Acquired, Released, Cancelled };
// Hysteretic, rate-independent follow policy. Parameters are explicit UX
// choices, not estimates of a measured pelvis. Caller supplies elapsed seconds.
class SmoothOrientation {
    Frame frame_;
    float yaw_=0;
    bool following_=false;
public:
    void Reset() { frame_=Frame{};yaw_=0;following_=false; }
    const Frame& Snapshot() const { return frame_; }
    bool Update(float headYaw,Point origin,unsigned long long epoch,bool active,
        float seconds,float start,float stop,float response) {
        if(!active||!epoch||!Finite(origin)||!std::isfinite(headYaw)
            ||!std::isfinite(seconds)||seconds<0||!std::isfinite(start)
            ||!std::isfinite(stop)||stop<0||start<=stop||start>=Pi/2
            ||!std::isfinite(response)||response<=0) { Reset();return false; }
        headYaw=Wrap(headYaw);
        if(!frame_.valid||frame_.epoch!=epoch) { yaw_=headYaw;following_=false; }
        else {
            const float gap=Wrap(headYaw-yaw_), magnitude=std::abs(gap);
            if(magnitude>=start)following_=true;
            if(magnitude<=stop)following_=false;
            if(following_) {
                // Approach head heading, but stop exactly at the inner band.
                // Cap elapsed time after stalls: never catch up in one jump.
                const float dt=seconds<.05f?seconds:.05f;
                const float step=magnitude*(1.f-std::exp(-response*dt));
                const float allowed=magnitude-stop;
                yaw_=Wrap(yaw_+std::copysign(step<allowed?step:allowed,gap));
                if(step>=allowed)following_=false;
            }
        }
        frame_={origin,std::cos(yaw_),std::sin(yaw_),epoch,true};
        return true;
    }
};

// Frozen acquisition axes and tracking-space displacement prevent head motion
// from manufacturing the old pull gesture. Epoch loss requires a fresh press.
class Pull {
    Frame captured_;
    Point start_;
public:
    void Begin(const Frame& f,Point hand) { captured_=f;start_=hand; }
    bool Delta(const Frame& current,Point hand,Point* out) const {
        if(!out||!captured_.valid||!current.valid||current.epoch!=captured_.epoch
            ||!Finite(start_)||!Finite(hand))return false;
        *out=captured_.VectorToLocal({hand.x-start_.x,hand.y-start_.y,hand.z-start_.z});
        return Finite(*out);
    }
};
// Direct object ownership, NOT the old pull-to-select gesture. A caller supplies
// an item hit by validated geometry (-1 means none). One fresh press owns one
// item until release or invalidation; dragging across another item cannot steal
// ownership. Caller handles native action and hand attachment separately.
class Grip {
    bool armed_=false,down_=false;
    int item_=-1;
    Frame captured_;
    Point start_;
public:
    int Item() const { return item_; }
    GripEvent Update(bool down,int hitItem,const Frame& frame,Point hand,bool tracked) {
        const bool pressed=down&&!down_;down_=down;
        const bool valid=frame.valid&&tracked&&Finite(hand);
        if(!valid||(item_>=0&&captured_.epoch!=frame.epoch)) {
            const bool owned=item_>=0;item_=-1;armed_=false;
            return owned?GripEvent::Cancelled:GripEvent::None;
        }
        if(!down) {
            const bool owned=item_>=0;item_=-1;armed_=true;
            return owned?GripEvent::Released:GripEvent::None;
        }
        if(pressed&&armed_&&item_<0&&hitItem>=0) {
            item_=hitItem;captured_=frame;start_=hand;
            return GripEvent::Acquired;
        }
        return GripEvent::None;
    }
    bool Displacement(Point hand,Point* local) const {
        if(item_<0||!local||!Finite(hand))return false;
        // Fixed grab-time axes and TRACKING-space hand displacement: neither
        // later head yaw nor head translation can fabricate a hand movement.
        *local=captured_.VectorToLocal({hand.x-start_.x,hand.y-start_.y,hand.z-start_.z});
        return Finite(*local);
    }
};
}
