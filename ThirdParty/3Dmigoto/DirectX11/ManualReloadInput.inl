static void RevokeManualReloadInput(){
    if(!VRMenu::ManualReloadActive())return;
    AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
    const bool held=ManualReloadRenderRuntime::handling.State()==ManualReloadHandling::Mode::Carry;
    ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);if(held)return;
    ManualReloadRuntime::Abort(0x400);
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);
    ManualReloadRenderRuntime::handling.Reset();ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);
}
static bool UpdateManualReloadInteraction(bool grip,bool trigger,bool blocked,bool releaseButton,bool releaseBlocked,
    bool ammoSelect,bool& ammoSelectConsumed,DupletGraspContact& dupletGrasp,bool& shoulderContact,const void* faceDrop){
    static bool selectUntilRelease=false;
    if(!ammoSelect)selectUntilRelease=false;
    ammoSelectConsumed=selectUntilRelease;
    EquipmentSnapshot equipment;
    const bool body=VRMenu::ManualReloadActive()&&GetEquipmentSnapshot(equipment);
    shoulderContact=!ManualReloadShoulder::UseWaistPouch&&body&&equipment.leftValid
        &&!WeaponSupportGripHeld()&&ManualReloadShoulder::Contains(equipment.body,
            {equipment.left[3],equipment.left[7],equipment.left[11]},VRMenu::LeftHandedActive());
    if(ManualReloadLooseRuntime::UpdateInput(grip,trigger,blocked,releaseButton,releaseBlocked,
        dupletGrasp,equipment,body,shoulderContact,faceDrop))return true;
    using namespace ManualReloadRuntime;
    static bool wasActive=false;
    if(!installed||!VRMenu::ManualReloadActive()){
        if(wasActive){Abort();AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::handling.Reset();ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadDropsRuntime::Disable();wasActive=false;}
        return false;
    }
    wasActive=true;
    const bool liveHeldPose=RefreshManualReloadHeldSample();
    NativeState native;ManualReload::Session session;std::uint64_t revision=0;ULONGLONG observed=0;bool valid=false,rendered=false,wasMilitary=false;
    AcquireSRWLockShared(&lock);native=shared.native;session=shared.session;valid=shared.nativeValid;revision=shared.revision;observed=shared.observedAt;
    rendered=shared.renderReady&&shared.renderOwner==native.owner&&G->frame_no-shared.renderFrame<=1;
    wasMilitary=shared.pouchOwner==native.owner&&shared.pouchMilitary;
    ReleaseSRWLockShared(&lock);
    ManualReloadHandling::Handling handler;ManualReloadHandling::Sample sample;unsigned sampled=~0u;ManualReload::Owner visualOwner,sampleOwner;
    AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
    handler=ManualReloadRenderRuntime::handling;sample=ManualReloadRenderRuntime::handlingSample;sampled=ManualReloadRenderRuntime::handlingFrame;
    sampleOwner=ManualReloadRenderRuntime::handlingSampleOwner;
    visualOwner=ManualReloadRenderRuntime::profile.owner;
    ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
    ManualReloadHandling::Context context;context.owner=native.owner;context.now=GetTickCount64();context.grip=grip;context.trigger=trigger;context.sample=sample;
    context.releaseButton=ManualReload::ManualButton(releaseButton,faceDrop,native.owner.weapon);
    AcquireSRWLockShared(&lock);if(shared.carriedOwner==handler.Identity())context.retainedUnit=shared.carriedUnit;ReleaseSRWLockShared(&lock);
    context.carryEnabled=handler.Identity().lifetime==CurrentManualReloadEngineLifetime()&&!IsNativeMainMenuCached();
    context.carrySuspended=(!liveHeldPose&&G->frame_no-sampled>1)||!body||!equipment.leftValid||VRMenu::IsOpen()||IsPauseMenuExpected()||IsInventoryMenuHeld()||IsJournalPresented();
    const auto phase=session.State();
    const bool chamberShot=native.allowed&&(phase==ManualReload::Phase::Held||phase==ManualReload::Phase::Empty)&&native.ammo.magazine==0
        &&(native.current==0||native.current==5||native.current==6);
    context.presentationReady=rendered&&sampleOwner==native.owner&&G->frame_no-sampled<=1;
    const bool available=ManualReloadDropsRuntime::Available()&&valid&&context.now-observed<250
        &&body&&equipment.leftValid&&equipment.rightValid&&equipment.body.epoch==native.owner.epoch
        &&equipment.recenter==native.owner.recenter&&native.owner.viewGeneration==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0))
        &&IsGameplayModeActive()&&!VRMenu::IsOpen()&&!IsNativeMainMenuCached()&&!IsInventoryMenuHeld()&&!IsJournalPresented()
        &&!ScriptedHandPerformanceActive()&&!VRMenu::GetSettings().gamepadMode
        &&FastOwner(reinterpret_cast<void*>(native.owner.weapon));
    context.nativeInterrupted=valid&&!native.quiet&&!chamberShot;
    const bool qualified=available&&sample.valid&&visualOwner==native.owner
        &&ManualReloadRenderRuntime::ContentsReady(native.owner)&&(native.quiet||chamberShot);
    context.enabled=qualified&&!blocked;
#if defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
    if(context.enabled&&context.presentationReady&&sample.strip&&phase==ManualReload::Phase::Ready
        &&handler.Pressed(grip)&&!trigger)
        context.palmOnSupport=NativeSupportGripRuntime::PalmOnSupport(equipment,
            reinterpret_cast<const void*>(native.owner.weapon));
#endif
    context.releaseEnabled=qualified&&!releaseBlocked;
    const float scale=ManualReloadHandling::Scale(sample.seat);
    context.unitsPerMetre=GetTrackingWorldScale();
    context.pouchAssistClear=ReloadPouchAssistClear;
    context.contactRadius=std::isfinite(scale)&&scale>.001f?.028f*GetTrackingWorldScale()/scale:.028f;
    if(!ManualReloadShoulder::UseWaistPouch){
        context.pouchContactKnown=true;
        context.pouchContact=shoulderContact;
        // Fresh units use the seated unit's scale and the authored hand grip.
        context.sample.supplyValid=shoulderContact;
        if(shoulderContact)memcpy(context.sample.supply,sample.seat,sizeof(sample.seat));
    }
    if(ammoSelect&&native.ammo.selectable&&context.enabled&&context.presentationReady&&phase==Phase::Empty){
        if(!context.pouchContactKnown)context.pouchContact=ManualReloadHandling::PouchContact(context);
        context.pouchContactKnown=true;
        context.ammoSelect=context.pouchContact;
        selectUntilRelease|=context.ammoSelect;
        ammoSelectConsumed=selectUntilRelease;
    }
    const bool militaryPreview=context.ammoSelect;
    const bool militaryAvailable=militaryPreview&&native.ammo.StockFor(3).reserve;
    const auto cue=handler.Update(context,session);
    bool committed=false;AcquireSRWLockExclusive(&lock);
    if(shared.revision==revision&&shared.nativeValid==valid&&shared.native.owner==native.owner
        &&shared.session.State()==phase&&shared.native.ammo.SamePool(native.ammo)
        &&shared.native.ammo.magazine==native.ammo.magazine&&shared.native.ammo.chamber==native.ammo.chamber&&shared.native.ammo.reserve==native.ammo.reserve){
        const auto previousSequence=shared.session.Pending().sequence;
        shared.session=session;shared.mechanismBlocks=handler.MechanismOpen();shared.inputAllowed=context.enabled;shared.returningAttached=handler.ReturningAttached();
        shared.pouchOwner=native.owner;shared.pouchMilitary=militaryPreview;
        if((cue==ManualReloadHandling::Cue::Grab||cue==ManualReloadHandling::Cue::Removed)&&handler.State()==ManualReloadHandling::Mode::Carry){shared.carriedUnit={};shared.carriedOwner={};}
        if(cue==ManualReloadHandling::Cue::Seat)
            shared.magazines[native.kind]={native.owner,handler.Carried(),MagazineState::Position::Seated};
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
    if((cue==ManualReloadHandling::Cue::Grab||cue==ManualReloadHandling::Cue::Removed)&&handler.State()==ManualReloadHandling::Mode::Carry)ManualReloadRenderRuntime::FreezeAppearance();
    if(cue==ManualReloadHandling::Cue::Drop)ManualReloadDropsRuntime::Queue(handler);
    if(sVRSystem&&sChargerInputLeftIndex<vr::k_unMaxTrackedDeviceCount){
        if(cue!=ManualReloadHandling::Cue::None)
            sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,cue==ManualReloadHandling::Cue::Grab?700:1400);
        else if(militaryAvailable&&!wasMilitary)
            sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,350);
    }
    return handler.Consumes();
}

static bool UpdateManualReloadInput(bool grip,bool trigger,bool blocked,bool releaseButton,bool releaseBlocked,
    bool ammoSelect,bool& ammoSelectConsumed,DupletGraspContact& dupletGrasp,bool& shoulderContact,const void* faceDrop){
    const bool consumed=UpdateManualReloadInteraction(grip,trigger,blocked,releaseButton,releaseBlocked,
        ammoSelect,ammoSelectConsumed,dupletGrasp,shoulderContact,faceDrop);
    ManualReloadHelpRuntime::Update();
    return consumed;
}
