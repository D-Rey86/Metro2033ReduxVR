#pragma once
#include "HandFingerPose.h"
#include "ManualReloadAssets.h"
#include <cstdint>
namespace HandArticulation {
// Immutable measured rig, read once. Optional development assets never replace
// native poses if absent or malformed. No graphics resource is created here.
class Runtime {
    bool attempted_=false,ready_=false,authoredClosed_=false;
    HandFingerPose::Prepared prepared_={};
    HandFingerPose::FrameCache cache_;
public:
    bool Initialize(const wchar_t*path,unsigned expectedPalm,unsigned firstFinger=~0u){
        if(attempted_)return ready_;
        attempted_=true;
        if(firstFinger==~0u)firstFinger=expectedPalm==51?0:54;
        ManualReloadAssets::Reader file;if(!file.Open(path))return false;
        char tag[4];uint32_t count=0,palm=0,floats=0;
        HandFingerPose::Rig rig={};
        bool ok=file.Read(tag,4)&&file.Read(&count,4)&&file.Read(&palm,4)&&file.Read(&floats,4)
            &&(!std::memcmp(tag,"HFP1",4)||!std::memcmp(tag,"HFP2",4))
            &&count==15&&palm==expectedPalm&&floats<=1040;
        // HFP1 retains the native left-hand closed endpoint exactly. HFP2
        // explicitly supplies an authored free-hand endpoint. Equipment owners
        // reject free-hand input before this adapter is reached.
        if(ok)authoredClosed_=!std::memcmp(tag,"HFP2",4);
        if(ok){rig.count=count;rig.palmBaseRow=palm;ok=file.Read(&rig.bindPalm,48);}
        for(unsigned i=0;ok&&i<count;++i){
            auto &joint=rig.joints[i];
            ok=file.Read(&joint.baseRow,4)&&file.Read(&joint.digit,4)&&file.Read(&joint.parent,4)
                &&file.Read(&joint.bindLocal,48)&&file.Read(&joint.closedLocal,48)&&file.Read(&joint.inverseBindGlobal,48);
            // The caller supplies the geometry-audited palette layout. Never
            // infer a mesh family or admit arbitrary row numbers from the file.
            ok=ok&&joint.baseRow==firstFinger+i*3&&joint.digit==i/3;
        }
        if(ok)ok=file.HasTail(size_t(floats)*4);
        if(ok)ready_=HandFingerPose::Prepare(rig,prepared_);
        return ready_;
    }
    bool Apply(unsigned frame,const float curls[5],float*palette,size_t floats,bool exactClosed){
        return ready_&&cache_.Update(frame,prepared_,curls)
            &&cache_.ApplyTo(palette,floats,exactClosed&&!authoredClosed_);
    }
    // A separate owner can register an object-fitted closed endpoint once,
    // without changing the source rig or the ordinary free/throwable profiles.
    bool InitializeHolding(const wchar_t*path,unsigned palm,unsigned first,const float jointCurls[15],const float thumbRotation[12]=nullptr){
        if(attempted_)return ready_;
        if(!Initialize(path,palm,first))return false;
        ready_=false;
        if(!jointCurls||prepared_.count!=15)return false;
        HandFingerPose::Rig rig={};rig.count=prepared_.count;
        rig.palmBaseRow=prepared_.palmBaseRow;rig.bindPalm=prepared_.bindPalm;
        for(unsigned i=0;i<15;++i){
            if(!std::isfinite(jointCurls[i])||jointCurls[i]<0||jointCurls[i]>1)return false;
            rig.joints[i]=prepared_.joints[i].measured;
            rig.joints[i].closedLocal=HandFingerPose::Interpolate(prepared_.joints[i],jointCurls[i]);
        }
        if(thumbRotation){
            HandFingerPose::Affine rotation;std::memcpy(rotation.m,thumbRotation,sizeof(rotation.m));
            if(!HandFingerPose::Rigid(rotation)||rotation.m[3]!=0||rotation.m[7]!=0||rotation.m[11]!=0)return false;
            rig.joints[0].closedLocal=HandFingerPose::Multiply(rig.joints[0].closedLocal,rotation);
        }
        authoredClosed_=true;return ready_=HandFingerPose::Prepare(rig,prepared_);
    }
    bool Ready()const{return ready_;}
};
}
