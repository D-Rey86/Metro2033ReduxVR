// Included inside the existing equipment coordinator. The accepted two opaque
// filter ranges share one immutable mesh, material and current/previous pose.
static std::unique_ptr<NextGenCachedGasMask>filter;
static FilterTimeTexture filterTimer;
static bool filterAttempted=false,filterPoseValid=false,filterGrabbed=false,filterRight=false;
static Boundary filterGate;
static unsigned filterFrame=~0u,filterRevision=~0u,filterRecenter=0;
static unsigned long long filterEpoch=0;
static float filterParent[12]={};
static NextGenInstanceFormat::Payload filterInstance={};
static NextGenStoredInstanceHistory::History filterHistory;
static RenderedHandAttachment filterAttachment;
static void ResetFilterScene(){
    filterGate=Boundary{};filterFrame=~0u;filterPoseValid=false;
    filterAttachment.Reset();filterHistory.Reset();
}
static void ObserveFilter(ID3D11DeviceContext1*context,bool boundary,
    UINT nextCount,ID3D11RenderTargetView*const*next,ID3D11DepthStencilView*nextDepth){
    if(!filterAttempted){
        filterAttempted=true;wchar_t geometry[MAX_PATH],native[MAX_PATH];HRESULT hr=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-filter",geometry)&&BuildVisualChargerPath(L"nextgen-native-gas-mask",native)){
            hr=NextGenCachedGasMask::LoadFilter(device.Get(),context,geometry,native,filter);
            if(SUCCEEDED(hr))filterTimer.Load(device.Get(),geometry);
        }
        VRPose::SetFilterVisualReady(SUCCEEDED(hr));LogInfo("NextGen filter: asset initialization %08X\n",unsigned(hr));
    }
    if(!filter)return;
    const unsigned frame=G->frame_no,revision=VRPose::EquipmentMountRevision();
    const auto generation=static_cast<unsigned long long>(StereoTwin::gViewGeneration);
    if(filterFrame!=frame||filterRevision!=revision){
        filterFrame=frame;filterRevision=revision;float mount[12],body[12];unsigned tracked=0;
        bool grabbedNow=false,rightNow=false;
        const float centre[12]={1,0,0,.00018310546875f,0,1,0,.00018310546875f,0,0,1,-.05145263671875f};
        filterPoseValid=!VRMenu::IsOpen()&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetFilterVisualTransform(mount,&grabbedNow,&rightNow)
            &&VRPose::GetArmBodyFrameHeadRelative(body,&filterEpoch,&tracked)
            &&ComposeHeadCenteredMount(mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],centre,filterParent);
        if(grabbedNow!=filterGrabbed||rightNow!=filterRight||!filterPoseValid){filterAttachment.Reset();filterHistory.Reset();}
        filterGrabbed=grabbedNow;filterRight=rightNow;filterRecenter=VRPose::GetControllerRecenterGeneration();
    }
    const unsigned phase=unsigned(routes.Match(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV));
    const bool eligible=filterPoseValid&&!VRMenu::IsOpen();
    if(!boundary){filterGate.Draw(frame,generation,phase,eligible);return;}
    const unsigned nextPhase=unsigned(routes.Match(generation,0,nextCount,next,nextDepth));
    const unsigned permission=filterGate.Exit(frame,generation,phase,nextPhase,eligible);
    if(!permission)return;
    bool passed=true;
    if(phase==1){
        filterTimer.Update(context,VRPose::GetFilterInventorySeconds());
        float low=0,high=1;passed=GetEquipmentDepthRange(frame,generation,low,high)&&screenSeen[0]&&!screenConflict[0];
        if(filterGrabbed){float hand[12];const bool fresh=NextGenArmRender::GetSubmittedPalm(filterRight?1:0,
            frame,generation,filterEpoch,filterRecenter,hand);
            passed=passed&&filterAttachment.Apply(frame,generation,fresh,hand,filterParent);
        }
        passed=passed&&filterHistory.Prepare(frame,generation,filterEpoch,filterRecenter,filterParent,filterInstance);
        const auto&camera=sNextGenEquipmentCamera;
        passed=passed&&camera.Matches(frame,generation,cameraSource.Get());
        EyeBindings eyes[2];passed=passed&&routes.BindMatched(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
        if(passed){
            for(unsigned e=0;e<2;++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=generation;
                eye.instance=reinterpret_cast<const float*>(&filterInstance);eye.instanceBytes=112;
                eye.viewport=sRSViewport;eye.viewport.MinDepth=low;eye.viewport.MaxDepth=high;
                eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());eye.psConstants[2].gpu=&screen[0];
                for(unsigned i=0;i<3;++i)eye.liveTextures[i]=filter->Texture(0,i);
                if(filterTimer.View())eye.liveTextures[0]=filterTimer.View();
                eye.liveTextures[3]=environment[0].Get(baseDevice.Get(),frame,1,generation);
            }
            passed=filter->ForReplay(0)->ReplayStereo(context,eyes,0,120)
                &&filter->ForReplay(0)->ReplayStereo(context,eyes,120,1308);
            if(passed)passed=filterHistory.Commit(frame,generation,filterEpoch,filterRecenter,filterInstance);
        }
    }
    filterGate.Complete(permission,passed);
}
