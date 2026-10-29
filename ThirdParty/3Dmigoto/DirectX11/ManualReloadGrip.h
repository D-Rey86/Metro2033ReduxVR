#pragma once
// Fixed left-hand grasp fitted to the native Kalash shell and the existing
// native hand curves. MR33 reverses front/back about the magazine's long axis,
// preserving its upright direction, with contact fitted to the same hand rig. Acquisition
// angle never changes this chart; carrying remains unrestricted.
namespace ManualReloadGrip {
inline const float* ReferenceFromMagazine(){
    static const float m[12]={-0.4817205118f,0.f,-0.8763249104f,0.05558093332f,0.f,-1.f,0.f,-0.06446413140f,-0.8763249104f,0.f,0.4817205118f,-0.03714240148f};return m;
}
inline void Curls(float out[5]){
    static const float curls[5]={0.02025042415f,0.6078865240f,0.6078865240f,0.6078865240f,0.6078865240f};for(unsigned i=0;i<5;++i)out[i]=curls[i];
}
}
