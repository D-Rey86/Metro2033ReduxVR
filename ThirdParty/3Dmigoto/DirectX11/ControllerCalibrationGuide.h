#pragma once
#include "ControllerGripPose.h"

// Generic outline in metres around the runtime's grip origin. It is only a
// visual reference. Calibration still uses the original unmodified pose data.
namespace ControllerCalibrationGuide {
template<class Lines>
bool Build(const float grip[12],float scale,bool left,bool namedGrip,Lines& lines) {
    if(!grip || !ControllerGripPose::Rigid(grip) || !std::isfinite(scale) || scale<=0)return false;
    struct Point {float x,y,z;};
    const float blue[]={.06f,.68f,1.f}, light[]={.54f,.94f,1.f}, gold[]={1.f,.51f,.08f};
    auto vertex=[&](Point p,float out[3]){
        // The outline was authored with +Y along the handle toward the controls.
        // In grip space that direction is -Z and the trigger faces -Y.
        // A raw device origin has driver-specific axes. Keep its original outline.
        if(namedGrip)p=Point{p.x,p.z,-p.y};
        for(unsigned r=0;r<3;++r){
            const float* row=grip+4*r;
            out[r]=(row[0]*p.x+row[1]*p.y+row[2]*p.z+row[3])*(r==2?-scale:scale);
        }
    };
    auto line=[&](Point a,Point b,const float* color){
        float from[3],to[3];vertex(a,from);vertex(b,to);lines.Line(from,to,color);
    };
    constexpr float xy[][2]={{1,0},{.866f,.5f},{.5f,.866f},{0,1},{-.5f,.866f},{-.866f,.5f},
        {-1,0},{-.866f,-.5f},{-.5f,-.866f},{0,-1},{.5f,-.866f},{.866f,-.5f}};
    auto ring=[](Point center,float width,float depth,const float* v){
        return Point{center.x+width*v[0],center.y,center.z+depth*v[1]};
    };
    const float side=left?-1.f:1.f;
    const float stickSide=namedGrip?side:-side;
    const Point base={0,-.066f,.015f},neck={0,.029f,-.006f},face={0,.048f,-.012f};
    const Point stick={.012f*stickSide,.054f,-.018f};
    for(unsigned i=0;i<12;++i){
        const auto a=xy[i],b=xy[(i+1)%12];
        auto loop=[&](Point c,float x,float z,const float* color){
            line(ring(c,x,z,a),ring(c,x,z,b),color);
        };
        loop(base,.015f,.017f,blue);
        loop(neck,.019f,.021f,blue);
        loop(face,.033f,.035f,light);
        loop(stick,.009f,.009f,light);
        loop({-.012f*stickSide,.05f,-.005f},.005f,.005f,blue);
        loop({-.014f*stickSide,.05f,-.022f},.005f,.005f,blue);
        if(i%3==0){
            line(ring(base,.015f,.017f,a),ring(neck,.019f,.021f,a),blue);
            line(ring(neck,.019f,.021f,a),ring(face,.033f,.035f,a),blue);
        }
    }
    for(const float x:{-.008f,.008f}){
        line({x,.041f,-.040f},{x,.018f,-.039f},light);
        line({x,.018f,-.039f},{x,.009f,-.025f},light);
    }
    line({-.008f,.018f,-.039f},{.008f,.018f,-.039f},light);
    line({-.009f,0,0},{.009f,0,0},gold);
    line({0,-.009f,0},{0,.009f,0},gold);
    line({0,0,-.009f},{0,0,.009f},gold);
    return true;
}
}
