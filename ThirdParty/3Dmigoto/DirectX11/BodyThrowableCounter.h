#pragma once
#include "BodyThrowableGeometry.h"
namespace BodyThrowableCounter {
struct Point {float x,y;};

// Resolve once for both eyes. The broad handle faces are normal to mount X.
// The flat part between packed Z -195 and -118 spans packed Y -40 to +37.
// MeshToMount centres the knife on (-.5, -9.5, -.5) and maps -Z to mount Y.
struct Label {
    float centre[3],right[3],up[3];
    void Place(const float m[12],bool knife,float width){
        constexpr float unit=3.f/8192.f;
        const unsigned normal=knife?0:2,across=knife?2:0;
        const float facing=m[normal]*m[3]+m[4+normal]*m[7]+m[8+normal]*m[11];
        const float side=facing>0?-1.f:1.f;
        // Packed X -10 to +9 on the grip. At zero stock use the holder
        // itself, whose packed Z extends 75 units either side of centre.
        const float depth=knife?side*9.5f*unit:BodyThrowableGeometry::HolderBacking(0)+side*75.f*unit;
        const float scale=width>74.f*unit?74.f*unit/width:1.f;
        for(unsigned i=0;i<3;++i){
            const float* row=m+4*i;
            centre[i]=row[3]+depth*row[normal]+(knife?unit*(156.f*row[1]+8.f*row[2]):0.f);
            up[i]=row[1];
            right[i]=row[across]*scale;
        }
        // Choose winding using the eye midpoint, including mirrored mounts.
        const float winding=centre[0]*(right[1]*up[2]-right[2]*up[1])
            +centre[1]*(right[2]*up[0]-right[0]*up[2])
            +centre[2]*(right[0]*up[1]-right[1]*up[0]);
        if(winding<0)for(float& v:right)v=-v;
    }
    void Transform(Point p,float out[3])const{
        for(unsigned i=0;i<3;++i)out[i]=centre[i]+right[i]*p.x+up[i]*(p.y-.009f);
    }
};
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
    float Width()const{return points_[1].x-points_[0].x;}
    const Point* Points()const{return points_;}unsigned Size()const{return size_;}
};
}
