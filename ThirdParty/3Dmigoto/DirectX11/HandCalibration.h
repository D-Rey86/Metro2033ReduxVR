#pragma once
#include "SharedWeaponCalibration.h"

// One correction per physical hand, expressed in the runtime palm frame.
// The supplied model pose already includes its authored or imported fit.
// No frame of the animated mesh, controller-specific angle or eye offset is
// part of the saved correction.
namespace HandCalibration {
using ControllerGripCalibration::Offset;

inline bool Changed(const Offset& fit) {
    for(unsigned i=0;i<3;++i)
        if(fit.position[i]!=0.f||fit.rotation[i]!=0.f)return true;
    return false;
}

// P = tracked palm, B = unedited model. Apply P * edit * inverse(P) * B.
// Identity preserves the exact original mount even on the named grip fallback.
inline bool Apply(const float palm[12],const float base[12],const Offset& edit,float out[12]) {
    using namespace NativeVisualReplay;
    if(!out||!ControllerGripPose::Rigid(base))return false;
    if(!Changed(edit)){
        if(out!=base)std::memcpy(out,base,sizeof(edit.local));
        return true;
    }
    float inverse[12],adjusted[12],relative[12];
    if(!edit.Apply(palm,adjusted)||!MountInverse(palm,inverse))return false;
    MountMultiply(inverse,base,relative);
    MountMultiply(adjusted,relative,out);
    return ControllerGripPose::Rigid(out);
}

// Solve in the opposite direction only on confirmation. The reference is
// frozen in tracking space and has been converted to the current head space.
inline bool Solve(const float palm[12],const float base[12],const float reference[12],Offset& edit) {
    using namespace NativeVisualReplay;
    float inverse[12],local[12],desired[12];
    if(!ControllerGripPose::Rigid(base)||!ControllerGripPose::Rigid(reference)
        ||!ControllerGripPose::Rigid(palm)||!MountInverse(base,inverse))return false;
    MountMultiply(inverse,palm,local);
    MountMultiply(reference,local,desired);
    return SharedWeaponCalibration::MatchPose(palm,desired,edit);
}

// Reset ignores the old saved fits for that hand, even on the next launch.
// They stay on disk so installing Beta 8 again restores its exact settings.
// A few OpenVR drivers omit the hand model. Keep their named fallback
// explicit so a device change never reinterprets the saved axes.
enum class Frame : unsigned { Palm, XRGrip, Grip, Wrist };
struct Fit {
    Offset edit;
    bool defaults=false;
    Frame frame=Frame::Palm;
};
inline bool Read(FILE* file,Fit out[2]) {
    unsigned version=0,mask=0;
    Offset values[2];
    if(!file||!out||fscanf_s(file,"METRO_HAND_FIT %u %u ",&version,&mask)!=2
        ||version!=1||mask>63||!ControllerGripCalibration::Read(file,values))return false;
    for(unsigned i=0;i<2;++i)
        out[i]={values[i],(mask&(1u<<i))!=0,Frame((mask>>(2+2*i))&3u)};
    return true;
}
inline bool Write(FILE* file,const Fit fits[2]) {
    if(!file||!fits)return false;
    const unsigned mask=unsigned(fits[0].defaults)|(unsigned(fits[1].defaults)<<1)
        |(unsigned(fits[0].frame)<<2)|(unsigned(fits[1].frame)<<4);
    const Offset values[]={fits[0].edit,fits[1].edit};
    return std::fprintf(file,"METRO_HAND_FIT 1 %u\n",mask)>0
        &&ControllerGripCalibration::Write(file,values);
}
}
