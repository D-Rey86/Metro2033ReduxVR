#if defined(METRO_SHARED_BODY_GRAB)
#include "ArmEquipmentDefault.h"
namespace ArmGeometry06 {
static bool DefaultArmKnifePlacement(ArmEquipment::Placement& out){
    out=ArmEquipment::DefaultKnifePlacement();return ArmEquipment::Valid(out);
}
static void PublishArmEquipment(){
    using namespace ArmGeometryCore06;
    if(!Allowed()||frame!=G->frame_no||!(readyMask&1)||!ArmReference21::ready
        ||ArmReference21::generation!=StereoTwin::gViewGeneration)return;
    ArmEquipment::Frame sample;sample.frame=frame;sample.recenter=bodyGeneration;sample.epoch=bodyEpoch;
    sample.reference=ArmReference21::serial;sample.generation=ArmReference21::generation;
    const auto lower=TargetHinge(0,1,A(targets[0])),upper=TargetHinge(0,0,A(targets[2]));
    const auto wrist=FitAttachment(0,1,lower,HandFingerPose::Multiply(lower,Rig().palmFromLower[0]));
    const Vector ends[3]={P(upper),P(lower),P(wrist)};
    for(unsigned segment=0;segment<2;++segment){
        auto& output=sample.segments[segment];output.rigid=A(equipmentTargets[segment]);
        if(!HandArmRetarget::StretchAtPivot(output.rigid,stretchAxes[0][segment],stretchFactors[0][segment],output.deformed))return;
        for(unsigned r=0;r<3;++r){
            output.start[r]=float(r==0?ends[segment].x:r==1?ends[segment].y:ends[segment].z);
            output.end[r]=float(r==0?ends[segment+1].x:r==1?ends[segment+1].y:ends[segment+1].z);
        }
    }
    ArmEquipment::Placement defaults;
    if(DefaultArmKnifePlacement(defaults))VRPose::PublishLeftArmEquipmentFrame(sample,defaults);
}
}
#endif
