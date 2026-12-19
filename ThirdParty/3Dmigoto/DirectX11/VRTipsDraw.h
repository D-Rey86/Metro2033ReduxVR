#pragma once
#include "VRTips.h"
#include <cmath>
#include <string>
#include <cstdio>

namespace VRTips {
struct Color { float r,g,b; };
constexpr Color charcoal{.088f,.092f,.086f}, ink{.125f,.118f,.094f}, cream{.948f,.918f,.835f},
    muted{.34f,.324f,.28f}, paper{.875f,.836f,.74f}, rule{.717f,.674f,.58f},
    rust{.596f,.185f,.073f}, amber{1.f,.64f,.27f}, ivory{.99f,.98f,.95f};

// All positions are pixels of the existing 2048-square VR panel. The controller
// drawings share the UI vertex buffer. The public face letters never mirror.
template<class Measure,class Label,class Vertex>
void Paint(int selected,const Preferences& p,Measure measure,Label label,Vertex v) {
    const auto box=[&](float x,float y,float w,float h,Color c) {
        v(x,y,c); v(x+w,y,c); v(x+w,y+h,c);
        v(x,y,c); v(x+w,y+h,c); v(x,y+h,c);
    };
    const auto line=[&](float x,float y,float xx,float yy,float w,Color c) {
        const float dx=xx-x,dy=yy-y, t=w*.5f/std::sqrt(dx*dx+dy*dy);
        const float a=-dy*t,b=dx*t;
        v(x+a,y+b,c);v(xx+a,yy+b,c);v(xx-a,yy-b,c);
        v(x+a,y+b,c);v(xx-a,yy-b,c);v(x-a,y-b,c);
    };
    const auto disk=[&](float x,float y,float w,float h,Color c,int n=24) {
        const float step=6.283185307f/n,cs=std::cos(step),sn=std::sin(step);
        float a=1,b=0;
        for(int k=0;k<n;++k) {
            v(x,y,c);v(x+w*a,y+h*b,c);
            const float ax=a*cs-b*sn;
            b=a*sn+b*cs;a=ax;
            v(x+w*a,y+h*b,c);
        }
    };
    const auto fit=[&](const char* s,float x,float y,float limit,float h,Color c,bool center=false) {
        const float w=measure(s,h);
        if(w>limit)h*=limit/w;
        label(s,center?x-.5f*measure(s,h):x,y,h,c);
    };
    const auto paragraph=[&](const char* s,float x,float y,float w) {
        std::string row;
        while(*s) {
            const auto start=s;
            while(*s&&*s!=' ')++s;
            std::string next=row;
            if(!next.empty())next+=' ';
            next.append(start,s);
            if(!row.empty()&&measure(next.c_str(),52)>w) {
                label(row.c_str(),x,y,52,ink);
                y+=63;
                row.assign(start,s);
            } else row.swap(next);
            if(*s)++s;
        }
        if(!row.empty())label(row.c_str(),x,y,52,ink);
    };
    const auto topic=Topic(selected,p);
    constexpr int visible=12;
    const int first=selected<6?0:selected-5>Count-visible?Count-visible:selected-5;
    box(46,152,1956,1744,charcoal);
    box(46,152,1956,9,rust);
    box(60,300,1928,1460,cream);
    box(60,300,556,1460,paper);
    box(615,300,3,1460,rule);
    fit("VR MENU    /    TIPS",103,195,485,66,cream);
    fit(topic.section,665,211,650,43,amber);
    char number[40];
    sprintf_s(number,"%02d   /   %02d",selected+1,Count);
    fit(number,1800,203,301,49,cream,true);
    fit("TOPICS",108,345,345,43,muted);
    if(first)fit("MORE  ^",413,349,159,34,rust);
    for(int n=0;n<visible;++n) {
        const int i=first+n;
        const float y=418.f+n*104.f;
        const bool active=i==selected;
        if(active) {box(74,y,527,96,charcoal);box(74,y,9,96,amber);}
        else box(104,y+97,470,2,rule);
        fit(Topic(i,p).name,107,y+20,471,49,active?ivory:ink);
    }
    if(first+visible<Count)fit("MORE  v",413,1685,159,34,rust);
    fit(p.pad?"D-PAD   UP / DOWN":"LEFT STICK   UP / DOWN",104,1804,535,41,amber);
    fit("Hold to scroll",672,1804,520,41,cream);
    fit("B    Back",1812,1797,256,53,ivory,true);
    fit(topic.name,671,337,1260,79,ink);
    box(675,455,1260,4,rust);
    if(selected>1) {
        const Block blocks[]={topic.a,topic.b,topic.c};
        for(int i=0;i<3;++i) {
            const float y=527.f+i*392.f;
            if(i)box(675,y-40,1260,2,rule);
            sprintf_s(number,"%02d",i+1);
            box(676,y+5,83,67,rust);
            fit(number,717,y+10,73,49,ivory,true);
            fit(blocks[i].heading,796,y,1129,62,ink);
            paragraph(blocks[i].body,678,y+104,1247);
        }
        return;
    }
    const bool leftMode=selected==1;
    const char* chord=leftMode?"Right Trigger + L3 (press left stick)":p.swap?
        "Left Trigger + L3 (press left stick)":"Left Trigger + R3 (press right stick)";
    const auto controller=[&](bool left) {
        const bool main=left==leftMode, move=left!=p.swap;
        const float cx=left?975.f:1629.f, cy=742.f,side=left?1.f:-1.f;
        const auto x=[&](float u){return cx+side*u;};
        fit(left?"LEFT CONTROLLER":"RIGHT CONTROLLER",cx,492,599,43,rust,true);
        const Color shadow{.676f,.634f,.553f},base{.738f,.751f,.743f},
            body{.929f,.93f,.908f},dark{.208f,.206f,.20f},face{.29f,.29f,.287f},
            rubber{.11f,.11f,.114f},rim{.445f,.448f,.434f};
        // Curved handle, rear trigger and side grip, in front view.
        disk(x(-23),cy+247,84,32,shadow);
        line(x(0),cy+44,x(-27),cy+208,145,base);
        disk(x(-27),cy+208,72,61,base);
        line(x(-5),cy+42,x(-33),cy+202,132,body);
        disk(x(-32),cy+204,66,57,body);
        line(x(-54),cy+112,x(-68),cy+216,11,ivory);
        disk(x(79),cy+75,38,58,base);
        disk(x(80),cy+70,31,53,ivory);
        line(x(62),cy+137,x(49),cy+193,18,base);
        line(x(63),cy+137,x(50),cy+192,10,ivory);
        disk(cx,cy+10,151,137,base,48);
        disk(cx,cy+6,150,134,ivory,48);
        disk(cx,cy,149,134,rubber,48);
        disk(cx,cy-3,146,129,dark,48);
        disk(cx,cy-7,144,125,face,48);
        disk(x(-54),cy-32,55,54,dark);
        disk(x(-55),cy-36,50,50,rubber);
        disk(x(-56),cy-41,45,44,rim);
        disk(x(-56),cy-40,42,41,dark);
        disk(x(-56),cy-40,34,33,rubber);
        disk(x(-56),cy-39,32,31,dark);
        const auto key=[&](float u,float dy,const char* name) {
            disk(x(u),cy+dy+3,31,31,rubber);
            disk(x(u),cy+dy,29,29,rim);
            disk(x(u),cy+dy-1,27,27,dark);
            fit(name,x(u),cy+dy-24,48,42,ivory,true);
        };
        key(64,-35,left?"Y":"B");
        key(25,41,left?"X":"A");
        disk(x(-65),cy+64,25,25,rubber);
        disk(x(-65),cy+63,23,23,dark);
        if(left)for(int j=-1;j<=1;++j)box(x(-65)-12,cy+62+j*7.f,24,3,ivory);
        else {
            disk(x(-65),cy+63,12,12,ivory,24);
            disk(x(-65),cy+63,8,8,dark,24);
        }
        const auto point=[&](const char* word,float u,float dy,float px,float py) {
            line(x(u),cy+dy,x(px),cy+py,3.5f,rust);
            disk(x(px),cy+py,7,7,amber,12);
            fit(word,x(u),cy+dy-43,141,38,ink,true);
        };
        point("Stick",-217,-81,-87,-54);
        point("Trigger",215,100,99,98);
        point("Grip",183,199,59,169);
        point(left?"Menu":"System",-212,117,-83,77);
        const char* turn=p.stickJump?"Turn / up jump / down crouch":"Turn";
        // L3/R3 name the physical sticks. Swap Sticks moves their actions.
        const char* action=p.manual?"Drop mag / open or close gun":"Manual reload off";
        const bool splitX=left && leftMode && p.manual;
        float y=1030;
        const auto row=[&](const char* button,const char* value,const char* second=nullptr) {
            const float height=(splitX||(!main&&p.manual&&!p.triggerGrab))?68.f:77.f;
            box(cx-300,y,600,2,rule);
            fit(button,cx-289,y+(second?32.f:12.f),133,44,rust);
            fit(value,cx-143,y+(second?6.f:12.f),437,44,ink);
            if(second)fit(second,cx-143,y+52,437,44,ink);
            y+=height+(second?40.f:0.f);
        };
        row("Stick",move?"Move":turn);
        row(left?"L3":"R3",move?"Sprint":action);
        if(main)row("Trigger","Fire / use item in hand");
        else row("Trigger","Night vision gesture",p.manual&&p.triggerGrab?"Pump / reload grab":"Pump Grab");
        if(main)row("Grip","Use / holster /","Unholster / grab");
        else row("Grip","Use / grab / support",p.manual&&!p.triggerGrab?"Reload grab":nullptr);
        if(splitX) {
            row("X tap",action);
            row("X hold","Auto reload");
        } else if(left)row("X","Reload");
        else row("A",p.stickJump?"Select in menus":"Jump / select");
        row(left?"Y":"B",left?"Cycle weapons":(p.stickJump?"Back in menus":"Crouch / back"));
        row(left?"Menu":"System",left?"Pause if available":"Headset menu");
    };
    box(1302,493,2,1099,rule);
    controller(true);controller(false);
    box(674,1632,1262,85,paper);
    fit("PAUSE",701,1650,205,45,rust);
    fit(chord,946,1649,976,46,ink);
}
template<class Measure,class Label,class Vertex>
void Draw(int page,Measure measure,Label label,Vertex v) {
    Paint(page,Current(),measure,label,v);
}
} // namespace VRTips
