// Unmodified, same-frame rig acquisition. Select only an admitted visible outfit.
namespace ArmReference21 {
static HandArmNativeReference::Sample samples[2],pendingNormal;
static float palettes[2][964],pendingNormalPalette[964];
static ID3D11DeviceContext1* owner=nullptr,*pendingOwner=nullptr;
static unsigned long long generation=0,serial=0;
static unsigned pairs=0;static bool ready=false;
#if defined(METRO_IK_DIAGNOSTICS)
static unsigned rejections=0,acquiredFrame=~0u;
#endif
static void Select(ID3D11DeviceContext1* context,HandArmFamily::Kind family){
    const auto gen=StereoTwin::gViewGeneration;
    if(owner==context&&generation==gen&&ArmGeometryCore06::family==family)return;
    owner=context;generation=gen;++serial;ready=false;pairs=0;
#if defined(METRO_SHARED_BODY_GRAB)
    VRPose::ResetLeftArmEquipmentFrame();
#endif
    ArmGeometryCore06::family=family;ArmGeometryCore06::ResetReference();
    ArmGeometry06::inferredFit=false;ArmGeometry06::bodyReady=false;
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
static void Acquire(){
    if(ready||pairs>=64||samples[0].frame!=G->frame_no||samples[1].frame!=G->frame_no
        ||samples[0].generation!=generation||samples[1].generation!=generation)return;
    float head[12],view[12],inverse[12];unsigned long long epoch;unsigned tracked;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    if(!VRPose::GetArmBodyFrameHeadRelative(head,&epoch,&tracked)
        ||!NativeVisualReplay::ComposeHeadCenteredMount(head,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],identity,view)
        ||!NativeVisualReplay::MountInverse(view,inverse))return;
    ++pairs;
    if(!ArmGeometryCore06::AcquireReference(samples[0],samples[1])
        ||!ArmGeometryCore06::AcquireClavicles(samples[0],inverse)){
        ArmGeometryCore06::ResetReference();ARM_DIAGNOSTIC(++rejections);return;
    }
    const auto& rig=ArmGeometryCore06::Rig();float middle[3];
    for(unsigned axis=0;axis<3;++axis)middle[axis]=float((axis==0?rig.source[0].shoulder.x:axis==1?rig.source[0].shoulder.y:rig.source[0].shoulder.z)
        +(axis==0?rig.source[1].shoulder.x:axis==1?rig.source[1].shoulder.y:rig.source[1].shoulder.z))*.5f;
    ArmGeometry06::inferredCentre[0]=0;
    for(unsigned axis=1;axis<3;++axis)ArmGeometry06::inferredCentre[axis]=inverse[axis*4]*middle[0]+inverse[axis*4+1]*middle[1]+inverse[axis*4+2]*middle[2]+inverse[axis*4+3];
    ArmGeometry06::inferredFit=true;ready=true;ARM_DIAGNOSTIC(acquiredFrame=G->frame_no);
}
static void Note(ID3D11DeviceContext1* context,unsigned kind){
    if(!ArmProbe::requested||!context||kind>1||!StereoTwin::gViewGeneration)return;
    if(kind==0){
        if(ready&&owner==context&&generation==StereoTwin::gViewGeneration)return;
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
    sArmSleeveStagedFrame=G->frame_no;return true;
}
}
