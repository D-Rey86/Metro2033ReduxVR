#pragma once
#include "EquipmentLayout.h"
#include <cstdio>
#include <cctype>
namespace EquipmentLayout {
inline bool Valid(const Layout& layout){
    for(unsigned i=0;i<Count;++i)if(!ValidMount(layout.mounts[i])||layout.targets[i]>=TargetCount
        ||(layout.targets[i]==Backpack&&!BackpackItem(i))||!ValidMount(layout.backpackMounts[i])
        ||!ArmEquipment::Valid(layout.arms[i]))return false;
    return layout.targets[Revolver]==Body;
}
inline bool Read(FILE* file,Layout& out,unsigned* fileVersion=nullptr){
    if(!file)return false;Layout candidate;unsigned version=0;
    if(fscanf_s(file,"METRO_BODY_LAYOUT %u",&version)!=1||version<1||version>7)return false;
    const unsigned count=version==1?LegacyCount:version<4?ThrowableLayoutCount:version==4?MeleeLayoutCount:
        version<7?unsigned(Revolver):unsigned(Count);
    for(unsigned i=0;i<count;++i){unsigned id=~0u;
        if(fscanf_s(file," %u",&id)!=1||id!=i)return false;
        for(unsigned j=0;j<12;++j)if(fscanf_s(file," %f",&candidate.mounts[i][j])!=1)return false;
        if(version>=3){
            if(fscanf_s(file," %u %u",candidate.targets+i,&candidate.arms[i].segment)!=2)return false;
            if(version<6&&candidate.targets[i]>=Backpack)return false;
            for(unsigned j=0;j<12;++j)if(fscanf_s(file," %f",candidate.arms[i].local.m+j)!=1)return false;
            if(version>=6)for(float& v:candidate.backpackMounts[i])if(fscanf_s(file," %f",&v)!=1)return false;
        }
    }
    int c;do{c=fgetc(file);}while(c!=EOF&&std::isspace(c));
    if(c!=EOF||!Valid(candidate))return false;out=candidate;if(fileVersion)*fileVersion=version;return true;
}
inline bool Write(FILE* file,const Layout& layout){
    if(!file||!Valid(layout))return false;
    const Layout defaults;
    const bool extended=std::memcmp(layout.mounts[Revolver],defaults.mounts[Revolver],sizeof(layout.mounts[Revolver]))!=0;
    const unsigned count=extended?unsigned(Count):unsigned(Revolver);
    bool pack=extended;
    for(unsigned i=0;i<count;++i)
        pack=pack||layout.targets[i]==Backpack
            ||std::memcmp(layout.backpackMounts[i],defaults.backpackMounts[i],sizeof(layout.backpackMounts[i]))!=0;
    if(fprintf(file,"METRO_BODY_LAYOUT %u\n",extended?7u:pack?6u:5u)<=0)return false;
    for(unsigned i=0;i<count;++i){
        if(fprintf(file,"%u",i)<=0)return false;
        for(float v:layout.mounts[i])if(fprintf(file," %.9g",v)<=0)return false;
        if(fprintf(file," %u %u",layout.targets[i],layout.arms[i].segment)<=0)return false;
        for(float v:layout.arms[i].local.m)if(fprintf(file," %.9g",v)<=0)return false;
        if(pack)for(float v:layout.backpackMounts[i])if(fprintf(file," %.9g",v)<=0)return false;
        if(fprintf(file,"\n")<=0)return false;
    }
    return true;
}
}
