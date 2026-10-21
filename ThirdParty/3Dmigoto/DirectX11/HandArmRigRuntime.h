#pragma once
#include "HandArmRigData.h"
#include <cstdio>

namespace HandArmRigData {
// Owner calls Initialize at asset acquisition, Reset only on invalidation.
// Missing/malformed optional assets leave native rendering authoritative.
class Runtime {
    bool attempted_=false,ready_=false;
    Rig rig_={};
public:
    bool Initialize(const wchar_t* path,const unsigned char meshSHA[32],
        const unsigned char skeletonSHA[32]){
        if(attempted_)return ready_;
        attempted_=true;
        if(!path||!meshSHA||!skeletonSHA)return false;
        FILE* file=nullptr;if(_wfopen_s(&file,path,L"rb")||!file)return false;
        unsigned char bytes[ByteWidth];
        const bool complete=std::fread(bytes,1,sizeof(bytes),file)==sizeof(bytes)
            &&std::fgetc(file)==EOF&&!std::ferror(file);
        std::fclose(file);
        ready_=complete&&Decode(bytes,sizeof(bytes),meshSHA,skeletonSHA,rig_);
        return ready_;
    }
    const Rig* Get()const{return ready_?&rig_:nullptr;}
    void Reset(){attempted_=ready_=false;rig_={};}
};
}
