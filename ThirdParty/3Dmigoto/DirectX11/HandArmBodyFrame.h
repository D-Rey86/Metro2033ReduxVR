#pragma once
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
#include "HandFingerPose.h"

// Reuse the existing inferred torso heading. No item layout, input polling,
// shoulder defaults, clocks or second orientation owner belong in this bridge.
namespace HandArmBodyFrame {
inline bool HeadRelative(const EquipmentBody::Frame& body,
    const float trackingFromHead[12],float worldScale,float out[12]) {
    if(!out||!body.valid||!body.epoch)return false;
    float tracking[12],head[12];
    if(!body.ItemTransform({},tracking)
        ||!NativeVisualReplay::TrackingItemToHead(trackingFromHead,tracking,worldScale,head))return false;
    HandFingerPose::Affine rigid;
    std::memcpy(rigid.m,head,sizeof(head));
    if(!HandFingerPose::Rigid(rigid))return false;
    std::memcpy(out,head,sizeof(head));return true;
}
}
