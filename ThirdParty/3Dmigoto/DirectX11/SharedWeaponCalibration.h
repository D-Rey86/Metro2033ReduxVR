#pragma once
#include "ControllerGripCalibration.h"

// One aim-local correction about the grasp point, shared by the entire arsenal.
// The rejected palm-local and older per-weapon files use different axes and
// must never be silently reinterpreted as this aiming-frame calibration.
namespace SharedWeaponCalibration {
using Offset=ControllerGripCalibration::Offset;
inline Offset Defaults() {
    Offset value;
    // Accepted common gun fit, in the named aim frame. Saved values replace
    // this complete correction rather than adding a second pitch adjustment.
    // Exact saved float32 angle for the accepted -5.40-degree fit.
    value.rotation[0]=-.0942477509f;
    value.Rebuild();return value;
}
inline bool Read(FILE* file,Offset& out) {
    if(!file)return false;
    unsigned version=0;Offset next;
    if(fscanf_s(file,"METRO_WEAPONAIM %u",&version)!=1||version!=1)return false;
    if(fscanf_s(file," %f %f %f %f %f %f",&next.position[0],&next.position[1],&next.position[2],
        &next.rotation[0],&next.rotation[1],&next.rotation[2])!=6||!next.Rebuild())return false;
    int c;
    while((c=std::fgetc(file))!=EOF)
        if(c!=' '&&c!='\r'&&c!='\n'&&c!='\t')return false;
    if(std::ferror(file))return false;
    out=next;return true;
}
inline bool Write(FILE* file,const Offset& value) {
    if(!file||!value.Valid())return false;
    if(std::fprintf(file,"METRO_WEAPONAIM 1\n%.9g %.9g %.9g %.9g %.9g %.9g\n",
        value.position[0],value.position[1],value.position[2],
        value.rotation[0],value.rotation[1],value.rotation[2])<0)return false;
    return std::fflush(file)==0&&!std::ferror(file);
}
struct State {
    Offset preview,committed;
    State():preview(Defaults()),committed(preview){}
    bool Load(FILE* file) {
        Offset next;if(!Read(file,next))return false;
        preview=committed=next;return true;
    }
    bool Save(FILE* file) {
        if(!Write(file,preview))return false;
        committed=preview;return true;
    }
};
}
