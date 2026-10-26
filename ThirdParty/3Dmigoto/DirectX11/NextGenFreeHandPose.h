#pragma once
#include "ControllerGripPose.h"
#include "HandArmFamily.h"
#include "EmbeddedPrologueLeftHandPose.h"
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
    float rows_[18][12]={},inversePalm_[12]={},inverseOpeningPalm_[12]={};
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
        ready_=NativeVisualReplay::MountInverse(rows_[17],inversePalm_)
            &&NativeVisualReplay::MountInverse(kEmbeddedPrologueLeftBoneRows[18],inverseOpeningPalm_);
        return ready_;
    }
    bool Apply(float* palette,unsigned floats,HandArmFamily::Kind family=HandArmFamily::Kind::Normal)const {
        if(!ready_||!palette)return false;
        if(family==HandArmFamily::Kind::Opening){
            if(floats<232)return false;
            std::memcpy(palette+4,kEmbeddedPrologueLeftBoneRows,sizeof(kEmbeddedPrologueLeftBoneRows));
        }else if(family==HandArmFamily::Kind::Late){
            if(floats<244)return false;
            // Exact Legacy lateVisiblePoseMap; unused clavicle/forearm rows
            // remain native until the existing complete-island/IK solve.
            for(unsigned i=0;i<15;++i)std::memcpy(palette+(3+3*i+1)*4,rows_[i],48);
            std::memcpy(palette+(54+1)*4,rows_[16],48);
            std::memcpy(palette+(57+1)*4,rows_[17],48);
        }else if(family==HandArmFamily::Kind::Normal||family==HandArmFamily::Kind::Armory){
            if(floats<220)return false;
            std::memcpy(palette+4,rows_,sizeof(rows_));
        }else return false;
        return true;
    }
    bool Approved()const{return ready_&&approved_;}
    // Recover the original posed-model parent from the actual completed palm
    // deformer, including the complete island's collision transport. Arm IK
    // changes only forearm channels. The existing contact code owns eye0.
    bool ContactParent(const float* palette,unsigned floats,const float parent[12],
        const float correction[12],float headParent[12],HandArmFamily::Kind family=HandArmFamily::Kind::Normal)const {
        if(!ready_||!palette||!headParent)return false;
        const bool opening=family==HandArmFamily::Kind::Opening;
        if(!opening&&!Approved())return false;
        if(family!=HandArmFamily::Kind::Normal&&family!=HandArmFamily::Kind::Armory
            &&family!=HandArmFamily::Kind::Late&&!opening)return false;
        const unsigned palm=(HandArmFamily::Get(family).palms[0]+1)*4;
        if(floats<palm+12||!ControllerGripPose::Rigid(palette+palm)||!ControllerGripPose::Rigid(parent)
            ||!ControllerGripPose::Rigid(correction))return false;
        float delta[12],submitted[12],head[12];
        NativeVisualReplay::MountMultiply(palette+palm,opening?inverseOpeningPalm_:inversePalm_,delta);
        NativeVisualReplay::MountMultiply(parent,delta,submitted);
        NativeVisualReplay::MountMultiply(correction,submitted,head);
        if(!ControllerGripPose::Rigid(head))return false;
        std::memcpy(headParent,head,48);return true;
    }
};
}
