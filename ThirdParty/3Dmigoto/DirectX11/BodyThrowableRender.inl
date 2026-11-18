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
    static std::unique_ptr<CachedHealing> reloadPouch;
    static bool attemptedCanvas=false;
#if defined(METRO_MANUAL_RELOAD)
    static std::unique_ptr<CachedHealing> reloadMagazine,reloadExtendedMagazine;
    static bool pouchValid=false,pouchFresh=false,pouchStrip=false,pouchBullpup=false,pouchBeltBox=false,pouchVSV=false,pouchTikhar=false,pouchHelsing=false,pouchHellbreath=false,pouchFlame=false,pouchExtended=false,pouchShell=false,pouchBullet=false,pouchShambler=false,pouchBigun=false,attemptedPouch=false;
    static float pouchMountParent[12],pouchUnitLocal[12],pouchUnitLow[3],pouchUnitHigh[3];
    static unsigned pouchReserve=0,pouchCapacity=0;
    static float pouchInstances[ReloadPouchReserve::MaxCarrierSlots][16];
    static float sleeveInstances[ReloadPouchReserve::MaxCarrierSlots+1][16];
    static ReloadPouchReserve::Carrier pouchCarrier;
    static float pouchModelScale=1;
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
    bool wantsCanvas=false;
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS)
    wantsCanvas=VRMenu::ImmersivePickupsActive();
#endif
#if defined(METRO_MANUAL_RELOAD)
    wantsCanvas=wantsCanvas||VRMenu::ManualReloadActive();
#endif
    if(ready&&device&&wantsCanvas&&!attemptedCanvas){
        attemptedCanvas=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH];
        if(BuildVisualChargerPath(L"manual-reload\\pouch",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)){
            CachedHealing::LoadRigid(device.Get(),context,geometry,shaders,recipes,
                ReloadPouchGeometry::VertexCount,ReloadPouchGeometry::IndexCount,reloadPouch,false,
                ReloadPouchReserve::MaxCarrierSlots+1);
        }
    }
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
    if(ready&&device&&grabRenderer&&VRMenu::ImmersivePickupsActive())grabRenderer->InitWorldAmmo(device.Get());
#endif
#if defined(METRO_MANUAL_RELOAD)
    if(ready&&device&&VRMenu::ManualReloadActive()&&!attemptedPouch){
        attemptedPouch=true;
        wchar_t geometry[MAX_PATH],shaders[MAX_PATH],recipes[MAX_PATH],fresh[MAX_PATH],receiver[MAX_PATH];
        HRESULT pouchResult=E_INVALIDARG;
        if(reloadPouch&&BuildVisualChargerPath(L"manual-reload\\magazine",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes)){
            pouchResult=CachedHealing::LoadRigid(device.Get(),context,geometry,shaders,recipes,676,2184,
                reloadMagazine,false,ReloadPouchReserve::MaxCarrierSlots);
            if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\contents\\spring-indices.bin",geometry)
                &&BuildVisualChargerPath(L"manual-reload\\contents\\fresh-poses.bin",fresh))
                pouchResult=ReloadContentsReplay::Initialize(device.Get(),geometry,fresh);
            if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\bastard\\strip-indices.bin",geometry)
                &&BuildVisualChargerPath(L"manual-reload\\bastard\\strip-poses.bin",fresh)){
                ReloadContentsReplay::InitializeStrip(device.Get(),geometry,fresh);
            }
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\kalash2012\\magazine-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\kalash2012\\magazine-poses.bin",fresh)){
            ReloadContentsReplay::InitializeBullpup(device.Get(),geometry,fresh);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\abzats\\belt-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\abzats\\belt-poses.bin",fresh)){
            ReloadContentsReplay::InitializeBeltBox(device.Get(),geometry,fresh);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\vsv\\magazine-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\vsv\\magazine-poses.bin",fresh)){
            ReloadContentsReplay::InitializeVSV(device.Get(),geometry,fresh);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\helsing\\magazine-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\helsing\\magazine-poses.bin",fresh)
            &&BuildVisualChargerPath(L"manual-reload\\helsing\\receiver-indices.bin",receiver)){
            ReloadContentsReplay::InitializeHelsing(device.Get(),geometry,fresh,receiver);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\flame\\magazine-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\flame\\magazine-pose.bin",fresh)
            &&BuildVisualChargerPath(L"manual-reload\\flame\\receiver-indices.bin",receiver)){
            ReloadContentsReplay::InitializeFlame(device.Get(),geometry,fresh,receiver);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\hellbreath\\magazine-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\hellbreath\\magazine-poses.bin",fresh)){
            ReloadContentsReplay::InitializeHellbreath(device.Get(),geometry,fresh);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\tikhar\\magazine-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\tikhar\\magazine-poses.bin",fresh)){
            ReloadContentsReplay::InitializeTikhar(device.Get(),geometry,fresh);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\shambler\\shell-indices.bin",geometry)
            &&BuildVisualChargerPath(L"manual-reload\\shambler\\tip-indices.bin",fresh)){
            ReloadContentsReplay::InitializeShambler(device.Get(),geometry,fresh);
        }
        if(SUCCEEDED(pouchResult)&&BuildVisualChargerPath(L"manual-reload\\aksu\\spring-indices.bin",geometry))
            ReloadContentsReplay::InitializeAKSU(device.Get(),geometry);
        // This optional attachment cannot disable existing weapon visuals if
        // its private assets are unavailable. Both immutable resources load once.
        HRESULT extendedResult=E_INVALIDARG;
        if(BuildVisualChargerPath(L"manual-reload\\kalash-extended",geometry)
            &&BuildVisualChargerPath(L"cached-native-charger\\shaders",shaders)
            &&BuildVisualChargerPath(L"cached-native-charger\\pipeline",recipes))
            extendedResult=CachedHealing::LoadRigid(device.Get(),context,geometry,shaders,recipes,
                ManualReloadExtendedKalash::VertexCount,ManualReloadExtendedKalash::IndexCount,
                reloadExtendedMagazine,false,ReloadPouchReserve::MaxCarrierSlots);
        if(SUCCEEDED(extendedResult)&&BuildVisualChargerPath(L"manual-reload\\kalash-extended\\fresh-poses.bin",fresh))
            extendedResult=ReloadContentsReplay::LoadExtendedPoses(fresh);
        VRPose::SetReloadExtendedVisualReady(SUCCEEDED(extendedResult));
        VRPose::SetReloadPouchVisualReady(SUCCEEDED(pouchResult));
    }
#endif
    const unsigned armRevision=VRPose::LeftArmEquipmentRevision();
    if(throwableFrame!=frame||throwableArmRevision!=armRevision){
        throwableFrame=frame;
        throwableArmRevision=armRevision;
#if defined(METRO_MANUAL_RELOAD)
        float pouchMount[12],magazineScale=1;const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        pouchReserve=0;pouchCapacity=1;
        pouchShell=ManualReloadShoulder::UseWaistPouch&&VRPose::GetLoosePouchPose(pouchMount,&pouchFresh,&magazineScale,pouchReserve,
            &pouchBullet,&pouchShambler,&pouchBigun,nullptr);
        if(pouchShell){
            pouchStrip=pouchBullpup=pouchBeltBox=pouchVSV=pouchTikhar=pouchHelsing=false;
            pouchHellbreath=pouchFlame=pouchExtended=false;
        }else pouchBullet=pouchShambler=pouchBigun=false;
        pouchValid=ManualReloadShoulder::UseWaistPouch&&reloadPouch&&reloadMagazine&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid
            &&G->vrStereoParamsValid&&(pouchShell||VRPose::GetReloadPouchPose(pouchMount,&pouchFresh,&magazineScale,
                pouchReserve,pouchCapacity,&pouchStrip,&pouchBullpup,&pouchBeltBox,&pouchVSV,&pouchTikhar,&pouchHelsing,
                &pouchHellbreath,&pouchFlame,&pouchExtended))
            &&(!pouchExtended||reloadExtendedMagazine)
            &&ComposeHeadCenteredMount(pouchMount,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],identity,pouchMountParent);
        if(pouchValid){
            pouchModelScale=magazineScale;
            float bounds[12];
            if(pouchShell){
                // A quad reload may pick up a bundle, but each reserve
                // cartridge has its own loop. The belt shows brass first.
                ReloadPouchGeometry::CarrierRound(magazineScale,pouchBullet,pouchShambler,pouchBigun,pouchUnitLocal);
                ReloadPouchGeometry::RoundBounds(pouchBullet,pouchShambler,pouchBigun,bounds);
            }else{
                ReloadMagazineDrop::BoundsFor(pouchStrip,bounds,false,false,pouchBullpup,pouchBeltBox,pouchVSV,
                    false,pouchTikhar,pouchHelsing,pouchHellbreath,false,pouchFlame,pouchExtended);
                ReloadPouchGeometry::CarrierMagazine(magazineScale,pouchUnitLocal,pouchStrip,pouchBullpup,
                    pouchBeltBox,pouchVSV,pouchTikhar,pouchHelsing,pouchHellbreath,pouchFlame,pouchExtended);
            }
            ReloadPouchGeometry::TransformedBounds(pouchUnitLocal,bounds,pouchUnitLow,pouchUnitHigh);
            pouchCarrier=ReloadPouchGeometry::CarrierFor(pouchUnitLow,pouchUnitHigh,magazineScale,pouchShell);
            pouchValid=pouchCarrier.Slots()!=0;
        }
#endif
        throwablePoseValid=throwable[4]&&ready&&sceneUpdate.replay&&known&&G->vrCachedViewValid&&G->vrStereoParamsValid
            &&VRPose::GetThrowableHolders(holders);
        for(unsigned i=0;i<4&&throwablePoseValid;++i){
            if(!holders[i].valid)continue;
            float mesh[12];BodyThrowableGeometry::MeshToMount(i,mesh);
            throwablePoseValid=ComposeHeadCenteredMount(holders[i].mount,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],mesh,throwableParent[i]);
            if(!i){BodyThrowableGeometry::MeshToMount(4,mesh);
                mesh[11]+=BodyThrowableGeometry::HolderBacking(0);
                throwablePoseValid=throwablePoseValid&&ComposeHeadCenteredMount(holders[0].mount,G->vrViewCorrection3x4,
                    G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],mesh,throwableParent[4]);}
        }
#if defined(METRO_PHYSICAL_THROWABLES)
        heldThrowablePrepared=false;
        heldThrowableValid=throwablePoseValid&&VRPose::GetThrowableHeldPose(heldThrowableParent,&heldThrowableItem,&heldThrowablePrepared)
            &&heldThrowableItem<ARRAYSIZE(holders);
        float storedMelee[12];bool holdingMelee=false;
        meleePoseValid=throwable[5]&&throwablePoseValid&&VRPose::GetMeleeKnifePoses(storedMelee,meleeParent,&holdingMelee);
        if(meleePoseValid&&!holdingMelee){float mesh[12];MeleeKnifeGeometry::MeshToMount(mesh);
            meleePoseValid=ComposeHeadCenteredMount(storedMelee,G->vrViewCorrection3x4,G->vrEyeOffsetView[VRPose::PrimaryRenderEye()],mesh,meleeParent);}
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
                for(unsigned e=0;e<EquipmentEyeCount()&&passed;++e){auto& eye=eyes[e];eye.frame=frame;eye.generation=current;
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
                        passed=throwable[4]->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount());}
                    if(passed&&holders[i].item){memcpy(instance,throwableParent[i],12*sizeof(float));
                        if(i){grenadeCounts[i-1].Update(context,holders[i].count,holders[i].counter);
                            for(auto& eye:eyes)eye.liveTextures[0]=grenadeCounts[i-1].View();}
                        passed=throwable[i]->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount());}
                }
#if defined(METRO_PHYSICAL_THROWABLES)
                if(passed&&heldThrowableValid){
                    memcpy(instance,heldThrowableParent,12*sizeof(float));
                    // Reuse the same cached mesh and count texture. The ink is
                    // contextual to the holder, including while picking it up.
                    for(auto& eye:eyes)eye.liveTextures[0]=heldThrowableItem?grenadeCounts[heldThrowableItem-1].View():nullptr;
                    passed=throwable[heldThrowableItem]->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,
                        VRMenu::LeftHandedActive()&&ReversesWinding(heldThrowableParent));

                }
                if(passed&&meleePoseValid){
                    memcpy(instance,meleeParent,12*sizeof(float));
                    for(auto& eye:eyes)eye.liveTextures[0]=nullptr;
                    passed=throwable[5]->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,
                        VRMenu::LeftHandedActive()&&ReversesWinding(meleeParent));
                }
#endif
#if defined(METRO_MANUAL_RELOAD)
                if(passed&&pouchValid){
                    for(auto& eye:eyes)eye.liveTextures[0]=nullptr;
                    const auto supply=ReloadPouchReserve::Split(pouchReserve,pouchCapacity);
                    const unsigned slots=pouchCarrier.Slots();
                    const unsigned visible=(std::min)(supply.full+unsigned(supply.partial!=0),slots);
                    const unsigned full=(std::min)(supply.full,visible);
                    const float width=pouchUnitHigh[0]-pouchUnitLow[0];
                    const float height=pouchUnitHigh[1]-pouchUnitLow[1];
                    const float depth=pouchUnitHigh[2]-pouchUnitLow[2];
                    const float clearance=.003f*pouchModelScale;
                    const float lip=ReloadPouchGeometry::Mouth*pouchModelScale;
                    const float exposed=ReloadPouchGeometry::Exposed(height,pouchShell);
                    const float floor=lip+exposed-height-clearance;
                    for(unsigned i=0;i<slots;++i){
                        float x,y,z,local[12];
                        pouchCarrier.Slot(i,x,y,z);
                        ReloadPouchGeometry::Sleeve(width+2*clearance,depth+2*clearance,
                            lip+y,floor+y,x,z,local);
                        MountMultiply(pouchMountParent,local,sleeveInstances[i]);
                        sleeveInstances[i][15]=1;
                        if(i>=visible)continue;
                        memcpy(local,pouchUnitLocal,sizeof(local));
                        ReloadPouchGeometry::CentreAtSlot(x,y,z,lip,pouchUnitLow,pouchUnitHigh,pouchShell,local);
                        MountMultiply(pouchMountParent,local,pouchInstances[i]);
                        pouchInstances[i][15]=1;
                    }
                    unsigned canvasParts=slots;
                    if(!pouchShell&&slots>1){
                        // A continuous outer pocket covers the separate
                        // sleeves below the exposed dividers.
                        float outer[12];
                        ReloadPouchGeometry::Sleeve(pouchCarrier.spacing*slots+2*clearance,
                            depth+4*clearance,lip-clearance,floor-2*clearance,0,0,outer);
                        MountMultiply(pouchMountParent,outer,sleeveInstances[canvasParts]);
                        sleeveInstances[canvasParts++][15]=1;
                    }
                    EyeBindings carrierEyes[2]={eyes[0],eyes[1]};
                    for(auto& eye:carrierEyes){eye.instance=sleeveInstances[0];eye.instanceCount=canvasParts;}
                    passed=reloadPouch->ForReplay(0)->ReplayEyes(context,carrierEyes,EquipmentEyeCount());
                    if(passed&&pouchFresh&&visible){
                        EyeBindings supplyEyes[2]={eyes[0],eyes[1]};
                        const bool rigidHousing=!pouchShell&&!pouchStrip&&!pouchBullpup&&!pouchBeltBox&&!pouchVSV
                            &&!pouchTikhar&&!pouchHelsing&&!pouchHellbreath&&!pouchFlame;
                        for(auto& eye:supplyEyes){eye.instance=pouchInstances[0];eye.instanceCount=visible;}
                        if(passed&&visible&&rigidHousing)
                            passed=(pouchExtended?reloadExtendedMagazine:reloadMagazine)->ForReplay(0)
                                ->ReplayEyes(context,supplyEyes,EquipmentEyeCount());
                        ReloadMagazineAppearance::Snapshot appearance;
                        if(passed&&full&&VRPose::GetReloadContentsSnapshot(false,&appearance,pouchCapacity)){
                            for(auto& eye:supplyEyes)eye.instanceCount=full;
                            passed=ReloadContentsReplay::Replay(context,appearance,supplyEyes,EquipmentEyeCount());
                        }
                        if(passed&&visible>full&&VRPose::GetReloadContentsSnapshot(false,&appearance,supply.partial)){
                            for(auto& eye:supplyEyes){eye.instance=pouchInstances[full];eye.instanceCount=1;}
                            passed=ReloadContentsReplay::Replay(context,appearance,supplyEyes,EquipmentEyeCount());
                        }
                    }
                }
                if(passed&&reloadMagazine){
                    // Same world projection, stereo surfaces and depth result.
                    // Each cosmetic keeps the exact native contents snapshot
                    // of its unit. Stack storage avoids per-frame allocation.
                    for(auto& eye:eyes){eye.liveTextures[0]=nullptr;eye.viewport.MinDepth=0;eye.viewport.MaxDepth=1;}
                    float dropped[12],worldToSubmitted[12];ReloadMagazineAppearance::Snapshot appearance;unsigned first=0,count=0;
                    const auto replayMagazine=[&](){
                        memcpy(instance,dropped,sizeof(dropped));
                        const bool reflected=VRMenu::LeftHandedActive()&&ReversesWinding(instance);
                        const auto& housing=appearance.extended?reloadExtendedMagazine:reloadMagazine;
                        return (appearance.strip||appearance.bullpup||appearance.beltBox||appearance.vsv
                            ||appearance.tikhar||appearance.helsing||appearance.hellbreath||appearance.flame||appearance.shell
                            ||(housing&&housing->ForReplay(0)->ReplayEyes(context,eyes,EquipmentEyeCount(),0,0,nullptr,reflected)))
                            &&ReloadContentsReplay::Replay(context,appearance,eyes,EquipmentEyeCount(),reflected);
                    };
                    passed=camera.WorldToSubmitted(worldToSubmitted);
                    if(passed&&VRPose::GetHeldReloadPose(worldToSubmitted,dropped)&&VRPose::GetReloadContentsSnapshot(true,&appearance))
                        passed=replayMagazine();
                    do {count=passed?VRPose::GetDroppedReloadPoses(worldToSubmitted,dropped,first,1,&appearance):0;
                        if(count&&passed)passed=replayMagazine();
                        first+=count;
                    }while(passed&&count==1);
                }
#endif
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_CONTROLLER_GRIP_HANDS)
#if defined(METRO_WEAPON_HOLSTER)
                VRPose::WorldAmmoVisual ammo;
                if(passed&&grabRenderer&&VRPose::GetWorldAmmoVisual(ammo)){
                    float worldToSubmitted[12],submitted[12];
                    if(camera.WorldToSubmitted(worldToSubmitted)){
                        MountMultiply(worldToSubmitted,ammo.pose,submitted);
                        grabRenderer->DrawWorldAmmo(context,eyes,EquipmentEyeCount(),submitted,ammo);
                    }
                }
#endif
                if(passed&&reloadPouch&&VRMenu::ImmersivePickupsActive()){
                    float world[2][12],worldToSubmitted[12],mesh[12];
                    const unsigned count=VRPose::GetCorpseLootPouches(world);
                    if(count&&camera.WorldToSubmitted(worldToSubmitted)){
                        using namespace CorpseLootPouch;
                        ReloadPouchGeometry::Sleeve(Width,Depth,Height*.5f,-Height*.5f,0,0,mesh);
                        float lootInstances[2][16]={};
                        for(unsigned i=0;i<count;++i){
                            float object[12];
                            MountMultiply(world[i],mesh,object);
                            MountMultiply(worldToSubmitted,object,lootInstances[i]);
                            lootInstances[i][15]=1;
                        }
                        EyeBindings lootEyes[2]={eyes[0],eyes[1]};
                        for(auto& eye:lootEyes){
                            eye.instance=lootInstances[0];eye.instanceCount=count;eye.liveTextures[0]=nullptr;
                            eye.viewport.MinDepth=0;eye.viewport.MaxDepth=1;
                        }
                        reloadPouch->ForReplay(0)->ReplayEyes(context,lootEyes,EquipmentEyeCount());
                    }
                }
#endif
            }
            throwableGate.Complete(permission,passed);
        }
    }
}
