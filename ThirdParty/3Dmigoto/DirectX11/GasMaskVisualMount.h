#pragma once
#include "NativeVisualMount.h"

namespace NativeVisualReplay {
inline bool BeginRemovedGasMask(ControllerAttachment& attachment,
    const float controller[12],unsigned long long epoch)
{
    if(!controller){attachment.Reset();return false;}
    float item[12];std::memcpy(item,controller,sizeof(item));
    // EquipmentBody::Frame::ItemTransform uses right/up/FORWARD (det -1),
    // whereas OpenVR controller poses use right/up/BACK (det +1). Preserve
    // that same model basis on removal, before TrackingItemToHead converts
    // tracking space to native space. Otherwise triangle winding reverses.
    for(unsigned r=0;r<3;++r)item[r*4+2]=-item[r*4+2];
    return attachment.Begin(controller,item,epoch);
}
}
