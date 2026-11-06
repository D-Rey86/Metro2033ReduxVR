#pragma once
#include <cstddef>
#include <cstring>

namespace ArmoryRightHandPose {
inline bool CopyNormalOpening(const float* normal,std::size_t sourceCount,float* opening,std::size_t targetCount){
    if(!normal||!opening||sourceCount<436||targetCount<508)return false;
    float palm[12];std::memcpy(palm,normal+(105+1)*4,48);
    for(unsigned i=18;i--;){
        const unsigned source=54+i*3,target=source+(i<15?9:12);
        std::memcpy(opening+(target+1)*4,normal+(source+1)*4,48);
    }
    // These auxiliary cuff/forearm entries are outside the digit bank. In an
    // independent hand they share the palm's rigid skin chart; IK may replace
    // them with its completed sleeve solution, just as for the other outfits.
    constexpr unsigned cuffs[]={108u,120u,123u};
    for(unsigned row:cuffs)std::memcpy(opening+(row+1)*4,palm,48);
    return true;
}
// The 21,762-index outfit adds two left-wrist entries before the right bank.
// All 18 named right digit/twist/palm global binds match the normal outfit.
// Preserve the outfit's extra cuff rows and every left-hand/material word.
inline bool CopyNormal(const float* normal,std::size_t sourceCount,float* armory,std::size_t targetCount){
    constexpr unsigned source=(54+1)*4,target=(60+1)*4,words=18*12;
    if(!normal||!armory||sourceCount<source+words||targetCount<target+words)return false;
    std::memmove(armory+target,normal+source,words*sizeof(float));
    return true;
}
}
