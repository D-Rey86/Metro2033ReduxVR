#pragma once
#include "HandFingerPose.h"
#include <cstdio>
#include <cstdint>
namespace HandArticulation {
// Immutable measured rig, read once. Optional development assets never replace
// native poses if absent or malformed. No graphics resource is created here.
class Runtime {
    bool attempted_=false,ready_=false,authoredClosed_=false;
    HandFingerPose::Prepared prepared_={};
    HandFingerPose::FrameCache cache_;
    static bool Read(FILE*file,void*data,size_t bytes){return std::fread(data,1,bytes,file)==bytes;}
public:
    bool Initialize(const wchar_t*path,unsigned expectedPalm,unsigned firstFinger=~0u){
        if(attempted_)return ready_;
        attempted_=true;
        if(firstFinger==~0u)firstFinger=expectedPalm==51?0:54;
        FILE *file=nullptr;if(_wfopen_s(&file,path,L"rb")||!file)return false;
        char tag[4];uint32_t count=0,palm=0,floats=0;
        HandFingerPose::Rig rig={};
        bool ok=Read(file,tag,4)&&Read(file,&count,4)&&Read(file,&palm,4)&&Read(file,&floats,4)
            &&(!std::memcmp(tag,"HFP1",4)||!std::memcmp(tag,"HFP2",4))
            &&count==15&&palm==expectedPalm&&floats<=1040;
        // HFP1 retains the native left-hand closed endpoint exactly. HFP2
        // explicitly supplies an authored free-hand endpoint. Equipment owners
        // reject free-hand input before this adapter is reached.
        if(ok)authoredClosed_=!std::memcmp(tag,"HFP2",4);
        if(ok){rig.count=count;rig.palmBaseRow=palm;ok=Read(file,&rig.bindPalm,48);}
        for(unsigned i=0;ok&&i<count;++i){
            auto &joint=rig.joints[i];
            ok=Read(file,&joint.baseRow,4)&&Read(file,&joint.digit,4)&&Read(file,&joint.parent,4)
                &&Read(file,&joint.bindLocal,48)&&Read(file,&joint.closedLocal,48)&&Read(file,&joint.inverseBindGlobal,48);
            // The caller supplies the geometry-audited palette layout. Never
            // infer a mesh family or admit arbitrary row numbers from the file.
            ok=ok&&joint.baseRow==firstFinger+i*3&&joint.digit==i/3;
        }
        if(ok){
            const long current=std::ftell(file);
            ok=current>=0&&!std::fseek(file,0,SEEK_END)
                &&std::ftell(file)==current+long(floats)*4;
        }
        std::fclose(file);
        if(ok)ready_=HandFingerPose::Prepare(rig,prepared_);
        return ready_;
    }
    bool Apply(unsigned frame,const float curls[5],float*palette,size_t floats,bool exactClosed){
        return ready_&&cache_.Update(frame,prepared_,curls)
            &&cache_.ApplyTo(palette,floats,exactClosed&&!authoredClosed_);
    }
    bool Ready()const{return ready_;}
};
}
