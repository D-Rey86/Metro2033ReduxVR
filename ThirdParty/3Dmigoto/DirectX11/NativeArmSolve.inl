// Experimental independent arms. Actual submitted hand/gun parents remain authoritative.
#include "HandArmEligibility.h"
namespace ArmGeometry06 {
#if defined(METRO_SHARED_BODY_GRAB)
static void PublishArmEquipment(unsigned side);
#endif

#include "NativeArmClavicle.inl"
static unsigned bodyGeneration=~0u,frame=~0u,readyMask=0,trackedHands=0;
#if defined(METRO_IK_DIAGNOSTICS)
static unsigned attempts[2]={},solves[2]={},handApplies[2]={};
#endif
static float targets[8][12]={};
#if defined(METRO_SHARED_BODY_GRAB)
// Same-frame position-driven IK targets, captured before sleeve pronation.
// Equipment follows the arm and its stretch without rolling around it when
// the wrist rotates. Skinning and the watch still use the original targets.
static float equipmentTargets[2][2][12]={};
#endif
#if defined(METRO_IK_DIAGNOSTICS)
static float wrists[2][12]={},submittedParents[2][12]={},palmSkins[2][12]={};
#endif
#if defined(METRO_IK_DIAGNOSTICS)
static float bodyHead[12]={};
#endif
static float bodyView[12]={},shouldersBody[2][3]={},shouldersView[2][3]={},claviclesView[2][3]={};
static float bodyReflection[12]={};
static bool reflectedArm[2]={};
static unsigned long long bodyEpoch=0;static bool bodyReady=false,inferredFit=false;static float inferredCentre[3]={};
static unsigned previousFrame[2]={~0u,~0u},previousGeneration[2]={~0u,~0u};static unsigned long long previousEpoch[2]={};
static bool twistValid[2]={};static double twistAngles[2]={};
static HandArmIK::Vector seatedElbowBends[2]={};
static double twistSeconds=0;
static LARGE_INTEGER twistFrequency={},twistTick={};
#if defined(METRO_IK_DIAGNOSTICS)
static bool twistHeld[2]={},clavicleAdjusted[2]={};
#endif
static bool Body(const float identity[12]){
    float head[12],view[12],inverse[12];unsigned long long epoch=0;unsigned hands=0;
    if(!VRPose::GetArmBodyFrameHeadRelative(head,&epoch,&hands)
        ||!NativeVisualReplay::ComposeHeadCenteredMount(head,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],identity,view)
        ||!NativeVisualReplay::MountInverse(view,inverse)){bodyReady=false;return false;}
    if(VRMenu::LeftHandedActive()){
        float reflected[12];memcpy(reflected,view,48);
        NativeVisualReplay::ReflectLocalX(reflected);
        NativeVisualReplay::MountMultiply(reflected,inverse,bodyReflection);
    }
    if(!inferredFit){bodyReady=false;return false;}
    const float half=.1849787357f; // audited normal bind shoulder separation / 2
    float fit[2]={};VRPose::GetArmShoulderFitOffset(fit);
    // User-requested prologue fit: both anchors sit 3 cm farther back.
    // Preserve the shared saved fit, height, hand targets and other outfits.
    const float outfitDepth=ArmGeometryCore06::family==HandArmFamily::Kind::Opening?-.03f:0.f;
    for(unsigned side=0;side<2;++side){
        float p[3]={side?half:-half,inferredCentre[1]+VRMenu::GetSettings().ikShoulderHeightCm*.01f+fit[0],inferredCentre[2]+fit[1]+outfitDepth};
        memcpy(shouldersBody[side],p,sizeof(p));
        for(unsigned axis=0;axis<3;++axis)shouldersView[side][axis]=view[axis*4]*p[0]+view[axis*4+1]*p[1]+view[axis*4+2]*p[2]+view[axis*4+3];
    }
    ARM_DIAGNOSTIC(memcpy(bodyHead,head,sizeof(head)));memcpy(bodyView,view,sizeof(view));bodyEpoch=epoch;trackedHands=hands;bodyReady=true;return true;
}
static bool Allowed(){
    const unsigned steps=unsigned(sizeof(kWeaponScaleSteps)/sizeof(kWeaponScaleSteps[0]));
    return ArmProbe::requested && VRPose::IsGameplayModeActive() && !VRPose::IsNativeMainMenuCached()

        && !VRPose::NativeScriptedHandAssemblyActive()
        && (!VRPose::NativeScriptedViewmodelActive()||ArmGeometryCore06::family==HandArmFamily::Kind::Late)
        && !VRPose::IsChargerVisualActive() && !VRPose::IsJournalPresented()
        && !VRMenu::GetSettings().gamepadMode
        && kWeaponScaleSteps[unsigned(VRPose::GetWeaponScaleStep())%steps]==1.f
        && HandArmEligibility::DefaultTrackingScale(VRPose::GetTrackingWorldScale())
        && G->vrCachedViewValid && sWeaponFirstEyeCorrectionValid;
}

static bool Enabled(){return ArmProbe::requested;}

static bool BeginFrame(){
    if(!Enabled()||!Allowed()||sArmSleeveStagedFrame!=G->frame_no){readyMask=0;twistValid[0]=twistValid[1]=false;return false;}
    const unsigned generation=VRPose::GetControllerRecenterGeneration();
    if(frame==G->frame_no&&bodyGeneration==generation)return bodyReady;
    frame=G->frame_no;bodyGeneration=generation;readyMask=0;bodyReady=false;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};if(!Body(identity)){twistValid[0]=twistValid[1]=false;return false;}
    // One clock sample shared by both arms and both eyes, with no device or
    // scene queries. Continuity reset below still owns gaps/recenter changes.
    if(!twistFrequency.QuadPart)QueryPerformanceFrequency(&twistFrequency);
    LARGE_INTEGER tick;QueryPerformanceCounter(&tick);
    twistSeconds=twistTick.QuadPart&&twistFrequency.QuadPart&&tick.QuadPart>=twistTick.QuadPart
        ?double(tick.QuadPart-twistTick.QuadPart)/double(twistFrequency.QuadPart):0.;
    twistTick=tick;
    for(unsigned side=0;side<2;++side){if(!(trackedHands&(1u<<side)))twistValid[side]=false;}
    for(unsigned side=0;side<2;++side)for(unsigned axis=0;axis<3;++axis){
        const float* b=bodyView;const auto* rest=shouldersBody[side];const auto* d=clavicleToRestShoulder[side];
        claviclesView[side][axis]=b[axis*4]*(rest[0]-d[0])+b[axis*4+1]*(rest[1]-d[1])+b[axis*4+2]*(rest[2]-d[2])+b[axis*4+3];
    }
    return true;
}
static bool Hand(bool left,const float parent[12],ID3D11Buffer* bound,float out[1024]){
    const unsigned side=left?0:1,bit=1u<<side;
    if(!ArmGeometryCore06::Bindings()||!BeginFrame()||!(trackedHands&bit)){twistValid[side]=false;return false;}
    const auto found=sBonePaletteUploaded.find(bound);
    if(found==sBonePaletteUploaded.end()||found->second.frame!=G->frame_no||found->second.data.size()!=3856){
        sBonePaletteUploadWanted.insert(bound);twistValid[side]=false;return false;
    }
    memcpy(out,found->second.data.data(),3856);
    // Solve the authored anatomy in its original torso chart. Reflect the
    // submitted parent into that chart, then skin there. The actual draw's
    // reflected parent takes the completed sleeve and hand back to the player.
    const bool reflected=VRMenu::LeftHandedActive()&&NativeVisualReplay::ReversesWinding(parent);
    float canonical[12];
    if(reflected){NativeVisualReplay::MountMultiply(bodyReflection,parent,canonical);parent=canonical;}
    if(!(readyMask&bit)){
        ARM_DIAGNOSTIC(++attempts[side]);const unsigned generation=VRPose::GetControllerRecenterGeneration();
        if(previousFrame[side]+1u!=G->frame_no||previousGeneration[side]!=generation||previousEpoch[side]!=bodyEpoch)twistValid[side]=false;
        float posedPalm[12],wrist[12],staged[4][12];const unsigned palmRow=HandArmFamily::Get(ArmGeometryCore06::family).palms[side];
        const auto palm=ArmGeometryCore06::A(out+(palmRow+1)*4),p=ArmGeometryCore06::A(parent);
        if(!HandFingerPose::Rigid(p)||!HandFingerPose::Rigid(palm)){twistValid[side]=false;return false;}
        NativeVisualReplay::MountMultiply(palm.m,ArmGeometryCore06::Bindings()->palmBind[side].m,posedPalm);
        NativeVisualReplay::MountMultiply(parent,posedPalm,wrist);bool adjusted=false,held=false;double next;
        const bool seated=VRMenu::SeatedModeActive();
        ArmGeometryCore06::SeatedBend seatedBend={twistValid[side]?seatedElbowBends+side:nullptr,twistSeconds,{}};
        if(!ArmGeometryCore06::SolveSide(side,wrist,shouldersView[side],bodyView,claviclesView[side],staged,&adjusted,
            seated?&seatedBend:nullptr)){twistValid[side]=false;return false;}
#if defined(METRO_SHARED_BODY_GRAB)
        memcpy(equipmentTargets[side][ArmEquipment::Upper],staged[3],48);memcpy(equipmentTargets[side][ArmEquipment::Forearm],staged[1],48);
#endif
        if(!ArmForearmTwist06::ApplySide(side,staged,wrist,twistValid[side]?twistAngles+side:nullptr,twistSeconds,&next,&held)){twistValid[side]=false;return false;}
        if(seated)seatedElbowBends[side]=seatedBend.next;
        memcpy(targets+side*4,staged,sizeof(staged));ARM_DIAGNOSTIC(memcpy(wrists[side],wrist,48);memcpy(submittedParents[side],parent,48);memcpy(palmSkins[side],palm.m,48));
        reflectedArm[side]=reflected;
        twistAngles[side]=next;ARM_DIAGNOSTIC(twistHeld[side]=held;clavicleAdjusted[side]=adjusted);twistValid[side]=true;
        previousFrame[side]=G->frame_no;previousGeneration[side]=generation;previousEpoch[side]=bodyEpoch;readyMask|=bit;ARM_DIAGNOSTIC(++solves[side]);
    }
    if(ArmGeometryCore06::family==HandArmFamily::Kind::Normal){
        if(!ArmGeometryCore06::Skin(targets,parent,false,left,bit,out))return false;
    }else if(!ArmGeometryCore06::SkinCombined(targets,parent,side,out))return false;
    ARM_DIAGNOSTIC(++handApplies[side]);
#if defined(METRO_SHARED_BODY_GRAB)
    PublishArmEquipment(side);
#endif
    return true;
}
static bool Sleeve(float out[1024],float parent[12],unsigned* sides){
    if(!sides||!BeginFrame()||!readyMask)return false;
    const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);const auto* bytes=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
    if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no||raw->second.data.size()!=3856||!bytes||sIAStrides[1]!=64)return false;
    memcpy(out,raw->second.data.data(),3856);memcpy(parent,bytes,48);
    if(!ArmGeometryCore06::Skin(targets,parent,true,false,readyMask,out))return false;
    *sides=readyMask;return true;
}
}
