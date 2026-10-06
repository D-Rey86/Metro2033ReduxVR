#pragma once
#include <cmath>
namespace HandFingerInput {
// Digital grip closes synchronously with acquisition so existing equipment
// contact geometry stays valid. Release opens over 120ms; trigger is continuous.
class State {
    float grip_=0;
    bool valid_=false;
    unsigned device_=~0u, origin_=~0u;
public:
    void Reset(){grip_=0;valid_=false;}
    // A new controller or recentered origin must not inherit a release blend.
    void SetSource(unsigned device,unsigned origin){
        if(device!=device_||origin!=origin_)Reset();
        device_=device;origin_=origin;
    }
    bool Update(bool connected,bool grip,float trigger,float seconds,float out[5]){
        if(!connected||!out||!std::isfinite(trigger)||trigger<0||trigger>1
            ||!std::isfinite(seconds)||seconds<0){Reset();return false;}
        if(!valid_)grip_=grip?1.f:0.f;
        if(grip)grip_=1;
        else {grip_-=seconds/.12f;if(grip_<0)grip_=0;}
        valid_=true;
        for(unsigned i=0;i<5;++i)out[i]=grip_;
        out[1]=trigger>grip_?trigger:grip_;
        return true;
    }
};
}
