// Native Spartan watch attachment, measured in the same frame as the arm rig.
// Cached source data only; no GPU reads, model scans, or controller sampling.
#include "HandArmAttachment.h"
namespace ArmGeometry06 {
static HandFingerPose::Affine watchNativeSample={},watchFromForearm={};
static unsigned watchNativeFrame=~0u;
static unsigned long long watchGeneration=0;
static unsigned long long watchReferenceSerial=0;
static ID3D11DeviceContext1* watchOwner=nullptr;
static bool watchReferenceReady=false;
static void ResolveWatchReference(){
    if(watchReferenceReady||!ArmReference21::ready||!ArmGeometryCore06::Rig().valid
        ||watchOwner!=ArmReference21::owner||watchGeneration!=ArmReference21::generation
        ||watchNativeFrame!=ArmReference21::samples[0].frame)return;
    HandFingerPose::Affine inverse,local;
    if(!HandArmAttachment::Correction(ArmGeometryCore06::Rig().joints[1],HandFingerPose::Identity(),inverse)
        ||!HandArmAttachment::Mount(inverse,watchNativeSample,0,local)
        ||!HandFingerPose::Rigid(local))return;
    watchFromForearm=local;watchReferenceReady=true;
}
static void NoteNativeWatch(ID3D11DeviceContext1* context,const float native[16]){
    if(!context||!native||!Allowed()||!StereoTwin::gViewGeneration)return;
    const auto gen=StereoTwin::gViewGeneration;
    if(watchOwner!=context||watchGeneration!=gen||watchReferenceSerial!=ArmReference21::serial){
        watchOwner=context;watchGeneration=gen;watchReferenceSerial=ArmReference21::serial;watchNativeFrame=~0u;watchReferenceReady=false;
    }
    // If the casing preceded the arm-reference draw, resolve that earlier
    // same-frame sample before replacing it with this frame's casing.
    ResolveWatchReference();
    if(watchReferenceReady)return;
    const auto sample=ArmGeometryCore06::A(native);
    if(!HandFingerPose::Rigid(sample))return;
    watchNativeSample=sample;watchNativeFrame=G->frame_no;ResolveWatchReference();
}
static bool MountWatchOnForearm(float instance[16]){
    if(!instance||!watchReferenceReady||!Allowed()||frame!=G->frame_no||!(readyMask&1u)
        ||watchReferenceSerial!=ArmReference21::serial
        ||watchGeneration!=StereoTwin::gViewGeneration||watchGeneration!=ArmReference21::generation
        ||watchOwner!=ArmReference21::owner||!ArmReference21::ready)return false;
    HandFingerPose::Affine mounted;
    if(!HandArmAttachment::Mount(ArmGeometryCore06::A(targets[1]),watchFromForearm,0,mounted))return false;
    mounted=ArmGeometryCore06::FitAttachment(0,1,ArmGeometryCore06::A(targets[1]),mounted);
    if(ArmGeometryCore06::family==HandArmFamily::Kind::Late){
        // Clipped Ranger sleeve / 6108-index Spartan casing triangle pairs
        // require 10.700874 mm of separation along the native face normal.
        // Add one native packed-position unit to avoid coplanar contact across
        // reference acquisitions; keep the casing and all children rigid.
        const float clearance=0.010700874f+12.f/32768.f;
        for(unsigned row=0;row<3;++row)mounted.m[row*4+3]+=mounted.m[row*4+1]*clearance;
    }
    memcpy(instance,mounted.m,sizeof(mounted.m));return true;
}
}
