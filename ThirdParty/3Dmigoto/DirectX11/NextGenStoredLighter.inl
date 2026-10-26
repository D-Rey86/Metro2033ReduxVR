// Closed body copy only. Native body/flame rendering owns an open lighter.
static std::unique_ptr<NextGenCachedGasMask>lighter;
static bool lighterAttempted=false,lighterPoseValid=false;
static Boundary lighterGate;
static unsigned lighterFrame=~0u,lighterRevision=~0u,lighterRecenter=0;
static unsigned long long lighterEpoch=0;
static float lighterParent[12]={};
static NextGenInstanceFormat::Payload lighterInstance={};
static NextGenStoredInstanceHistory::History lighterHistory;
static void ResetLighterScene(){lighterGate=Boundary{};lighterFrame=~0u;lighterPoseValid=false;lighterHistory.Reset();}
static void ObserveLighter(ID3D11DeviceContext1*context,bool boundary,
    UINT nextCount,ID3D11RenderTargetView*const*next,ID3D11DepthStencilView*nextDepth){
    if(!lighterAttempted){
        lighterAttempted=true;wchar_t geometry[MAX_PATH],native[MAX_PATH];HRESULT hr=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-lighter",geometry)&&BuildVisualChargerPath(L"nextgen-native-gas-mask",native))
            hr=NextGenCachedGasMask::LoadLighter(device.Get(),context,geometry,native,lighter);
        VRPose::SetLighterVisualReady(SUCCEEDED(hr));LogInfo("NextGen lighter: asset initialization %08X\n",unsigned(hr));
    }
    if(!lighter)return;
    const unsigned frame=G->frame_no,revision=VRPose::EquipmentMountRevision();
    const auto generation=static_cast<unsigned long long>(StereoTwin::gViewGeneration);
    if(lighterFrame!=frame||lighterRevision!=revision){
        lighterFrame=frame;lighterRevision=revision;float mount[12],body[12];unsigned tracked=0;
        lighterPoseValid=!VRMenu::IsOpen()&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetLighterVisualTransform(mount)
            &&VRPose::GetArmBodyFrameHeadRelative(body,&lighterEpoch,&tracked)
            &&ComposeHeadCenteredMount(mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],LighterVisual::MeshToMount(),lighterParent);
        lighterRecenter=VRPose::GetControllerRecenterGeneration();if(!lighterPoseValid)lighterHistory.Reset();
    }
    const unsigned phase=unsigned(routes.Match(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV));
    const bool eligible=lighterPoseValid&&!VRMenu::IsOpen();
    if(!boundary){lighterGate.Draw(frame,generation,phase,eligible);return;}
    const unsigned nextPhase=unsigned(routes.Match(generation,0,nextCount,next,nextDepth));
    const unsigned permission=lighterGate.Exit(frame,generation,phase,nextPhase,eligible);if(!permission)return;
    bool passed=true;
    if(phase==1){
        float low=0,high=1;passed=GetEquipmentDepthRange(frame,generation,low,high)&&screenSeen[0]&&!screenConflict[0];
        passed=passed&&lighterHistory.Prepare(frame,generation,lighterEpoch,lighterRecenter,lighterParent,lighterInstance);
        const auto&camera=sNextGenEquipmentCamera;passed=passed&&camera.Matches(frame,generation,cameraSource.Get());
        EyeBindings eyes[2];passed=passed&&routes.BindMatched(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
        if(passed){
            for(unsigned e=0;e<2;++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=generation;
                eye.instance=reinterpret_cast<const float*>(&lighterInstance);eye.instanceBytes=112;
                eye.viewport=sRSViewport;eye.viewport.MinDepth=low;eye.viewport.MaxDepth=high;
                eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());eye.psConstants[2].gpu=&screen[0];
                for(unsigned i=0;i<3;++i)eye.liveTextures[i]=lighter->Texture(0,i);
                eye.liveTextures[3]=environment[0].Get(baseDevice.Get(),frame,1,generation);
            }
            passed=lighter->ForReplay(0)->ReplayStereo(context,eyes);
            if(passed)passed=lighterHistory.Commit(frame,generation,lighterEpoch,lighterRecenter,lighterInstance);
        }
    }
    lighterGate.Complete(permission,passed);
}
