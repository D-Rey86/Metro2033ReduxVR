#pragma once
#include <cstdint>
#include <cstring>

inline bool ApplicationMenuIsFaceButton(const char* controllerType) {
    return std::strncmp(controllerType, "oculus_touch", 12) == 0
        || std::strcmp(controllerType, "knuckles") == 0
        || std::strcmp(controllerType, "hpmotioncontroller") == 0;
}

class RightMenuGesture {
public:
    enum class Action { None, Crouch, Recenter };
    static constexpr std::uint64_t HoldMilliseconds=400;

    bool TrackingPress() const { return down_; }

    Action Update(bool down,bool allowed,unsigned frame,unsigned viewGeneration,std::uint64_t now) {
        const bool interrupted=lastFrame_!=~0u&&(frame-lastFrame_>1||viewGeneration!=viewGeneration_);
        lastFrame_=frame;
        viewGeneration_=viewGeneration;
        if(!allowed||interrupted){
            down_=blocked_=down;
            recentered_=false;
            return Action::None;
        }
        if(!down){
            const bool tap=down_&&!blocked_&&!recentered_;
            down_=blocked_=recentered_=false;
            if(!tap)return Action::None;
            return now-start_>=HoldMilliseconds?Action::Recenter:Action::Crouch;
        }
        if(!down_){down_=true;start_=now;}
        if(blocked_||recentered_||now-start_<HoldMilliseconds)return Action::None;
        recentered_=true;
        return Action::Recenter;
    }

private:
    bool down_=false,blocked_=false,recentered_=false;
    unsigned lastFrame_=~0u,viewGeneration_=0;
    std::uint64_t start_=0;
};
