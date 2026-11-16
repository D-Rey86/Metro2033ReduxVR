// Shared coordinator locals supply the existing stereo surfaces, camera and
// environment maps. No added surface, scene capture, search, or GPU readback.
{
    static std::unique_ptr<CachedLighter> lighter;
    static bool attemptedLighter=false;
    static Boundary lighterGate;
    static unsigned lighterFrame=~0u,lighterMountRevision=~0u;
    static bool lighterPoseValid=false,lighterForeground=false;
    static float lighterParent[12]={},lighterMin=0,lighterMax=1;
    if(sceneUpdate.invalidate){lighterGate=Boundary{};lighterFrame=~0u;lighterPoseValid=false;}
    if(ready&&device&&!attemptedLighter){
        attemptedLighter=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],materials[MAX_PATH];
        HRESULT result=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-lighter",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)
            &&BuildVisualChargerPath(L"cached-native-charger\\materials",materials))
            result=CachedLighter::Load(device.Get(),context,geometry,shaders,recipes,materials,lighter);
        VRPose::SetLighterVisualReady(SUCCEEDED(result));
        LogInfo("Lighter visual: asset initialization %08X\n",unsigned(result));
    }
    const unsigned lighterRevision=VRPose::EquipmentMountRevision();
    if(lighterFrame!=frame||lighterMountRevision!=lighterRevision){
        lighterMountRevision=lighterRevision;
        lighterFrame=frame;lighterForeground=false;
        float mount[12];
        lighterPoseValid=lighter&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetLighterVisualTransform(mount)
            &&ComposeHeadCenteredMount(mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],
                LighterVisual::MeshToMount(),lighterParent);
    }
    const bool allowed=lighterPoseValid&&generation==current;
    if(!boundary)lighterGate.Draw(frame,current,phase,allowed);
    else{
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=lighterGate.Exit(frame,current,phase,nextPhase,allowed);
        if(permission){
            bool passed=true;
            if(phase==1){
                if(phase==1)lighterForeground=GetEquipmentDepthRange(frame,current,lighterMin,lighterMax);
                EyeBindings eyes[2];float instance[16]={};instance[15]=1;
                const auto&camera=sEquipmentCamera;
                const bool cameraOK=camera.Matches(frame,current,cameraSource.Get())
                    &&camera.eye0Bytes.size()>=160&&camera.eye0Bytes.size()==camera.eye1Bytes.size()
                    &&camera.eye1PSBytes.size()==camera.eye0Bytes.size();
                routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
                for(unsigned e=0;e<EquipmentEyeCount();++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=current;
                    eye.instance=instance;eye.viewport=sRSViewport;
                    if(lighterForeground){eye.viewport.MinDepth=lighterMin;eye.viewport.MaxDepth=lighterMax;}
                    eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                    if(cameraOK){const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;
                        const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                        eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                        eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());}
                    eye.liveTextures[3]=textures[0].Get(baseDevice.Get(),frame,phase,current);
                }
                memcpy(instance,lighterParent,sizeof(lighterParent));
                passed=cameraOK&&lighter->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,
                    VRMenu::LeftHandedActive()&&ReversesWinding(instance));
            }
            lighterGate.Complete(permission,passed);
        }
    }
}
