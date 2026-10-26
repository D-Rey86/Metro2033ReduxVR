// Included after the shared equipment depth policy. Only the audited Next-Gen
// mask and syringe use this coordinator; Legacy keeps its existing coordinator.
#include "HealingGeometry.h"
#include "FilterTimeTexture.h"
#include "LighterGeometry.h"
#include "NextGenGasMaskCachedAsset.h"
#include "NextGenVisualRoutes.h"
#include "NextGenStoredInstanceHistory.h"
#include "NativeVisualSceneLifecycle.h"
namespace NextGenEquipmentRender {
using namespace NativeVisualReplay;
static std::unique_ptr<NextGenCachedGasMask>mask;
static ComPtr<ID3D11Device1>device;
static ComPtr<ID3D11Device>baseDevice;
static bool attempted=false,ready=false;
static SceneLifecycle scene;
static NextGenRoutes routes;
static NextGenRouteEye inputs[2];
static ComPtr<ID3D11RenderTargetView>colors[2][6];
static ComPtr<ID3D11DepthStencilView>depthWrite[2],depthRead[2];
static ComPtr<ID3D11ShaderResourceView>depthSample[2];
static ComPtr<ID3D11Buffer>cameraSource;
static unsigned collectionFrame=~0u,collectionMask=0,poseFrame=~0u,poseRevision=~0u;
static unsigned recenter=0;
static unsigned long long bodyEpoch=0;
static Boundary gate;
static LiveTexture environment[2];
static LiveConstant screen[3];
static bool screenSeen[3]={},screenConflict[3]={};
static ID3D11Buffer*screenSource[3]={};
static unsigned screenFrame=~0u;
static bool poseValid=false,grabbed=false,cracked=false,rightHand=false;
static RenderedHandAttachment attachment;
static NextGenStoredInstanceHistory::History history;
static NextGenInstanceFormat::Payload instance={};
static float parent[12]={},minimum=0,maximum=1;
static void ResetHealingScene();
static void ResetFilterScene();
static void ResetLighterScene();
static void ResetScene(){
    ResetHealingScene();
    ResetFilterScene();
    ResetLighterScene();
    routes.Reset();ready=false;collectionFrame=~0u;collectionMask=0;cameraSource.Reset();
    for(unsigned e=0;e<2;++e){inputs[e]={};for(auto&v:colors[e])v.Reset();
        depthWrite[e].Reset();depthRead[e].Reset();depthSample[e].Reset();environment[e].Reset();}
    gate=Boundary{};poseValid=false;poseFrame=~0u;attachment.Reset();history.Reset();
}
static int Role(UINT64 ps){
    switch(ps){
    case 0x01b6069b15e2ae8bULL:case 0x65d3f6eb63837894ULL:return 0;
    case 0x19c172afcbb0c916ULL:case 0x6e736252fb926920ULL:return 1;
    case 0x377fadcc7e22c8d3ULL:case 0x234ec9ea682cec26ULL:return 2;
    default:return -1;
    }
}
#include "NextGenHealingRender.inl"
#include "NextGenFilterRender.inl"
#include "NextGenStoredLighter.inl"
static void Observe(ID3D11DeviceContext1*context,UINT64 ps,bool boundary,
    UINT nextCount,ID3D11RenderTargetView*const*next,ID3D11DepthStencilView*nextDepth){
    if(!NativeGameBuild::ExperimentalNextGen()||!context)return;
    const unsigned frame=G->frame_no;const auto generation=static_cast<unsigned long long>(StereoTwin::gViewGeneration);
    const bool gameplay=VRPose::IsGameplayModeActive();
    const auto lifecycle=scene.Observe(frame,generation,gameplay);
    if(lifecycle.invalidate)ResetScene();
    if(!gameplay||!generation)return;
    if(!attempted){
        attempted=true;context->GetDevice(baseDevice.GetAddressOf());
        HRESULT hr=baseDevice.As(&device);wchar_t geometry[MAX_PATH],native[MAX_PATH];
        if(SUCCEEDED(hr)&&BuildVisualChargerPath(L"native-gas-mask",geometry)
            &&BuildVisualChargerPath(L"nextgen-native-gas-mask",native))
            hr=NextGenCachedGasMask::Load(device.Get(),context,geometry,native,mask);
        else hr=E_INVALIDARG;
        VRPose::SetGasMaskVisualReady(SUCCEEDED(hr));
        LogInfo("NextGen gas mask: asset initialization %08X\n",unsigned(hr));
    }
    if(!mask)return;
    const int role=boundary?-1:Role(ps);
    if(lifecycle.collect&&role>=0){
        if(collectionFrame!=frame){collectionFrame=frame;collectionMask=0;}
        const unsigned expected=role==0?4:role==1?2:1;
        if(sBoundRTVCount==expected&&sBoundDSV){
            for(unsigned e=0;e<2;++e){auto&input=inputs[e];
                if(!role){for(unsigned i=0;i<3;++i){colors[e][i]=e?StereoTwin::TwinRTV(sBoundRTVs[i]):sBoundRTVs[i];input.common.body[i]=colors[e][i].Get();}
                    colors[e][4]=e?StereoTwin::TwinRTV(sBoundRTVs[3]):sBoundRTVs[3];input.motion=colors[e][4].Get();
                    depthWrite[e]=e?StereoTwin::TwinDSV(sBoundDSV):sBoundDSV;input.common.bodyDepth=depthWrite[e].Get();}
                else if(role==1){colors[e][3]=e?StereoTwin::TwinRTV(sBoundRTVs[0]):sBoundRTVs[0];input.common.transparent=colors[e][3].Get();
                    colors[e][5]=e?StereoTwin::TwinRTV(sBoundRTVs[1]):sBoundRTVs[1];input.alpha=colors[e][5].Get();
                    depthRead[e]=e?StereoTwin::TwinDSV(sBoundDSV):sBoundDSV;input.common.detailDepth=depthRead[e].Get();}
                else{input.common.normal=e?StereoTwin::TwinRTV(sBoundRTVs[0]):sBoundRTVs[0];
                    depthSample[e]=e?StereoTwin::TwinSRV(sBoundPSSRVs[1]):sBoundPSSRVs[1];input.common.sampledDepth=depthSample[e].Get();}
            }
            if(!role)cameraSource=sBoundVSCB[1];
            collectionMask|=1u<<role;
            if(collectionMask==7){const auto token=scene.BeginConfigure(frame,generation);
                ready=token&&routes.Configure(baseDevice.Get(),generation,inputs);scene.Complete(token,ready);}
        }
    }
    if(!ready||!lifecycle.replay)return;
    if(screenFrame!=frame){screenFrame=frame;for(unsigned i=0;i<3;++i){screenSeen[i]=screenConflict[i]=false;screenSource[i]=nullptr;}}
    const auto phase=unsigned(routes.Match(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV));
    for(unsigned i=0;i<2;++i)environment[i].Begin(baseDevice.Get(),D3D11_SRV_DIMENSION_TEXTURECUBE,frame,i+1,generation);
    if(!boundary&&role>=0&&phase==unsigned(role+1)){
        if(role<2)environment[role].ObserveQualified(sBoundPSSRVs[role?1:3]);
        // Reuse the current native screen/light buffer, never freeze lighting
        // or read it back. Descriptors are checked only when identity changes.
        ComPtr<ID3D11Buffer>b;UINT first=0,count=0;context->PSGetConstantBuffers1(2,1,b.GetAddressOf(),&first,&count);
        if((screenSeen[role]&&screenSource[role]!=b.Get())
            ||!screen[role].Set(device.Get(),b.Get(),first,count,frame,generation))screenConflict[role]=true;
        screenSeen[role]=true;screenSource[role]=b.Get();
    }
    ObserveHealing(context,boundary,nextCount,next,nextDepth);
    ObserveFilter(context,boundary,nextCount,next,nextDepth);
    ObserveLighter(context,boundary,nextCount,next,nextDepth);
    const unsigned revision=VRPose::EquipmentMountRevision();
    if(poseFrame!=frame||poseRevision!=revision){
        poseFrame=frame;poseRevision=revision;poseValid=false;
        float mount[12],body[12];unsigned tracked=0;bool selectedRight=false;
        const float centre[12]={-1,0,0,-.00018310546875f,0,1,0,-.00787353515625f,0,0,-1,.02783203125f};
        if(!VRMenu::IsOpen()&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetGasMaskVisualTransform(mount,&grabbed,&cracked,&selectedRight)
            &&VRPose::GetArmBodyFrameHeadRelative(body,&bodyEpoch,&tracked)
            &&ComposeHeadCenteredMount(mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],centre,parent)){
            if(selectedRight!=rightHand){attachment.Reset();history.Reset();}rightHand=selectedRight;
            recenter=VRPose::GetControllerRecenterGeneration();poseValid=true;
        }
        if(!poseValid||!grabbed)attachment.Reset();
        if(!poseValid)history.Reset();
    }
    const bool eligible=poseValid&&!VRMenu::IsOpen();
    if(!boundary){gate.Draw(frame,generation,phase,eligible);return;}
    const unsigned nextPhase=unsigned(routes.Match(generation,0,nextCount,next,nextDepth));
    const unsigned permission=gate.Exit(frame,generation,phase,nextPhase,eligible);
    if(!permission)return;
    bool passed=screenSeen[phase-1]&&!screenConflict[phase-1];
    if(phase==1){
        passed=passed&&GetEquipmentDepthRange(frame,generation,minimum,maximum);
        if(grabbed){float hand[12];const bool fresh=NextGenArmRender::GetSubmittedPalm(
                rightHand?1:0,frame,generation,bodyEpoch,recenter,hand);
            passed=passed&&attachment.Apply(frame,generation,fresh,hand,parent);
        }
        // EquipmentMountRevision is a pose-cache invalidation counter: arm
        // publication advances it each frame. It is not this mask's identity.
        // One history belongs to this immutable asset for its scene lifetime.
        passed=passed&&history.Prepare(frame,generation,bodyEpoch,recenter,parent,instance);
    }
    const auto&camera=sNextGenEquipmentCamera;
    passed=passed&&camera.Matches(frame,generation,cameraSource.Get());
    EyeBindings eyes[2];passed=passed&&routes.BindMatched(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
    if(passed){const unsigned part=phase-1;
        for(unsigned e=0;e<2;++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=generation;
            eye.instance=reinterpret_cast<const float*>(&instance);eye.instanceBytes=112;
            eye.viewport=sRSViewport;eye.viewport.MinDepth=minimum;eye.viewport.MaxDepth=maximum;
            eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
            const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;
            eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
            eye.psConstants[2].gpu=&screen[part];
            if(!part){const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());
                for(unsigned i=0;i<3;++i)eye.liveTextures[i]=mask->Texture(part,i);
                eye.liveTextures[3]=environment[0].Get(baseDevice.Get(),frame,1,generation);
            }else{eye.liveTextures[0]=mask->Texture(part,0,cracked);
                if(part==1){eye.liveTextures[1]=environment[1].Get(baseDevice.Get(),frame,2,generation);eye.liveTextures[2]=mask->Texture(part,2);}
                else eye.liveTextures[1]=routes.DepthInput(generation,e);}
        }
        passed=mask->ForReplay(part)->ReplayStereo(context,eyes);
        if(passed&&phase==1)passed=history.Commit(frame,generation,bodyEpoch,recenter,instance);
    }
    gate.Complete(permission,passed);
}
}
