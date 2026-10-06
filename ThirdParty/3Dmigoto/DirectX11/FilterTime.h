#pragma once
#include <cmath>
#include <cstdint>

namespace FilterTime {
// Match equipment +180: individually round reserve (+250, getter 1EA334)
// and active (+44C when +454>0, getter 4F8BE0), then add. No native calls.
inline int Seconds(float reserve,float active,float capacity) {
    if(!std::isfinite(reserve)||!std::isfinite(active)||!std::isfinite(capacity)
        ||reserve<0||active<0||capacity<0||reserve>65535||active>65535)return -1;
    return int(reserve+.5f)+(capacity>0?int(active+.5f):0);
}
// Albedo coordinates measured from att_filtr's original sidewall UVs:
// native +Y crown = (U,V)=(.976,.4995), UV scale 1/2048.
// Lettering faces the wearer (+Y/-Z), opposite the native yellow inscription.
// Verified against the decoded mesh in preview_filter_time_blender.py. The mesh
// supplies curvature, stereo, depth, lighting and the held/chest transform.
constexpr unsigned Size=1024, Left=960, Top=384, Width=64, Height=256;
inline void Paint(uint8_t* rgba,int seconds) {
    auto rect=[&](int x,int y,int w,int h,bool ink) {
        // Half-size around the accepted label centre (64,18), including its
        // backing. Round shared rectangle edges onto the texture pixel grid.
        const int x0=32+int(std::floor(x*.5f)),x1=32+int(std::floor((x+w)*.5f));
        const int y0=9+int(std::floor(y*.5f)),y1=9+int(std::floor((y+h)*.5f));
        for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){
            const unsigned u=unsigned(964+j),v=unsigned(576-i);
            auto*p=rgba+4*(v*Size+u);
            p[0]=ink?235:22;p[1]=ink?224:27;p[2]=ink?147:23;
            // Preserve native albedo alpha/material response.
        }
    };
    rect(-8,-3,144,42,false);
    static const unsigned masks[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    int digits[4]={-1,-1,-1,-1};
    if(seconds>=0&&seconds<6000){digits[0]=seconds/600;digits[1]=(seconds/60)%10;
        digits[2]=(seconds%60)/10;digits[3]=seconds%10;}
    const int offsets[]={0,30,74,104};
    for(unsigned d=0;d<4;++d){const int x=offsets[d];const unsigned m=digits[d]<0?0x40:masks[digits[d]];
        if(m&1)rect(x+3,0,18,4,true);
        if(m&2)rect(x+20,3,4,13,true);
        if(m&4)rect(x+20,20,4,13,true);
        if(m&8)rect(x+3,32,18,4,true);
        if(m&16)rect(x,20,4,13,true);
        if(m&32)rect(x,3,4,13,true);
        if(m&64)rect(x+3,16,18,4,true);
    }
    rect(64,9,4,4,true);rect(64,23,4,4,true);
}
}
