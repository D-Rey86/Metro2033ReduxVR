// Included by HackerContext.cpp for visual equipment or development harness.
// Production has no test timer, marker activation, or diagnostic reports. Uses
// existing CPU camera/light snapshots and exact registered stereo surfaces.
#include "NativeVisualSceneLifecycle.h"
#include "NativeEnvironmentCube.h"
#if defined(METRO_GAS_MASK_VISUAL)
#include "NativeGasMaskCachedAsset.h"
#include "NativeFilterCachedAsset.h"
#include "NativeHealingCachedAsset.h"
#include "HealingGeometry.h"
#if defined(METRO_SHARED_BODY_GRAB)
#include "BodyThrowableGeometry.h"
#include "ReloadPouchGeometry.h"
#if defined(METRO_MANUAL_RELOAD)
#include "ReloadPouchReserve.h"
#include "ReloadMagazineDrop.h"
#include "ReloadContentsReplay.h"
#endif
#include "GrenadeCountTexture.h"
#endif
#include "NativeLighterCachedAsset.h"
#include "LighterGeometry.h"
#endif
static bool ChargerCoordinatorProbe(ID3D11DeviceContext1* context,int nativeSlot,UINT64 ps,
    bool boundary=false,UINT nextCount=0,ID3D11RenderTargetView*const* next=nullptr,
    ID3D11DepthStencilView* nextDepth=nullptr,bool replaceHeld=false,
    const NativeVisualReplay::Geometry** heldGeometry=nullptr,float* heldInstance=nullptr)
{
    using namespace NativeVisualReplay;
#if defined(METRO_VISUAL_EQUIPMENT)
    static const bool production=true;
#else
    static const bool production=false;
#endif
    static bool checked=false,enabled=false,configured=false,ready=false,known=false,out=false,sceneKnown=false;
    static bool render=false,reported=false;
    static bool cold=false,coldAttempted=false,coldConflict=false;
    static unsigned coldRoutes=0,coldFrame=0;
    static bool allowDepthFallback=false,usingDepthFallback=false,depthFallbackRejected=false;
    static unsigned animatedFrame=~0u;
    static bool heldPoseValid=false;
    static bool heldGeometryDecided=false,heldGeometryCommitted=false;
    static unsigned long long heldGeneration=0;
    static const Geometry* heldParts[6]={};
    static float heldInstances[6][16]={};
    static float heldMount[12]={};
    static LiveConstant heldConstants[3];
    static unsigned heldAttempts[6]={},heldDraws[6]={};
    static bool heldReportWritten=false;
    static std::unique_ptr<CachedCharger> cached;
    static SceneLifecycle scene;
    static bool lifecycleAudit=false;
    static unsigned sceneEpoch=0,sceneReports=0;
    static bool exportPipeline=false;
    static PipelineRecipe pipelineRecipes[6];
    static unsigned pipelineCaptured=0;
    static bool exportMaterials=false;
    static unsigned materialMasks[6]={};
    static unsigned draws[3]={},completeFrames=0,lastCompleteFrame=0,failedPhases=0;
    // Bounded CPU-only reason accounting; report once, never per-frame logging.
    static unsigned failureCounts[14]={},rejectedParts[6]={},phaseFailures[3]={};
    static unsigned firstFailureFrame=0,firstFailurePhase=0,firstFailureMask=0;
    static unsigned lightReasons=0;
    static unsigned frame=~0u,attempted=0,valid=0,passMasks[3]={},sampleFrames[3]={};
    static unsigned long long generation=0;
    static ULONGLONG now=0,started=0,away=0;
    static AcquisitionProbe acquisition;static Assembly assembly;static Routes routes;static Boundary gate;
    static ComPtr<ID3D11Device1> device;
    static ComPtr<ID3D11Device> baseDevice;
    static ComPtr<ID3D11RenderTargetView> body[2][3],transparent[2];
    static ComPtr<ID3D11DepthStencilView> bodyDepth[2],detailDepth[2];
    static ComPtr<ID3D11ShaderResourceView> depth[2];
    static ComPtr<ID3D11Buffer> cameraSource;
    static bool normalMatches=false,assetReady=false;
    static bool depthEnabled=false,depthReady=false,foregroundThisFrame=false,depthReported=false;
    static float foregroundMin=0,foregroundMax=1;
    static RenderedHandAttachment renderedHandAttachment;
    static bool renderedChargerInDominantHand=false;
    static float canonicalInstances[6][16]={},anchorFromCapture[12]={};
    static LiveTexture textures[3];static LiveConstant screen;
#if defined(METRO_GAS_MASK_VISUAL)
    // Shared by optional calibration outlines and nearby inventory counts.
    static std::unique_ptr<EquipmentGrabRenderer> grabRenderer;
    static ID3D11Device1* grabDevice=nullptr;
    static unsigned grabFrame=~0u;
#endif
    static ComPtr<ID3D11Buffer> screenSource;
    static bool screenSeen=false,screenConflict=false,lightSeen=false,lightConflict=false;
    static LaserLightCBSnapshot ambient={},light={};
    static ID3D11Buffer* ambientSource=nullptr,*lightSource=nullptr;
    if(!checked){checked=true;
        if(production){enabled=render=cold=depthEnabled=true;}
        else {wchar_t path[MAX_PATH];enabled=BuildVisualChargerPath(
        L"observe_native_charger_coordinator.txt",path)&&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
        render=BuildVisualChargerPath(L"test_native_charger_coordinator.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;enabled=enabled||render;
        exportPipeline=BuildVisualChargerPath(L"export_native_charger_pipeline.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
        exportMaterials=BuildVisualChargerPath(L"export_native_charger_materials.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
        cold=BuildVisualChargerPath(L"observe_native_charger_cold.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
        const bool coldRender=BuildVisualChargerPath(L"test_native_charger_cold.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
        // An observation marker always wins over rendering. Cold preflight must
        // pass separately before the explicit bounded visual candidate is used.
        if(cold||coldRender){render=!cold&&coldRender;cold=true;enabled=true;
            exportPipeline=exportMaterials=false;}
        lifecycleAudit=cold&&render&&BuildVisualChargerPath(L"test_native_charger_lifecycle.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
        depthEnabled=cold&&render&&BuildVisualChargerPath(L"test_equipment_depth.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;}}
    if(!enabled)return false;
    if(frame!=G->frame_no){
        heldGeometryDecided=heldGeometryCommitted=false;
        foregroundThisFrame=false;
        frame=G->frame_no;now=GetTickCount64();
        const bool previouslyOut=known&&out;
        // The VR menu hides equipment, but does not retire the native scene.
        // Invalidating here loses the cache while holstered: no native gun draw
        // remains to reacquire the shared equipment camera/material bindings.
        sceneKnown=VRPose::IsGameplayModeActive()&&VRPose::GetChargerOutForDiagnostics(&out);
        known=sceneKnown&&!VRMenu::IsOpen();
        if(!production&&previouslyOut&&known&&!out&&!heldReportWritten&&heldAttempts[0]){
            wchar_t path[MAX_PATH];FILE*f=nullptr;
            if(BuildVisualChargerPath(L"native_charger_held_handoff.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
                fprintf(f,"{\"schema\":1,\"frame\":%u,\"attempts\":[",frame);
                for(unsigned n=0;n<6;++n)fprintf(f,"%s%u",n?",":"",heldAttempts[n]);
                fprintf(f,"],\"replaced_stereo_parts\":[");
                for(unsigned n=0;n<6;++n)fprintf(f,"%s%u",n?",":"",heldDraws[n]);
                fprintf(f,"],\"visual_acceptance\":false}\n");fclose(f);heldReportWritten=true;
            }
        }
        heldPoseValid=known&&VRPose::GetPersistentChargerAttachment(heldMount,out);
        const bool dominant=heldPoseValid&&VRPose::IsChargerHeldInDominantHand();
        if(!heldPoseValid||dominant!=renderedChargerInDominantHand)renderedHandAttachment.Reset();
        renderedChargerInDominantHand=dominant;
        if(known&&out)away=0;else if(known&&started&&!away)away=now;
        if(!known)away=0;
        screenSeen=screenConflict=lightSeen=lightConflict=false;
        lightReasons=0;
    }
    const auto current=static_cast<unsigned long long>(StereoTwin::gViewGeneration);
    SceneLifecycle::Update sceneUpdate;
    if(cold){
        sceneUpdate=scene.Observe(frame,current,sceneKnown);
        if(sceneUpdate.invalidate){
            ++sceneEpoch;
            animatedFrame=~0u;
            heldPoseValid=false;
            renderedHandAttachment.Reset();
            // Tracked equipment uses the same body frame across replacement
            // render targets. Only native world transitions retire that frame.
            if(sceneUpdate.worldChanged){
                VRPose::ResetPersistentChargerAttachment();
                VRPose::ResetEquipmentBodyFrame();
            }
            for(auto& constant:heldConstants)constant.Reset();
            if(cached)cached->RestoreBodyRest(context);
            // Scene references must not keep retired render targets alive or
            // allow an old phase to finish after world/registry invalidation.
            // Device-owned immutable asset resources remain cached.
            assembly.Reset();routes.Reset();gate=Boundary{};
            configured=ready=normalMatches=false;coldRoutes=0;coldFrame=~0u;
            allowDepthFallback=usingDepthFallback=depthFallbackRejected=false;
            coldConflict=false;generation=0;
            for(auto& eye:body)for(auto& view:eye)view.Reset();
            for(auto& view:transparent)view.Reset();
            for(auto& view:bodyDepth)view.Reset();
            for(auto& view:detailDepth)view.Reset();
            for(auto& view:depth)view.Reset();
            cameraSource.Reset();screenSource.Reset();screen.Reset();
            for(auto& texture:textures)texture.Reset();
            screenSeen=screenConflict=lightSeen=lightConflict=false;
            ambient={};light={};ambientSource=lightSource=nullptr;lightReasons=0;
            if(lifecycleAudit){
                // Per-epoch evidence, never a startup receipt reused as reload proof.
                reported=false;attempted=valid=completeFrames=lastCompleteFrame=failedPhases=0;
                firstFailureFrame=firstFailurePhase=firstFailureMask=0;
                for(auto& n:draws)n=0;for(auto& n:passMasks)n=0;
                for(auto& n:sampleFrames)n=0;for(auto& n:phaseFailures)n=0;
                for(auto& n:failureCounts)n=0;for(auto& n:rejectedParts)n=0;
                away=known&&!out?now:0;
            }
        }
    }
    if(known&&out&&nativeSlot==0&&!started)started=now;
    if(cold&&!coldAttempted&&known){
        coldAttempted=true;started=now;
        context->GetDevice(baseDevice.GetAddressOf());baseDevice.As(&device);
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],materials[MAX_PATH];
        HRESULT hr=E_INVALIDARG;
        if(device&&BuildVisualChargerPath(L"approved-native-charger",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)
            &&BuildVisualChargerPath(L"cached-native-charger\\materials",materials))
            hr=CachedCharger::Load(device.Get(),context,geometry,shaders,recipes,materials,cached);
        const ULONGLONG elapsed=GetTickCount64()-now;
        if(SUCCEEDED(hr)){
            if(depthEnabled){
                wchar_t path[MAX_PATH];FILE*f=nullptr;
                if(BuildVisualChargerPath(L"equipment-depth-detail.bin",path)&&!_wfopen_s(&f,path,L"rb")&&f){
                    unsigned char bytes[16384];const size_t size=fread(bytes,1,sizeof(bytes),f);
                    const bool complete=size>0&&size<sizeof(bytes)&&!ferror(f);fclose(f);
                    depthReady=complete&&SUCCEEDED(cached->ForReplay(3)->ConfigureForegroundDepth(bytes,size));
                }
            }
            const wchar_t*names[]={L"body",L"detail-99",L"detail-180-a",L"detail-84",L"detail-180-b",L"detail-180-c"};
            auto read=[&](const wchar_t*part,const wchar_t*file,void*bytes,size_t size){
                wchar_t path[MAX_PATH];FILE*f=nullptr;
                if(swprintf_s(path,L"%s\\%s\\%s",geometry,part,file)<0||_wfopen_s(&f,path,L"rb")||!f)return false;
                const bool ok=fread(bytes,1,size,f)==size;fclose(f);return ok;
            };
            assetReady=true;
            for(unsigned i=0;i<6;++i)assetReady=read(names[i],L"instance.bin",canonicalInstances[i],64)
                &&MountFinite(canonicalInstances[i],16)&&assetReady;
            float palette[160],captureFromRoot[12],rootFromCapture[12];
            assetReady=read(L"body",L"cb8.bin",palette,sizeof(palette))&&assetReady;
            if(assetReady){
                MountMultiply(canonicalInstances[0],palette+148,captureFromRoot);
                assetReady=MountInverse(captureFromRoot,rootFromCapture);
                if(assetReady)MountMultiply(ChargerHandleGrab::AnchorFromRoot(),rootFromCapture,anchorFromCapture);
            }
        }
        wchar_t path[MAX_PATH];FILE*f=nullptr;
        if(!production&&BuildVisualChargerPath(L"native_charger_cold_init.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
            fprintf(f,"{\"schema\":1,\"cold\":true,\"frame\":%u,\"result\":\"%08X\",\"elapsed_ms\":%llu,\"asset_ready\":%s,\"render_ready\":false}\n",
                frame,unsigned(hr),elapsed,assetReady?"true":"false");fclose(f);
        }
    }
    // Measured shared-shader roles, collected in ONE frame/generation. Exact
    // stereo surface descriptors/relationships are subsequently checked by Routes.
    // No output-count-only selection, extra camera, surface or per-frame search.
    if(cold&&sceneUpdate.collect&&cached&&assetReady&&!configured&&known&&!out&&!boundary){
        if(coldFrame!=frame){
            allowDepthFallback=!depthFallbackRejected&&coldRoutes==1&&!coldConflict&&frame-coldFrame==1&&generation==current;
            usingDepthFallback=false;
            coldFrame=frame;coldRoutes=0;coldConflict=false;
            generation=StereoTwin::gViewGeneration;}
        if(generation!=StereoTwin::gViewGeneration)coldConflict=true;
        // An unarmed outfit change can fill the G-buffer without submitting
        // the charger's opaque material. Armory's registered scene surfaces
        // are also populated by the native static-world material.
        const bool worldOpaque=ps==0xBD723CC8D6496169ULL&&sGBufferAlbedoFrame==frame
            &&sBoundRTVs[2]==sGBufferAlbedoRTV&&sBoundDSV==sGBufferSceneDSV&&sBoundVSCB[1];
        if((ps==0xC60F5D5B4F618297ULL||worldOpaque)&&sBoundRTVCount==3){
            if(coldRoutes&1){
                for(unsigned i=0;i<3;++i)if(body[0][i].Get()!=sBoundRTVs[i])coldConflict=true;
                if(bodyDepth[0].Get()!=sBoundDSV||cameraSource.Get()!=sBoundVSCB[1])coldConflict=true;
            }else{
                for(unsigned i=0;i<3;++i){body[0][i]=sBoundRTVs[i];body[1][i]=StereoTwin::TwinRTV(sBoundRTVs[i]);}
                bodyDepth[0]=sBoundDSV;bodyDepth[1]=StereoTwin::TwinDSV(sBoundDSV);cameraSource=sBoundVSCB[1];
                coldRoutes|=1;
            }
        }
        // Both audited native effects sample t_zbuffer in the transparent
        // scene stage. Ghosts has the soft-particle effect before any charger
        // has been drawn; requiring the charger glow stranded initialization.
        // Frontline can start facing a wall with neither effect visible.
        // The alternate material declares t_zbuffer at t2. Its camera, color,
        // read-only depth and sampled depth matched the normal route exactly.
        // Admit it only after an opaque-only frame, with the same validation.
        const bool alternate=allowDepthFallback&&coldRoutes==1&&ps==0xCC6B75435B2C136EULL
            &&sBoundVSCB[1]==cameraSource.Get()&&sBoundRTVs[0]&&sBoundDSV&&sBoundPSSRVs[2];
        const int startupDepthSlot=(ps==0x62476B887061B62EULL||alternate)?2:
            ps==0x74E951E588F5E7C3ULL?1:-1;
        if((coldRoutes&1)&&startupDepthSlot>=0&&sBoundRTVCount==1){
            if(cameraSource.Get()!=sBoundVSCB[1])coldConflict=true;
            if(coldRoutes&2){
                if(transparent[0].Get()!=sBoundRTVs[0]||detailDepth[0].Get()!=sBoundDSV
                    ||depth[0].Get()!=sBoundPSSRVs[startupDepthSlot])coldConflict=true;
            }else{
                transparent[0]=sBoundRTVs[0];transparent[1]=StereoTwin::TwinRTV(sBoundRTVs[0]);
                detailDepth[0]=sBoundDSV;detailDepth[1]=StereoTwin::TwinDSV(sBoundDSV);
                usingDepthFallback=alternate;
                depth[0]=sBoundPSSRVs[startupDepthSlot];depth[1]=StereoTwin::TwinSRV(sBoundPSSRVs[startupDepthSlot]);coldRoutes|=2;
            }
        }
        // The exact normal G-buffer view and read-only depth identify this
        // phase independently of which level material happens to draw into it.
        if((coldRoutes&3)==3&&sBoundRTVCount==1&&sBoundRTVs[0]==body[0][1].Get()){
            normalMatches=sBoundRTVs[0]==body[0][1].Get()&&sBoundDSV==detailDepth[0].Get()
                &&cameraSource.Get()==sBoundVSCB[1];
            // A mismatched candidate must not consume the one configuration
            // attempt for this scene. Retry the normal route next frame.
            if(usingDepthFallback&&!normalMatches)coldConflict=true;
            coldRoutes|=4;
        }
    }
    if(acquisition.Started())acquisition.FinishFrame(frame);
    if(!cold&&known&&out&&started&&now-started>=3000&&nativeSlot>=0&&!acquisition.Done()){
        if(!device){context->GetDevice(baseDevice.GetAddressOf());baseDevice.As(&device);}
        wchar_t root[MAX_PATH];
        if(device&&BuildVisualChargerPath(L"approved-native-charger",root)){
            const HRESULT hr=acquisition.Capture(device.Get(),context,root,unsigned(nativeSlot),frame);
            if(SUCCEEDED(hr)){
                if(exportMaterials){
                    const UINT mask=AcquisitionProbe::Spec(unsigned(nativeSlot)).materialTextures;
                    for(UINT binding=0;binding<16;++binding)if(mask&(1u<<binding)){
                        ComPtr<ID3D11ShaderResourceView>view;context->PSGetShaderResources(binding,1,view.GetAddressOf());
                        wchar_t name[100],path[MAX_PATH];
                        swprintf_s(name,L"native_charger_material_%u_%u.bin",unsigned(nativeSlot),binding);
                        if(BuildVisualChargerPath(name,path)&&WriteMaterialArchive(context,view.Get(),path))
                            materialMasks[nativeSlot]|=1u<<binding;
                    }
                }
                if(exportPipeline&&CapturePipelineRecipe(context,unsigned(nativeSlot),frame,
                    AcquisitionProbe::Spec(unsigned(nativeSlot)).samplers,&pipelineRecipes[nativeSlot]))
                    pipelineCaptured|=1u<<unsigned(nativeSlot);
                if(nativeSlot==0&&sBoundRTVCount==3){
                    generation=StereoTwin::gViewGeneration;
                    for(unsigned i=0;i<3;++i){body[0][i]=sBoundRTVs[i];body[1][i]=StereoTwin::TwinRTV(sBoundRTVs[i]);}
                    bodyDepth[0]=sBoundDSV;bodyDepth[1]=StereoTwin::TwinDSV(sBoundDSV);cameraSource=sBoundVSCB[1];
                    // Canonical instance and root palette MUST come from the
                    // same approved asset pack as AcquisitionProbe, not the
                    // animated instance currently bound by the game.
                    const wchar_t* names[]={L"body",L"detail-99",L"detail-180-a",L"detail-84",L"detail-180-b",L"detail-180-c"};
                    auto read=[&](const wchar_t* part,const wchar_t* file,void* bytes,size_t size){
                        wchar_t path[MAX_PATH];FILE*f=nullptr;
                        if(swprintf_s(path,L"%s\\%s\\%s",root,part,file)<0||_wfopen_s(&f,path,L"rb")||!f)return false;
                        const bool ok=fread(bytes,1,size,f)==size;fclose(f);return ok;
                    };
                    assetReady=true;
                    for(unsigned i=0;i<6;++i)assetReady=read(names[i],L"instance.bin",canonicalInstances[i],64)
                        &&MountFinite(canonicalInstances[i],16)&&assetReady;
                    float palette[160],captureFromRoot[12],rootFromCapture[12];
                    assetReady=read(L"body",L"cb8.bin",palette,sizeof(palette))&&assetReady;
                    if(assetReady){
                        MountMultiply(canonicalInstances[0],palette+148,captureFromRoot);
                        assetReady=MountInverse(captureFromRoot,rootFromCapture);
                        // Measured packed-mesh fixed-loop outermost vertex:
                        // [-.139892578125,-.0091552734375,.10107421875].
                        // -X up, +Y outward, -Z right; no reflection or resize.
                        const float anchorFromRoot[12]={0,0,-1,.10107421875f,
                            -1,0,0,-.139892578125f,0,1,0,.0091552734375f};
                        if(assetReady)MountMultiply(anchorFromRoot,rootFromCapture,anchorFromCapture);
                    }
                }
                if(nativeSlot==3&&sBoundRTVCount==1){
                    transparent[0]=sBoundRTVs[0];transparent[1]=StereoTwin::TwinRTV(sBoundRTVs[0]);
                    detailDepth[0]=sBoundDSV;detailDepth[1]=StereoTwin::TwinDSV(sBoundDSV);
                    depth[0]=sBoundPSSRVs[2];depth[1]=StereoTwin::TwinSRV(sBoundPSSRVs[2]);
                }
                if(nativeSlot==5)normalMatches=sBoundRTVCount==1&&sBoundRTVs[0]==body[0][1].Get();
            }
        }
    }
    if(!configured&&((!cold&&acquisition.Done())||(cold&&sceneUpdate.collect&&coldRoutes==7&&!coldConflict))){
        RouteEye inputs[2];
        if(exportMaterials){
            wchar_t path[MAX_PATH];FILE*f=nullptr;
            if(BuildVisualChargerPath(L"native_charger_material_export.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
                fprintf(f,"{\"schema\":1,\"acquisition_frame\":%u,\"written_masks\":[%u,%u,%u,%u,%u,%u],\"render_ready\":false}\n",
                    acquisition.Frame(),materialMasks[0],materialMasks[1],materialMasks[2],materialMasks[3],materialMasks[4],materialMasks[5]);
                fclose(f);
            }
        }
        if(exportPipeline){
            unsigned written=0;wchar_t path[MAX_PATH],name[80];
            if(pipelineCaptured==63)for(unsigned i=0;i<6;++i){
                swprintf_s(name,L"native_charger_pipeline_%u.bin",i);
                if(BuildVisualChargerPath(name,path)&&WritePipelineRecipe(path,pipelineRecipes[i]))written|=1u<<i;
            }
            FILE*f=nullptr;
            if(BuildVisualChargerPath(L"native_charger_pipeline_export.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
                fprintf(f,"{\"schema\":1,\"acquisition_frame\":%u,\"captured\":%u,\"written\":%u,\"recipe_bytes\":%u,\"render_ready\":false}\n",
                    acquisition.Frame(),pipelineCaptured,written,unsigned(sizeof(PipelineRecipe)));
                fclose(f);
            }
        }
        for(unsigned e=0;e<2;++e){
            for(unsigned i=0;i<3;++i)inputs[e].body[i]=body[e][i].Get();
            inputs[e].transparent=transparent[e].Get();inputs[e].normal=body[e][1].Get();
            inputs[e].bodyDepth=bodyDepth[e].Get();inputs[e].detailDepth=detailDepth[e].Get();
            inputs[e].sampledDepth=depth[e].Get();
        }
        // Check both eye slices and the shared depth resource before committing
        // a fallback. A rejected binding leaves the original route available.
        const bool validRoute=assetReady&&normalMatches&&routes.Configure(baseDevice.Get(),generation,inputs);
        if(cold&&usingDepthFallback&&!validRoute){
            depthFallbackRejected=coldConflict=true;
        }else{
            const auto sceneToken=cold?scene.BeginConfigure(frame,current):0;
            configured=true;
            Pass* parts[6];for(unsigned i=0;i<6;++i)parts[i]=cold?cached->ForReplay(i):acquisition.ForReplay(i);
            ready=validRoute&&assembly.Configure(context,generation,parts);
            if(cold)ready=scene.Complete(sceneToken,ready);
        }
    }
    // Exact native body at its original draw, before hand/eye patching. Reuse
    // the existing CPU upload snapshot; a missing/stale sample never readbacks.
    if(cold&&cached&&assetReady&&known&&out&&nativeSlot==0&&!boundary
        &&animatedFrame!=frame&&VRPose::IsChargerAttachmentPreviewEnabled()){
        ID3D11Buffer*source=sBoundVSCB[8];
        if(source){
            sBonePaletteSnapshotWanted.insert(source);
            auto pose=sBonePaletteCPUSnapshots.find(source);
            if(pose!=sBonePaletteCPUSnapshots.end()&&pose->second.frame==frame
                &&pose->second.data.size()>=160*sizeof(float)){
                float live[160];memcpy(live,pose->second.data.data(),sizeof(live));
                if(cached->UploadBodyAnimation(context,live,160,frame,frame)){
                    animatedFrame=frame;
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_ARTICULATED_HANDS) && (defined(METRO_TEST_HARNESS) || defined(METRO_VISUAL_EQUIPMENT))
                    if(VRPose::TrackedChargerSession())VRPose::RecordChargerLever(frame,live);
#endif
                }
            }
        }
    }
    const unsigned phase=unsigned(routes.Match(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV));
    auto lockToRenderedHand=[&](float parent[12]){
        if(!heldPoseValid)return true;
        float hand[12];
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_CONTROLLER_GRIP_HANDS)
        if(VRPose::IsChargerHeldInDominantHand()){
            const bool ready=sBodyEquipmentSubmittedGrip[1].Get(frame,hand);
            return renderedHandAttachment.Apply(frame,current,ready,hand,parent);
        }
#endif
        memcpy(hand,sLeftHandCompletedInstance,sizeof(hand));
        for(unsigned r=0;r<3;++r)hand[r*4+3]=sLeftHandSubmittedWristPivot[r];
        return renderedHandAttachment.Apply(frame,current,
            sLeftHandCompletedInstanceFrame==frame&&sLeftHandSubmittedWristPivotFrame==frame,hand,parent);
    };
    if(replaceHeld){
        if(!heldGeometry||!heldInstance||nativeSlot<0||nativeSlot>=6)return false;
        // Decide once, at the body's native draw, for the entire assembly.
        // Once committed, later phases use the same immutable geometry and pose,
        // with their native live materials. No per-part material replay can fail.
        if(!heldGeometryDecided){
            if(nativeSlot!=0)return false;
            heldGeometryDecided=true;
            // This path replaces geometry at Metro's own identified body draw.
            // The holstered replay needs scene targets and transparent passes,
            // but the held model inherits the current draw's materials and eyes.
            if(!render||!cold||!cached||!assetReady||!known||!out||!current
                ||std::abs(VRMenu::GetSettings().worldScale-1.f)>=.00001f)return false;
            if(!heldPoseValid)heldPoseValid=VRPose::GetPersistentChargerAttachment(heldMount,true);
            if(!heldPoseValid)return false;
            float parent[12];
            if(!G->vrCachedViewValid||!G->vrStereoParamsValid
                ||!ComposeHeadCenteredMount(heldMount,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],anchorFromCapture,parent))
                return false;
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_CONTROLLER_GRIP_HANDS)
            const bool dominantHand=VRPose::IsChargerHeldInDominantHand();
            const bool pumpHand=VRPose::IsChargerHeldByPumpHand();
            float palm[12],captureFromAnchor[12];
            if(!(pumpHand ? GetHeldChargerPumpPalm(dominantHand,palm) : GetHeldChargerPalm(dominantHand,palm))
                ||!MountInverse(anchorFromCapture,captureFromAnchor))return false;
            if(pumpHand){
                float captureFromRoot[12];
                MountMultiply(captureFromAnchor,ChargerHandleGrab::AnchorFromRoot(),captureFromRoot);
                // Compose the native root directly from the submitted hand.
                // The acquisition pose is only used until the charger is out.
                if(!ChargerHandleGrab::FitPumpGrip(captureFromRoot,palm,parent))return false;
#if defined(METRO_PHYSICAL_THROWABLES)
                VRPose::RecordRightHeldChargerMount(parent,captureFromAnchor);
                if(VRPose::ApplyTwoHandChargerParent(parent,captureFromAnchor)){
                    float support[12];
                    if(GetHeldChargerPalm(!dominantHand,support))RecordCarriedCharger(parent,captureFromRoot,support);
                }
#endif
            } else {
                ChargerHandleGrab::PlaceCarryGripAtPalm(parent,captureFromAnchor,palm);
                float captureFromRoot[12];
                MountMultiply(captureFromAnchor,ChargerHandleGrab::AnchorFromRoot(),captureFromRoot);
                RecordCarriedCharger(parent,captureFromRoot,palm);
            }
#else
            if(!lockToRenderedHand(parent))return false;
#endif
            for(unsigned i=0;i<6;++i){
                auto*p=cached->ForReplay(i);
                heldParts[i]=p?p->NativeGeometry(context):nullptr;
                if(!heldParts[i])return false;
                ReparentInstance(parent,canonicalInstances[i],heldInstances[i]);
                if(!MountFinite(heldInstances[i],16))return false;
            }
            heldGeneration=current;
            heldGeometryCommitted=true;
        }
        if(!heldGeometryCommitted||heldGeneration!=current)return false;
        *heldGeometry=heldParts[nativeSlot];
        memcpy(heldInstance,heldInstances[nativeSlot],16*sizeof(float));
        return true;
    }
    // Only the measured scale is enabled for this pilot. Do not silently claim
    // alternate world-scale settings before their geometry policy is verified.
    const bool eligible=ready&&(!cold||sceneUpdate.replay)&&known&&!out&&away&&now-away>=1000&&generation==current
        &&std::abs(VRMenu::GetSettings().worldScale-1.f)<.00001f;
    for(unsigned i=0;i<3;++i)textures[i].Begin(baseDevice.Get(),i==2?D3D11_SRV_DIMENSION_TEXTURE2D:
        D3D11_SRV_DIMENSION_TEXTURECUBE,frame,i==0?1:2,current);
    if(!boundary){
        gate.Draw(frame,current,phase,eligible);
        int source=-1;
        // The charger's material need not be visible in this direction. Other
        // audited native materials consume the same scene environment cube at
        // different slots. Keep the existing frame/generation/conflict checks.
        if(phase==1){
            const int cubeSlot=EnvironmentCubeSlot(ps);
            if(cubeSlot>=0)textures[0].ObserveQualified(sBoundPSSRVs[cubeSlot]);
        }
        if(phase==2&&(ps==0x631AAC8352FD0AEEULL||ps==0xAE44CA1E2081CDAEULL))source=1;
        if(phase==2&&ps==0x62476B887061B62EULL)source=2;
        if(source>=0)textures[source].ObserveQualified(sBoundPSSRVs[source==0?3:1]);
        if(source==1||source==2){
            ComPtr<ID3D11Buffer>b;UINT first=0,count=0;
            context->PSGetConstantBuffers1(2,1,b.GetAddressOf(),&first,&count);
            if((screenSeen&&screenSource.Get()!=b.Get())||!screen.Set(device.Get(),b.Get(),first,count,frame,current))screenConflict=true;
            screenSeen=true;screenSource=b;
        }
        if(source==2){
            auto a=sPS3Snapshots.find(sBoundPSCB[3]),l=sPS12Snapshots.find(sBoundPSCB[12]);
            const bool fresh=a!=sPS3Snapshots.end()&&l!=sPS12Snapshots.end()
                &&a->second.valid&&l->second.valid&&a->second.frame==frame&&l->second.frame==frame
                &&a->second.bytes&&a->second.bytes<=sizeof(ambient.data)
                &&l->second.bytes&&l->second.bytes<=sizeof(light.data);
            if(!fresh){lightConflict=true;lightReasons|=1u<<5;}
            else if(lightSeen&&(ambientSource!=sBoundPSCB[3]||lightSource!=sBoundPSCB[12]
                ||ambient.bytes!=a->second.bytes||light.bytes!=l->second.bytes
                ||memcmp(ambient.data,a->second.data,ambient.bytes)||memcmp(light.data,l->second.data,light.bytes))){
                lightConflict=true;
                if(ambientSource!=sBoundPSCB[3]||lightSource!=sBoundPSCB[12])lightReasons|=1u<<6;
                if(ambient.bytes!=a->second.bytes||light.bytes!=l->second.bytes)lightReasons|=1u<<7;
                else if(memcmp(ambient.data,a->second.data,ambient.bytes)||memcmp(light.data,l->second.data,light.bytes))lightReasons|=1u<<8;
            }
            else {ambient=a->second;light=l->second;ambientSource=sBoundPSCB[3];lightSource=sBoundPSCB[12];}
            lightSeen=true;
        }
    }
    if(boundary){
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=gate.Exit(frame,current,phase,nextPhase,eligible);
        if(permission){
            // Freeze one observed range at body phase for all following parts.
            // Missing/conflicting observation retains the verified world path.
            if(phase==1)foregroundThisFrame=depthReady&&GetEquipmentDepthRange(
                frame,current,foregroundMin,foregroundMax);
            unsigned reasonMask=0,partMask=0;
            EyeBindings inputs[6][2];float parent[12],mount[12],instances[6][16];bool grabbed=false;
            const auto&camera=sEquipmentCamera;
            const bool cameraOK=camera.Matches(frame,current,cameraSource.Get())
                &&G->vrCachedViewValid&&G->vrStereoParamsValid&&camera.eye0Bytes.size()>=160
                &&camera.eye0Bytes.size()==camera.eye1Bytes.size()&&camera.eye1PSBytes.size()==camera.eye0Bytes.size();
            if(heldPoseValid){memcpy(mount,heldMount,sizeof(mount));grabbed=true;}
            const bool mountOK=cameraOK&&(heldPoseValid||VRPose::GetHolsteredChargerVisualTransform(mount,&grabbed))
                &&(!grabbed||VRPose::IsChargerAttachmentPreviewEnabled())
                &&ComposeHeadCenteredMount(mount,camera.correction,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],anchorFromCapture,parent);
            const bool handOK=mountOK&&lockToRenderedHand(parent);
            if(!cameraOK)reasonMask|=1u<<0;
            else if(!mountOK)reasonMask|=1u<<1;
            if(phase==2){
                if(!screenSeen)reasonMask|=1u<<2;
                if(screenConflict)reasonMask|=1u<<3;
                if(!lightSeen)reasonMask|=1u<<4;
                reasonMask|=lightReasons;
            }
            for(unsigned i=0;i<6;++i){const auto spec=AcquisitionProbe::Spec(i);if(spec.phase!=phase)continue;
                routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,inputs[i]);
                if(handOK)ReparentInstance(parent,canonicalInstances[i],instances[i]);
                for(unsigned e=0;e<EquipmentEyeCount();++e){auto&eye=inputs[i][e];eye.frame=frame;eye.generation=current;
                    eye.instance=handOK?instances[i]:nullptr;eye.viewport=sRSViewport;
                    if(foregroundThisFrame){eye.viewport.MinDepth=foregroundMin;eye.viewport.MaxDepth=foregroundMax;
                        eye.remapForegroundDepth=i==3;}
                    eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                    if(cameraOK){const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;
                        eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                        if(spec.livePSConstants&(1u<<1)){const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                            eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());}}
                    if((spec.livePSConstants&(1u<<2))&&screenSeen&&!screenConflict)eye.psConstants[2].gpu=&screen;
                    if(i==0)eye.liveTextures[3]=textures[0].Get(baseDevice.Get(),frame,phase,current);
                    else if(i==3){eye.liveTextures[1]=textures[2].Get(baseDevice.Get(),frame,phase,current);
                        eye.liveTextures[2]=routes.DepthInput(current,e);
                        if(lightSeen&&!lightConflict){eye.psConstants[3].bytes=ambient.data;eye.psConstants[3].size=ambient.bytes;
                            eye.psConstants[12].bytes=light.data;eye.psConstants[12].size=light.bytes;}}
                    else if(i!=5)eye.liveTextures[1]=textures[1].Get(baseDevice.Get(),frame,phase,current);
                    if(i==0&&!eye.liveTextures[3])reasonMask|=1u<<9;
                    else if(i==3&&!eye.liveTextures[1])reasonMask|=1u<<11;
                    else if(i!=0&&i!=3&&i!=5&&!eye.liveTextures[1])reasonMask|=1u<<10;
                }
                if(!production){
                    Pass*p=cold?cached->ForReplay(i):acquisition.ForReplay(i);if(p&&p->CanReplayEyes(context,inputs[i],EquipmentEyeCount()))passMasks[phase-1]|=1u<<i;
                    else partMask|=1u<<i;
                }
            }
            bool passed=assembly.Preflight(phase,frame,current,inputs,EquipmentEyeCount());
            if(passed&&render){const auto result=assembly.Replay(phase,frame,current,inputs,EquipmentEyeCount());
                if(!production)draws[phase-1]+=result.draws;passed=result.complete;
                if(!passed)reasonMask|=1u<<12;}
            if(!production&&!passed){
                ++failedPhases;++phaseFailures[phase-1];
                if(!reasonMask)reasonMask=1u<<13;
                for(unsigned i=0;i<14;++i)if(reasonMask&(1u<<i))++failureCounts[i];
                for(unsigned i=0;i<6;++i)if(partMask&(1u<<i))++rejectedParts[i];
                if(!firstFailureFrame){firstFailureFrame=frame;firstFailurePhase=phase;firstFailureMask=reasonMask;}
            }
            if(!production){attempted|=1u<<phase;if(passed)valid|=1u<<phase;sampleFrames[phase-1]=frame;}
            gate.Complete(permission,passed);
            if(!production&&passed&&phase==3){++completeFrames;lastCompleteFrame=frame;}
            if(!production&&passed&&phase==3&&foregroundThisFrame&&!depthReported){
                depthReported=true;LogInfo("Equipment depth: shared hand range %.9g..%.9g; private detail shader active\n",
                    foregroundMin,foregroundMax);
            }
        }
    }
#if defined(METRO_GAS_MASK_VISUAL)
#include "NativeGasMaskRender.inl"
#include "NativeFilterRender.inl"
#include "NativeHealingRender.inl"
#if defined(METRO_SHARED_BODY_GRAB)
#include "BodyThrowableRender.inl"
#endif
#include "NativeLighterRender.inl"
#include "EquipmentGrabRender.inl"
#endif
    // Extra time only for explicit isolated reload tests, never the normal pilot.
    const bool expired=!production&&started&&now-started>=(lifecycleAudit?300000:90000);
    if(!production&&!reported&&started&&(!lifecycleAudit||sceneReports<8)&&((away&&now-away>=2500)||expired)){
        wchar_t path[MAX_PATH];FILE*f=nullptr;
        wchar_t sceneName[80];swprintf_s(sceneName,L"native_charger_scene_%u.json",sceneReports);
        if(BuildVisualChargerPath(lifecycleAudit?sceneName:cold?(render?L"native_charger_cold_render.json":L"native_charger_cold_preflight.json"):render?L"native_charger_coordinator_render.json":L"native_charger_coordinator.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
            fprintf(f,"{\"schema\":2,\"no_replay\":%s,\"acquired\":%u,\"ready\":%s,\"attempted\":%u,\"valid\":%u,\"pass_masks\":[%u,%u,%u],\"frames\":[%u,%u,%u],\"generation\":%llu,\"current_generation\":%llu,\"draws\":[%u,%u,%u],\"complete_frames\":%u,\"last_complete_frame\":%u,\"failed_phases\":%u}\n",
                render?"false":"true",cold?(cached?63:0):acquisition.Ready(),ready?"true":"false",attempted,valid,passMasks[0],passMasks[1],passMasks[2],sampleFrames[0],sampleFrames[1],sampleFrames[2],generation,current,draws[0],draws[1],draws[2],completeFrames,lastCompleteFrame,failedPhases);
            fclose(f);
            // Separate receipt keeps existing strict schema2 acceptance intact.
            f=nullptr;
            swprintf_s(sceneName,L"native_charger_scene_%u_failures.json",sceneReports);
            if(BuildVisualChargerPath(lifecycleAudit?sceneName:L"native_charger_coordinator_failures.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
                const char*names[]={"camera","mount_or_grab","screen_missing","screen_conflict",
                    "light_missing","light_stale","light_identity_changed","light_size_changed",
                    "light_bytes_changed","body_cube_missing","detail_cube_missing",
                    "projected_texture_missing","replay_failed","unclassified_preflight"};
                fprintf(f,"{\"schema\":1,\"frame\":%u,\"generation\":%llu,\"failed_phases\":%u,"
                    "\"first_frame\":%u,\"first_phase\":%u,\"first_mask\":%u,\"phase_failures\":[%u,%u,%u],\"rejected_parts\":[",
                    frame,current,failedPhases,firstFailureFrame,firstFailurePhase,firstFailureMask,
                    phaseFailures[0],phaseFailures[1],phaseFailures[2]);
                for(unsigned i=0;i<6;++i)fprintf(f,"%s%u",i?",":"",rejectedParts[i]);
                fprintf(f,"],\"reasons\":{");
                for(unsigned i=0;i<14;++i)fprintf(f,"%s\"%s\":%u",i?",":"",names[i],failureCounts[i]);
                fprintf(f,"}}\n");fclose(f);
            }
        }
        if(lifecycleAudit){
            swprintf_s(sceneName,L"native_charger_scene_%u_epoch.json",sceneReports);
            if(BuildVisualChargerPath(sceneName,path)&&!_wfopen_s(&f,path,L"wb")&&f){
                fprintf(f,"{\"schema\":1,\"epoch\":%u,\"frame\":%u,\"generation\":%llu,\"known\":%s,\"out\":%s}\n",
                    sceneEpoch,frame,current,known?"true":"false",out?"true":"false");fclose(f);
            }
            ++sceneReports;
        }
        reported=true;
    }
    if(expired||(reported&&!render)){
        enabled=false;for(auto&t:textures)t.Reset();screen.Reset();
    }
    return false;
}
