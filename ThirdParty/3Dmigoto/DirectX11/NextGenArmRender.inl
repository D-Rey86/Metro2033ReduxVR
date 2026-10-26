// Audited outfit bridge. Native draw/material/geometry and both stereo targets
// remain in charge; only the consumed bone rows are privately substituted.
#include "NextGenArmPalette.h"
#include "NextGenFreeHandPose.h"
#include "NextGenFreeRightHandPose.h"
#if defined(METRO_ARTICULATED_HANDS)
static bool ApplyFreeHandFingerPose(bool,float*,size_t,bool,bool);
#endif
namespace NextGenArmRender {
static NextGenFreeHandPose::Pose freeLeftPose;
static NextGenFreeRightHandPose::Pose freeRightPose;
static bool rightFree=false,rightContactReady=false;
static float drawParent[12]={},rightPalm[3]={},rightBounds[6]={},rightGrip[12]={};
static unsigned healingPublishedFrame=~0u;
static bool EligibleFreeRight(HandArmFamily::Kind kind){
    return NextGenFreeRightHandPose::Supported(kind)&&VRPose::IsNativePrimaryEmptyForFreeHand()
        &&!VRPose::IsJournalPresented()&&!VRPose::IsChargerVisualActive();
}
static float contactHeadParent[12]={};
static bool contactReady=false;
static NextGenArmPalette::History<108> handHistory;
static NextGenArmPalette::History<24> sleeveHistory;
static NextGenArmPalette::History<138> rangerHistory;
static NextGenArmPalette::History<120> armoryHistory;
static NextGenArmPalette::History<126> openingHistory;
static NativeVisualReplay::ComPtr<ID3D11Buffer> previousBuffer;
static ID3D11Buffer* currentBuffer=nullptr;
static ID3D11DeviceContext1* owner=nullptr;
static uint64_t resourceGeneration=0,bodyEpoch=0;
static unsigned frame=~0u;
static HandArmFamily::Kind family=HandArmFamily::Kind::Normal;
static bool prepared=false,historyReady=false,solved=false,twistValid=false;
static double twist[2]={};
static LARGE_INTEGER frequency={},tick={};
static NextGenViewmodelPacket::Hand hand={};
static NextGenViewmodelPacket::Rig rig={};
static NextGenInstanceFormat::Payload nativeWatch={};
static float watchTarget[12]={};
static HandFingerPose::Affine watchCorrection={},watchPivot={};
static HandArmRetarget::Vector watchStretchAxis={};
static double watchStretchFactor=1;
static bool watchReady=false;
static float completedPalms[2][12]={};
static unsigned submittedPalmFrame=~0u,palmRecenter=0;
static float nativeCurrent[2][964]={},current[2][964]={},previous[2][552]={};
static void Invalidate(){prepared=historyReady=solved=watchReady=contactReady=rightFree=rightContactReady=false;submittedPalmFrame=healingPublishedFrame=~0u;handHistory.Reset();sleeveHistory.Reset();rangerHistory.Reset();armoryHistory.Reset();openingHistory.Reset();twistValid=false;}
static void Reset(){Invalidate();previousBuffer.Reset();currentBuffer=nullptr;owner=nullptr;resourceGeneration=0;frame=~0u;}
static bool CopyPacket(const void* packet,const NextGenViewmodelPacket::Rig& source,const NextGenHandFamily::Profile& profile) {
    __try {
        const auto* bytes=static_cast<const BYTE*>(packet);
        if(!bytes)return false;
        const NextGenViewmodelPacket::PaletteSpan palettes[2]={source.hands,source.sleeves};
        for(unsigned i=0;i<(profile.kind==HandArmFamily::Kind::Normal?2u:1u);++i){const auto& p=palettes[i];
            if(p.rows!=(i?24u:profile.rows)||!p.current||!p.previous
                ||p.current>32768-p.rows*16||p.previous>32768-p.rows*16)return false;
            memset(nativeCurrent[i],0,sizeof(nativeCurrent[i]));
            for(unsigned lane=0;lane<4;++lane)memcpy(nativeCurrent[i]+lane,&p.rows,4);
            memcpy(nativeCurrent[i]+4,bytes+p.current,p.rows*16);
            memcpy(previous[i],bytes+p.previous,p.rows*16);
        }
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool PrepareWatch(const NextGenInstanceFormat::Payload& source) {
    using namespace ArmGeometryCore06;
    HandFingerPose::Affine mounted;
    if(!NextGenInstanceFormat::FiniteTransforms(source)
        ||!HandArmAttachment::Mount(watchCorrection,A(source.current),0,mounted))return false;
    if(watchStretchFactor!=1){
        const auto shift=Scale(watchStretchAxis,Dot(Subtract(P(mounted),P(watchPivot)),watchStretchAxis)*(watchStretchFactor-1));
        mounted.m[3]+=float(shift.x);mounted.m[7]+=float(shift.y);mounted.m[11]+=float(shift.z);
    }
    if(family==HandArmFamily::Kind::Late){
        const float clearance=0.010700874f+12.f/32768.f;
        for(unsigned row=0;row<3;++row)mounted.m[row*4+3]+=mounted.m[row*4+1]*clearance;
    }
    if(!HandFingerPose::Rigid(mounted))return false;
    nativeWatch=source;memcpy(watchTarget,mounted.m,48);watchReady=true;return true;
}
#if defined(METRO_SHARED_BODY_GRAB)
static void PublishEquipment(unsigned side,unsigned recenter,const float (&targets)[8][12],
    const float (&equipment)[2][2][12]) {
    using namespace ArmGeometryCore06;
    ArmEquipment::Frame sample;sample.frame=frame;sample.recenter=recenter;sample.epoch=bodyEpoch;
    sample.reference=ArmReference21::serial;sample.generation=resourceGeneration;
    const auto lower=TargetHinge(side,1,A(targets[side*4]));
    const auto upper=TargetHinge(side,0,A(targets[side*4+2]));
    const auto wrist=FitAttachment(side,1,lower,HandFingerPose::Multiply(lower,Rig().palmFromLower[side]));
    const Vector ends[3]={P(upper),P(lower),P(wrist)};
    for(unsigned segment=0;segment<2;++segment){
        auto& output=sample.segments[segment];output.rigid=A(equipment[side][segment]);
        if(!HandArmRetarget::StretchAtPivot(output.rigid,stretchAxes[side][segment],
            stretchFactors[side][segment],output.deformed))return;
        for(unsigned r=0;r<3;++r){
            output.start[r]=float(r==0?ends[segment].x:r==1?ends[segment].y:ends[segment].z);
            output.end[r]=float(r==0?ends[segment+1].x:r==1?ends[segment+1].y:ends[segment+1].z);
        }
    }
    VRPose::PublishArmEquipmentFrame(side,sample);
}
#endif
static bool Solve(const float submittedParent[12],unsigned recenter,double seconds) {
    using namespace ArmGeometryCore06;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    if(!ArmReference21::ready||!ArmGeometry06::Body(identity)||ArmGeometry06::trackedHands!=3)return false;
    if(bodyEpoch!=ArmGeometry06::bodyEpoch)twistValid=false;
    bodyEpoch=ArmGeometry06::bodyEpoch;
    float modelGrip[12],headGrip[12],headParent[12],leftParent[12];
    const auto* profile=NextGenHandFamily::Get(family);if(!profile)return false;
    const auto& layout=HandArmFamily::Get(family);
    contactReady=false;
    rightContactReady=false;
    const bool frozen=family!=HandArmFamily::Kind::Opening
        ||(VRPose::IsGameplayModeActive()&&!VRPose::ScriptedHandPerformanceActive());
    if(frozen){
        if(!freeLeftPose.Initialize()||!freeLeftPose.Apply(current[0],964,family))return false;
#if defined(METRO_ARTICULATED_HANDS)
        if(family!=HandArmFamily::Kind::Opening&&freeLeftPose.Approved())
            ApplyFreeHandFingerPose(true,current[0],964,true,family==HandArmFamily::Kind::Late);
#endif
    }
    if(rightFree){
        if(!freeRightPose.Initialize()||!freeRightPose.Apply(current[0],964,family))return false;
#if defined(METRO_ARTICULATED_HANDS)
        if(freeRightPose.Approved())
            ApplyFreeHandFingerPose(false,current[0],964,false,family==HandArmFamily::Kind::Late);
#endif
    }
    if(!ControllerHandMount::ModelFromGrip(current[0],964,layout.palms[0],true,modelGrip)
        ||!VRPose::GetControllerHandModelPoseHeadRelative(true,headGrip)
        ||!ControllerHandMount::HeadParent(headGrip,modelGrip,1.f,1.f,headParent)
        ||!NativeVisualReplay::ComposeHeadCenteredMount(headParent,G->vrViewCorrection3x4,
            G->vrEyeOffsetView[0],identity,leftParent)
        ||!NextGenArmPalette::Left(current[0],submittedParent,leftParent,profile->leftBones)) return false;
    if(rightFree){
        float rightModel[12],rightHead[12],rightTarget[12],rightTracking[12];
        if(!ControllerHandMount::ModelFromGrip(current[0],964,layout.palms[1],false,rightModel)
            ||!VRPose::GetControllerHandModelPoseHeadRelative(false,rightHead)
            ||!ControllerHandMount::HeadParent(rightHead,rightModel,1.f,1.f,rightTracking)
            ||!NativeVisualReplay::ComposeHeadCenteredMount(rightTracking,G->vrViewCorrection3x4,
                G->vrEyeOffsetView[0],identity,rightTarget)
            ||!NextGenArmPalette::Right(current[0],submittedParent,rightTarget,profile->leftBones))return false;
    }
    float targets[8][12]={};double next[2]={};
#if defined(METRO_SHARED_BODY_GRAB)
    float equipment[2][2][12]={};
#endif
    const auto* bind=Bindings();if(!bind)return false;
    for(unsigned side=0;side<2;++side){
        const unsigned row=layout.palms[side];
        float modelPalm[12],wrist[12],clavicle[3];
        NativeVisualReplay::MountMultiply(current[0]+(row+1)*4,bind->palmBind[side].m,modelPalm);
        NativeVisualReplay::MountMultiply(submittedParent,modelPalm,wrist);
        if(side==0||rightFree){
            // Transport each free island before IK so palm, cuff and wrist
            // share the existing hand collision result. Armed right stays native.
            float bounds[6],contactParent[12],delta[12];
            memcpy(contactParent,submittedParent,48);
            if(VRPose::GetWorldHandBounds(unsigned(family),side==0,current[0],964,bounds)
                &&VRPose::ConstrainWorldHandInEyeChart(side==0,contactParent,bounds,modelPalm,unsigned(family),delta)){
                if(side==0){
                    if(!NextGenArmPalette::Contact(current[0],submittedParent,contactParent,
                        modelPalm,profile->leftBones,wrist))return false;
                }else{
                    if(!NextGenArmPalette::Right(current[0],submittedParent,contactParent,profile->leftBones))return false;
                    NativeVisualReplay::MountMultiply(contactParent,modelPalm,wrist);
                }
            }
        }
        for(unsigned axis=0;axis<3;++axis){const auto* b=ArmGeometry06::bodyView;
            const auto* rest=ArmGeometry06::shouldersBody[side];const auto* d=ArmGeometry06::clavicleToRestShoulder[side];
            clavicle[axis]=b[axis*4]*(rest[0]-d[0])+b[axis*4+1]*(rest[1]-d[1])+b[axis*4+2]*(rest[2]-d[2])+b[axis*4+3];
        }
        bool adjusted=false,held=false;
        if(!SolveSide(side,wrist,ArmGeometry06::shouldersView[side],ArmGeometry06::bodyView,
            clavicle,targets+side*4,&adjusted))return false;
#if defined(METRO_SHARED_BODY_GRAB)
        // Match the accepted attachment contract: position-driven arm frames
        // precede sleeve pronation; stretches are the completed IK results.
        memcpy(equipment[side][ArmEquipment::Upper],targets[side*4+3],48);
        memcpy(equipment[side][ArmEquipment::Forearm],targets[side*4+1],48);
#endif
        if(!ArmForearmTwist06::ApplySide(side,targets+side*4,wrist,twistValid?twist+side:nullptr,
            seconds,next+side,&held))return false;
    }
    if(family==HandArmFamily::Kind::Normal){
        if(!Skin(targets,submittedParent,false,true,1,current[0])
            ||!Skin(targets,submittedParent,false,false,2,current[0])
            ||!Skin(targets,submittedParent,true,false,3,current[1]))return false;
    }else if(!SkinCombined(targets,submittedParent,0,current[0])
        ||!SkinCombined(targets,submittedParent,1,current[0]))return false;
    // Derive the attachment from this frame's unmodified native forearm.
    // Each audited cuff maps its second lower-arm deformer to joint1.
    const auto forearm=HandFingerPose::Multiply(A(sNextGenNativeHandReference.instance.current),
        HandFingerPose::Multiply(A(nativeCurrent[0]+(layout.twists[0][1]+1)*4),bind->jointBind[1]));
    if(!HandArmAttachment::Correction(forearm,A(targets[1]),watchCorrection))return false;
    watchPivot=A(targets[1]);watchStretchAxis=stretchAxes[0][1];watchStretchFactor=stretchFactors[0][1];
    // Combined-outfit casings can be in a later command packet. Derive the target at
    // that actual native draw, using this frame's solved forearm and stretch.
    if(family==HandArmFamily::Kind::Normal&&!PrepareWatch(nativeWatch))return false;
    // Retain the actual completed skin palm for held rigid equipment. The
    // acquisition below admits it only when this hand palette reaches a draw.
    for(unsigned side=0;side<2;++side){float modelPalm[12];
        NativeVisualReplay::MountMultiply(current[0]+(layout.palms[side]+1)*4,bind->palmBind[side].m,modelPalm);
        NativeVisualReplay::MountMultiply(submittedParent,modelPalm,completedPalms[side]);}
    palmRecenter=recenter;
    contactReady=frozen&&freeLeftPose.ContactParent(current[0],964,submittedParent,
        G->vrViewCorrection3x4,contactHeadParent,family);
    memcpy(drawParent,submittedParent,48);
    if(rightFree){
        const bool late=family==HandArmFamily::Kind::Late;
        rightContactReady=NextGenFreeRightHandPose::Palm(current[0],964,family,rightPalm)
            &&SharedHandContact::Bounds(current[0],964,late,rightBounds)
            &&HealingVisual::RightModelGrip(current[0],964,late,rightGrip);
    }
    memcpy(twist,next,sizeof(twist));twistValid=true;
#if defined(METRO_SHARED_BODY_GRAB)
    for(unsigned side=0;side<2;++side)PublishEquipment(side,recenter,targets,equipment);
#endif
    (void)recenter;return true;
}
static void Begin(ID3D11DeviceContext1* context,ID3D11Device1* device,
    const NextGenNativeHandReference& reference,const float affine[12],uint64_t epoch,bool deform,bool freeRight) {
    const auto gen=reference.generation;
    if(owner!=context||resourceGeneration!=gen||family!=reference.hand.family){
        Reset();owner=context;resourceGeneration=gen;family=reference.hand.family;}
    frame=G->frame_no;prepared=false;solved=false;watchReady=false;contactReady=false;
    const auto* profile=NextGenHandFamily::Get(family);
    if(!profile||!ArmProbe::requested||!gen||!epoch||reference.rig.hands.rows!=profile->rows
        ||!HandArmEligibility::DefaultTrackingScale(VRPose::GetTrackingWorldScale())
        ||kWeaponScaleSteps[unsigned(VRPose::GetWeaponScaleStep())%_countof(kWeaponScaleSteps)]!=1.f) {Invalidate();return;}
    if(family==HandArmFamily::Kind::Normal){
        if(!MatchesIKHandFamilyGeometry(context,reference.rig.sleeve.start,INT(reference.rig.sleeve.base),6576,
            HandArmRigData::SleeveGeometry)){Invalidate();return;}
        const auto* sleeve=ViewDynamicShadowRange(sIAVertexBuffers[1],reference.rig.sleeve.instanceOffset,112);
        if(!sleeve||memcmp(sleeve,&reference.instance,96)){Invalidate();return;}
    }
    if(!CopyPacket(VRPose::GetNextGenNativeCommandPacket(),reference.rig,*profile)) {Invalidate();return;}
    hand=reference.hand;rig=reference.rig;
    if(family==HandArmFamily::Kind::Normal){
        const auto* watch=ViewDynamicShadowRange(sIAVertexBuffers[1],rig.watch.instanceOffset,112);
        if(rig.watch.count!=6108 || !watch
            ||!MatchesIKHandFamilyGeometry(context,rig.watch.start,INT(rig.watch.base),6108,0x407AE531C15FB3E2ull)){
            Invalidate();return;
        }
        memcpy(&nativeWatch,watch,sizeof(nativeWatch));
        if(!NextGenInstanceFormat::FiniteTransforms(nativeWatch)){Invalidate();return;}
    }else if(!rig.camera.valid){
        Invalidate();return;
    }
    // Reuse the established current-palette resource. Previous skinning needs
    // its own native3888-byte layout; neither buffer is a render surface.
    currentBuffer=ArmCombined::Palette(context);
    if(!previousBuffer){D3D11_BUFFER_DESC desc={};desc.ByteWidth=3888;desc.Usage=D3D11_USAGE_DEFAULT;
        desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if(FAILED(device->CreateBuffer(&desc,nullptr,previousBuffer.GetAddressOf()))){Invalidate();return;}}
    if(!currentBuffer){Invalidate();return;}
    ArmReference21::Select(context,family);
    if(!ArmReference21::ready){
        for(unsigned i=0;i<2;++i){auto& sample=ArmReference21::samples[i];sample.frame=frame;
            sample.generation=gen;sample.floats=964;sample.palette=ArmReference21::palettes[i];
            memcpy(ArmReference21::palettes[i],nativeCurrent[family==HandArmFamily::Kind::Normal&&!i?1:0],3856);
            memcpy(sample.parent.m,reference.instance.current,48);}
        ArmReference21::Acquire();
    }
    const unsigned recenter=VRPose::GetControllerRecenterGeneration();
    float retained[2][552]={};
    if(family==HandArmFamily::Kind::Normal)
        historyReady=handHistory.Previous(previous[0],reference.instance.previous,frame,epoch,gen,recenter,retained[0])
            &&sleeveHistory.Previous(previous[1],reference.instance.previous,frame,epoch,gen,recenter,retained[1]);
    else if(family==HandArmFamily::Kind::Armory)
        historyReady=armoryHistory.Previous(previous[0],reference.instance.previous,frame,epoch,gen,recenter,retained[0]);
    else if(family==HandArmFamily::Kind::Opening)
        historyReady=openingHistory.Previous(previous[0],reference.instance.previous,frame,epoch,gen,recenter,retained[0]);
    else historyReady=rangerHistory.Previous(previous[0],reference.instance.previous,frame,epoch,gen,recenter,retained[0]);
    memcpy(current,nativeCurrent,sizeof(current));
    if(!frequency.QuadPart)QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    const double seconds=tick.QuadPart&&frequency.QuadPart&&now.QuadPart>=tick.QuadPart
        ?double(now.QuadPart-tick.QuadPart)/double(frequency.QuadPart):0.;tick=now;
    if(!historyReady)twistValid=false;
    float parent[12];NativeVisualReplay::MountMultiply(affine,reference.instance.current,parent);
    // Tracking loss changes the current deformation, not the preceding draw.
    // Retain that actual palette for the same exact native-history identity;
    // subsequent native frames then require no private binding at all.
    rightFree=freeRight;
    solved=deform&&historyReady&&Solve(parent,recenter,seconds);
    if(!solved){memcpy(current,nativeCurrent,sizeof(current));twistValid=rightFree=rightContactReady=false;}
    if(historyReady)memcpy(previous,retained,sizeof(previous));
    if(family==HandArmFamily::Kind::Normal){
        handHistory.Store(nativeCurrent[0]+4,current[0]+4,reference.instance.current,frame,epoch,gen,recenter);
        sleeveHistory.Store(nativeCurrent[1]+4,current[1]+4,reference.instance.current,frame,epoch,gen,recenter);
    }else if(family==HandArmFamily::Kind::Armory)
        armoryHistory.Store(nativeCurrent[0]+4,current[0]+4,reference.instance.current,frame,epoch,gen,recenter);
    else if(family==HandArmFamily::Kind::Opening)
        openingHistory.Store(nativeCurrent[0]+4,current[0]+4,reference.instance.current,frame,epoch,gen,recenter);
    else rangerHistory.Store(nativeCurrent[0]+4,current[0]+4,reference.instance.current,frame,epoch,gen,recenter);
    prepared=true;
}
// The casing and its two face geometries are a single native rigid assembly.
// Preserve all native palette/digit animation and use the existing instance
// history for both current and previous parents, including tracking fallback.
static bool MountWatch(ID3D11DeviceContext1* ctx,UINT count,UINT start,INT base,UINT64 vs,UINT64 ps,
    const NextGenInstanceFormat::Payload& native,float out[12]) {
    if(!solved||!prepared||frame!=G->frame_no||owner!=ctx)return false;
    if(family!=HandArmFamily::Kind::Normal&&!watchReady){
        if(count!=6108||vs!=0xB9ECCDBF5CCE75E3ull||ps!=0x65D3F6EB63837894ull
            ||!MatchesIKHandFamilyGeometry(ctx,start,base,count,0x407AE531C15FB3E2ull)
            ||!MatchesNextGenWatchPacket({count,start,UINT(base),sIAOffsets[1]},rig)
            ||!PrepareWatch(native))return false;
        rig.watch={count,start,UINT(base),sIAOffsets[1]};
    }
    if(!watchReady)return false;
    uint64_t geometry=0;
    if(count==6108 && start==rig.watch.start && UINT(base)==rig.watch.base
        &&sIAOffsets[1]==rig.watch.instanceOffset &&vs==0xB9ECCDBF5CCE75E3ull&&ps==0x65D3F6EB63837894ull)
        geometry=0x407AE531C15FB3E2ull;
    if(count==2628&&vs==0xBC7F3566D76628C2ull&&ps==0x43592E5DAA071740ull)
        geometry=0xBE159976E35E79B4ull;
    if(count==750&&((vs==0xBEBBEA70BF2257A3ull&&ps==0x19C172AFCBB0C916ull)
        ||(vs==0x19BC4A0421227E92ull&&ps==0x377FADCC7E22C8D3ull)))geometry=0x28992CAE6FF09DECull;
    if(count==60&&vs==0x0352CDC647743749ull&&ps==0x1965B57E43D087E1ull)geometry=0x607CD322D38E1D61ull;
    if(!geometry)return false;
    for(unsigned i=0;i<12;++i)
        if(fabsf(native.current[i]-nativeWatch.current[i])>0.000001f
            ||fabsf(native.previous[i]-nativeWatch.previous[i])>0.000001f)return false;
    if(!MatchesIKHandFamilyGeometry(ctx,start,base,count,geometry))return false;
    memcpy(out,watchTarget,48);return true;
}
static bool GetSubmittedPalm(unsigned side,unsigned now,unsigned long long generation,
    unsigned long long epoch,unsigned recenter,float out[12]){
    if(side>1||!out||!prepared||!solved||submittedPalmFrame!=now||frame!=now
        ||resourceGeneration!=generation||bodyEpoch!=epoch||palmRecenter!=recenter)return false;
    memcpy(out,completedPalms[side],48);return true;
}
static bool GetSubmittedModelParent(float out[12],unsigned& variant){
    if(!out||!prepared||!solved||!contactReady||frame!=G->frame_no
        ||submittedPalmFrame!=frame||resourceGeneration!=static_cast<unsigned long long>(StereoTwin::gViewGeneration))return false;
    float inverse[12];if(!NativeVisualReplay::MountInverse(G->vrViewCorrection3x4,inverse))return false;
    NativeVisualReplay::MountMultiply(inverse,contactHeadParent,out);
    variant=family==HandArmFamily::Kind::Opening?2u:0u;
    return NativeVisualReplay::MountFinite(out,12);
}
class Submission {
    ID3D11DeviceContext1* context=nullptr;
    bool palmsQualified=false;
    ID3D11Buffer* saved[2]={};
public:
    Submission(ID3D11DeviceContext1* ctx,UINT count,UINT instances,UINT start,INT base,UINT first) {
        if(!prepared||frame!=G->frame_no||owner!=ctx||instances!=1||first||sIAStrides[1]!=112)return;
        unsigned side=2;
        const auto* profile=NextGenHandFamily::Get(family);if(!profile)return;
        if(count==profile->indices&&start==hand.start&&UINT(base)==hand.base&&sIAOffsets[1]==hand.instanceOffset)side=0;
        if(family==HandArmFamily::Kind::Normal&&count==6576&&start==rig.sleeve.start
            &&UINT(base)==rig.sleeve.base&&sIAOffsets[1]==rig.sleeve.instanceOffset)side=1;
        if(side>1)return;
        const unsigned rows=side?24:profile->rows;
        float native[964],prior[972];
        if(!VRPose::CopyNextGenNativeBoneConstants(native,prior,rows)
            ||memcmp(native+4,nativeCurrent[side]+4,rows*16)){Invalidate();return;}
        palmsQualified=side==0&&solved;
        // Unchanged current/previous requires no binding work.
        if(!memcmp(native+4,current[side]+4,rows*16)
            &&(!historyReady||!memcmp(prior+12,previous[side],rows*16)))return;
        memcpy(native+4,current[side]+4,rows*16);
        if(historyReady)memcpy(prior+12,previous[side],rows*16);
        ctx->VSGetConstantBuffers(8,1,saved);ctx->VSGetConstantBuffers(13,1,saved+1);
        if(!saved[0]||!saved[1]){for(auto p:saved)if(p)p->Release();saved[0]=saved[1]=nullptr;palmsQualified=false;Invalidate();return;}
        ctx->UpdateSubresource(currentBuffer,0,nullptr,native,0,0);
        ctx->UpdateSubresource(previousBuffer.Get(),0,nullptr,prior,0,0);context=ctx;
    }
    void Bind(){if(context){auto* prior=previousBuffer.Get();context->VSSetConstantBuffers(8,1,&currentBuffer);context->VSSetConstantBuffers(13,1,&prior);}if(palmsQualified){
        submittedPalmFrame=frame;
        VRPose::PublishChargerGrabHand(contactHeadParent,contactReady,family==HandArmFamily::Kind::Opening
#if defined(METRO_PHYSICAL_THROWABLES)
            ,nullptr
#endif
            ,family==HandArmFamily::Kind::Armory?1u:family==HandArmFamily::Kind::Late?2u:0u
        );
        if(healingPublishedFrame!=frame){
            healingPublishedFrame=frame;
#if defined(METRO_SHARED_BODY_GRAB)
            if(rightFree&&rightContactReady
                &&VRPose::PublishSharedBodyRightPalm(drawParent,rightPalm,rightBounds,rightGrip))
                VRPose::NoteControllerGripHandApplied(false);
#endif
            if(family==HandArmFamily::Kind::Normal){
                // Actual combined GPU palette and shared instance, including
                // the free-right transport. Existing injection bounds/identity.
                VRPose::PublishHealingRightHand(drawParent,current[0],964);
            }
        }
    }}
    ~Submission(){if(context){context->VSSetConstantBuffers(8,1,saved);context->VSSetConstantBuffers(13,1,saved+1);for(auto p:saved)p->Release();}}
};
}
