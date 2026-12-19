#if defined(METRO_SHARED_BODY_GRAB)
#include "ArmEquipmentDefault.h"
namespace ArmGeometry06 {
static void PublishArmEquipment(unsigned side){
    using namespace ArmGeometryCore06;
    if(!Allowed()||frame!=G->frame_no||!(readyMask&(1u<<side))||!ArmReference21::ready
        ||ArmReference21::generation!=StereoTwin::gViewGeneration)return;
    ArmEquipment::Frame sample;sample.frame=frame;sample.recenter=bodyGeneration;sample.epoch=bodyEpoch;
    sample.reference=ArmReference21::serial;sample.generation=ArmReference21::generation;
    const auto lower=TargetHinge(side,1,A(targets[side*4])),upper=TargetHinge(side,0,A(targets[side*4+2]));
    const auto wrist=FitAttachment(side,1,lower,HandFingerPose::Multiply(lower,Rig().palmFromLower[side]));
    const Vector ends[3]={P(upper),P(lower),P(wrist)};
    for(unsigned segment=0;segment<2;++segment){
        auto& output=sample.segments[segment];output.rigid=A(equipmentTargets[side][segment]);
        if(!HandArmRetarget::StretchAtPivot(output.rigid,stretchAxes[side][segment],stretchFactors[side][segment],output.deformed))return;
        for(unsigned r=0;r<3;++r){
            output.start[r]=float(r==0?ends[segment].x:r==1?ends[segment].y:ends[segment].z);
            output.end[r]=float(r==0?ends[segment+1].x:r==1?ends[segment+1].y:ends[segment+1].z);
        }
        if(reflectedArm[side]){
            NativeVisualReplay::MountMultiply(bodyReflection,output.rigid.m,output.rigid.m);
            NativeVisualReplay::MountMultiply(bodyReflection,output.deformed.m,output.deformed.m);
            NativeVisualReplay::ReflectLocalX(output.rigid.m);
            NativeVisualReplay::ReflectLocalX(output.deformed.m);
            for(auto* point : {output.start,output.end}){
                float physical[3];
                for(unsigned r=0;r<3;++r)physical[r]=bodyReflection[r*4]*point[0]
                    +bodyReflection[r*4+1]*point[1]+bodyReflection[r*4+2]*point[2]+bodyReflection[r*4+3];
                memcpy(point,physical,sizeof(physical));
            }
        }
        const float scale=RigScale();
        if(scale!=1.f){
            ScaleAboutBody(output.deformed.m,scale);
            for(unsigned r=0;r<3;++r){
                const float origin=bodyView[4*r+3];
                for(auto* point : {output.start,output.end})
                    point[r]=origin+scale*(point[r]-origin);
                output.rigid.m[4*r+3]=output.deformed.m[4*r+3];
            }
        }
    }
    VRPose::PublishArmEquipmentFrame(side,sample);
}
}
#endif
