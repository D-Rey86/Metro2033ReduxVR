#pragma once
#include "NextGenInstanceFormat.h"

namespace NextGenStoredInstanceHistory {
// Authored rigid geometry has no native animation history to substitute. Retain
// exactly the parent submitted by the preceding successful stereo body draw.
// First visibility/re-entry starts with zero object motion at its current pose;
// it never uses an unrelated old scene/controller pose as temporal history.
class History {
    float submitted_[12]={};
    unsigned frame_=0,recenter_=0;
    unsigned long long generation_=0,bodyEpoch_=0;
    bool valid_=false;
public:
    void Reset(){valid_=false;}
    bool Prepare(unsigned frame,unsigned long long generation,unsigned long long bodyEpoch,
        unsigned recenter,const float*current,NextGenInstanceFormat::Payload&out)const{
        if(!generation||!bodyEpoch||!current)return false;
        for(unsigned i=0;i<12;++i)if(!std::isfinite(current[i]))return false;
        NextGenInstanceFormat::Payload next={};
        std::memcpy(next.current,current,sizeof(next.current));
        const bool continuous=valid_&&frame-frame_==1&&generation==generation_
            &&bodyEpoch==bodyEpoch_&&recenter==recenter_;
        std::memcpy(next.previous,continuous?submitted_:current,sizeof(next.previous));
        const float opacity=1;std::memcpy(next.metadata+3,&opacity,sizeof(opacity));
        out=next;return true;
    }
    bool Commit(unsigned frame,unsigned long long generation,unsigned long long bodyEpoch,
        unsigned recenter,const NextGenInstanceFormat::Payload&actual){
        if(!generation||!bodyEpoch||!NextGenInstanceFormat::FiniteTransforms(actual)
            ||(valid_&&frame==frame_&&generation==generation_))return false;
        std::memcpy(submitted_,actual.current,sizeof(submitted_));frame_=frame;generation_=generation;
        bodyEpoch_=bodyEpoch;recenter_=recenter;valid_=true;return true;
    }
};
}
