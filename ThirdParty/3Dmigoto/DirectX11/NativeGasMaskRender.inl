// Shared coordinator locals supply the existing stereo surfaces, camera and
// environment maps. No added surface, scene capture, search, or GPU readback.
{
    static std::unique_ptr<CachedGasMask> mask;
    static bool attemptedMask=false;
    static Boundary maskGate;
    static unsigned maskFrame=~0u,maskMountRevision=~0u;
    static bool maskPoseValid=false,maskForeground=false;
    static bool maskGrabbed=false;
    static bool maskCracked=false,maskStowed=false;
#if defined(METRO_SHARED_BODY_GRAB)
    static bool maskRightHand=false;
#endif
    static RenderedHandAttachment maskHandAttachment;
    static float maskParent[12]={},maskMin=0,maskMax=1;
    if(sceneUpdate.invalidate){maskGate=Boundary{};maskFrame=~0u;maskPoseValid=false;maskHandAttachment.Reset();}
    if(ready&&device&&!attemptedMask){
        attemptedMask=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],materials[MAX_PATH];
        HRESULT result=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-gas-mask",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)
            &&BuildVisualChargerPath(L"cached-native-charger\\materials",materials))
            result=CachedGasMask::Load(device.Get(),context,geometry,shaders,recipes,materials,mask);
        VRPose::SetGasMaskVisualReady(SUCCEEDED(result));
        LogInfo("Gas mask visual: asset initialization %08X\n",unsigned(result));
        if(mask&&BuildVisualChargerPath(L"native-backpack",geometry)){
            const auto stowedResult=mask->LoadStowed(device.Get(),geometry);
            LogInfo("Backpack mask visual: initialization %08X\n",unsigned(stowedResult));
        }
    }
    const unsigned maskRevision=VRPose::EquipmentMountRevision();
    if(maskFrame!=frame||maskMountRevision!=maskRevision){
        maskMountRevision=maskRevision;
        maskFrame=frame;maskForeground=false;
        float mount[12];
#if defined(METRO_SHARED_BODY_GRAB)
        bool rightHand=false;
#endif
        // Centre of the selected body in exact native units, decoded by the
        // existing VS (3/8192). Rotate 180 degrees around local Y after
        // centring, presenting the interior without moving the grab bounds.
        const float centre[12]={-1,0,0,-.00018310546875f,0,1,0,-.00787353515625f,0,0,-1,.02783203125f};
        maskPoseValid=mask&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetGasMaskVisualTransform(mount,&maskGrabbed,&maskCracked
#if defined(METRO_SHARED_BODY_GRAB)
                ,&rightHand,&maskStowed
#else
                ,nullptr,&maskStowed
#endif
                )
            &&ComposeHeadCenteredMount(mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],centre,maskParent);
        if(!maskPoseValid||!maskGrabbed)maskHandAttachment.Reset();
#if defined(METRO_SHARED_BODY_GRAB)
        if(maskRightHand!=rightHand)maskHandAttachment.Reset();maskRightHand=rightHand;
#endif
    }
    const bool allowed=maskPoseValid&&generation==current;
    if(!boundary)maskGate.Draw(frame,current,phase,allowed);
    else{
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=maskGate.Exit(frame,current,phase,nextPhase,allowed);
        if(permission){
            bool passed=true;
            if(phase==1||phase==2){
                const unsigned part=phase-1;
                if(phase==1)maskForeground=GetEquipmentDepthRange(frame,current,maskMin,maskMax);
                bool handOK=true;
                if(maskGrabbed){
                    float hand[12];bool fresh=false;
#if defined(METRO_SHARED_BODY_GRAB)
                    if(maskRightHand)fresh=sSharedBodyRightSubmittedHand.Get(frame,hand);
                    else
#endif
                    {
                        memcpy(hand,sLeftHandCompletedInstance,sizeof(hand));
                        for(unsigned r=0;r<3;++r)hand[r*4+3]=sLeftHandSubmittedWristPivot[r];
                        fresh=sLeftHandCompletedInstanceFrame==frame&&sLeftHandSubmittedWristPivotFrame==frame;
                    }
                    handOK=maskHandAttachment.Apply(frame,current,fresh,hand,maskParent);
                }
                EyeBindings eyes[2];float instance[16]={};memcpy(instance,maskParent,sizeof(maskParent));instance[15]=1;
                const auto&camera=sEquipmentCamera;
                const bool cameraOK=camera.Matches(frame,current,cameraSource.Get())
                    &&camera.eye0Bytes.size()>=160&&camera.eye0Bytes.size()==camera.eye1Bytes.size()
                    &&camera.eye1PSBytes.size()==camera.eye0Bytes.size();
                routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
                for(unsigned e=0;e<EquipmentEyeCount();++e){auto&eye=eyes[e];eye.frame=frame;eye.generation=current;
                    eye.instance=instance;eye.viewport=sRSViewport;
                    if(maskForeground){eye.viewport.MinDepth=maskMin;eye.viewport.MaxDepth=maskMax;}
                    eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                    if(cameraOK){const auto&v=e?camera.eye1Bytes:camera.eye0Bytes;
                        const auto&p=e?camera.eye1PSBytes:camera.eye0Bytes;
                        eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                        eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());}
                    if(part==0)eye.liveTextures[3]=textures[0].Get(baseDevice.Get(),frame,phase,current);
                    else {eye.liveTextures[0]=mask->Glass(maskCracked);
                        eye.liveTextures[1]=textures[1].Get(baseDevice.Get(),frame,phase,current);
                        if(screenSeen&&!screenConflict)eye.psConstants[2].gpu=&screen;}
                }
                passed=cameraOK&&handOK&&mask->ForReplay(part)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,
                    VRMenu::LeftHandedActive()&&ReversesWinding(instance),
                    maskStowed?mask->StowedVertices(part):nullptr);
            }
            maskGate.Complete(permission,passed);
        }
    }
}
