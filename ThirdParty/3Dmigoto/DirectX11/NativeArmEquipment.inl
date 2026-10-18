#if defined(METRO_SHARED_BODY_GRAB)
#include "BodyThrowableGeometry.h"
namespace ArmGeometry06 {
static bool DefaultArmKnifePlacement(ArmEquipment::Placement& out){
    using namespace ArmGeometryCore06;
    static bool ready=false;static ArmEquipment::Placement cached;
    if(ready){out=cached;return true;}
    const auto* bind=Bindings();if(!bind)return false;
    const auto lower=HandFingerPose::Multiply(bind->jointBind[0],bind->hingeFromTwist[0]);
    const Vector start=P(lower),end=P(bind->palmBind[0]);Vector direction,normal,x;
    if(!Normalize(Subtract(end,start),direction)
        ||!Normalize(Subtract(Vector{0,1,0},Scale(direction,Dot(Vector{0,1,0},direction))),normal)
        ||!Normalize(Cross(direction,Scale(normal,-1)),x))return false;
    // Measured support plane of the 99 normal-sleeve vertices at 40..75%
    // forearm length, plus native holder backing/half-depth and 2 mm clearance.
    // The normal bind asset supplies axes; no controller-specific trim is used.
    const double radius=.0580402976+BodyThrowableGeometry::HolderBacking(0)+75.*3./8192.+.002;
    const auto centre=Add(Add(start,Scale(Subtract(end,start),.58)),Scale(normal,radius));
    const Vector z=Scale(normal,-1),columns[3]={x,direction,z};
    HandFingerPose::Affine pose={};
    for(unsigned c=0;c<3;++c){pose.m[c]=float(columns[c].x);pose.m[4+c]=float(columns[c].y);pose.m[8+c]=float(columns[c].z);}
    pose.m[3]=float(centre.x);pose.m[7]=float(centre.y);pose.m[11]=float(centre.z);
    ArmEquipment::Frame canonical;
    canonical.segments[ArmEquipment::Forearm].rigid=bind->jointBind[1];
    canonical.segments[ArmEquipment::Forearm].deformed=bind->jointBind[1];
    if(!ArmEquipment::Relative(canonical,ArmEquipment::Forearm,pose,cached))return false;
    ready=true;out=cached;return true;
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
        auto& output=sample.segments[segment];output.rigid=A(targets[segment?1:3]);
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
