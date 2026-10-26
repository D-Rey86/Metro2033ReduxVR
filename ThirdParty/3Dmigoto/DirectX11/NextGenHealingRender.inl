// Included inside NextGenEquipmentRender: all outputs, native lighting and
// camera resources belong to the existing coordinator. No new scene query.
static std::unique_ptr<NextGenCachedGasMask>healing;
static bool healingAttempted=false;
static Boundary healingGate;
static unsigned healingFrame=~0u,healingRevision=~0u,healingVisible=0;
static unsigned long long healingEpoch=0;
static unsigned healingRecenter=0;
static int healingHeld=-1;
static bool healingRight=false,healingPoseValid=false;
static float healingParent[5][12]={};
static NextGenInstanceFormat::Payload healingInstance[5]={};
static NextGenStoredInstanceHistory::History healingHistory[5];
static RenderedHandAttachment healingAttachment;
static void ResetHealingScene(){
    healingGate=Boundary{};healingFrame=~0u;healingVisible=0;healingPoseValid=false;
    healingHeld=-1;healingAttachment.Reset();for(auto&h:healingHistory)h.Reset();
}
static void ObserveHealing(ID3D11DeviceContext1*context,bool boundary,
    UINT nextCount,ID3D11RenderTargetView*const*next,ID3D11DepthStencilView*nextDepth){
    if(!healingAttempted){
        healingAttempted=true;wchar_t geometry[MAX_PATH],native[MAX_PATH];HRESULT hr=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-healing",geometry)&&BuildVisualChargerPath(L"nextgen-native-gas-mask",native))
            hr=NextGenCachedGasMask::LoadHealing(device.Get(),context,geometry,native,healing);
        VRPose::SetHealingVisualReady(SUCCEEDED(hr));LogInfo("NextGen healing: asset initialization %08X\n",unsigned(hr));
    }
    if(!healing)return;
    const unsigned frame=G->frame_no;
    const auto generation=static_cast<unsigned long long>(StereoTwin::gViewGeneration);
    const unsigned revision=VRPose::EquipmentMountRevision();
    if(healingFrame!=frame||healingRevision!=revision){
        healingFrame=frame;healingRevision=revision;float mount[5][12],body[12];unsigned tracked=0;
        int held=-1;bool right=false;healingVisible=0;
        healingPoseValid=!VRMenu::IsOpen()&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetHealingVisualTransforms(mount,&healingVisible,&held,&right)
            &&VRPose::GetArmBodyFrameHeadRelative(body,&healingEpoch,&tracked);
        if(held!=healingHeld||right!=healingRight){
            healingAttachment.Reset();for(auto&h:healingHistory)h.Reset();
        }
        healingHeld=held;healingRight=right;healingRecenter=VRPose::GetControllerRecenterGeneration();
        if(healingPoseValid)for(unsigned i=0;i<5;++i)if(healingVisible&(1u<<i)){
            if(!ComposeHeadCenteredMount(mount[i],G->vrViewCorrection3x4,G->vrEyeOffsetView[0],
                HealingVisual::MeshToMount(),healingParent[i]))healingVisible&=~(1u<<i);
        }
        if(!healingPoseValid){healingVisible=0;healingAttachment.Reset();for(auto&h:healingHistory)h.Reset();}
    }
    const unsigned phase=unsigned(routes.Match(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV));
    const bool eligible=healingPoseValid&&healingVisible&&!VRMenu::IsOpen();
    if(!boundary){healingGate.Draw(frame,generation,phase,eligible);return;}
    const unsigned nextPhase=unsigned(routes.Match(generation,0,nextCount,next,nextDepth));
    const unsigned permission=healingGate.Exit(frame,generation,phase,nextPhase,eligible);
    if(!permission)return;
    bool passed=true;
    if(phase==1){
        float low=0,high=1;
        passed=GetEquipmentDepthRange(frame,generation,low,high)&&screenSeen[0]&&!screenConflict[0];
        if(healingHeld>=0){
            float hand[12];const bool fresh=NextGenArmRender::GetSubmittedPalm(healingRight?1:0,
                frame,generation,healingEpoch,healingRecenter,hand);
            passed=passed&&healingAttachment.Apply(frame,generation,fresh,hand,healingParent[healingHeld]);
        }
        const auto&camera=sNextGenEquipmentCamera;
        passed=passed&&camera.Matches(frame,generation,cameraSource.Get());
        EyeBindings eyes[2];passed=passed&&routes.BindMatched(generation,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
        if(passed){
            for(unsigned e=0;e<2;++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=generation;
                eye.instanceBytes=112;eye.viewport=sRSViewport;eye.viewport.MinDepth=low;eye.viewport.MaxDepth=high;
                eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());eye.psConstants[2].gpu=&screen[0];
                for(unsigned i=0;i<3;++i)eye.liveTextures[i]=healing->Texture(0,i);
                eye.liveTextures[3]=environment[0].Get(baseDevice.Get(),frame,1,generation);
            }
            for(unsigned i=0;i<5&&passed;++i){
                if(!(healingVisible&(1u<<i))){healingHistory[i].Reset();continue;}
                passed=healingHistory[i].Prepare(frame,generation,healingEpoch,healingRecenter,healingParent[i],healingInstance[i]);
                for(auto&eye:eyes)eye.instance=reinterpret_cast<const float*>(&healingInstance[i]);
                passed=passed&&healing->ForReplay(0)->ReplayStereo(context,eyes);
                if(passed)passed=healingHistory[i].Commit(frame,generation,healingEpoch,healingRecenter,healingInstance[i]);
            }
        }
    }
    healingGate.Complete(permission,passed);
}
