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
    // The casing is rigidly attached to the same distal forearm deformer
    // as the cuff. The solved sleeve rotates this joint around its own
    // origin, keeping the casing at the measured distance from the wrist.
    const auto forearm=ArmGeometryCore06::A(targets[1]);
    HandFingerPose::Affine mounted;
    if(!HandArmAttachment::Mount(forearm,watchFromForearm,0,mounted))return false;
    const unsigned outfit=static_cast<unsigned>(ArmGeometryCore06::family);
    struct AnalogSeat {float along,normal,across;};
    // Seat the analog backing at the crown of each sleeve. These offsets use
    // the casing, dial and filter-indicator meshes so the backing can meet
    // the sleeve with the visible faces clear. Rows follow HandArmFamily::Kind.
    constexpr AnalogSeat analogSeats[]={
        {0.f,    .005553187f,-.010f},
        {0.f,   -.001527917f, .001f},
        {0.f,    .006598301f, .009f},
        {.003f,  .006730891f, .004f},
    };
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
    if(analog){
        const auto& seat=analogSeats[outfit];
        for(unsigned row=0;row<3;++row)
            mounted.m[row*4+3]+=mounted.m[row*4]*seat.along+mounted.m[row*4+2]*seat.across;
    }
    mounted=ArmGeometryCore06::FitAttachment(0,1,forearm,mounted);
    // Maximum sleeve/casing overlap in the native watch's face-normal
    // direction for the digital casing, plus one packed vertex unit.
    constexpr float digitalLift[]={0.f,0.f,.003956353f,.018705608f};
    const float digitalOverlap=digitalLift[outfit];
    if(analog||digitalOverlap>0.f){
        const float clearance=analog?analogSeats[outfit].normal:digitalOverlap+12.f/32768.f;
        for(unsigned row=0;row<3;++row)
            mounted.m[row*4+3]+=mounted.m[row*4+1]*clearance;
    }
    if(reflectedArm[0])NativeVisualReplay::MountMultiply(bodyReflection,mounted.m,mounted.m);
    ScaleAboutBody(mounted.m,RigScale());
    memcpy(instance,mounted.m,sizeof(mounted.m));return true;
}
}
