// Shared coordinator locals supply the existing stereo surfaces, camera and
// environment maps. No added surface, scene capture, search, or GPU readback.
{
    static std::unique_ptr<CachedHealing> healing;
    static bool attemptedHealing=false;
    static Boundary healingGate;
    static unsigned healingFrame=~0u,healingMountRevision=~0u;
    static bool healingPoseValid=false,healingForeground=false;
    static int healingGrabbed=-1;
    static bool healingRightHand=false;
    static unsigned healingVisible=0;
    static float healingParent[5][12]={},healingMin=0,healingMax=1;
    if(sceneUpdate.invalidate){healingGate=Boundary{};healingFrame=~0u;healingPoseValid=false;}
    if(ready&&device&&!attemptedHealing){
        attemptedHealing=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],materials[MAX_PATH];
        HRESULT result=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-healing",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)
            &&BuildVisualChargerPath(L"cached-native-charger\\materials",materials))
            result=CachedHealing::Load(device.Get(),context,geometry,shaders,recipes,materials,healing);
        VRPose::SetHealingVisualReady(SUCCEEDED(result));
        LogInfo("Healing visual: asset initialization %08X\n",unsigned(result));
    }
    const unsigned healingRevision=VRPose::EquipmentMountRevision();
    if(healingFrame!=frame||healingMountRevision!=healingRevision){
        healingMountRevision=healingRevision;
        healingFrame=frame;healingForeground=false;
        float mount[5][12];healingVisible=0;bool rightHand=false;
        healingPoseValid=healing&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetHealingVisualTransforms(mount,&healingVisible,&healingGrabbed,&rightHand);
        healingRightHand=rightHand;
        for(unsigned i=0;i<5;++i)if(healingVisible&(1u<<i)){
            if(!ComposeHeadCenteredMount(mount[i],G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],
                HealingVisual::MeshToMount(),healingParent[i]))healingVisible&=~(1u<<i);
        }
    }
    const bool allowed=healingPoseValid&&generation==current;
    if(!boundary)healingGate.Draw(frame,current,phase,allowed);
    else{
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=healingGate.Exit(frame,current,phase,nextPhase,allowed);
        if(permission){
            bool passed=true;
            if(phase==1){
                if(phase==1)healingForeground=GetEquipmentDepthRange(frame,current,healingMin,healingMax);
                bool handOK=true;
                if(healingGrabbed>=0){
#if defined(METRO_SHARED_BODY_GRAB)
                    if(healingRightHand){
                        float grip[12];handOK=sHealingRightSubmittedGrip.Get(frame,grip);
                        if(handOK)MountMultiply(grip,HealingVisual::MeshToMount(),healingParent[healingGrabbed]);
                    }else
#endif
                    {
                    handOK=sLeftHandCompletedInstanceFrame==frame;
                    if(handOK){
                        float grip[12];
                        MountMultiply(sLeftHandCompletedInstance,
                            HealingVisual::ModelFromGripForHand(sLeftHandCompletedInstanceIsPrologue),grip);
                        MountMultiply(grip,HealingVisual::MeshToMount(),healingParent[healingGrabbed]);
                    }
                    }
                }
                EyeBindings eyes[2];float instance[16]={};instance[15]=1;
                const auto&camera=sEquipmentCamera;
                const bool cameraOK=camera.Matches(frame,current,cameraSource.Get())
                    &&camera.eye0Bytes.size()>=160&&camera.eye0Bytes.size()==camera.eye1Bytes.size()
                    &&camera.eye1PSBytes.size()==camera.eye0Bytes.size();
                routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
                for(unsigned e=0;e<EquipmentEyeCount();++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=current;
                    eye.instance=instance;eye.viewport=sRSViewport;
                    if(healingForeground){eye.viewport.MinDepth=healingMin;eye.viewport.MaxDepth=healingMax;}
                    eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                    if(cameraOK){const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;
                        const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                        eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                        eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());}
                    eye.liveTextures[3]=textures[0].Get(baseDevice.Get(),frame,phase,current);
                }
                passed=cameraOK&&handOK;
                for(unsigned i=0;i<5&&passed;++i)if(healingVisible&(1u<<i)){
                    memcpy(instance,healingParent[i],sizeof(healingParent[i]));
                    passed=healing->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,
                        VRMenu::LeftHandedActive()&&ReversesWinding(instance));
                }
            }
            healingGate.Complete(permission,passed);
        }
    }
}
