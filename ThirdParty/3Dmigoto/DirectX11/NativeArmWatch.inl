// Native watch attachment, measured in the same frame as the arm rig.
// Cached source data only; no GPU reads, model scans, or controller sampling.
#include "HandArmAttachment.h"
namespace ArmGeometry06 {
static HandFingerPose::Affine watchNativeSample={},watchFromForearm={};
static unsigned watchNativeFrame=~0u;
static unsigned long long watchGeneration=0;
static unsigned long long watchReferenceSerial=0;
static ID3D11DeviceContext1* watchOwner=nullptr;
static bool watchReferenceReady=false;
static bool watchAnalog=false;
static void ResolveWatchReference(){
    if(watchReferenceReady||!ArmReference21::ready||!ArmGeometryCore06::Rig().valid
        ||watchOwner!=ArmReference21::owner||watchGeneration!=ArmReference21::generation
        ||watchNativeFrame==~0u)return;
    const HandFingerPose::Affine* forearm=nullptr;
    if(watchNativeFrame==ArmReference21::samples[0].frame)
        forearm=&ArmGeometryCore06::Rig().joints[1];
    else if(watchNativeFrame==ArmReference21::watchForearmFrame)
        forearm=&ArmReference21::watchForearm;
    if(!forearm)return;
    HandFingerPose::Affine inverse,local;
    if(!HandArmAttachment::Correction(*forearm,HandFingerPose::Identity(),inverse)
        ||!HandArmAttachment::Mount(inverse,watchNativeSample,0,local)
        ||!HandFingerPose::Rigid(local))return;
    watchFromForearm=local;watchReferenceReady=true;
    ArmReference21::watchForearmRequested=false;
}
static void NoteNativeWatch(ID3D11DeviceContext1* context,const float native[16],bool analog){
    if(!context||!native||!Allowed()||!StereoTwin::gViewGeneration)return;
    const auto gen=StereoTwin::gViewGeneration;
    if(watchOwner!=context||watchGeneration!=gen||watchAnalog!=analog){
        watchOwner=context;
        watchGeneration=gen;
        watchAnalog=analog;
        watchNativeFrame=~0u;
        watchReferenceReady=false;
    }
    if(watchReferenceSerial!=ArmReference21::serial){
        // The casing may precede the first draw that selects the outfit.
        // Retain that native sample; ResolveWatchReference checks its frame.
        watchReferenceSerial=ArmReference21::serial;
        watchReferenceReady=false;
    }
    // If the casing preceded the arm-reference draw, resolve that earlier
    // same-frame sample before replacing it with this frame's casing.
    ResolveWatchReference();
    if(watchReferenceReady)return;
    ArmReference21::watchForearmRequested=true;
    const auto sample=ArmGeometryCore06::A(native);
    if(!HandFingerPose::Rigid(sample))return;
    watchNativeSample=sample;watchNativeFrame=G->frame_no;ResolveWatchReference();
}
static bool MountWatchOnForearm(float instance[16],bool analog){
    if(!instance||!watchReferenceReady||watchAnalog!=analog||!Allowed()||frame!=G->frame_no||!(readyMask&1u)
        ||watchReferenceSerial!=ArmReference21::serial
        ||watchGeneration!=StereoTwin::gViewGeneration||watchGeneration!=ArmReference21::generation
        ||watchOwner!=ArmReference21::owner||!ArmReference21::ready)return false;
    HandFingerPose::Affine mounted;
    if(!HandArmAttachment::Mount(ArmGeometryCore06::A(targets[1]),watchFromForearm,0,mounted))return false;
    // The Ranger cuff ends behind the authored wrist mount. Keep the entire
    // casing on that cuff, including its forward edge, instead of supporting
    // only the rear half above a much thinner wrist. Both case meshes share
    // the measured forward extent. Apply before arm-length fitting so the
    // attachment follows the same longitudinal stretch as the sleeve.
    if(ArmGeometryCore06::family==HandArmFamily::Kind::Late){
        for(unsigned row=0;row<3;++row){
            mounted.m[row*4+3]-=mounted.m[row*4]*.022695200f;
            // Center the digital backplate over the cuff's crown. Its old
            // lateral position touched one high point while leaving most of
            // the back unsupported. The measured seat embeds the hidden rear
            // plate in the fabric while keeping the complete front bezel clear.
            if(!analog)mounted.m[row*4+3]+=mounted.m[row*4+2]*.014250000f;
        }
    }
    mounted=ArmGeometryCore06::FitAttachment(0,1,ArmGeometryCore06::A(targets[1]),mounted);
    // Maximum sleeve/casing overlap in the native watch's face-normal
    // direction, plus one packed vertex unit. Rows follow HandArmFamily::Kind.
    constexpr float analogLift[]={.009748449f,.002046022f,.008285018f,.019994044f};
    constexpr float digitalLift[]={0.f,0.f,.003956353f,.018705608f};
    const unsigned outfit=static_cast<unsigned>(ArmGeometryCore06::family);
    const float overlap=analog?analogLift[outfit]:digitalLift[outfit];
    if(overlap>0.f){
        const float clearance=overlap+12.f/32768.f;
        for(unsigned row=0;row<3;++row)
            mounted.m[row*4+3]+=mounted.m[row*4+1]*clearance;
    }
    if(reflectedArm[0])NativeVisualReplay::MountMultiply(bodyReflection,mounted.m,mounted.m);
    memcpy(instance,mounted.m,sizeof(mounted.m));return true;
}
}
