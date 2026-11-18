#pragma once
#include <cstdint>
#include "GripInteract.h"
namespace TempleTap {
enum class Action { None, Flashlight, NightVision };
// Monotonic milliseconds, not rendered frames. First press waits so a double
// tap never briefly toggles the flashlight. Every tap requires a fresh edge.
class Gesture {
    struct Tap {
        bool active=false;
        std::uint64_t started=0;
        std::uint32_t worldPress=0;
    };
    bool previous_=true,armed_=false;
    Tap first_,second_;

    Action Resolve(std::uint64_t now,const GripInteract::WorldPressResults& world){
        using GripInteract::WorldOutcome;
        const auto second=world.Get(second_.worldPress);
        if(second==WorldOutcome::Claimed)second_={};
        auto first=world.Get(first_.worldPress);
        if(first==WorldOutcome::Claimed){
            first_=second_;
            second_={};
            first=world.Get(first_.worldPress);
        }
        if(!first_.active||first==WorldOutcome::Pending)return Action::None;
        if(second_.active&&second_.started-first_.started<=WindowMs){
            if(second==WorldOutcome::Pending)return Action::None;
            first_=second_={};
            return Action::NightVision;
        }
        if(now>=first_.started&&now-first_.started<=WindowMs)return Action::None;
        first_=second_;
        second_={};
        return Action::Flashlight;
    }
public:
    static constexpr std::uint64_t WindowMs=350;
    void Cancel(bool grip){previous_=grip;armed_=false;first_=second_={};}
    bool NeedsTarget(bool grip)const{return grip&&!previous_&&armed_;}
    bool Pending()const{return first_.active;}
    Action Update(bool grip,bool allowed,bool atTemple,std::uint64_t now,
        std::uint32_t worldPress=0,GripInteract::WorldPressResults world=GripInteract::WorldPressResults()){
        const bool pressed=grip&&!previous_;previous_=grip;
        if(!allowed){Cancel(grip);return Action::None;}
        if(!grip)armed_=true;
        const auto result=Resolve(now,world);
        if(pressed&&armed_&&atTemple&&!second_.active
            &&world.Get(worldPress)!=GripInteract::WorldOutcome::Claimed){
            auto& tap=first_.active?second_:first_;
            tap={true,now,worldPress};
            if(result==Action::None)return Resolve(now,world);
        }
        return result;
    }
};
}
