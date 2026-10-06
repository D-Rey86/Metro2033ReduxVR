#pragma once
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>

namespace NativeVisualReplay {
// One common affine inverse/reparent per body, reused by all 13 bones.
inline bool MakeChargerRootParent(const float canonical[12],const float live[12],double parent[12])
{
    if(!canonical||!live||!parent)return false;
    for(unsigned n=0;n<12;++n)if(!std::isfinite(canonical[n])||!std::isfinite(live[n]))return false;
    const double a=live[0],b=live[1],c=live[2],d=live[4],e=live[5],f=live[6],g=live[8],h=live[9],i=live[10];
    const double det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    if(!std::isfinite(det)||std::fabs(det)<1e-8)return false;
    const double inv[9]={(e*i-f*h)/det,(c*h-b*i)/det,(b*f-c*e)/det,
        (f*g-d*i)/det,(a*i-c*g)/det,(c*d-a*f)/det,
        (d*h-e*g)/det,(b*g-a*h)/det,(a*e-b*d)/det};
    for(unsigned r=0;r<3;++r){
        for(unsigned col=0;col<3;++col){
            double v=0;for(unsigned k=0;k<3;++k)v+=canonical[r*4+k]*inv[k*3+col];
            parent[r*4+col]=v;
        }
        parent[r*4+3]=canonical[r*4+3];
        for(unsigned k=0;k<3;++k)parent[r*4+3]-=parent[r*4+k]*live[k*4+3];
    }
    return true;
}

// Body palette has 13 measured bone matrices. Root and non-bone payload stay
// byte-exact; appended housing repairs remain attached to the canonical root.
// Input/output may alias. Failure publishes nothing. No per-bone inversions.
inline bool TransferChargerBody(float* privatePalette,std::size_t words,
    const float* livePalette,std::size_t liveWords)
{
    if(!privatePalette||!livePalette||words<160||liveWords<160)return false;
    double parent[12];
    if(!MakeChargerRootParent(privatePalette+148,livePalette+148,parent))return false;
    float pending[144];
    for(unsigned bone=0;bone<12;++bone){
        const float* source=livePalette+4+bone*12;
        for(unsigned n=0;n<12;++n)if(!std::isfinite(source[n]))return false;
        for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col){
            double v=col==3?parent[r*4+3]:0;
            for(unsigned k=0;k<3;++k)v+=parent[r*4+k]*source[k*4+col];
            if(!std::isfinite(v)||std::fabs(v)>(std::numeric_limits<float>::max)())return false;
            pending[bone*12+r*4+col]=static_cast<float>(v);
        }
    }
    std::memcpy(privatePalette+4,pending,sizeof(pending));
    return true;
}
// Measured native body layout: header row0, needle rows13..15, root37..39.
// Only operates on a privately owned palette. Caller must establish matching
// object/generation and current-frame source before calling, once per frame.
// No inferred charge, axis guesses, rigid-only inverse or native buffer writes.
inline bool TransferGaugeNeedle(float* privatePalette, std::size_t words,
    const float canonicalRoot[12], const float liveRoot[12], const float liveNeedle[12])
{
    if (!privatePalette || words < 160 || !canonicalRoot || !liveRoot || !liveNeedle) return false;
    for (unsigned i=0;i<12;++i)
        if (!std::isfinite(canonicalRoot[i]) || !std::isfinite(liveRoot[i])
            || !std::isfinite(liveNeedle[i])) return false;
    const double a=liveRoot[0],b=liveRoot[1],c=liveRoot[2];
    const double d=liveRoot[4],e=liveRoot[5],f=liveRoot[6];
    const double g=liveRoot[8],h=liveRoot[9],i=liveRoot[10];
    const double det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    if (!std::isfinite(det) || std::fabs(det)<1e-8) return false;
    const double inverse[9]={(e*i-f*h)/det,(c*h-b*i)/det,(b*f-c*e)/det,
        (f*g-d*i)/det,(a*i-c*g)/det,(c*d-a*f)/det,
        (d*h-e*g)/det,(b*g-a*h)/det,(a*e-b*d)/det};
    double relative[12]={};
    for(unsigned row=0;row<3;++row) for(unsigned col=0;col<4;++col)
        for(unsigned k=0;k<3;++k)
            relative[row*4+col]+=inverse[row*3+k]
                *(double(liveNeedle[k*4+col])-(col==3?liveRoot[k*4+3]:0.0));
    float result[12];
    for(unsigned row=0;row<3;++row) for(unsigned col=0;col<4;++col) {
        double value=col==3?canonicalRoot[row*4+3]:0.0;
        for(unsigned k=0;k<3;++k)value+=canonicalRoot[row*4+k]*relative[k*4+col];
        if (!std::isfinite(value) || std::fabs(value)>(std::numeric_limits<float>::max)()) return false;
        result[row*4+col]=static_cast<float>(value);
    }
    // Transactional, alias-safe publication: nothing changes on failure.
    std::memcpy(privatePalette+13*4,result,sizeof(result));
    return true;
}
}
