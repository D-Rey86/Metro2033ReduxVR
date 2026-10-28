// Rigid stored items use the existing native opaque equipment pass and camera.
// Grenades stand alone; counts use their private albedo. Only the knife has a holder.
{
    static std::unique_ptr<CachedHealing> throwable[6];
    static GrenadeCountTexture grenadeCounts[3];
    static bool attemptedThrowables=false;
    static Boundary throwableGate;
    static unsigned throwableFrame=~0u;
    static unsigned throwableArmRevision=~0u;
    static bool throwablePoseValid=false;
    static VRPose::ThrowableHolder holders[4];
    static float throwableParent[8][12];
#if defined(METRO_MANUAL_RELOAD)
    static std::unique_ptr<CachedHealing> reloadPouch,reloadMagazine;
    static bool pouchValid=false,pouchFresh=false,attemptedPouch=false;
    static float pouchParent[12],pouchMagazineParent[12];
#endif
#if defined(METRO_PHYSICAL_THROWABLES)
    static bool heldThrowableValid=false,heldThrowablePrepared=false;static unsigned heldThrowableItem=0;
    static float heldThrowableParent[12];
    static bool meleePoseValid=false;
    static float meleeParent[12];
#endif
    if(sceneUpdate.invalidate){throwableGate=Boundary{};throwableFrame=~0u;throwablePoseValid=false;}
    if(ready&&device&&!attemptedThrowables){
        attemptedThrowables=true;
        static const wchar_t* names[5]={L"knife",L"grenade",L"sticky",L"incendiary",L"knife-holder"};
        static const UINT vertices[5]={223,966,966,1184,108},indices[5]={807,3846,3846,4290,204};
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],name[128];
        HRESULT result=E_INVALIDARG;
        if(BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)){
            result=S_OK;
            for(unsigned i=0;i<5&&SUCCEEDED(result);++i){
                swprintf_s(name,L"native-throwables\\%s",names[i]);
                result=BuildVisualChargerPath(name,geometry)?S_OK:E_INVALIDARG;
                const bool grenade=i>0&&i<4;
                if(SUCCEEDED(result)&&grenade)result=grenadeCounts[i-1].Load(device.Get(),geometry);
                if(SUCCEEDED(result))result=CachedHealing::LoadRigid(device.Get(),context,
                    geometry,shaders,recipes,vertices[i],indices[i],throwable[i],grenade);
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

#if defined(METRO_PHYSICAL_THROWABLES)
        HRESULT meleeResult=E_INVALIDARG;
        if(BuildVisualChargerPath(L"native-melee-knife",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes))
            meleeResult=CachedHealing::LoadRigid(device.Get(),context,geometry,shaders,recipes,
                MeleeKnifeGeometry::VertexCount,MeleeKnifeGeometry::IndexCount,throwable[5]);
        VRPose::SetMeleeKnifeVisualReady(SUCCEEDED(meleeResult));
        LogInfo("Melee knife visual: asset initialization %08X\n",unsigned(meleeResult));
#endif
    }
#if defined(METRO_MANUAL_RELOAD)
    if(ready&&device&&VRMenu::ManualReloadActive()&&!attemptedPouch){
        attemptedPouch=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],fresh[MAX_PATH];
        HRESULT pouchResult=E_INVALIDARG;
        if(BuildVisualChargerPath(L"manual-reload\\pouch",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)){
            pouchResult=CachedHealing::LoadRigid(device.Get(),context,geometry,shaders,recipes,
                ReloadPouchGeometry::VertexCount,ReloadPouchGeometry::IndexCount,reloadPouch);
            if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\magazine",geometry))
                pouchResult=CachedHealing::LoadRigid(device.Get(),context,geometry,shaders,recipes,676,2184,reloadMagazine);
            if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\contents\\spring-indices.bin",geometry)
                &&BuildVisualChargerPath(L"manual-reload\\contents\\fresh-poses.bin",fresh))
                pouchResult=ReloadContentsReplay::Initialize(device.Get(),geometry,fresh);
        }
        VRPose::SetReloadPouchVisualReady(SUCCEEDED(pouchResult));
        LogInfo("Reload pouch visuals: asset initialization %08X\n",unsigned(pouchResult));
    }
#endif
    const unsigned armRevision=VRPose::LeftArmEquipmentRevision();
    if(throwableFrame!=frame||throwableArmRevision!=armRevision){
        throwableFrame=frame;
        throwableArmRevision=armRevision;
#if defined(METRO_MANUAL_RELOAD)
        float pouchMount[12],magazineScale=1;const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        pouchValid=reloadPouch&&reloadMagazine&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid
            &&G->vrStereoParamsValid&&VRPose::GetReloadPouchPose(pouchMount,&pouchFresh,&magazineScale)
            &&ComposeHeadCenteredMount(pouchMount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],identity,pouchParent);
        if(pouchValid){float magazine[12];ReloadPouchGeometry::Magazine(magazineScale,magazine);
            pouchValid=ComposeHeadCenteredMount(pouchMount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],magazine,pouchMagazineParent);}
#endif
        throwablePoseValid=throwable[4]&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetThrowableHolders(holders);
        for(unsigned i=0;i<4&&throwablePoseValid;++i){
            if(!holders[i].valid)continue;
            float mesh[12];BodyThrowableGeometry::MeshToMount(i,mesh);
            throwablePoseValid=ComposeHeadCenteredMount(holders[i].mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],mesh,throwableParent[i]);
            if(!i){BodyThrowableGeometry::MeshToMount(4,mesh);
                mesh[11]+=BodyThrowableGeometry::HolderBacking(0);
                throwablePoseValid=throwablePoseValid&&ComposeHeadCenteredMount(holders[0].mount,G->vrViewCorrection3x4,
                    G->vrEyeOffsetView[0],mesh,throwableParent[4]);}
        }
#if defined(METRO_PHYSICAL_THROWABLES)
        heldThrowablePrepared=false;
        heldThrowableValid=throwablePoseValid&&VRPose::GetThrowableHeldPose(heldThrowableParent,&heldThrowableItem,&heldThrowablePrepared)
            &&heldThrowableItem<ARRAYSIZE(holders);
        float storedMelee[12];bool holdingMelee=false;
        meleePoseValid=throwable[5]&&throwablePoseValid&&VRPose::GetMeleeKnifePoses(storedMelee,meleeParent,&holdingMelee);
        if(meleePoseValid&&!holdingMelee){float mesh[12];MeleeKnifeGeometry::MeshToMount(mesh);
            meleePoseValid=ComposeHeadCenteredMount(storedMelee,G->vrViewCorrection3x4,G->vrEyeOffsetView[0],mesh,meleeParent);}
#endif
    }
    const bool allowed=throwablePoseValid&&generation==current;
    if(!boundary)throwableGate.Draw(frame,current,phase,allowed);
    else{
        const unsigned nextPhase=unsigned(routes.Match(current,0,nextCount,next,nextDepth));
        const unsigned permission=throwableGate.Exit(frame,current,phase,nextPhase,allowed);
        if(permission){bool passed=true;
            if(phase==1){
                float nearMin=0,nearMax=1;const bool foreground=GetEquipmentDepthRange(frame,current,nearMin,nearMax);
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
                    if(!i&&holders[i].valid){memcpy(instance,throwableParent[4],12*sizeof(float));
                        passed=throwable[4]->ForReplay(0)->ReplayStereo(context,eyes);}
                    if(passed&&holders[i].item){memcpy(instance,throwableParent[i],12*sizeof(float));
                        if(i){grenadeCounts[i-1].Update(context,holders[i].count,holders[i].counter);
                            for(auto& eye:eyes)eye.liveTextures[0]=grenadeCounts[i-1].View();}
                        passed=throwable[i]->ForReplay(0)->ReplayStereo(context,eyes);}
                }
#if defined(METRO_PHYSICAL_THROWABLES)
                if(passed&&heldThrowableValid){
                    memcpy(instance,heldThrowableParent,12*sizeof(float));
                    // Reuse the same cached mesh and count texture. The ink is
                    // contextual to the holder, including while picking it up.
                    for(auto& eye:eyes)eye.liveTextures[0]=heldThrowableItem?grenadeCounts[heldThrowableItem-1].View():nullptr;
                    passed=throwable[heldThrowableItem]->ForReplay(0)->ReplayStereo(context,eyes);

                }
                if(passed&&meleePoseValid){
                    memcpy(instance,meleeParent,12*sizeof(float));
                    for(auto& eye:eyes)eye.liveTextures[0]=nullptr;
                    passed=throwable[5]->ForReplay(0)->ReplayStereo(context,eyes);
                }
#endif
#if defined(METRO_MANUAL_RELOAD)
                if(passed&&pouchValid){
                    for(auto& eye:eyes)eye.liveTextures[0]=nullptr;
                    memcpy(instance,pouchParent,12*sizeof(float));
                    passed=reloadPouch->ForReplay(0)->ReplayStereo(context,eyes);
                    if(passed&&pouchFresh){memcpy(instance,pouchMagazineParent,12*sizeof(float));
                        passed=reloadMagazine->ForReplay(0)->ReplayStereo(context,eyes);
                        ReloadMagazineAppearance::Snapshot appearance;
                        if(passed&&VRPose::GetReloadContentsSnapshot(false,&appearance))
                            passed=ReloadContentsReplay::Replay(context,appearance,eyes);}
                }
                if(passed&&reloadMagazine){
                    // Same world projection, stereo surfaces and depth result.
                    // Each cosmetic keeps the exact native contents snapshot
                    // of its unit. Stack storage avoids per-frame allocation.
                    for(auto& eye:eyes){eye.liveTextures[0]=nullptr;eye.viewport.MinDepth=0;eye.viewport.MaxDepth=1;}
                    float dropped[12];ReloadMagazineAppearance::Snapshot appearance;unsigned first=0,count=0;
                    if(VRPose::GetHeldReloadPose(dropped)&&VRPose::GetReloadContentsSnapshot(true,&appearance)){
                        memcpy(instance,dropped,12*sizeof(float));passed=reloadMagazine->ForReplay(0)->ReplayStereo(context,eyes)
                            &&ReloadContentsReplay::Replay(context,appearance,eyes);}
                    do {count=VRPose::GetDroppedReloadPoses(dropped,first,1,&appearance);
                        if(count&&passed){memcpy(instance,dropped,12*sizeof(float));
                            passed=reloadMagazine->ForReplay(0)->ReplayStereo(context,eyes)&&ReloadContentsReplay::Replay(context,appearance,eyes);}
                        first+=count;
                    }while(passed&&count==1);
                }
#endif
            }
            throwableGate.Complete(permission,passed);
        }
    }
}
