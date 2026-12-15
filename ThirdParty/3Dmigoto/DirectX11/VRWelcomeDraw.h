#pragma once
#include "VRTips.h"

namespace VRWelcome {
// Pixel coordinates in the existing settings panel. Geometry is generated
// once and the compositor keeps the same texture for the whole wait.
template<class Measure, class Label, class Vertex>
void Paint(Measure measure, Label label, Vertex vertex) {
    using VRTips::Color;
    constexpr Color black{.022f,.027f,.031f}, iron{.112f,.126f,.131f},
        shade{.058f,.071f,.079f}, edge{.28f,.29f,.276f}, white{.956f,.926f,.84f},
        paper{.87f,.853f,.79f}, red{.83f,.223f,.09f}, amber{1.f,.55f,.24f};
    const auto box=[&](float x,float y,float w,float h,Color c) {
        vertex(x,y,c);vertex(x+w,y,c);vertex(x+w,y+h,c);
        vertex(x,y,c);vertex(x+w,y+h,c);vertex(x,y+h,c);
    };
    const auto line=[&](float x,float y,float r,float b,float w,Color c) {
        const float a=r-x,d=b-y,k=.5f*w/std::sqrt(a*a+d*d);
        const float dx=-d*k,dy=a*k;
        vertex(x+dx,y+dy,c);vertex(r+dx,b+dy,c);vertex(r-dx,b-dy,c);
        vertex(x+dx,y+dy,c);vertex(r-dx,b-dy,c);vertex(x-dx,y-dy,c);
    };
    const auto arc=[&](float x,float y,float r,float w,Color c,int count) {
        float u=r,v=0;
        for(int i=0;i<count;++i) {
            const float a=.995184727f*u-.09801714f*v,b=.09801714f*u+.995184727f*v;
            line(x+u,y-v,x+a,y-b,w,c);
            u=a;v=b;
        }
    };
    const auto text=[&](const char* s,float x,float y,float h,float limit,Color c,bool center=false) {
        float width=measure(s,h);
        if(width>limit) { h*=limit/width; width=limit; }
        label(s,center?x-width*.5f:x,y,h,c);
    };
    box(0,0,2048,2048,black);
    // Tunnel ribs and parallel rails behind the enamel station sign.
    for(float r : {940.f,825.f,702.f,604.f,517.f,442.f}) {
        arc(1024,990,r,30,shade,32);
        arc(1024,990,r-14,3,iron,32);
        for(float x : {1024-r,1024+r}) box(x-15,990,30,548,shade);
    }
    for(int i=0;i<10;++i) {
        const float y=1490+float(i*i)*6.6f;
        box(72,y,1904,8.f+float(i)*2.f,shade);
    }
    for(float side : {-1.f,1.f}) {
        line(1024,1330,1024+side*612,2048,26,iron);
        line(1024,1330,1024+side*596,2048,4,edge);
        for(int i=0;i<7;++i) {
            const float x=1024+side*(180+103*i);
            box(x-16,244,32,5,edge);
        }
    }
    box(156,202,1736,307,shade);
    box(156,202,1736,10,red);
    box(156,509,1736,4,edge);
    for(float x : {172.f,1859.f})for(float y : {230.f,475.f}) {
        box(x,y,16,16,black); box(x+2,y+2,12,6,edge);
    }
    text("Metro 2033 Redux VR Mod",1028,243,158,1570,black,true);
    text("Metro 2033 Redux VR Mod",1024,237,158,1570,white,true);
    text("By D-Rey",1024,404,83,750,amber,true);
    box(156,564,1736,1020,shade);
    box(156,564,1736,3,edge);
    box(156,1581,1736,3,edge);
    line(237,812,237,1326,6,red);
    for(float y : {812.f,1107.f,1326.f}) {
        arc(237,y,19,8,red,64);
        box(226,y-11,22,22,shade);
    }
    text("Thank you for playing my mod for this amazing game!",1024,615,76,1586,white,true);
    box(219,734,1609,3,iron);
    text("Please go through the VR Menu located in the game's",295,777,69,1509,paper);
    text("Options screen (Main Menu and Pause Menu) to set up",295,862,69,1509,paper);
    text("the game the way you want to play it.",295,947,69,1509,paper);
    text("Open VR Menu > Tips for help with controls.",295,1072,69,1509,white);
    text("The last tip covers diagnostics and sending logs.",295,1157,69,1509,white);
    text("You can test every gun, attachment, and manual",295,1291,69,1509,paper);
    text("reloading in the Firing Range located in the Chapters",295,1376,69,1509,paper);
    text("selection screen.",295,1461,69,1509,paper);
    box(1103,1640,789,145,iron);
    box(1103,1640,12,145,red);
    for(int i=0;i<3;++i) {
        const float x=1153.f+23.f*i;
        line(x,1691,x+14,1712,7,amber);
        line(x+14,1712,x,1733,7,amber);
    }
    text("Press A to Continue",1551,1674,76,600,white,true);
}
}
