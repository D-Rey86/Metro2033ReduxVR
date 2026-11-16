// Shared coordinator locals supply the existing stereo surfaces, camera and
// environment maps. No added surface, scene capture, search, or GPU readback.
{
    static std::unique_ptr<CachedFilter> filter;
    static bool attemptedFilter=false;
    static Boundary filterGate;
    static unsigned filterFrame=~0u,filterMountRevision=~0u;
    static bool filterPoseValid=false,filterForeground=false;
    static bool filterGrabbed=false;
#if defined(METRO_SHARED_BODY_GRAB)
    static bool filterRightHand=false;
#endif
    static RenderedHandAttachment filterHandAttachment;
    static float filterParent[12]={},filterMin=0,filterMax=1;
    if(sceneUpdate.invalidate){filterGate=Boundary{};filterFrame=~0u;filterPoseValid=false;filterHandAttachment.Reset();}
    if(ready&&device&&!attemptedFilter){
        attemptedFilter=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],materials[MAX_PATH];
        HRESULT result=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-filter",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)
            &&BuildVisualChargerPath(L"cached-native-charger\\materials",materials))
            result=CachedFilter::Load(device.Get(),context,geometry,shaders,recipes,materials,filter);
        VRPose::SetFilterVisualReady(SUCCEEDED(result));
        LogInfo("Filter visual: asset initialization %08X\n",unsigned(result));
    }
    const unsigned filterRevision=VRPose::EquipmentMountRevision();
    if(filterFrame!=frame||filterMountRevision!=filterRevision){
        filterMountRevision=filterRevision;
        filterFrame=frame;filterForeground=false;
        float mount[12];
#if defined(METRO_SHARED_BODY_GRAB)
        bool rightHand=false;
#endif
        // Centre of the selected body in exact native units, decoded by the
        // existing VS (3/8192). Preserve the body mount basis for pickup.
        const float centre[12]={1,0,0,.00018310546875f,0,1,0,.00018310546875f,0,0,1,-.05145263671875f};
        filterPoseValid=filter&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetFilterVisualTransform(mount,&filterGrabbed
#if defined(METRO_SHARED_BODY_GRAB)
                ,&rightHand
#endif
                )
            &&ComposeHeadCenteredMount(mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],centre,filterParent);
        if(!filterPoseValid||!filterGrabbed)filterHandAttachment.Reset();
#if defined(METRO_SHARED_BODY_GRAB)
        if(filterRightHand!=rightHand)filterHandAttachment.Reset();filterRightHand=rightHand;
#endif
    }
    const bool allowed=filterPoseValid&&generation==current;
    if(!boundary)filterGate.Draw(frame,current,phase,allowed);
    else{
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=filterGate.Exit(frame,current,phase,nextPhase,allowed);
        if(permission){
            bool passed=true;
            if(phase==1){
                filter->Timer().Update(context,VRPose::GetFilterInventorySeconds());
                if(phase==1)filterForeground=GetEquipmentDepthRange(frame,current,filterMin,filterMax);
                bool handOK=true;
                if(filterGrabbed){
                    float hand[12];bool fresh=false;
#if defined(METRO_SHARED_BODY_GRAB)
                    if(filterRightHand)fresh=sSharedBodyRightSubmittedHand.Get(frame,hand);
                    else
#endif
                    {
                        memcpy(hand,sLeftHandCompletedInstance,sizeof(hand));
                        for(unsigned r=0;r<3;++r)hand[r*4+3]=sLeftHandSubmittedWristPivot[r];
                        fresh=sLeftHandCompletedInstanceFrame==frame&&sLeftHandSubmittedWristPivotFrame==frame;
                    }
                    handOK=filterHandAttachment.Apply(frame,current,fresh,hand,filterParent);
                }
                EyeBindings eyes[2];float instance[16]={};memcpy(instance,filterParent,sizeof(filterParent));instance[15]=1;
                const auto&camera=sEquipmentCamera;
                const bool cameraOK=camera.Matches(frame,current,cameraSource.Get())
                    &&camera.eye0Bytes.size()>=160&&camera.eye0Bytes.size()==camera.eye1Bytes.size()
                    &&camera.eye1PSBytes.size()==camera.eye0Bytes.size();
                routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
                for(unsigned e=0;e<EquipmentEyeCount();++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=current;
                    eye.instance=instance;eye.viewport=sRSViewport;
                    if(filterForeground){eye.viewport.MinDepth=filterMin;eye.viewport.MaxDepth=filterMax;}
                    eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                    if(cameraOK){const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;
                        const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                        eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                        eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());}
                    eye.liveTextures[3]=textures[0].Get(baseDevice.Get(),frame,phase,current);
                    eye.liveTextures[0]=filter->Timer().View();
                }
                passed=cameraOK&&handOK;
                const bool reflected=VRMenu::LeftHandedActive()&&ReversesWinding(instance);
                for(unsigned part=0;part<2&&passed;++part)passed=filter->ForReplay(part)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,reflected);
            }
            filterGate.Complete(permission,passed);
        }
    }
}
