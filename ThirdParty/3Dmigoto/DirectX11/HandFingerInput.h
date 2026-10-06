#pragma once
#include <cmath>
namespace HandFingerInput {
// A scalar axis declaration alone does not prove a populated grip binding.
// Reserved/unmapped axes must not prevent a digital grip from closing the hand.
class GripSignal {
    bool observed_=false;
public:
    void Reset(){observed_=false;}
    bool Observe(bool scalar,float value,bool pressed){
        if(!scalar){Reset();return false;}
        if(std::isfinite(value)&&value>0&&value<=1)observed_=true;
        return observed_&&(!pressed||value!=0);
    }
};
// Analog grip follows the supplied pressure exactly. Digital-only controllers
// retain the existing immediate close / 120ms release behavior.
class State {
    float grip_=0;
    bool valid_=false,analog_=false;
    unsigned device_=~0u, origin_=~0u;
public:
    void Reset(){grip_=0;valid_=false;analog_=false;}
    // A new controller or recentered origin must not inherit a release blend.
    void SetSource(unsigned device,unsigned origin){
        if(device!=device_||origin!=origin_)Reset();
        device_=device;origin_=origin;
    }
    bool Update(bool connected,bool grip,float trigger,float seconds,float out[5]){
        if(!connected||!out||!std::isfinite(trigger)||trigger<0||trigger>1
            ||!std::isfinite(seconds)||seconds<0){Reset();return false;}
        if(analog_)Reset();
        if(!valid_)grip_=grip?1.f:0.f;
        if(grip)grip_=1;
        else {grip_-=seconds/.12f;if(grip_<0)grip_=0;}
        valid_=true;
        for(unsigned i=0;i<5;++i)out[i]=grip_;
        out[1]=trigger>grip_?trigger:grip_;
        return true;
    }
    bool UpdateAnalog(bool connected,float grip,float trigger,float out[5]){
        if(!connected||!out||!std::isfinite(grip)||grip<0||grip>1
            ||!std::isfinite(trigger)||trigger<0||trigger>1){Reset();return false;}
        grip_=grip;valid_=true;analog_=true;
        for(unsigned i=0;i<5;++i)out[i]=grip;
        out[1]=trigger>grip?trigger:grip;
        return true;
    }
};
}
