// Rigid stored items use the existing native opaque equipment pass and camera.
// One grenade holder resource is instanced three times; no additional surfaces.
{
    static std::unique_ptr<CachedHealing> throwable[6];
    static bool attemptedThrowables=false;
    static Boundary throwableGate;
    static unsigned throwableFrame=~0u;
    static bool throwablePoseValid=false;
    static VRPose::ThrowableHolder holders[4];
    static float throwableParent[8][12];
    if(sceneUpdate.invalidate){throwableGate=Boundary{};throwableFrame=~0u;throwablePoseValid=false;}
    if(ready&&device&&!attemptedThrowables){
        attemptedThrowables=true;
        static const wchar_t* names[6]={L"knife",L"grenade",L"sticky",L"incendiary",L"knife-holder",L"grenade-holder"};
        static const UINT vertices[6]={223,966,966,1092,108,362},indices[6]={807,3846,3846,4290,204,792};
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],name[128];
        HRESULT result=E_INVALIDARG;
        if(BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)){
            result=S_OK;
            for(unsigned i=0;i<6&&SUCCEEDED(result);++i){
                swprintf_s(name,L"native-throwables\\%s",names[i]);
                result=BuildVisualChargerPath(name,geometry)?CachedHealing::LoadRigid(device.Get(),context,
                    geometry,shaders,recipes,vertices[i],indices[i],throwable[i]):E_INVALIDARG;
            }
        }
        // Prepare the shared label pipeline during asset initialization, so
        // approaching a holder cannot trigger shader compilation in that frame.
        if(SUCCEEDED(result)){
            if(grabDevice!=device.Get()){grabRenderer.reset();grabDevice=device.Get();grabFrame=~0u;}
            if(!grabRenderer)grabRenderer.reset(new EquipmentGrabRenderer);
            if(!grabRenderer->Init(device.Get()))result=E_FAIL;
        }
        VRPose::SetThrowableVisualReady(SUCCEEDED(result));
        LogInfo("Body throwable visuals: asset initialization %08X\n",unsigned(result));
    }
    if(throwableFrame!=frame){
        throwableFrame=frame;
        throwablePoseValid=throwable[5]&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetThrowableHolders(holders);
        for(unsigned i=0;i<4&&throwablePoseValid;++i){
            float mesh[12];BodyThrowableGeometry::MeshToMount(i,mesh);
            throwablePoseValid=ComposeHeadCenteredMount(holders[i].mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],mesh,throwableParent[i]);
            BodyThrowableGeometry::MeshToMount(i?5:4,mesh);
            mesh[11]+=BodyThrowableGeometry::HolderBacking(i);
            throwablePoseValid=throwablePoseValid&&ComposeHeadCenteredMount(holders[i].mount,G->vrViewCorrection3x4,
                G->vrEyeOffsetView[0],mesh,throwableParent[i+4]);
        }
    }
    const bool allowed=throwablePoseValid&&generation==current;
    if(!boundary)throwableGate.Draw(frame,current,phase,allowed);
    else{
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=throwableGate.Exit(frame,current,phase,nextPhase,allowed);
        if(permission){bool passed=true;
            if(phase==1){
                float nearMin=0,nearMax=1;const bool foreground=sEquipmentDepthRange.Get(frame,current,nearMin,nearMax);
                EyeBindings eyes[2];float instance[16]={};instance[15]=1;
                const auto& camera=sEquipmentCamera;
                const bool cameraOK=camera.Matches(frame,current,cameraSource.Get())&&camera.eye0Bytes.size()>=160
                    &&camera.eye0Bytes.size()==camera.eye1Bytes.size()&&camera.eye1PSBytes.size()==camera.eye0Bytes.size();
                passed=cameraOK&&routes.BindMatched(current,0,sBoundRTVCount,sBoundRTVs,sBoundDSV,eyes);
                for(unsigned e=0;e<2&&passed;++e){auto& eye=eyes[e];eye.frame=frame;eye.generation=current;
                    eye.instance=instance;eye.viewport=sRSViewport;
                    if(foreground){eye.viewport.MinDepth=nearMin;eye.viewport.MaxDepth=nearMax;}
                    eye.scissor={0,0,LONG(sRSViewport.Width),LONG(sRSViewport.Height)};
                    const auto& v=e?camera.eye1Bytes:camera.eye0Bytes;const auto& p=e?camera.eye1PSBytes:camera.eye0Bytes;
                    eye.vsConstants[1].bytes=v.data();eye.vsConstants[1].size=UINT(v.size());
                    eye.psConstants[1].bytes=p.data();eye.psConstants[1].size=UINT(p.size());
                    eye.liveTextures[3]=textures[0].Get(baseDevice.Get(),frame,phase,current);
                }
                for(unsigned i=0;i<4&&passed;++i){
                    memcpy(instance,throwableParent[i+4],12*sizeof(float));
                    passed=throwable[i?5:4]->ForReplay(0)->ReplayStereo(context,eyes);
                    if(passed&&holders[i].item){memcpy(instance,throwableParent[i],12*sizeof(float));
                        passed=throwable[i]->ForReplay(0)->ReplayStereo(context,eyes);}
                }
            }
            throwableGate.Complete(permission,passed);
        }
    }
}
