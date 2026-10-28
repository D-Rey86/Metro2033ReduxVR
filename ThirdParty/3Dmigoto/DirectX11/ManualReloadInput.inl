static void RevokeManualReloadInput(){
    if(!VRMenu::ManualReloadActive())return;
    AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
    const bool held=ManualReloadRenderRuntime::handling.State()==ManualReloadHandling::Mode::Carry;
    ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);if(held)return;
    ManualReloadRuntime::Abort(0x400);
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);
    ManualReloadRenderRuntime::handling.Reset();ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);
}
static bool UpdateManualReloadInput(bool grip,bool trigger,bool blocked){
    using namespace ManualReloadRuntime;
    static bool wasActive=false;
    if(!installed||!VRMenu::ManualReloadActive()){
        if(wasActive){Abort();AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::handling.Reset();ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadDropsRuntime::Disable();wasActive=false;}
        return false;
    }
    wasActive=true;
    const bool liveHeldPose=RefreshManualReloadHeldSample();
    NativeState native;ManualReload::Session session;std::uint64_t revision=0;ULONGLONG observed=0;bool valid=false,rendered=false;
    AcquireSRWLockShared(&lock);native=shared.native;session=shared.session;valid=shared.nativeValid;revision=shared.revision;observed=shared.observedAt;
    rendered=shared.renderReady&&shared.renderOwner==native.owner&&G->frame_no-shared.renderFrame<=1;
    ReleaseSRWLockShared(&lock);
    ManualReloadHandling::Handling handler;ManualReloadHandling::Sample sample;unsigned sampled=~0u;ManualReload::Owner visualOwner;
#if defined(METRO_TEST_HARNESS)
    ManualReloadRenderRuntime::Frame diagnosticFrame;
#endif
    AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
    handler=ManualReloadRenderRuntime::handling;sample=ManualReloadRenderRuntime::handlingSample;sampled=ManualReloadRenderRuntime::handlingFrame;
    visualOwner=ManualReloadRenderRuntime::profile.owner;
#if defined(METRO_TEST_HARNESS)
    diagnosticFrame=ManualReloadRenderRuntime::frame;
#endif
    ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
    EquipmentSnapshot equipment;const bool body=GetEquipmentSnapshot(equipment);
    ManualReloadHandling::Context context;context.owner=native.owner;context.now=GetTickCount64();context.grip=grip;context.trigger=trigger;context.sample=sample;
    AcquireSRWLockShared(&lock);if(shared.carriedOwner==handler.Identity())context.retainedUnit=shared.carriedUnit;ReleaseSRWLockShared(&lock);
    context.carryEnabled=handler.Identity().lifetime==CurrentManualReloadEngineLifetime()&&!IsNativeMainMenuCached();
    context.carrySuspended=(!liveHeldPose&&G->frame_no-sampled>1)||!body||!equipment.leftValid||VRMenu::IsOpen()||IsPauseMenuExpected()||IsInventoryMenuHeld()||IsJournalPresented();
    const auto phase=session.State();
    const bool chamberShot=native.allowed&&(phase==ManualReload::Phase::Held||phase==ManualReload::Phase::Empty)&&native.ammo.magazine==0
        &&(native.current==0||native.current==5||native.current==6);
    context.presentationReady=rendered&&G->frame_no-sampled<=1;
    context.enabled=ManualReloadDropsRuntime::Available()&&ManualReloadRenderRuntime::ContentsReady(native.owner)&&!blocked&&valid&&sample.valid&&visualOwner==native.owner&&context.now-observed<250
        &&(native.quiet||chamberShot)&&body&&equipment.leftValid&&equipment.rightValid&&equipment.body.epoch==native.owner.epoch
        &&equipment.recenter==native.owner.recenter&&native.owner.viewGeneration==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0))
        &&IsGameplayModeActive()&&!VRMenu::IsOpen()&&!IsNativeMainMenuCached()&&!IsInventoryMenuHeld()&&!IsJournalPresented()
        &&!ScriptedHandPerformanceActive()&&!VRMenu::GetSettings().gamepadMode&&!VRMenu::GetSettings().leftHandedMode
        &&FastOwner(reinterpret_cast<void*>(native.owner.weapon));
    const float scale=ManualReloadHandling::Scale(sample.seat);
    context.unitsPerMetre=GetTrackingWorldScale();
    context.contactRadius=std::isfinite(scale)&&scale>.001f?.028f*GetTrackingWorldScale()/scale:.028f;
    std::uint64_t rejected=0;
#if defined(METRO_TEST_HARNESS)
    if(!context.enabled&&phase!=ManualReload::Phase::Ready){
        const bool tests[]={blocked,valid,rendered,sample.valid,visualOwner==native.owner,context.now-observed<250,
            G->frame_no-sampled<=1,native.quiet||chamberShot,body,equipment.leftValid,equipment.rightValid,
            equipment.body.epoch==native.owner.epoch,equipment.recenter==native.owner.recenter,
            native.owner.viewGeneration==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0)),
            IsGameplayModeActive(),!VRMenu::IsOpen(),!IsNativeMainMenuCached(),!IsInventoryMenuHeld(),!IsJournalPresented(),
            !ScriptedHandPerformanceActive(),!VRMenu::GetSettings().gamepadMode,!VRMenu::GetSettings().leftHandedMode,
            FastOwner(reinterpret_cast<void*>(native.owner.weapon))};
        for(unsigned i=0;i<sizeof(tests)/sizeof(tests[0]);++i)if(i==0?tests[i]:!tests[i])rejected|=std::uint64_t(1)<<i;
    }
#endif
    const auto cue=handler.Update(context,session);
    bool committed=false;AcquireSRWLockExclusive(&lock);
    if(shared.revision==revision&&shared.nativeValid==valid&&shared.native.owner==native.owner
        &&shared.session.State()==phase&&shared.native.ammo.SamePool(native.ammo)
        &&shared.native.ammo.magazine==native.ammo.magazine&&shared.native.ammo.chamber==native.ammo.chamber&&shared.native.ammo.reserve==native.ammo.reserve){
        const auto previousSequence=shared.session.Pending().sequence;
#if defined(METRO_TEST_HARNESS)
        if(context.enabled&&!context.presentationReady&&phase!=ManualReload::Phase::Ready){
            auto* p=shared.lastPresentation;const auto total=p[15]+1;
            const auto age=G->frame_no-shared.renderFrame;const auto maximum=(std::max)(p[14],std::uint64_t(age));
            const std::uint64_t data[16]={total,G->frame_no,diagnosticFrame.frame,diagnosticFrame.paletteEyes,
                diagnosticFrame.rigidEyes,diagnosticFrame.parts,unsigned(phase),sampled,shared.renderFrame,
                context.now-observed,unsigned(handler.State()),diagnosticFrame.valid,rendered,context.presentationReady,maximum,total};
            memcpy(p,data,sizeof(data));
        }
#endif
        if(phase!=ManualReload::Phase::Ready&&!session.Busy())NoteAbortLocked(0x600,rejected);
        shared.session=session;shared.inputAllowed=context.enabled;shared.returningAttached=handler.ReturningAttached();
        if(cue==ManualReloadHandling::Cue::Grab&&handler.State()==ManualReloadHandling::Mode::Carry){shared.carriedUnit={};shared.carriedOwner={};}
        if(cue==ManualReloadHandling::Cue::Seat){shared.magazineOwner=native.owner;shared.magazineDetached=false;shared.magazineSeated=true;shared.seatedUnit=handler.Carried();}
        if(session.Pending().Valid()){shared.mailbox.Publish(session.Pending());if(previousSequence!=session.Pending().sequence)shared.queuedAt=context.now;}
        else shared.mailbox.Clear();
        if(phase!=ManualReload::Phase::Ready&&!session.Busy())shared.restoreVisual=true;
        ++shared.revision;committed=true;
    }
    ReleaseSRWLockExclusive(&lock);
    if(!committed)return handler.Consumes();
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);
    if(ManualReloadRenderRuntime::profile.owner==native.owner)ManualReloadRenderRuntime::handling=handler;
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);
    PublishFast(native);
    if(cue==ManualReloadHandling::Cue::Grab&&handler.State()==ManualReloadHandling::Mode::Carry)ManualReloadRenderRuntime::FreezeAppearance();
    if(cue==ManualReloadHandling::Cue::Drop)ManualReloadDropsRuntime::Queue(handler);
    if(cue!=ManualReloadHandling::Cue::None&&sVRSystem&&sChargerInputLeftIndex<vr::k_unMaxTrackedDeviceCount)
        sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,cue==ManualReloadHandling::Cue::Grab?700:1400);
    return handler.Consumes();
}
