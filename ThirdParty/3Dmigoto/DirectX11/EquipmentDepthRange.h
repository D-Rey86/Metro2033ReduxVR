#pragma once
#include <cmath>
namespace EquipmentDepth {
// Numeric state only; observation comes from the successfully posed native
// left hand, not every viewport change (which includes shadows and UI).
class Range {
    unsigned frame_=~0u;
    unsigned long long generation_=0;
    float min_=0,max_=0;
    bool valid_=false,conflict_=false;
public:
    void Observe(unsigned frame,unsigned long long generation,float lo,float hi){
        if(frame_!=frame||generation_!=generation){frame_=frame;generation_=generation;valid_=conflict_=false;}
        if(!std::isfinite(lo)||!std::isfinite(hi)||lo<0||hi>=.5f||hi<=lo){conflict_=true;return;}
        if(valid_&&(lo!=min_||hi!=max_)){conflict_=true;return;}
        min_=lo;max_=hi;valid_=true;
    }
    bool Get(unsigned frame,unsigned long long generation,float&lo,float&hi)const{
        if(!valid_||conflict_||frame!=frame_||generation!=generation_)return false;
        lo=min_;hi=max_;return true;
    }
};
}
