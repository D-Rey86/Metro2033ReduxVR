#pragma once
#include "ManualReloadHelsing.h"
#include "ManualReloadHellbreath.h"
#include "ManualReloadFlame.h"
#include "ManualReloadTikhar.h"
#include "ManualReloadVSV.h"
#include <cstring>
#include "ManualReloadBullpup.h"
#include "ManualReloadAbzats.h"
// Fixed left-hand grasp fitted to the native Kalash shell and the existing
// native hand curves. MR33 reverses front/back about the magazine's long axis,
// preserving its upright direction, with contact fitted to the same hand rig. Acquisition
// angle never changes this chart; carrying remains unrestricted.
namespace ManualReloadGrip {
inline const float* ReferenceFromMagazine(bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false){
    if(flame)return ManualReloadFlame::Grip();
    if(hellbreath)return ManualReloadHellbreath::Grip();
    if(helsing)return ManualReloadHelsing::Grip();
    if(tikhar)return ManualReloadTikhar::Grip();
    if(vsv)return ManualReloadVSV::Grip();
    if(beltBox)return ManualReloadAbzats::Grip();
    if(bullpup)return ManualReloadBullpup::Grip();
    // The headset trace showed native X/Y reversed during the natural approach.
    // Turn the strip about cartridge +Z, preserving bullet direction, and grip
    // its far end. Translation/curls fit the native geometry and all six outfits.
    static const float feedStrip[12] = {
        0.8859645724297f, 0.1314145028591f, -0.444743514061f, 0.2177683115005f,
        0.0160229858011f, -0.9671114087105f, -0.2538464963436f, 0.03090934827924f,
        -0.4634761214256f, 0.2177730500698f, -0.8589325547218f, -0.007120046298951f
    };
    if(strip)return feedStrip;
    static const float m[12]={-0.4817205118f,0.f,-0.8763249104f,0.05558093332f,0.f,-1.f,0.f,-0.06446413140f,-0.8763249104f,0.f,0.4817205118f,-0.03714240148f};return m;
}
inline void Curls(float out[5],bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false){
    if(flame){std::memcpy(out,ManualReloadFlame::Curls(),20);return;}
    if(hellbreath){std::memcpy(out,ManualReloadHellbreath::Curls(),20);return;}
    if(helsing){std::memcpy(out,ManualReloadHelsing::Curls(),20);return;}
    if(tikhar){std::memcpy(out,ManualReloadTikhar::Curls(),5*sizeof(float));return;}
    if(vsv){std::memcpy(out,ManualReloadVSV::Curls(),5*sizeof(float));return;}
    if(beltBox){std::memcpy(out,ManualReloadAbzats::Curls(),5*sizeof(float));return;}
    if(bullpup){std::memcpy(out,ManualReloadBullpup::Curls(),5*sizeof(float));return;}
    if(strip){static const float curls[5]={0.7642796635628f, 0.6693289875984f, 0.4312489628792f, 0.8656483888626f, 0.9989323019981f};for(unsigned i=0;i<5;++i)out[i]=curls[i];return;}
    static const float curls[5]={0.02025042415f,0.6078865240f,0.6078865240f,0.6078865240f,0.6078865240f};for(unsigned i=0;i<5;++i)out[i]=curls[i];
}
}
