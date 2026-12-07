// Unmodified, same-frame rig acquisition. Select only an admitted visible outfit.
namespace ArmReference21 {
static HandArmNativeReference::Sample samples[2],pendingNormal;
static float palettes[2][964],pendingNormalPalette[964];
static ID3D11DeviceContext1* owner=nullptr,*pendingOwner=nullptr;
static unsigned long long generation=0,serial=0;
static unsigned pairs=0;static bool ready=false;
struct ClavicleReference {
    HandFingerPose::Affine clavicles[2]={};
    bool hasClavicles=false,valid=false;
};
static ClavicleReference clavicleReferences[static_cast<unsigned>(HandArmFamily::Kind::Opening)+1];
static bool watchForearmRequested=false;
static unsigned watchForearmFrame=~0u;
static HandFingerPose::Affine watchForearm={};
#if defined(METRO_IK_DIAGNOSTICS)
static unsigned rejections=0,acquiredFrame=~0u;
#endif
static void Select(ID3D11DeviceContext1* context,HandArmFamily::Kind family){
    const auto gen=StereoTwin::gViewGeneration;
    if(owner==context&&generation==gen&&ArmGeometryCore06::family==family)return;
    owner=context;generation=gen;++serial;ready=false;pairs=0;
    watchForearmFrame=~0u;
#if defined(METRO_SHARED_BODY_GRAB)
    VRPose::ResetLeftArmEquipmentFrame();
#endif
    ArmGeometryCore06::family=family;ArmGeometryCore06::ResetReference();
    ArmGeometry06::bodyReady=false;
    ArmGeometry06::frame=~0u;ArmGeometry06::readyMask=0;sArmSleeveStagedFrame=~0u;
    ArmGeometry06::twistValid[0]=ArmGeometry06::twistValid[1]=false;
    samples[0].generation=samples[1].generation=0;
    ARM_DIAGNOSTIC(rejections=0;acquiredFrame=~0u);
}
static bool CopySource(unsigned kind){
    const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);
    const auto* parent=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
    if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no
        ||raw->second.data.size()!=3856||!parent||sIAStrides[1]!=64)return false;
    auto& sample=samples[kind];sample.frame=G->frame_no;sample.floats=964;
    sample.generation=generation;sample.palette=palettes[kind];
    memcpy(palettes[kind],raw->second.data.data(),3856);memcpy(sample.parent.m,parent,48);return true;
}
static void NoteWatchForearm(ID3D11DeviceContext1* context,unsigned row){
    if(!watchForearmRequested||!ready||owner!=context
        ||generation!=StereoTwin::gViewGeneration||watchForearmFrame==G->frame_no)return;
    const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);
    const auto* parent=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
    if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no
        ||raw->second.data.size()!=3856||!parent||sIAStrides[1]!=64)return;
    const auto* bindings=ArmGeometryCore06::Bindings();
    if(!bindings)return;
    HandFingerPose::Affine skin,instance;
    memcpy(skin.m,raw->second.data.data()+(1+row)*16,sizeof(skin.m));
    memcpy(instance.m,parent,sizeof(instance.m));
    if(!HandFingerPose::Rigid(skin)||!HandFingerPose::Rigid(instance))return;
    const auto joint=HandFingerPose::Multiply(instance,
        HandFingerPose::Multiply(skin,bindings->jointBind[1]));
    if(!HandFingerPose::Rigid(joint))return;
    watchForearm=joint;
    watchForearmFrame=G->frame_no;
}
static void Acquire(){
    if(ready||pairs>=64||samples[0].frame!=G->frame_no||samples[1].frame!=G->frame_no
        ||samples[0].generation!=generation||samples[1].generation!=generation)return;
    float head[12],view[12],inverse[12];unsigned long long epoch;unsigned tracked;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    if(!VRPose::GetArmBodyFrameHeadRelative(head,&epoch,&tracked)
        ||!NativeVisualReplay::ComposeHeadCenteredMount(head,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],identity,view)
        ||!NativeVisualReplay::MountInverse(view,inverse))return;
    ++pairs;
    auto& reference=clavicleReferences[static_cast<unsigned>(ArmGeometryCore06::family)];
    if(!ArmGeometryCore06::AcquireReference(samples[0],samples[1])
        ||(!reference.valid&&!ArmGeometryCore06::AcquireClavicles(samples[0],inverse))){
        ArmGeometryCore06::ResetReference();ARM_DIAGNOSTIC(++rejections);return;
    }
    if(!reference.valid){
        reference.hasClavicles=ArmGeometryCore06::clavicleReference;
        if(reference.hasClavicles)
            memcpy(reference.clavicles,ArmGeometryCore06::clavicleBody,sizeof(reference.clavicles));
        reference.valid=true;
    }
    ArmGeometryCore06::clavicleReference=reference.hasClavicles;
    if(reference.hasClavicles)
        memcpy(ArmGeometryCore06::clavicleBody,reference.clavicles,sizeof(reference.clavicles));
    ready=true;ARM_DIAGNOSTIC(acquiredFrame=G->frame_no);
}
static void Note(ID3D11DeviceContext1* context,unsigned kind){
    if(!ArmProbe::requested||!context||kind>1||!StereoTwin::gViewGeneration)return;
    if(kind==0){
        if(ready&&owner==context&&generation==StereoTwin::gViewGeneration){
            if(ArmGeometryCore06::family==HandArmFamily::Kind::Normal)NoteWatchForearm(context,3);
            return;
        }
        // Hidden normal sleeves must not invalidate another visible outfit.
        const auto raw=sBonePaletteCPUSnapshots.find(sBoundVSCB[8]);
        const auto* parent=ViewDynamicShadowRange(sIAVertexBuffers[1],sIAOffsets[1],64);
        if(raw==sBonePaletteCPUSnapshots.end()||raw->second.frame!=G->frame_no
            ||raw->second.data.size()!=3856||!parent||sIAStrides[1]!=64)return;
        pendingNormal.frame=G->frame_no;pendingNormal.floats=964;pendingNormal.generation=StereoTwin::gViewGeneration;
        pendingNormal.palette=pendingNormalPalette;pendingOwner=context;
        memcpy(pendingNormalPalette,raw->second.data.data(),3856);memcpy(pendingNormal.parent.m,parent,48);
        if(owner!=context||generation!=pendingNormal.generation||ArmGeometryCore06::family!=HandArmFamily::Kind::Normal)return;
        samples[0]=pendingNormal;Acquire();return;
    }
    Select(context,HandArmFamily::Kind::Normal);
    NoteWatchForearm(context,HandArmFamily::Get(HandArmFamily::Kind::Normal).twists[0][1]);
    if(!ArmGeometry06::Allowed()||ready||pairs>=64)return;
    if(pendingOwner==context&&pendingNormal.generation==generation&&pendingNormal.frame==G->frame_no)samples[0]=pendingNormal;
    if(CopySource(1))Acquire();
}
static bool NoteCombined(ID3D11DeviceContext1* context,HandArmFamily::Kind family){
    if(!ArmProbe::requested||!context||!StereoTwin::gViewGeneration||family==HandArmFamily::Kind::Normal)return false;
    Select(context,family);
    if(!ArmGeometry06::Allowed())return false;
    if(!ready&&pairs<64&&CopySource(0)){samples[1]=samples[0];Acquire();}
    if(!ready)return false;
    NoteWatchForearm(context,HandArmFamily::Get(family).twists[0][1]);
    sArmSleeveStagedFrame=G->frame_no;return true;
}
}
