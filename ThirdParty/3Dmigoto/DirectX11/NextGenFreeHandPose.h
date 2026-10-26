#pragma once
#include "ControllerGripPose.h"
#include <cstdio>
#include <cstdint>

namespace NextGenFreeHandPose {
// This is the same authored normal hand geometry/pose as the Legacy path.
// Optional developer overrides retain their pose but cannot qualify the
// calibrated contact box or the standard finger articulation profile.
inline const float (&ApprovedRows())[18][12] {
    static const float rows[18][12]={
#include "PreferredLeftHandPoseRows.inl"
    };
    return rows;
}
class Pose {
    float rows_[18][12]={},inversePalm_[12]={};
    bool attempted_=false,ready_=false,approved_=false;
public:
    bool Initialize(const char* path="vr_left_hand_pose.bin") {
        if(attempted_)return ready_;
        attempted_=true;std::memcpy(rows_,ApprovedRows(),sizeof(rows_));
        FILE* file=nullptr;
        if(path&&!fopen_s(&file,path,"rb")&&file){
            uint32_t magic=0;float candidate[18][12];
            const bool loaded=std::fread(&magic,4,1,file)==1&&magic==0x4C485031
                &&std::fread(candidate,sizeof(candidate),1,file)==1;
            std::fclose(file);
            if(loaded){
                bool valid=true;for(const auto& row:candidate)valid=ControllerGripPose::Rigid(row)&&valid;
                if(valid)std::memcpy(rows_,candidate,sizeof(rows_));
            }
        }
        approved_=!std::memcmp(rows_,ApprovedRows(),sizeof(rows_));
        ready_=NativeVisualReplay::MountInverse(rows_[17],inversePalm_);
        return ready_;
    }
    bool Apply(float* palette,unsigned floats)const {
        if(!ready_||!palette||floats<220)return false;
        std::memcpy(palette+4,rows_,sizeof(rows_));return true;
    }
    bool Approved()const{return ready_&&approved_;}
    // Recover the original posed-model parent from the actual completed palm
    // deformer, including the complete island's collision transport. Arm IK
    // changes only forearm channels. The existing contact code owns eye0.
    bool ContactParent(const float* palette,unsigned floats,const float parent[12],
        const float correction[12],float headParent[12])const {
        if(!Approved()||!palette||floats<220||!headParent
            ||!ControllerGripPose::Rigid(palette+208)||!ControllerGripPose::Rigid(parent)
            ||!ControllerGripPose::Rigid(correction))return false;
        float delta[12],submitted[12],head[12];
        NativeVisualReplay::MountMultiply(palette+208,inversePalm_,delta);
        NativeVisualReplay::MountMultiply(parent,delta,submitted);
        NativeVisualReplay::MountMultiply(correction,submitted,head);
        if(!ControllerGripPose::Rigid(head))return false;
        std::memcpy(headParent,head,48);return true;
    }
};
}
