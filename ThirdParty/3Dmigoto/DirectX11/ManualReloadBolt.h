#pragma once
#include "ManualReloadVSV.h"
#include "ManualReloadAKSU.h"
#include <cmath>
#include <cstdint>

namespace ManualReloadBolt {
// Center of the native bone-51 handle-tip vertices, in the model's bind chart.
// Native Kalash mesh bounds: x .03955078125..041748046875,
// y .0113525390625..0223388671875, z .0025634765625..00732421875.
inline const float* HandleDatum(bool strip=false,bool vsv=false,bool aksu=false){
    if(aksu)return ManualReloadAKSU::HandleDatum();
    if(vsv)return ManualReloadVSV::HandleDatum();
    static constexpr float feedStrip[]={1,0,0,.040283203125f,
        0,1,0,-.00567626953125f,0,0,1,.00677490234375f};
    if(strip)return feedStrip;
    static constexpr float m[]={1,0,0,.0406494140625f,
        0,1,0,.016845703125f,0,0,1,.00494384765625f};
    return m;
}
constexpr std::uint64_t ReturnMilliseconds=116;
constexpr float StripTravel=.04436641329f;
inline std::uint64_t ReturnDuration(bool strip,bool vsv=false){return vsv?ManualReloadVSV::ReturnMilliseconds:strip?231:ReturnMilliseconds;}
inline const float* PullAxis(bool strip){
    static constexpr float kalash[]={0,0,-1},bastard[]={.00945296689f,.00000595470481f,-.999955320f};
    return strip?bastard:kalash;
}
// Measured native empty-reload return, normalized to its peak stroke. Sampling
// is independent of headset refresh rate. The final native residual (<.05 mm)
// is the closed stop, not another motion to accumulate after releasing grip.
inline float ReturnFraction(std::uint64_t elapsed,bool strip=false,bool vsv=false){
    if(vsv)return ManualReloadVSV::ReturnFraction(elapsed);
    if(strip){
        // Native Bastard empty-reload return, including its authored rebound.
        // Two runs agree on stroke within 15 micrometres and settle in 227..231 ms.
        constexpr unsigned time[]={0,6,13,19,25,31,38,44,50,57,62,68,74,79,89,95,100,107,114,119,125,130,135,141,147,153,159,165,172,178,185,191,197,203,209,214,219,224,231};
        constexpr float distance[]={1,.98206638f,.93178596f,.84995523f,.73657014f,.60876732f,.49582981f,.38346162f,.28169612f,.19827871f,.12440772f,-.01968636f,-.16540883f,-.20841905f,-.29209542f,-.31748881f,-.30635454f,-.22875065f,-.11891262f,-.05637529f,.01241126f,.04395346f,.10274865f,.13593373f,.15324229f,.15605181f,.14511637f,.12659227f,.09721095f,.06689430f,.04494594f,.02429596f,.01163957f,.00372892f,.00035075f,-.00113918f,-.00139202f,-.00131410f,0};
        if(elapsed>=ReturnDuration(true))return 0;
        for(unsigned i=1;i<sizeof(time)/sizeof(*time);++i)if(elapsed<=time[i]){
            const float t=float(elapsed-time[i-1])/float(time[i]-time[i-1]);return distance[i-1]+t*(distance[i]-distance[i-1]);}
        return 0;
    }
    constexpr unsigned time[]={0,16,33,50,65,83,99,116};
    constexpr float distance[]={1,.9507681161f,.8187862113f,.6231636336f,
        .4063351557f,.2157988521f,.0640171314f,0};
    if(elapsed>=ReturnMilliseconds)return 0;
    for(unsigned i=1;i<8;++i)if(elapsed<=time[i]){
        const float t=float(elapsed-time[i-1])/float(time[i]-time[i-1]);
        return distance[i-1]+t*(distance[i]-distance[i-1]);
    }
    return 0;
}
}
