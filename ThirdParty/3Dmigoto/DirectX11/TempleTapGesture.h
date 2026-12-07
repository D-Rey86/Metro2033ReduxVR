#pragma once
#include <cstdint>
namespace TempleTap {
enum class Action { None, Flashlight, NightVision };

inline bool TriggerHeld(float axis,bool wasHeld) { return axis > (wasHeld ? .3f : .5f); }

class Gesture {
    bool previous_=true,armed_=false,temple_=false,pull_=false,owned_=false;
    bool pullUp_=false;
    float startHeight_=0.f;
    std::uint64_t started_=0;
public:
    void Cancel(bool held){previous_=held;armed_=false;temple_=pull_=owned_=false;}
    bool NeedsTarget(bool held)const{return held&&!previous_&&armed_;}
    bool TrackingPull()const{return pull_;}
    bool OwnsPress()const{return owned_;}
    // Coordinates are metres in tracking space relative to the headset.
    Action Update(bool held,bool allowed,bool atTemple,const float* face,std::uint64_t now,bool gogglesOn=false){
        if(!allowed){Cancel(held);return Action::None;}
        if(NeedsTarget(held)){
            temple_=atTemple;
            pullUp_=gogglesOn;
            pull_=face&&face[0]>=-.24f&&face[0]<=.24f&&face[2]>=-.60f&&face[2]<=-.07f
                &&(pullUp_ ? face[1]>=-.23f&&face[1]<=.10f : face[1]>=-.08f&&face[1]<=.26f);
            owned_=temple_||pull_;
            started_=now;
            if(pull_)startHeight_=face[1];
        }
        const bool released=previous_&&!held;
        previous_=held;
        if(!held){
            const bool tap=released&&temple_&&now-started_<=350;
            armed_=true;temple_=pull_=owned_=false;
            return tap?Action::Flashlight:Action::None;
        }
        if(pull_){
            if(!face||now-started_>1000||face[0]<-.30f||face[0]>.30f
                ||face[2]<-.73f||face[2]>-.045f){
                pull_=false;
            }else if(pullUp_ ? face[1]-startHeight_>=.125f&&face[1]>=.025f
                             : startHeight_-face[1]>=.125f&&face[1]<=-.02f){
                temple_=pull_=false;
                return Action::NightVision;
            }
        }
        return Action::None;
    }
};
}
