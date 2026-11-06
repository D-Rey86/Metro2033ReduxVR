#pragma once
#include "NativeVisualMount.h"
namespace HellbreathCharge {
// Native stored charge is C04. BF0 is the automatically refilling firing
// capacitor and must not be substituted for the manual charging eligibility.
struct Edges {bool acquired=false,released=false,cycle=false;};
struct Squeeze {
    bool held=false,previousGrip=false,pressed=false;
    float amount=0;
    Edges Update(bool grip,float trigger,bool allowed,bool touching){
        Edges out;const bool finite=std::isfinite(trigger);
        amount=finite?(trigger<0?0.f:(trigger>1?1.f:trigger)):0.f;
        const bool next=pressed?amount>.25f:amount>.5f;
        if(!allowed||!finite||!grip){out.released=held;held=false;}
        else if(!previousGrip&&touching){held=true;out.acquired=true;}
        // A trigger already squeezed when grabbing never credits a cycle.
        out.cycle=held&&!out.acquired&&!pressed&&next;
        previousGrip=grip;pressed=next;return out;
    }
    void Cancel(bool grip,float trigger){held=false;previousGrip=grip;pressed=std::isfinite(trigger)&&trigger>.25f;amount=0;}
};
inline unsigned Bones(unsigned indices){
    return indices==15222?6u:indices==4647?19u:
        (indices==11751||indices==2517||indices==273||indices==144||indices==288||indices==12||indices==60)?1u:0u;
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
