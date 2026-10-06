#pragma once
#include <cmath>
namespace GasMaskDamage {
// Native +343BE0: entry i owns (threshold[i+1], threshold[i]].
// Invalid/unknown data never enables damage on the carried model.
inline int Select(float health,const float* thresholds,unsigned count) {
    if(!thresholds||!count||count>32||!std::isfinite(health)||health<0||health>1)return -1;
    for(unsigned i=0;i<count;++i)
        if(!std::isfinite(thresholds[i])||thresholds[i]<0||thresholds[i]>1
            ||(i&&thresholds[i]>=thresholds[i-1]))return -1;
    for(unsigned i=1;i<count;++i)
        if(health>thresholds[i]&&health<=thresholds[i-1])return int(i-1);
    return health<=thresholds[count-1]?int(count-1):-1;
}
inline bool CrackedMesh(const char* name) {
    return name&&name[0]=='o'&&name[1]>='3'&&name[1]<='5'
        &&name[2]=='b'&&name[3]=='o'&&name[4]=='n'&&name[5]=='e'&&name[6]==0;
}
}
