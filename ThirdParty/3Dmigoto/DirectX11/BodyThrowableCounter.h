#pragma once
#include "BodyThrowableDisplay.h"
namespace BodyThrowableCounter {
struct Point {float x,y;};
// Bounded immutable glyph geometry. Rebuilt only after a count changes. Numeric
// stock is exact, including zero and all ten unsigned digits; no formatted logs.
class Glyph {
    Point points_[426]={};unsigned size_=0;std::uint32_t count_=0;bool ready_=false;
    void Quad(float x,float y,float w,float h){
        const Point p[6]={{x,y},{x+w,y},{x,y+h},{x,y+h},{x+w,y},{x+w,y+h}};
        for(auto v:p)points_[size_++]=v;
    }
public:
    void Set(std::uint32_t count){
        if(ready_&&count==count_)return;ready_=true;count_=count;size_=0;
        char text[11];const unsigned digits=BodyThrowableDisplay::CountText(count,text);
        // 18mm-high numerals, with a compact opaque backing only while near.
        constexpr float h=.018f,w=.009f,t=.0018f,step=.012f;
        const float start=-.5f*(digits*step-.003f);
        Quad(start-.003f,-.003f,digits*step+.003f,h+.006f);
        static const unsigned char segments[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        for(unsigned i=0;i<digits;++i){const float x=start+step*i;const unsigned mask=segments[text[i]-'0'];
            const float r[7][4]={{x+t,h-t,w-2*t,t},{x+w-t,h/2,t,h/2-t},{x+w-t,t,t,h/2-t},
                {x+t,0,w-2*t,t},{x,t,t,h/2-t},{x,h/2,t,h/2-t},{x+t,h/2-t/2,w-2*t,t}};
            for(unsigned s=0;s<7;++s)if(mask&(1u<<s))Quad(r[s][0],r[s][1],r[s][2],r[s][3]);
        }
    }
    const Point* Points()const{return points_;}unsigned Size()const{return size_;}
};
}
