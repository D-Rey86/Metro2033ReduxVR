// Normal-outfit bridge. Native draw/material/geometry and both stereo targets
// remain in charge; only the consumed bone rows are privately substituted.
#include "NextGenArmPalette.h"
namespace NextGenArmRender {
static NextGenArmPalette::History<108> handHistory;
static NextGenArmPalette::History<24> sleeveHistory;
static NativeVisualReplay::ComPtr<ID3D11Buffer> previousBuffer;
static ID3D11Buffer* currentBuffer=nullptr;
static ID3D11DeviceContext1* owner=nullptr;
static uint64_t resourceGeneration=0,bodyEpoch=0;
static unsigned frame=~0u;
static bool prepared=false,historyReady=false,solved=false,twistValid=false;
static double twist[2]={};
static LARGE_INTEGER frequency={},tick={};
static NextGenViewmodelPacket::Hand hand={};
static NextGenViewmodelPacket::Rig rig={};
static NextGenInstanceFormat::Payload nativeWatch={};
static float watchTarget[12]={};
static float nativeCurrent[2][964]={},current[2][964]={},previous[2][432]={};
static void Invalidate(){prepared=historyReady=solved=false;handHistory.Reset();sleeveHistory.Reset();twistValid=false;}
static void Reset(){Invalidate();previousBuffer.Reset();currentBuffer=nullptr;owner=nullptr;resourceGeneration=0;frame=~0u;}
static bool CopyPacket(const void* packet,const NextGenViewmodelPacket::Rig& source) {
    __try {
        const auto* bytes=static_cast<const BYTE*>(packet);
        if(!bytes)return false;
        const NextGenViewmodelPacket::PaletteSpan palettes[2]={source.hands,source.sleeves};
        for(unsigned i=0;i<2;++i){const auto& p=palettes[i];
            if(p.rows!=(i?24u:108u)||p.current>32768-p.rows*16||p.previous>32768-p.rows*16)return false;
            memset(nativeCurrent[i],0,sizeof(nativeCurrent[i]));
            for(unsigned lane=0;lane<4;++lane)memcpy(nativeCurrent[i]+lane,&p.rows,4);
            memcpy(nativeCurrent[i]+4,bytes+p.current,p.rows*16);
            memcpy(previous[i],bytes+p.previous,p.rows*16);
        }
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool Solve(const float submittedParent[12],unsigned recenter,double seconds) {
    using namespace ArmGeometryCore06;
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    if(!ArmReference21::ready||!ArmGeometry06::Body(identity)||ArmGeometry06::trackedHands!=3)return false;
    if(bodyEpoch!=ArmGeometry06::bodyEpoch)twistValid=false;
    bodyEpoch=ArmGeometry06::bodyEpoch;
    float modelGrip[12],headGrip[12],headParent[12],leftParent[12];
    if(!ControllerHandMount::ModelFromGrip(nativeCurrent[0],964,51,true,modelGrip)
        ||!VRPose::GetControllerHandModelPoseHeadRelative(true,headGrip)
        ||!ControllerHandMount::HeadParent(headGrip,modelGrip,1.f,1.f,headParent)
        ||!NativeVisualReplay::ComposeHeadCenteredMount(headParent,G->vrViewCorrection3x4,
            G->vrEyeOffsetView[0],identity,leftParent)
        ||!NextGenArmPalette::Left(current[0],submittedParent,leftParent)) return false;
    float targets[8][12]={};double next[2]={};
    const auto* bind=Bindings();if(!bind)return false;
    for(unsigned side=0;side<2;++side){
        const unsigned row=side?105:51;
        float modelPalm[12],wrist[12],clavicle[3];
        NativeVisualReplay::MountMultiply(current[0]+(row+1)*4,bind->palmBind[side].m,modelPalm);
        NativeVisualReplay::MountMultiply(submittedParent,modelPalm,wrist);
        for(unsigned axis=0;axis<3;++axis){const auto* b=ArmGeometry06::bodyView;
            const auto* rest=ArmGeometry06::shouldersBody[side];const auto* d=ArmGeometry06::clavicleToRestShoulder[side];
            clavicle[axis]=b[axis*4]*(rest[0]-d[0])+b[axis*4+1]*(rest[1]-d[1])+b[axis*4+2]*(rest[2]-d[2])+b[axis*4+3];
        }
        bool adjusted=false,held=false;
        if(!SolveSide(side,wrist,ArmGeometry06::shouldersView[side],ArmGeometry06::bodyView,
            clavicle,targets+side*4,&adjusted)
            ||!ArmForearmTwist06::ApplySide(side,targets+side*4,wrist,twistValid?twist+side:nullptr,
                seconds,next+side,&held))return false;
    }
    if(!Skin(targets,submittedParent,false,true,1,current[0])
        ||!Skin(targets,submittedParent,false,false,2,current[0])
        ||!Skin(targets,submittedParent,true,false,3,current[1]))return false;
    // Derive the attachment from this frame's unmodified native forearm.
    // The normal cuff uses joint1 / compact row48 in the audited bind rig.
    const auto forearm=HandFingerPose::Multiply(A(sNextGenNativeHandReference.instance.current),
        HandFingerPose::Multiply(A(nativeCurrent[0]+49*4),bind->jointBind[1]));
    HandFingerPose::Affine correction,mountedWatch;
    if(!HandArmAttachment::Correction(forearm,A(targets[1]),correction)
        ||!HandArmAttachment::Mount(correction,A(nativeWatch.current),0,mountedWatch))return false;
    mountedWatch=FitAttachment(0,1,A(targets[1]),mountedWatch);
    if(!HandFingerPose::Rigid(mountedWatch))return false;
    memcpy(watchTarget,mountedWatch.m,48);
    memcpy(twist,next,sizeof(twist));twistValid=true;
    (void)recenter;return true;
}
static void Begin(ID3D11DeviceContext1* context,ID3D11Device1* device,
    const NextGenNativeHandReference& reference,const float affine[12],uint64_t epoch,bool deform) {
    const auto gen=reference.generation;
    if(owner!=context||resourceGeneration!=gen){Reset();owner=context;resourceGeneration=gen;}
    frame=G->frame_no;prepared=false;solved=false;
    if(!ArmProbe::requested||!gen||!epoch||!reference.rig.hands.rows
        ||!HandArmEligibility::DefaultTrackingScale(VRPose::GetTrackingWorldScale())
        ||kWeaponScaleSteps[unsigned(VRPose::GetWeaponScaleStep())%_countof(kWeaponScaleSteps)]!=1.f
        ||!MatchesIKHandFamilyGeometry(context,reference.rig.sleeve.start,INT(reference.rig.sleeve.base),6576,
            HandArmRigData::SleeveGeometry)) {Invalidate();return;}
    const auto* sleeve=ViewDynamicShadowRange(sIAVertexBuffers[1],reference.rig.sleeve.instanceOffset,112);
    if(!sleeve||memcmp(sleeve,&reference.instance,96)
        ||!CopyPacket(VRPose::GetNextGenNativeCommandPacket(),reference.rig)) {Invalidate();return;}
    hand=reference.hand;rig=reference.rig;
    // All independent arm paths require their native wrist assembly first.
    const auto* watch=ViewDynamicShadowRange(sIAVertexBuffers[1],rig.watch.instanceOffset,112);
    if(rig.watch.count!=6108 || !watch
        ||!MatchesIKHandFamilyGeometry(context,rig.watch.start,INT(rig.watch.base),6108,0x407AE531C15FB3E2ull)){
        Invalidate();return;
    }
    memcpy(&nativeWatch,watch,sizeof(nativeWatch));
    if(!NextGenInstanceFormat::FiniteTransforms(nativeWatch)){Invalidate();return;}
    // Reuse the established current-palette resource. Previous skinning needs
    // its own native3888-byte layout; neither buffer is a render surface.
    currentBuffer=ArmCombined::Palette(context);
    if(!previousBuffer){D3D11_BUFFER_DESC desc={};desc.ByteWidth=3888;desc.Usage=D3D11_USAGE_DEFAULT;
        desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if(FAILED(device->CreateBuffer(&desc,nullptr,previousBuffer.GetAddressOf()))){Invalidate();return;}}
    if(!currentBuffer){Invalidate();return;}
    ArmReference21::Select(context,HandArmFamily::Kind::Normal);
    if(!ArmReference21::ready){
        for(unsigned i=0;i<2;++i){auto& sample=ArmReference21::samples[i];sample.frame=frame;
            sample.generation=gen;sample.floats=964;sample.palette=ArmReference21::palettes[i];
            memcpy(ArmReference21::palettes[i],nativeCurrent[i?0:1],3856);
            memcpy(sample.parent.m,reference.instance.current,48);}
        ArmReference21::Acquire();
    }
    const unsigned recenter=VRPose::GetControllerRecenterGeneration();
    float retained[2][432]={};
    historyReady=handHistory.Previous(previous[0],reference.instance.previous,frame,epoch,gen,recenter,retained[0])
        &&sleeveHistory.Previous(previous[1],reference.instance.previous,frame,epoch,gen,recenter,retained[1]);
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
    solved=deform&&historyReady&&Solve(parent,recenter,seconds);
    if(!solved){memcpy(current,nativeCurrent,sizeof(current));twistValid=false;}
    if(historyReady)memcpy(previous,retained,sizeof(previous));
    handHistory.Store(nativeCurrent[0]+4,current[0]+4,reference.instance.current,frame,epoch,gen,recenter);
    sleeveHistory.Store(nativeCurrent[1]+4,current[1]+4,reference.instance.current,frame,epoch,gen,recenter);
    prepared=true;
}
// The casing and its two face geometries are a single native rigid assembly.
// Preserve all native palette/digit animation and use the existing instance
// history for both current and previous parents, including tracking fallback.
static bool MountWatch(ID3D11DeviceContext1* ctx,UINT count,UINT start,INT base,UINT64 vs,UINT64 ps,
    const NextGenInstanceFormat::Payload& native,float out[12]) {
    if(!solved||!prepared||frame!=G->frame_no||owner!=ctx)return false;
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
class Submission {
    ID3D11DeviceContext1* context=nullptr;
    ID3D11Buffer* saved[2]={};
public:
    Submission(ID3D11DeviceContext1* ctx,UINT count,UINT instances,UINT start,INT base,UINT first) {
        if(!prepared||frame!=G->frame_no||owner!=ctx||instances!=1||first||sIAStrides[1]!=112)return;
        unsigned side=2;
        if(count==12132&&start==hand.start&&UINT(base)==hand.base&&sIAOffsets[1]==hand.instanceOffset)side=0;
        if(count==6576&&start==rig.sleeve.start&&UINT(base)==rig.sleeve.base&&sIAOffsets[1]==rig.sleeve.instanceOffset)side=1;
        if(side>1)return;
        const unsigned rows=side?24:108;
        float native[964],prior[972];
        if(!VRPose::CopyNextGenNativeBoneConstants(native,prior,rows)
            ||memcmp(native+4,nativeCurrent[side]+4,rows*16)){Invalidate();return;}
        // Unchanged current/previous requires no binding work.
        if(!memcmp(native+4,current[side]+4,rows*16)
            &&(!historyReady||!memcmp(prior+12,previous[side],rows*16)))return;
        memcpy(native+4,current[side]+4,rows*16);
        if(historyReady)memcpy(prior+12,previous[side],rows*16);
        ctx->VSGetConstantBuffers(8,1,saved);ctx->VSGetConstantBuffers(13,1,saved+1);
        if(!saved[0]||!saved[1]){for(auto p:saved)if(p)p->Release();saved[0]=saved[1]=nullptr;Invalidate();return;}
        ctx->UpdateSubresource(currentBuffer,0,nullptr,native,0,0);
        ctx->UpdateSubresource(previousBuffer.Get(),0,nullptr,prior,0,0);context=ctx;
    }
    void Bind(){if(context){auto* prior=previousBuffer.Get();context->VSSetConstantBuffers(8,1,&currentBuffer);context->VSSetConstantBuffers(13,1,&prior);}}
    ~Submission(){if(context){context->VSSetConstantBuffers(8,1,saved);context->VSSetConstantBuffers(13,1,saved+1);for(auto p:saved)p->Release();}}
};
}
