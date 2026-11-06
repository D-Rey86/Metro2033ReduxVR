#pragma once
#include "EquipmentLayout.h"
#include <cstdio>
#include <cctype>
namespace EquipmentLayout {
inline bool Valid(const Layout& layout){
    for(unsigned i=0;i<Count;++i)if(!ValidMount(layout.mounts[i])||layout.targets[i]>=TargetCount||!ArmEquipment::Valid(layout.arms[i]))return false;
    return true;
}
inline bool Read(FILE* file,Layout& out,unsigned* fileVersion=nullptr){
    if(!file)return false;Layout candidate;unsigned version=0;
    if(fscanf_s(file,"METRO_BODY_LAYOUT %u",&version)!=1||version<1||version>5)return false;
    const unsigned count=version==1?LegacyCount:version<4?ThrowableLayoutCount:version==4?MeleeLayoutCount:Count;
    for(unsigned i=0;i<count;++i){unsigned id=~0u;
        if(fscanf_s(file," %u",&id)!=1||id!=i)return false;
        for(unsigned j=0;j<12;++j)if(fscanf_s(file," %f",&candidate.mounts[i][j])!=1)return false;
        if(version>=3){
            if(fscanf_s(file," %u %u",candidate.targets+i,&candidate.arms[i].segment)!=2)return false;
            for(unsigned j=0;j<12;++j)if(fscanf_s(file," %f",candidate.arms[i].local.m+j)!=1)return false;
        }
    }
    int c;do{c=fgetc(file);}while(c!=EOF&&std::isspace(c));
    if(c!=EOF||!Valid(candidate))return false;out=candidate;if(fileVersion)*fileVersion=version;return true;
}
inline bool Write(FILE* file,const Layout& layout){
    if(!file||!Valid(layout)||fprintf(file,"METRO_BODY_LAYOUT 5\n")<=0)return false;
    for(unsigned i=0;i<Count;++i){
        if(fprintf(file,"%u",i)<=0)return false;
        for(float v:layout.mounts[i])if(fprintf(file," %.9g",v)<=0)return false;
        if(fprintf(file," %u %u",layout.targets[i],layout.arms[i].segment)<=0)return false;
        for(float v:layout.arms[i].local.m)if(fprintf(file," %.9g",v)<=0)return false;
        if(fprintf(file,"\n")<=0)return false;
    }
    return true;
}
}
