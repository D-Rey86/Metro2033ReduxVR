#pragma once
#include <cstdint>
namespace TempleTap {
enum class Action { None, Flashlight, NightVision };
// Monotonic milliseconds, not rendered frames. First press waits so a double
// tap never briefly toggles the flashlight. Every tap requires a fresh edge.
class Gesture {
    bool previous_=true,armed_=false,pending_=false;
    std::uint64_t started_=0;
public:
    static constexpr std::uint64_t WindowMs=350;
    void Cancel(bool grip){previous_=grip;armed_=false;pending_=false;}
    bool NeedsTarget(bool grip)const{return grip&&!previous_&&armed_;}
    bool Pending()const{return pending_;}
    Action Update(bool grip,bool allowed,bool atTemple,std::uint64_t now){
        const bool pressed=grip&&!previous_;previous_=grip;
        if(!allowed){Cancel(grip);return Action::None;}
        if(!grip)armed_=true;
        Action result=Action::None;
        if(pending_&&(now<started_||now-started_>WindowMs)){
            pending_=false;result=Action::Flashlight;
        }
        if(pressed&&armed_&&atTemple){
            if(pending_){pending_=false;return Action::NightVision;}
            pending_=true;started_=now;
        }
        return result;
    }
};
}
