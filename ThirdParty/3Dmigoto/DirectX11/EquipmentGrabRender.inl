// Draw after the native transparent equipment stage, into the same eye targets.
// Check the optional flag before any GPU work or geometry preparation.
if(boundary&&phase==2&&ready
    &&sceneUpdate.replay&&generation==current&&G->vrCachedViewValid&&G->vrStereoParamsValid){
    // A calibration preview owns input and hides normal equipment cues.
    // Only the moving controller outline may be drawn in this case.
    const int calibrationRole=known?-1:VRMenu::ControllerCalibrationRole();
    if(grabDevice!=device.Get()){grabRenderer.reset();grabDevice=device.Get();grabFrame=~0u;}
    if(grabFrame!=frame&&(known||calibrationRole>=0)){
        VRPose::EquipmentGrabBox boxes[EquipmentGrab::MaxBoxes];unsigned count=known?VRPose::GetEquipmentGrabBoxes(boxes,EquipmentGrab::MaxBoxes):0;
#if defined(METRO_SHARED_BODY_GRAB) && defined(METRO_PHYSICAL_THROWABLES)
        if(known&&count<EquipmentGrab::MaxBoxes&&VRPose::GetEquipmentTransferCue(boxes[count]))++count;
#endif
#if defined(METRO_SHARED_BODY_GRAB)
        VRPose::ThrowableHolder holders[4];
        const bool holdersValid=known&&VRPose::GetThrowableHolders(holders);
        // Grenade counts are ink in their native albedo, not floating labels.
        if(holdersValid)for(unsigned i=1;i<4;++i)holders[i].counter=false;
        bool counters=false;if(holdersValid)for(const auto& h:holders)counters=counters||h.counter;
#else
        const bool counters=false;
#endif
#if defined(METRO_MANUAL_RELOAD)
        ManualReloadHelp::Geometry help;
        const bool showHelp=known&&VRPose::GetManualReloadHelpGeometry(help);
        bool showController=false;
#if defined(METRO_CONTROLLER_GRIP_POSES)
        if(calibrationRole>=0){
            const bool support=calibrationRole!=0;
            float grip[12];
            bool namedGrip=false;
            if(VRPose::CalibrationControllerPose(support,grip,namedGrip)){
                showController=ControllerCalibrationGuide::Build(grip,VRPose::GetTrackingWorldScale(),
                    support!=VRMenu::LeftHandedActive(),namedGrip,help);
            }
        }
#endif
#else
        const bool showHelp=false,showController=false;
#endif
        EyeBindings eyes[2];
        if((count||counters||showHelp||showController)&&routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes)){
            if(!grabRenderer)grabRenderer.reset(new EquipmentGrabRenderer);
            if(grabRenderer->Init(device.Get())){
                // Same first-eye subtraction and correction as equipment. Eye 1
                // retains its relative correction; never collapse both eyes to 0.
                const unsigned primaryEye=VRPose::PrimaryRenderEye(),eyeCount=EquipmentEyeCount();
                const float* offset=G->vrEyeOffsetView[primaryEye];
                float inverse[12],origin[12]={1,0,0,-offset[0],0,1,0,-offset[1],0,0,1,-offset[2]};
                float parent[12],eyeMatrix[2][16];
                if(MountInverse(G->vrViewCorrection3x4,inverse)){
                    MountMultiply(inverse,origin,parent);
                    for(unsigned e=0;e<eyeCount;++e){float corrected[16];
                        VRPose::Multiply4x4Affine3x4(G->vrEyeProjection4x4[e?1u:primaryEye],e?sEye1ViewCorrection3x4:G->vrViewCorrection3x4,corrected);
                        VRPose::Multiply4x4Affine3x4(corrected,parent,eyeMatrix[e]);
                    }
                    ID3D11RenderTargetView* outputs[2]={eyes[0].outputs[0],eyes[1].outputs[0]};
                    bool passed=!count||grabRenderer->Draw(context,outputs,sRSViewport,eyeMatrix,boxes,count,eyeCount);
#if defined(METRO_SHARED_BODY_GRAB)
                    passed=passed&&(!counters||grabRenderer->DrawCounts(context,outputs,sRSViewport,eyeMatrix,holders,eyeCount));
#endif
#if defined(METRO_MANUAL_RELOAD)
                    if(showController)
                        passed=passed&&grabRenderer->DrawLines(context,outputs,sRSViewport,eyeMatrix,help,eyeCount);
                    if(showHelp){
                        // Reload samples already include the first-eye offset
                        // and C0 correction. Apply C1 * inverse(C0) only to eye 1.
                        float helpEye[2][16],relative[12];
                        memcpy(helpEye[0],G->vrEyeProjection4x4[primaryEye],sizeof(helpEye[0]));
                        if(eyeCount==2){
                            MountMultiply(sEye1ViewCorrection3x4,inverse,relative);
                            VRPose::Multiply4x4Affine3x4(G->vrEyeProjection4x4[1],relative,helpEye[1]);
                        }
                        passed=passed&&grabRenderer->DrawLines(context,outputs,sRSViewport,helpEye,help,eyeCount);
                    }
#endif
                    if(passed)grabFrame=frame;
                }
            }
        }
    }
}
