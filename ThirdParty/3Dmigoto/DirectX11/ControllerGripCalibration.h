#pragma once
#include "ControllerGripPose.h"
#include <cstdio>
#include <algorithm>

namespace ControllerGripCalibration {
constexpr float Pi = 3.14159265358979323846f;
struct Offset {
    float position[3] = {};
    float rotation[3] = {};
    float local[12] = {1,0,0,0,0,1,0,0,0,0,1,0};
    bool Valid() const {
        for (unsigned i=0;i<3;++i)
            if (!std::isfinite(position[i]) || std::fabs(position[i])>.75f
                || !std::isfinite(rotation[i]) || std::fabs(rotation[i])>Pi) return false;
        return true;
    }
    bool Rebuild() {
        if (!Valid()) return false;
        const float sx=std::sin(rotation[0]),cx=std::cos(rotation[0]);
        const float sy=std::sin(rotation[1]),cy=std::cos(rotation[1]);
        const float sz=std::sin(rotation[2]),cz=std::cos(rotation[2]);
        const float m[12]={cz*cy,cz*sy*sx-sz*cx,cz*sy*cx+sz*sx,position[0],
            sz*cy,sz*sy*sx+cz*cx,sz*sy*cx-cz*sx,position[1],
            -sy,cy*sx,cy*cx,position[2]};
        std::memcpy(local,m,sizeof(local));
        return ControllerGripPose::Rigid(local);
    }
    bool Adjust(bool angular, int axis, float delta) {
        if(axis<0 || axis>=3 || !std::isfinite(delta)) return false;
        float* values=angular?rotation:position;
        const float limit=angular?Pi:.75f;
        values[axis]=(std::max)(-limit,(std::min)(limit,values[axis]+delta));
        return Rebuild();
    }
    bool Apply(const float headFromGrip[12],float out[12]) const {
        if(!out || !ControllerGripPose::Rigid(headFromGrip)) return false;
        // Translation and rotation are local to the supplied runtime grip.
        // Default identity follows every controller without a hardware offset.
        NativeVisualReplay::MountMultiply(headFromGrip,local,out);
        return ControllerGripPose::Rigid(out);
    }
};
// Versioned storage cannot accidentally read the old head/raw-controller files.
// Parse the entire document into temporary values before accepting either hand.
inline bool Read(FILE* file,Offset out[2]) {
    if(!file || !out) return false;
    unsigned version=0;Offset next[2];
    if(fscanf_s(file,"METRO_HANDGRIP %u",&version)!=1 || version!=1) return false;
    for(unsigned h=0;h<2;++h) {
        auto& n=next[h];
        if(fscanf_s(file," %f %f %f %f %f %f",&n.position[0],&n.position[1],&n.position[2],
            &n.rotation[0],&n.rotation[1],&n.rotation[2])!=6 || !n.Rebuild()) return false;
    }
    int c;
    while((c=std::fgetc(file))!=EOF)
        if(c!=' ' && c!='\r' && c!='\n' && c!='\t') return false;
    if(std::ferror(file)) return false;
    out[0]=next[0];out[1]=next[1];return true;
}
inline bool Write(FILE* file,const Offset offsets[2]) {
    if(!file || !offsets || !offsets[0].Valid() || !offsets[1].Valid()) return false;
    if(std::fprintf(file,"METRO_HANDGRIP 1\n")<0) return false;
    for(unsigned h=0;h<2;++h) {
        const auto& n=offsets[h];
        if(std::fprintf(file,"%.9g %.9g %.9g %.9g %.9g %.9g\n",n.position[0],n.position[1],n.position[2],
            n.rotation[0],n.rotation[1],n.rotation[2])<0) return false;
    }
    return std::fflush(file)==0 && !std::ferror(file);
}
// Menu previews remain independent. Applying one hand never commits the other
// hand's unsaved preview. Runtime reads use the cached local matrix.
struct State {
    Offset preview[2], committed[2];
    bool Load(FILE* file) {
        Offset next[2];if(!Read(file,next))return false;
        for(unsigned h=0;h<2;++h) preview[h]=committed[h]=next[h];
        return true;
    }
    bool Save(FILE* file,unsigned hand) {
        if(hand>=2) return false;
        Offset next[2]={committed[0],committed[1]};next[hand]=preview[hand];
        if(!Write(file,next)) return false;
        committed[hand]=next[hand];return true;
    }
};
}
