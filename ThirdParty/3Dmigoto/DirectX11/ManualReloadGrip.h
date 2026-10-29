#pragma once
// Fixed left-hand grasp fitted to the native Kalash shell and the existing
// native hand curves. Feed lips point toward the index finger. Acquisition
// angle never changes this chart; carrying remains unrestricted.
namespace ManualReloadGrip {
inline const float* ReferenceFromMagazine(){
    static const float m[12]={0.4817205118f,0.f,0.8763249104f,0.02197915447f,0.f,-1.f,0.f,-0.05000104154f,0.8763249104f,0.f,-0.4817205118f,-0.005105890472f};return m;
}
inline void Curls(float out[5]){
    static const float curls[5]={0.f,0.720182213f,0.720182213f,0.720182213f,0.720182213f};for(unsigned i=0;i<5;++i)out[i]=curls[i];
}
}
