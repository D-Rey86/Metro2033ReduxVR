#pragma once
#include "ChargerHandleGrab.h"

namespace NextGenHandContact {
// Exact native disconnected left palm/finger components, clipped at the
// existing Legacy bind wrist plane(-0.77399553541). Offline PCA bounds of
// the approved normal pose, with the Legacy late-visible bone map for Ranger.
// Armory1198 vertices; Ranger1085. No equipment-target expansion.
// See Tools/audit_nextgen_hand_contact.py and the NG50 measurement receipts.
inline const float* ModelFromBox(unsigned shape){
    static const float frames[2][12]={
        {-0.0660352334f,0.99637562f,0.0536186472f,0.116630003f,0.527570009f,-0.0107467603f,0.849443614f,-0.134031937f,0.846941113f,0.0843807906f,-0.524948239f,0.627255142f},
        {-0.165500864f,0.981531024f,0.0959496945f,0.114559785f,0.508737206f,0.00162134506f,0.86092037f,-0.132542625f,0.844864428f,0.191296235f,-0.499609679f,0.634201348f}
    };
    return shape>=1&&shape<=2?frames[shape-1]:nullptr;
}
inline EquipmentBody::Point HalfSize(unsigned shape){
    static const EquipmentBody::Point half[2]={
        {0.0995113552f,0.0730483308f,0.0513140187f},
        {0.0928028077f,0.0718035176f,0.0447977334f}
    };
    return shape>=1&&shape<=2?half[shape-1]:EquipmentBody::Point{};
}
inline bool ContactInHandle(unsigned shape,const float headController[12],const float controllerModel[12],
    const float headHandle[12],const float eyeOffset[3],float out[12]){
    using namespace NativeVisualReplay;
    const float* frame=ModelFromBox(shape);
    if(!frame||!MountFinite(headController,12)||!MountFinite(controllerModel,12)
        ||!MountFinite(eyeOffset,3)||!out)return false;
    float inverse[12],model[12],box[12];if(!MountInverse(headHandle,inverse))return false;
    MountMultiply(headController,controllerModel,model);
    for(unsigned r=0;r<3;++r)model[r*4+3]+=eyeOffset[r];
    MountMultiply(model,frame,box);MountMultiply(inverse,box,out);
    return MountFinite(out,12);
}
}
