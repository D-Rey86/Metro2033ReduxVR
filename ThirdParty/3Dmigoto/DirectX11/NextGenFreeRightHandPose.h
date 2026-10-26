#pragma once
#include "ControllerGripPose.h"
#include "EmbeddedRightHandPose.h"
#include "HandArmFamily.h"
#include "LateVisibleChargerRightPalm.h"
#include <cstdio>
#include <cstdint>

namespace NextGenFreeRightHandPose {
// C25's approved normal pose and exact Ranger digit/twist/palm correspondence.
// Other outfits retain their native route until their separate contract passes.
inline bool Supported(HandArmFamily::Kind family){
    return family==HandArmFamily::Kind::Normal||family==HandArmFamily::Kind::Late;
}
class Pose {
    float source_[964]={};
    bool attempted_=false,ready_=false,approved_=false;
public:
    bool Initialize(const char* path="vr_right_hand_pose.bin"){
        if(attempted_)return ready_;attempted_=true;
        static_assert(sizeof(source_)==sizeof(kEmbeddedRightHandPoseBits),"C25 right pose extent");
        std::memcpy(source_,kEmbeddedRightHandPoseBits,sizeof(source_));
        FILE* file=nullptr;
        if(path&&!fopen_s(&file,path,"rb")&&file){
            uint32_t magic=0;float candidate[964];
            const bool loaded=std::fread(&magic,4,1,file)==1&&magic==0x52485031
                &&std::fread(candidate,sizeof(candidate),1,file)==1;
            std::fclose(file);
            if(loaded){bool valid=true;
                for(unsigned i=0;i<18;++i)valid=ControllerGripPose::Rigid(candidate+4+(18+i)*12)&&valid;
                if(valid)std::memcpy(source_,candidate,sizeof(source_));
            }
        }
        ready_=true;
        for(unsigned i=0;i<18;++i)ready_=ControllerGripPose::Rigid(source_+4+(18+i)*12)&&ready_;
        approved_=ready_&&!std::memcmp(source_,kEmbeddedRightHandPoseBits,sizeof(source_));
        return ready_;
    }
    bool Approved()const{return approved_;}
    bool Apply(float* palette,unsigned floats,HandArmFamily::Kind family)const{
        if(!ready_||!palette||!Supported(family))return false;
        if(family==HandArmFamily::Kind::Normal){
            if(floats<436)return false;
            std::memcpy(palette+220,source_+220,18*48);
        }else{
            if(floats<556)return false;
            for(unsigned i=0;i<18;++i){
                const unsigned source=54+i*3,target=source+(i<15?18:21);
                std::memcpy(palette+(target+1)*4,source_+(source+1)*4,48);
            }
        }
        return true;
    }
};
inline bool Palm(const float* palette,unsigned floats,HandArmFamily::Kind family,float out[3]){
    if(!palette||!out||!Supported(family))return false;
    if(family==HandArmFamily::Kind::Late){
        if(floats<520)return false;
        LateVisibleChargerRightPalm(palette,out);
    }else{
        if(floats<436)return false;
        static const unsigned bones[]={60,63,66,69,72,75,99,102,105};
        static const float coefficients[9][4]={
            {.131900959f,-.010674675f,.013380152f,.148979592f},
            {.065182144f,-.000042500f,.003756820f,.070268107f},
            {.059158272f,-.000580469f,.003544397f,.062889156f},
            {.000169128f,-.000002579f,.000010317f,.000176070f},
            {.010163009f,.000111560f,.000308529f,.010828331f},
            {.001336762f,.000011756f,.000041240f,.001416567f},
            {.005364823f,-.000120819f,.000008241f,.006834734f},
            {.424471822f,-.005142990f,-.005441580f,.553482726f},
            {.116888316f,-.002161056f,-.001408099f,.145124716f}};
        out[0]=out[1]=out[2]=0;
        for(unsigned i=0;i<9;++i)for(unsigned r=0;r<3;++r){
            const float* row=palette+(bones[i]+1+r)*4;
            for(unsigned c=0;c<4;++c)out[r]+=row[c]*coefficients[i][c];
        }
    }
    return NativeVisualReplay::MountFinite(out,3);
}
}
