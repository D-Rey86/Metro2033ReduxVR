#pragma once
#include "EquipmentGrabGeometry.h"
#include <cstdio>
#include <cctype>
namespace EquipmentGrab {
inline bool ReadSettings(FILE* file,Settings& out){
    if(!file)return false;
    Settings candidate;unsigned version=0;
    if(fscanf_s(file,"METRO_GRAB_SIZES %u",&version)!=1||version<1||version>4)return false;
    const unsigned count=version==1?EquipmentLayout::LegacyCount:version==2?EquipmentLayout::ThrowableLayoutCount:version==3?EquipmentLayout::MeleeLayoutCount:Count;
    for(unsigned i=0;i<count;++i){unsigned id=~0u;
        if(fscanf_s(file," %u",&id)!=1||id!=i)return false;
        for(unsigned axis=0;axis<3;++axis)if(fscanf_s(file," %f",&candidate.scale[i][axis])!=1)return false;
    }
    int c;do{c=fgetc(file);}while(c!=EOF&&std::isspace(c));
    if(c!=EOF||!Valid(candidate))return false;
    out=candidate;return true;
}
inline bool WriteSettings(FILE* file,const Settings& settings){
    if(!file||!Valid(settings)||fprintf(file,"METRO_GRAB_SIZES 4\n")<=0)return false;
    for(unsigned i=0;i<Count;++i)
        if(fprintf(file,"%u %.9g %.9g %.9g\n",i,settings.scale[i][0],settings.scale[i][1],settings.scale[i][2])<=0)return false;
    return true;
}
}
