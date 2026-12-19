#pragma once
#include "NativeVisualMount.h"

namespace NativeVisualReplay {
inline bool BeginRemovedGasMask(ControllerAttachment& attachment,
    const float controller[12],const float head[12],unsigned long long epoch)
{
    if(!controller||!head){attachment.Reset();return false;}
    // Take the worn orientation once. The relative attachment then follows
    // wrist rotation even when the wearer turns away.
    float item[12];std::memcpy(item,head,sizeof(item));
    for(unsigned r=0;r<3;++r)item[r*4+3]=controller[r*4+3];
    // EquipmentBody::Frame::ItemTransform uses right/up/FORWARD (det -1),
    // whereas OpenVR tracking poses use right/up/BACK (det +1). Preserve
    // that same model basis on removal, before TrackingItemToHead converts
    // tracking space to native space. Otherwise triangle winding reverses.
    for(unsigned r=0;r<3;++r)item[r*4+2]=-item[r*4+2];
    return attachment.Begin(controller,item,epoch);
}
}
