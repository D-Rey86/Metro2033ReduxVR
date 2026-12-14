namespace ManualReloadLooseRuntime {
static float BigunWrap(float value){while(value>3.14159265359f)value-=6.28318530718f;while(value< -3.14159265359f)value+=6.28318530718f;return value;}
static float BigunHammerPolar(const float reference[12]){const auto* p=ManualReloadBigun::HammerPivot();return std::atan2(reference[11]-p[2],reference[7]-p[1]);}
static bool ConstrainBigun(float hand[12],float watch[12],const float* modelFromGrip){
    Native current;Interaction held;AcquireSRWLockShared(&lock);current=native;held=interaction;ReleaseSRWLockShared(&lock);
    if(!current.bigun||!held.barrel||held.owner!=current.owner||!VRMenu::ManualReloadActive()||!RefreshBigunFrame(current))return false;
    float parent[12];AcquireSRWLockShared(&lock);memcpy(parent,bigunFrame.target[held.hammer?1:17],48);ReleaseSRWLockShared(&lock);
    float reference[12],raw[12],inverseGrip[12],inverseHand[12],desired[12],delta[12],movedWatch[12];
    if(!MountInverse(modelFromGrip,inverseGrip)||!MountInverse(hand,inverseHand))return false;
    MountMultiply(parent,held.grab,reference);MountMultiply(hand,modelFromGrip,raw);
    float distance=0;for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)reference[r*4+c]=raw[r*4+c];const float d=reference[r*4+3]-raw[r*4+3];distance+=d*d;}
    const float units=GetTrackingWorldScale(),blend=1-ManualReloadHandling::Smooth((std::sqrt(distance)-.04f*units)/(.04f*units));
    if(!ManualReloadHandling::Blend(raw,reference,blend,reference))return false;
    MountMultiply(reference,inverseGrip,desired);MountMultiply(desired,inverseHand,delta);MountMultiply(delta,watch,movedWatch);
    memcpy(hand,desired,48);memcpy(watch,movedWatch,48);return true;
}
static bool UpdateBigunInput(bool grip,bool trigger,bool blocked,
    const EquipmentSnapshot& equipment,bool body,bool shoulderContact){
    static bool wasActive=false;
    if(!installed||!VRMenu::ManualReloadActive()){
        if(wasActive)Abort();wasActive=false;return false;
    }
    wasActive=true;Native current;Presentation shown;Interaction held;Session state;ManualReloadBigun::Mechanism mechanism;
    std::uint64_t revision=0;ULONGLONG tick=0;bool enabled=false,drawReady=false,contents=false;
    float parts[3][12]={};bool haveParts=false;
    AcquireSRWLockShared(&lock);current=native;shown=presentation;held=interaction;state=session;mechanism=bigunMechanism;revision=bigunRevision;tick=observed;
    enabled=valid&&current.bigun;drawReady=renderReady&&geometryReady&&renderOwner==current.owner&&G->frame_no-bigunReadyFrame<=1;
    contents=shellReady&&shellLifetime==current.owner.lifetime&&shellAsset==reinterpret_cast<std::uintptr_t>(current.resource);
    haveParts=bigunFrame.valid&&bigunFrame.owner==current.owner&&G->frame_no-bigunFrame.frame<=1;
    if(haveParts){memcpy(parts[0],bigunFrame.target[17],48);memcpy(parts[1],bigunFrame.target[1],48);memcpy(parts[2],bigunFrame.target[22],48);}
    ReleaseSRWLockShared(&lock);
    const bool active=enabled&&Owns(current);
    if(!active&&!state.Held()&&!held.barrel){AcquireSRWLockExclusive(&lock);automaticAllowed=false;interaction.wasGrip=grip;InterlockedExchange(&bigunActive,0);ReleaseSRWLockExclusive(&lock);return false;}
    const bool oldHeld=state.Held(),oldOpen=state.Open();const auto oldSequence=state.Pending().sequence;
    if(held.owner!=current.owner){held={};held.owner=current.owner;held.wasGrip=grip;}
    const bool tracked=body&&equipment.leftValid&&equipment.rightValid&&equipment.body.epoch==current.owner.epoch&&equipment.recenter==current.owner.recenter;
    const bool menus=VRMenu::IsOpen()||IsPauseMenuExpected()||IsNativeMainMenuCached()||IsInventoryMenuHeld()||IsJournalPresented();
    const bool safe=tracked&&!menus&&IsGameplayModeActive()&&!ScriptedHandPerformanceActive()&&!VRMenu::GetSettings().gamepadMode;
    const bool available=enabled&&safe&&!blocked&&GetTickCount64()-tick<=250&&current.allowed&&drawReady&&contents&&ManualReloadDropsRuntime::Available()&&active;
    const bool physical=available&&current.quiet&&shown.valid&&shown.owner==current.owner&&G->frame_no-shown.handFrame<=1&&haveParts;
    const auto now=GetTickCount64();if(safe)mechanism.Advance(now);
    PhysicalThrowables::HandFrame hand;const bool haveHand=GetPhysicalThrowableHand(false,&hand);
    ManualReloadHandling::Sample motionSample;motionSample.shell=true;motionSample.bigun=true;
    float world[12];if(state.Held()&&haveHand&&ShellWorld(hand,current,world)){
        held.worldValid=true;memcpy(held.worldShell,world,48);ManualReloadDropsRuntime::SampleMotion(hand,current.owner,ManualReloadBigun::Grip(),motionSample);
    }
    bool drop=false;unsigned cue=0;
    if(current.owner.lifetime!=CurrentManualReloadEngineLifetime()){state.Invalidate();held={};mechanism.Reset();}
    else if(!safe){held.barrel=false;}
    else if(state.Held()){
        if(!state.Pending().Valid()){
            if(!grip){drop=held.worldValid&&state.Drop();cue=drop?700:0;}
            else if(physical&&mechanism.CanLoad()){
                float shell[12];MountMultiply(shown.reference,ManualReloadBigun::Grip(),shell);
                const unsigned side=current.ammo.rounds;
                if(side<6&&ManualReloadBigun::SeatNear(parts[2],shell,side)&&state.Seat(side))cue=1400;
            }
        }
    }else if(held.barrel){
        if(!grip||!physical){
            if(held.hammer&&safe)mechanism.Release(now);
            held.barrel=false;
        }else{
            float inverse[12],relative[12];
            if(MountInverse(shown.receiver,inverse)){
                MountMultiply(inverse,shown.reference,relative);
                if(held.hammer)mechanism.Pull(held.startAngle-BigunWrap(BigunHammerPolar(relative)-held.polar));
                else{
                    float fraction=held.startAngle;
                    if(mechanism.emptyOpening)fraction+=(relative[11]-held.polar)/ManualReloadBigun::EmptyTravel;
                    else{float startInverse[12],movement[12];
                        if(MountInverse(held.startReference,startInverse)){
                            MountMultiply(relative,startInverse,movement);
                            fraction+=std::atan2(movement[4]-movement[1],movement[0]+movement[5])/ManualReloadBigun::OpeningAngle;
                        }
                    }
                    mechanism.MoveOpening(mechanism.emptyOpening?fraction:ManualReloadHandling::AssistTurn(held.startAngle,fraction));
                    if(mechanism.opening>=.98f&&!state.Open()){state.SetOpen(true);cue=1400;}
                    if(mechanism.opening<=.001f&&state.Open()){state.SetOpen(false);cue=1400;}
                }
            }
        }
    }else if(grip&&!held.wasGrip&&!trigger&&physical){
        float inverse[12],relative[12];if(MountInverse(shown.receiver,inverse)){
            MountMultiply(inverse,shown.reference,relative);
            const float scale=ManualReloadHandling::Scale(shown.receiver),units=GetTrackingWorldScale();
            const float radius=ManualReloadHandling::PartGrabMetres*units/scale;
            const bool hammer=mechanism.CanCock()&&ManualReloadBigun::NearPart(parts[1],shown.reference,ManualReloadBigun::HammerBounds(),radius);
            const bool loop=!hammer&&(mechanism.opening>0||!mechanism.needsCock)&&!mechanism.returning
                &&ManualReloadBigun::NearPart(parts[0],shown.reference,ManualReloadBigun::LoopBounds(),radius);
            bool supply=shoulderContact;
            if(ManualReloadShoulder::UseWaistPouch){
                const float distance=PouchContactDistance(shown,ManualReloadBigun::Grip());
                supply=shown.pouch.Contains(shown.reference,.025f*units)||distance<=.01f*scale*scale
                    ||(!hammer&&!loop&&mechanism.CanLoad()&&current.ammo.reserve
                        &&distance<=.14f*.14f*units*units&&ReloadPouchAssistClear());
            }
            if(supply&&mechanism.CanLoad()&&state.PickUp()){held.worldValid=false;cue=700;}
            else if(hammer||loop){
                const bool permitted=hammer||mechanism.opening>0||mechanism.BeginOpening(current.ammo.rounds);
                float inversePart[12];if(permitted&&MountInverse(parts[hammer?1:0],inversePart)){
                    held.barrel=true;held.hammer=hammer;held.startAngle=hammer?mechanism.hammer*ManualReloadBigun::HammerAngle:mechanism.opening;
                    held.polar=hammer?BigunHammerPolar(relative):relative[11];memcpy(held.startReference,relative,48);
                    MountMultiply(inversePart,shown.reference,held.grab);cue=700;
                }
            }
        }
    }
    if(held.bigunBlocked&&!mechanism.BlocksFire()&&mechanism.indexed)cue=1400;
    held.bigunBlocked=mechanism.BlocksFire();held.wasGrip=grip;
    bool committed=false;AcquireSRWLockExclusive(&lock);
    if(native.owner==current.owner&&native.ammo==current.ammo&&session.Held()==oldHeld&&session.Open()==oldOpen
        &&session.Pending().sequence==oldSequence&&bigunRevision==revision){
        session=state;interaction=held;bigunMechanism=mechanism;angle=mechanism.opening;automaticAllowed=available;++bigunRevision;
        if(!oldHeld&&state.Held())heldAppearance=shellAppearance;committed=true;
    }
    ReleaseSRWLockExclusive(&lock);
    if(committed&&drop){ReloadMagazineAppearance::Snapshot dropped;AcquireSRWLockShared(&lock);if(heldAppearance.lifetime==current.owner.lifetime)dropped=heldAppearance;ReleaseSRWLockShared(&lock);
        ManualReloadDropsRuntime::QueueShell(held.worldShell,motionSample.releaseVelocity,motionSample.releaseAngular,dropped);
    }
    if(committed&&cue&&sVRSystem&&sChargerInputLeftIndex<vr::k_unMaxTrackedDeviceCount)sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,cue);
    return committed&&(held.barrel||state.Held());
}
}
