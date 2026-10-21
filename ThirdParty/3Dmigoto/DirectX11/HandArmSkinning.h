#pragma once
#include "ControllerGripPose.h"
#include "HandArmRetarget.h"

// Flat skin-palette boundary. Targets and inverse binds are supplied from the
// same measured rig and model chart. This does not choose shoulder anchors,
// elbow poles, twist weights, native draw ownership or controller transforms.
namespace HandArmSkinning {
constexpr unsigned MaxChannels = 16;
struct Channel {
    unsigned baseRow = 0;
    float inverseBind[12] = {};
    float targetGlobal[12] = {};
};

// Complete validation before changing any row. A paired hand/sleeve consumer
// supplies the same joint target with each part's own compact palette mapping.
// All unselected rows (including the palm/fingers and buffer payload) retain
// exact bytes. Fixed stack storage; no resource, cache, search or allocation.
inline bool Apply(const Channel* channels, unsigned count, float* palette, unsigned floats) {
    if (!channels || !palette || !count || count > MaxChannels) return false;
    float staged[MaxChannels][12];
    for (unsigned i = 0; i < count; ++i) {
        const auto& channel = channels[i];
        if (channel.baseRow % 3 || floats < 16
            || channel.baseRow > (floats - 16) / 4
            || !ControllerGripPose::Rigid(channel.inverseBind)
            || !ControllerGripPose::Rigid(channel.targetGlobal)) return false;
        for (unsigned previous = 0; previous < i; ++previous)
            if (channels[previous].baseRow == channel.baseRow) return false;
        NativeVisualReplay::MountMultiply(channel.targetGlobal, channel.inverseBind, staged[i]);
        if (!ControllerGripPose::Rigid(staged[i])) return false;
    }
    for (unsigned i = 0; i < count; ++i)
        std::memcpy(palette + (channels[i].baseRow + 1) * 4, staged[i], sizeof(staged[i]));
    return true;
}
inline bool ApplyAffine(const Channel* channels,unsigned count,float* palette,unsigned floats){
    if(!channels||!palette||!count||count>MaxChannels)return false;
    float staged[MaxChannels][12];
    for(unsigned i=0;i<count;++i){const auto& c=channels[i];HandFingerPose::Affine target;
        std::memcpy(target.m,c.targetGlobal,48);
        if(c.baseRow%3||floats<16||c.baseRow>(floats-16)/4
            ||!ControllerGripPose::Rigid(c.inverseBind)||!HandArmRetarget::PositiveAffine(target))return false;
        for(unsigned j=0;j<i;++j)if(channels[j].baseRow==c.baseRow)return false;
        NativeVisualReplay::MountMultiply(c.targetGlobal,c.inverseBind,staged[i]);
        std::memcpy(target.m,staged[i],48);if(!HandArmRetarget::PositiveAffine(target))return false;
    }
    for(unsigned i=0;i<count;++i)std::memcpy(palette+(channels[i].baseRow+1)*4,staged[i],48);
    return true;
}
}
