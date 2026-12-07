#pragma once
#include "NativeVisualMount.h"
#include <cstdint>
namespace HellbreathCharge {
// Native stored charge is C04. BF0 is the automatically refilling firing
// capacitor and must not be substituted for the manual charging eligibility.
struct Edges {bool acquired=false,released=false,cycle=false;};
struct Squeeze {
    bool held=false,previousHold=false,previousGrip=false;
    Edges Update(float trigger,bool grip,bool allowed,bool touching){
        Edges out;
        const bool hold=std::isfinite(trigger)&&trigger>(previousHold?.15f:.25f);
        if(!allowed||!hold){out.released=held;held=false;}
        else if(!previousHold&&touching){held=true;out.acquired=true;}
        // Grip already held during acquisition may belong to the foregrip.
        out.cycle=held&&!out.acquired&&grip&&!previousGrip;
        previousHold=hold;previousGrip=grip;return out;
    }
    void Cancel(float trigger,bool grip){held=false;previousHold=std::isfinite(trigger)&&trigger>.25f;previousGrip=grip;}
};

class FingerSqueeze {
    static constexpr std::uint64_t CloseMs = 70, HoldMs = 60, ReturnMs = 105;
    std::uint64_t start_ = 0;
    float initial_ = 0.f, closed_ = 0.f;

    static float Ease(float t) { return t * t * (3.f - 2.f * t); }

public:
    void Advance(std::uint64_t now, bool pressed)
    {
        if (start_) {
            const auto elapsed = now - start_;
            if (elapsed < CloseMs)
                closed_ = initial_ + (1.f - initial_) * Ease(float(elapsed) / float(CloseMs));
            else if (elapsed < CloseMs + HoldMs)
                closed_ = 1.f;
            else if (elapsed < CloseMs + HoldMs + ReturnMs)
                closed_ = 1.f - Ease(float(elapsed - CloseMs - HoldMs) / float(ReturnMs));
            else
                *this = {};
        }
        if (pressed) {
            initial_ = closed_;
            start_ = now;
        }
    }

    void Curls(float out[5]) const
    {
        // Measured clearance across all outfit meshes. Keep the thumb and
        // index finger planted and open only the remaining three fingers.
        constexpr float rest[5] = {1.f, 1.f, .91f, .83f, .80f};
        for (unsigned digit = 0; digit < 5; ++digit)
            out[digit] = 1.f - (1.f - rest[digit]) * (1.f - closed_);
    }
};

inline unsigned Bones(unsigned indices){
    return indices==15222?6u:indices==4647?19u:
        (indices==11751||indices==2517||indices==273||indices==144||indices==288||indices==12||indices==60)?1u:0u;
}
inline bool AttachmentDraw(unsigned indices, std::uint32_t config = 0){
    // Rigid LOD0 draws of the stock Hellbreath HUD attachments.
    switch(indices){
    case 10662: case 42: case 360: case 27:
        return !config||config==0x47a5a1b1; // 4x optic
    case 1092: case 834:
        return !config||config==0x414ac3fd; // optic rail
    case 3420: case 78: case 6:
        return !config||config==0x1d8f9dd5; // reflex sight
    case 6837: case 96: case 48: case 600: case 24: case 1308:
        return !config||config==0x37008456; // night vision sight
    case 1485: case 3840:
        return !config||config==0x8eff4650; // battery
    case 6972: case 3000:
        return !config||config==0xeeab07e3; // capacitor
    case 1392:
        return !config||config==0xffaf0f23||config==0xf25adf4a; // laser
    case 36:
        return !config||config==0xffaf0f23||config==0xf25adf4a||config==0x8eff4650;
    case 60:
        return !config||config==0x47a5a1b1||config==0x37008456;
    case 72:
        return !config||config==0x37008456||config==0xeeab07e3;
    default:
        return false;
    }
}
inline unsigned Skeleton(unsigned indices,unsigned local){
    static const unsigned body[]={0,3,4,5,12,13};
    if(indices==15222)return local<6?body[local]:~0u;
    if(indices==4647)return local<3?local:local<19?local+13:~0u;
    return Bones(indices)==1&&local==0?0u:~0u;
}
inline bool PinBones(float* palette,unsigned bones,const float liveRoot[12],const float restRoot[12]){
    using namespace NativeVisualReplay;
    if(!bones||bones>32||!palette||!MountFinite(palette,bones*12)||!MountFinite(restRoot,12))return false;
    float inverse[12],delta[12];if(!MountInverse(liveRoot,inverse))return false;
    MountMultiply(restRoot,inverse,delta);
    for(unsigned i=0;i<bones;++i){float* bone=palette+i*12;bool hidden=true;
        for(unsigned j=0;j<12;++j)hidden=hidden&&bone[j]==0;
        if(!hidden)MountMultiply(delta,bone,bone);
    }
    return true;
}
inline bool Pin(unsigned indices,float* palette,unsigned count,const float liveRoot[12],const float restRoot[12]){
    const unsigned bones=Bones(indices);
    return bones&&palette&&count>=4+bones*12&&PinBones(palette+4,bones,liveRoot,restRoot);
}
inline bool PinRigid(const float component[12],const float liveRoot[12],const float restRoot[12],float out[12]){
    using namespace NativeVisualReplay;if(!out||!MountFinite(component,12)||!MountFinite(restRoot,12))return false;
    float inverse[12],delta[12];if(!MountInverse(liveRoot,inverse))return false;
    MountMultiply(inverse,restRoot,delta);MountMultiply(component,delta,out);return MountFinite(out,12);
}
}
