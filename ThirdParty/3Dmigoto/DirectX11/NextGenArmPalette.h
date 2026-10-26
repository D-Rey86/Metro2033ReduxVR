#pragma once
#include "ControllerGripPose.h"
#include <cstdint>

namespace NextGenArmPalette {
// Audited hands use eighteen, twenty, twenty-one or twenty-three bones per side. Transport the complete left
// island, including palm/fingers; the existing arm solver later replaces
// only its two forearm deformers. No right-side or payload row is changed.
inline bool Left(float palette[964],const float submittedParent[12],const float leftParent[12],unsigned bones=18) {
    if(!palette||(bones!=18&&bones!=20&&bones!=21&&bones!=23)||!ControllerGripPose::Rigid(submittedParent)||!ControllerGripPose::Rigid(leftParent)) return false;
    float inverse[12],delta[12],staged[23][12];
    if(!NativeVisualReplay::MountInverse(submittedParent,inverse)) return false;
    NativeVisualReplay::MountMultiply(inverse,leftParent,delta);
    if(!ControllerGripPose::Rigid(delta)) return false;
    for(unsigned bone=0;bone<bones;++bone) {
        const float* source=palette+4+bone*12;
        if(!ControllerGripPose::Rigid(source)) return false;
        NativeVisualReplay::MountMultiply(delta,source,staged[bone]);
        if(!ControllerGripPose::Rigid(staged[bone])) return false;
    }
    std::memcpy(palette+4,staged,bones*48);return true;
}

// A combined NextGen draw has one shared instance. Move the complete left
// island into the constrained parent chart and publish its matching IK wrist
// together. Replacing forearm channels alone cannot move palm/finger rows.
inline bool Contact(float palette[964],const float parent[12],const float constrainedParent[12],
    const float reference[12],unsigned bones,float wrist[12]){
    if(!palette||!parent||!constrainedParent||!reference||!wrist
        ||!ControllerGripPose::Rigid(reference)||!ControllerGripPose::Rigid(constrainedParent))return false;
    float target[12];NativeVisualReplay::MountMultiply(constrainedParent,reference,target);
    if(!ControllerGripPose::Rigid(target)||!Left(palette,parent,constrainedParent,bones))return false;
    std::memcpy(wrist,target,48);return true;
}
// The native combined palette stores the complete right island immediately
// after the equally sized left island. Preserve the left, header and payload.
inline bool Right(float palette[964],const float parent[12],const float target[12],unsigned bones){
    if(!palette||(bones!=18&&bones!=23)||!ControllerGripPose::Rigid(parent)
        ||!ControllerGripPose::Rigid(target))return false;
    float inverse[12],delta[12],staged[23][12];
    if(!NativeVisualReplay::MountInverse(parent,inverse))return false;
    NativeVisualReplay::MountMultiply(inverse,target,delta);
    if(!ControllerGripPose::Rigid(delta))return false;
    for(unsigned bone=0;bone<bones;++bone){
        const float* source=palette+4+(bones+bone)*12;
        if(!ControllerGripPose::Rigid(source))return false;
        NativeVisualReplay::MountMultiply(delta,source,staged[bone]);
        if(!ControllerGripPose::Rigid(staged[bone]))return false;
    }
    std::memcpy(palette+4+bones*12,staged,bones*48);return true;
}
template<unsigned Rows> class History {
    static_assert(Rows==24||Rows==108||Rows==120||Rows==126||Rows==138,"Only audited NextGen sleeve/hand rows");
    float native_[Rows*4]={},submitted_[Rows*4]={},parent_[12]={};
    unsigned frame_=~0u,recenter_=0;
    uint64_t epoch_=0,generation_=0;
    bool valid_=false;
public:
    void Reset(){valid_=false;}
    bool Previous(const float* previous,const float parent[12],unsigned frame,
        uint64_t epoch,uint64_t generation,unsigned recenter,float* out)const {
        if(!valid_||!previous||!parent||!out||!epoch||!generation
            ||frame_==~0u||frame_+1u!=frame||epoch_!=epoch||generation_!=generation
            ||recenter_!=recenter||std::memcmp(previous,native_,sizeof(native_))
            ||std::memcmp(parent,parent_,sizeof(parent_))) return false;
        std::memcpy(out,submitted_,sizeof(submitted_));return true;
    }
    void Store(const float* current,const float* submitted,const float parent[12],
        unsigned frame,uint64_t epoch,uint64_t generation,unsigned recenter) {
        valid_=false;
        if(!current||!submitted||!parent||!epoch||!generation
            ||!NativeVisualReplay::MountFinite(current,Rows*4)
            ||!NativeVisualReplay::MountFinite(submitted,Rows*4)
            ||!ControllerGripPose::Rigid(parent)) return;
        std::memcpy(native_,current,sizeof(native_));std::memcpy(submitted_,submitted,sizeof(submitted_));
        std::memcpy(parent_,parent,sizeof(parent_));frame_=frame;epoch_=epoch;
        generation_=generation;recenter_=recenter;valid_=true;
    }
};
}
