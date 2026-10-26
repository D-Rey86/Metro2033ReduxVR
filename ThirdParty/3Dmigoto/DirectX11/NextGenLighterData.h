#pragma once
#include "NativeVisualMount.h"
#include <cstdint>

namespace NextGenLighterData {
constexpr std::uint64_t Geometry=0x640C7206AEB55670ull;
// Indexed native mesh: 750 distinct referenced vertices, rigid rows0/3/6.
// The coefficients are the exact weighted centre used by the C25 algorithm,
// measured from this build's packed stream rather than the stored closed mesh.
inline bool Centre(const float bones[36],float out[3]){
    if(!out||!NativeVisualReplay::MountFinite(bones,36))return false;
    static const float coefficients[3][4]={
        {-.00482666015625f,.04536572265625f,-.000197265625f,.624f},
        {.00051123046875f,.03486962890625f,-.0000498046875f,.256f},
        {-.0024384765625f,.015494140625f,-.0000439453125f,.12f}
    };
    for(unsigned r=0;r<3;++r){out[r]=0;
        for(unsigned bone=0;bone<3;++bone)for(unsigned c=0;c<4;++c)
            out[r]+=bones[bone*12+r*4+c]*coefficients[bone][c];
    }
    return NativeVisualReplay::MountFinite(out,3);
}
// Exact C25 centre-pivot calibration, using the recovered C25 posed-model
// parent. The native cap/base palettes remain untouched and keep animating.
inline bool Pose(const float parent[12],const float centre[3],const float position[3],
    const float rotation[3],float out[12]){
    using namespace NativeVisualReplay;
    if(!out||!MountFinite(parent,12)||!MountFinite(centre,3)
        ||!MountFinite(position,3)||!MountFinite(rotation,3))return false;
    const float sx=std::sin(rotation[0]),cx=std::cos(rotation[0]);
    const float sy=std::sin(rotation[1]),cy=std::cos(rotation[1]);
    const float sz=std::sin(rotation[2]),cz=std::cos(rotation[2]);
    const float local[9]={cz*cy,cz*sy*sx-sz*cx,cz*sy*cx+sz*sx,
        sz*cy,sz*sy*sx+cz*cx,sz*sy*cx-cz*sx,-sy,cy*sx,cy*cx};
    for(unsigned r=0;r<3;++r){
        for(unsigned c=0;c<3;++c){out[r*4+c]=0;
            for(unsigned k=0;k<3;++k)out[r*4+c]+=parent[r*4+k]*local[k*3+c];}
        float target=parent[r*4+3];for(unsigned k=0;k<3;++k)target+=parent[r*4+k]*position[k];
        out[r*4+3]=target-out[r*4]*centre[0]-out[r*4+1]*centre[1]-out[r*4+2]*centre[2];
    }
    return MountFinite(out,12);
}
// New shader identities, same measured native material profiles and complete
// VS output signature. Smoke/spark profiles still fail the existing CB10 gate.
inline std::uint64_t ParticlePixel(std::uint64_t vs,std::uint64_t ps){
    if(vs!=0x7558CE26DE68F2DDull)return 0;
    if(ps==0x82BBF56AF341C293ull)return 0x252FCE3C8790BFBCull;
    if(ps==0x96CFD5D34F624D66ull)return 0xFB0FCA1B2C641F6Eull;
    return 0;
}
}
