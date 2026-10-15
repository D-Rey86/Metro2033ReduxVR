#pragma once
#include "ControllerGripCalibration.h"

// One controller-palm-local correction shared by the entire arsenal. Legacy
// per-weapon files describe a different chart and must never be reinterpreted.
namespace SharedWeaponCalibration {
using Offset=ControllerGripCalibration::Offset;
inline bool Read(FILE* file,Offset& out) {
    if(!file)return false;
    unsigned version=0;Offset next;
    if(fscanf_s(file,"METRO_WEAPONPALM %u",&version)!=1||version!=1)return false;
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
    if(std::fprintf(file,"METRO_WEAPONPALM 1\n%.9g %.9g %.9g %.9g %.9g %.9g\n",
        value.position[0],value.position[1],value.position[2],
        value.rotation[0],value.rotation[1],value.rotation[2])<0)return false;
    return std::fflush(file)==0&&!std::ferror(file);
}
struct State {
    Offset preview,committed;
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
