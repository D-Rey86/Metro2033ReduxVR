#pragma once
#include "NativeVisualMount.h"
#include <cstdint>
#include <cmath>

// Decision/motion core only. The native adapter supplies verified contacts,
// availability and launch acknowledgements; this never writes inventory.
namespace PhysicalThrowables {
enum class Item : unsigned { Knife, Grenade, Sticky, Incendiary, Count };
enum class Action { None, Acquire, Arm, Return, Release, Cancel, Transfer };
enum class Acknowledgement { None, Launched, Rejected };
struct Vector { float x=0,y=0,z=0; };
inline bool Finite(Vector p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline Vector Add(Vector a,Vector b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vector Cross(Vector a,Vector b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float LengthSquared(Vector p){return p.x*p.x+p.y*p.y+p.z*p.z;}
inline bool VelocityAtGrip(Vector linear,Vector angular,Vector controllerToGrip,
    float limit,Vector& result){
    if(!Finite(linear)||!Finite(angular)||!Finite(controllerToGrip)||!std::isfinite(limit)||limit<=0)return false;
    result=Add(linear,Cross(angular,controllerToGrip));
    return Finite(result)&&LengthSquared(result)<=limit*limit;
}

// A bounded fallback and replay/comparison source. Positions are PHYSICAL
// tracking-space item positions; game locomotion/camera deltas never enter it.
// The adapter chooses a measured time window, not a refresh-dependent frame count.
class MotionHistory {
    struct Sample { std::uint64_t time=0; Vector point; };
    Sample samples_[32];unsigned count_=0,next_=0;
    std::uint64_t epoch_=0;
public:
    void Reset(){count_=next_=0;epoch_=0;}
    bool Add(std::uint64_t time,std::uint64_t epoch,Vector point){
        if(!Finite(point)){Reset();return false;}
        if(count_&&(epoch!=epoch_||time<=samples_[(next_+31)%32].time))Reset();
        epoch_=epoch;samples_[next_]={time,point};next_=(next_+1)%32;
        if(count_<32)++count_;
        return true;
    }
    bool Estimate(std::uint64_t now,std::uint64_t epoch,std::uint64_t windowMicros,
        float speedLimit,Vector& out)const{
        out={};if(count_<2||epoch!=epoch_||!windowMicros||!std::isfinite(speedLimit)||speedLimit<=0)return false;
        const auto latest=samples_[(next_+31)%32].time;
        if(now<latest||now-latest>windowMicros)return false;
        // Stable least-squares slope in seconds, relative to the latest timestamp.
        double t=0,tt=0,p[3]={},tp[3]={};unsigned used=0;
        for(unsigned i=0;i<count_;++i){const auto& s=samples_[i];
            if(s.time>now||now-s.time>windowMicros)continue;
            const double dt=-double(latest-s.time)/1000000.;
            const float xyz[3]={s.point.x,s.point.y,s.point.z};
            t+=dt;tt+=dt*dt;
            for(unsigned axis=0;axis<3;++axis){p[axis]+=xyz[axis];tp[axis]+=dt*xyz[axis];}
            ++used;
        }
        if(used<2)return false;
        const double divisor=used*tt-t*t;if(divisor<=1e-12)return false;
        out={float((used*tp[0]-t*p[0])/divisor),float((used*tp[1]-t*p[1])/divisor),float((used*tp[2]-t*p[2])/divisor)};
        return Finite(out)&&LengthSquared(out)<=speedLimit*speedLimit;
    }
};

struct Hand {
    bool valid=false,free=false,grip=false,trigger=false,ignition=false,transferContact=false;
    int contact=-1;
    float itemPose[12]={};
    Vector velocity,angular;
    bool motionValid=false;
};
struct Context {
    bool enabled=false;
    std::uint64_t player=0,epoch=0,time=0;
    unsigned recenter=0,devices[2]={~0u,~0u};
    unsigned known=0,counts[4]={};
    Hand hands[2];
};
struct Release {
    std::uint64_t request=0,player=0,epoch=0,time=0;
    unsigned recenter=0,device=~0u,hand=0;
    Item item=Item::Knife;
    float pose[12]={};
    Vector velocity,angular;
};
struct Event { Action action=Action::None; unsigned hand=0; Item item=Item::Knife; };

struct Grip { bool valid=false,down=false; };
// Capability-based input. Thresholds are explicit adapter configuration;
// neither a controller name nor an unverified pressure tuning is embedded.
class GripLatch {
    float acquire_,release_;
    bool configured_,sourceKnown_=false,analog_=false,armed_=false,held_=false;
public:
    GripLatch(float acquire,float release):acquire_(acquire),release_(release),
        configured_(std::isfinite(acquire)&&std::isfinite(release)&&release>=0&&release<acquire&&acquire<=1){}
    Grip Update(bool valid,bool analogAvailable,float pressure,bool button){
        if(!configured_||!valid||(analogAvailable&&(!std::isfinite(pressure)||pressure<0||pressure>1))){
            sourceKnown_=armed_=held_=false;return {};
        }
        if(!sourceKnown_||analog_!=analogAvailable){
            sourceKnown_=true;analog_=analogAvailable;armed_=held_=false;
        }
        const bool released=analogAvailable?pressure<=release_:!button;
        if(!armed_){if(!released)return {};armed_=true;return {true,false};}
        if(held_){if(released)held_=false;}
        else if(analogAvailable?pressure>=acquire_:button)held_=true;
        return {true,held_};
    }
};

class Interaction {
    bool previousGrip_[2]={true,true},previousTrigger_[2]={true,true};
    std::uint64_t player_=0,epoch_=0,sequence_=0;
    unsigned recenter_=0,devices_[2]={~0u,~0u};
    int owner_=-1,item_=-1;
    bool armed_=false,pending_=false,triggerReady_=false;
    Release release_;
    void Clear(){owner_=item_=-1;armed_=pending_=triggerReady_=false;}
public:
    int Owner()const{return owner_;}
    int HeldItem()const{return item_;}
    bool Armed()const{return armed_;}
    bool Pending()const{return pending_;}
    bool WantsPickup(unsigned hand,bool grip)const{return owner_<0&&grip&&!previousGrip_[hand];}
    bool WantsTransfer(unsigned hand,bool grip)const{
        return owner_>=0&&owner_!=int(hand)&&!pending_&&(item_==int(Item::Knife)||!armed_)
            &&grip&&!previousGrip_[hand];
    }
    bool GetRelease(Release& out)const{if(!pending_)return false;out=release_;return true;}
    unsigned DisplayCount(unsigned item,unsigned actual,bool nativeConsumed=false)const{
        const bool reserved=item_==int(item)&&!nativeConsumed;
        return actual&&reserved?actual-1:actual;
    }
    bool Acknowledge(std::uint64_t request,Acknowledgement result){
        if(!pending_||request!=release_.request||result==Acknowledgement::None)return false;
        Clear();return true;
    }
    Event Update(const Context& c){
        bool gripEdge[2],triggerEdge[2];
        for(unsigned h=0;h<2;++h){gripEdge[h]=c.hands[h].grip&&!previousGrip_[h];
            triggerEdge[h]=c.hands[h].trigger&&!previousTrigger_[h];
            previousGrip_[h]=c.hands[h].grip;previousTrigger_[h]=c.hands[h].trigger;}
        const bool changed=c.player!=player_||c.epoch!=epoch_||c.recenter!=recenter_;
        const bool ownerChanged=owner_>=0&&c.devices[owner_]!=devices_[owner_];
        const bool deviceChanged[2]={c.devices[0]!=devices_[0],c.devices[1]!=devices_[1]};
        player_=c.player;epoch_=c.epoch;recenter_=c.recenter;
        devices_[0]=c.devices[0];devices_[1]=c.devices[1];
        // Once submitted, menus/tracking loss cannot silently refund a grenade.
        // Its immutable snapshot survives until the native adapter resolves it.
        if(pending_)return {Action::None,unsigned(owner_),Item(item_)};
        if(!c.enabled||!c.player||!c.epoch||changed||ownerChanged){
            const Event result={owner_<0?Action::None:Action::Cancel,unsigned(owner_<0?0:owner_),Item(item_<0?0:item_)};
            Clear();return result;
        }
        if(owner_>=0){const unsigned h=unsigned(owner_);const auto& hand=c.hands[h];
            const Event event={Action::None,h,Item(item_)};
            // A dispatched native transaction is owned by its adapter until acknowledgement.
            if(pending_)return event;
            if(!hand.valid||!hand.free){Clear();return {Action::Cancel,h,event.item};}
            const unsigned recipient=1-h;
            const auto& other=c.hands[recipient];
            if((item_==int(Item::Knife)||!armed_)&&gripEdge[recipient]&&!deviceChanged[recipient]
                &&other.valid&&other.free&&other.transferContact){
                owner_=int(recipient);triggerReady_=!other.trigger;
                return {Action::Transfer,recipient,event.item};
            }
            if(!hand.trigger)triggerReady_=true;
            if(item_!=int(Item::Knife)&&!armed_&&((triggerReady_&&triggerEdge[h])||(hand.grip&&hand.ignition))){
                armed_=true;if(hand.grip)return {Action::Arm,h,event.item};
            }
            if(hand.grip)return event;
            const bool putAway=hand.contact==item_&&(item_==int(Item::Knife)||!armed_);
            if(putAway||!armed_){Clear();return {Action::Return,h,event.item};}
            if(!hand.motionValid||!NativeVisualReplay::MountFinite(hand.itemPose,12)
                ||!Finite(hand.velocity)||!Finite(hand.angular)){
                Clear();return {Action::Cancel,h,event.item};
            }
            release_={};release_.request=++sequence_;release_.player=c.player;release_.epoch=c.epoch;
            release_.time=c.time;release_.recenter=c.recenter;release_.device=c.devices[h];
            release_.hand=h;release_.item=event.item;
            std::memcpy(release_.pose,hand.itemPose,sizeof(release_.pose));
            release_.velocity=hand.velocity;release_.angular=hand.angular;pending_=true;
            return {Action::Release,h,event.item};
        }
        // Equal simultaneous presses have deterministic left priority. Neither
        // an already held grip nor entering a holder volume acquires an item.
        for(unsigned h=0;h<2;++h){const auto& hand=c.hands[h];const int item=hand.contact;
            if(deviceChanged[h]||!gripEdge[h]||!hand.valid||!hand.free||item<0||item>=4
                ||!(c.known&(1u<<item))||!c.counts[item])continue;
            owner_=int(h);item_=item;armed_=item==int(Item::Knife);triggerReady_=!hand.trigger;
            return {Action::Acquire,h,Item(item)};
        }
        return {};
    }
};
}
