static bool sEquipmentCalibrationOwnsInput=false;
static void UpdateEquipmentCalibration(bool grip,float width,float height,float depth){
    static EquipmentLayout::Layout saved=LoadEquipmentLayout();
    static EquipmentLayout::Drag drag;
    static EquipmentGrab::Settings grabSaved=LoadEquipmentGrabSettings(),grabPreview=grabSaved;
    static EquipmentGrab::Repeat repeat[3];
    static bool previousGrip=false;
    static unsigned long long grabEpoch=0;
    const bool pressed=grip&&!previousGrip;previousGrip=grip;
    static unsigned recenter=~0u,device=~0u;
    static bool releaseGuard=false;
    static bool initialized=false;
    if(!initialized){
        AcquireSRWLockExclusive(&sEquipmentLayoutLock);sEquipmentLayout=saved;ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
        AcquireSRWLockExclusive(&sEquipmentGrabLock);sEquipmentGrabSettings=grabSaved;ReleaseSRWLockExclusive(&sEquipmentGrabLock);
        initialized=true;
    }
    const LONG command=InterlockedExchange(&sEquipmentCalibrationCommand,0);
    bool active=IsEquipmentCalibrationActive();
    if(!active&&!command&&!releaseGuard){sEquipmentCalibrationOwnsInput=false;return;}
    EquipmentSnapshot snapshot{};
    const bool valid=IsGameplayModeActive()&&!IsPauseMenuExpected()&&!VRMenu::IsOpen()
        &&!VRMenu::GetSettings().gamepadMode&&GetEquipmentSnapshot(snapshot)&&snapshot.leftValid;
    if(command){
        drag.Cancel(grip);releaseGuard=true;
        grabPreview=grabSaved;InterlockedExchange(&sEquipmentGrabSelected,-1);
        for(auto& r:repeat)r=EquipmentGrab::Repeat{};
        if(command==2){EquipmentLayout::Layout defaults;
            if(SaveEquipmentLayout(defaults)){saved=defaults;InterlockedExchange(&sEquipmentCalibrationStatus,4);}
            else InterlockedExchange(&sEquipmentCalibrationStatus,2);
        }else if(command==4){EquipmentGrab::Settings defaults;
            if(SaveEquipmentGrabSettings(defaults)){grabSaved=grabPreview=defaults;InterlockedExchange(&sEquipmentCalibrationStatus,9);}
            else InterlockedExchange(&sEquipmentCalibrationStatus,8);
        }else if(active&&((command==3)==IsEquipmentGrabCalibrationActive())){active=false;}
        else if(IsChargerVisualActive()||IsLighterBodyRecentlyActive()||IsJournalPresented()
            ||IsJournalLighterRecentlyActive())InterlockedExchange(&sEquipmentCalibrationStatus,3);
        else{active=true;InterlockedExchange(&sEquipmentCalibrationKind,command==3?1:0);InterlockedExchange(&sEquipmentCalibrationStatus,0);}
        InterlockedExchange(&sEquipmentCalibrationActive,active?1:0);
    }
    if(!grip)releaseGuard=false;
    sEquipmentCalibrationOwnsInput=active||releaseGuard;
    // Move exactly with the cached controller. A recenter, device change or
    // menu cancels the preview; it never writes an interrupted pose to disk.
    const bool poseReset=recenter!=snapshot.recenter||device!=sChargerInputLeftIndex;
    if(poseReset)drag.Cancel(grip);
    recenter=snapshot.recenter;device=sChargerInputLeftIndex;
    const bool sizing=IsEquipmentGrabCalibrationActive();
    int selected=int(InterlockedCompareExchange(&sEquipmentGrabSelected,0,0));
    if(!sizing||!valid||poseReset||grabEpoch!=snapshot.body.epoch){
        grabPreview=grabSaved;selected=-1;InterlockedExchange(&sEquipmentGrabSelected,-1);
        for(auto& r:repeat)r=EquipmentGrab::Repeat{};
    }
    grabEpoch=snapshot.body.epoch;
    int hit=-1;float nearest=1e9f;
    if(active&&valid&&!releaseGuard&&(sizing?(pressed&&selected<0):drag.WantsPickup(grip))){
        bool touches[EquipmentLayout::Count]={RenderedHandTouchesChargerHandle(),
            InterlockedCompareExchange(&sGasMaskVisualReady,0,0)&&TouchesVisibleGasMask(snapshot),
            InterlockedCompareExchange(&sFilterVisualReady,0,0)&&TouchesVisibleFilter(snapshot),
            InterlockedCompareExchange(&sHealingVisualReady,0,0)&&FindHealingPickup(snapshot,5)>=0,
            InterlockedCompareExchange(&sLighterVisualReady,0,0)&&TouchesVisibleLighter(snapshot)};
        // Overlapping pickup volumes: choose the closest rendered palm centre.
        HandContactDescriptor contact;
        AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
        const float scale=TrackingWorldScale();
#if METRO_SHARED_BODY_GRAB
        const bool throwableContact=!sizing&&InterlockedCompareExchange(&sThrowableVisualReady,0,0)
            &&contact.valid&&snapshot.frame-contact.frame<=1&&contact.epoch==snapshot.body.epoch
            &&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex
            &&std::isfinite(scale)&&scale>0;
        for(unsigned i=EquipmentLayout::Knife;i<EquipmentLayout::Count;++i)touches[i]=throwableContact;
#endif
        float controller[12];
        if(NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller))
            for(unsigned i=0;i<EquipmentLayout::Count;++i)if(touches[i]){
                float item[12],mount[12],relative[12];
                if(EquipmentMount(i,snapshot.body,EquipmentLayout::Anchor(i),item)
                    &&NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,mount)
                    &&ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,G->vrEyeOffsetView[0],relative,contact.prologue)){
#if METRO_SHARED_BODY_GRAB
                    if(i>=EquipmentLayout::Knife&&!BodyThrowableGeometry::Near(
                        {relative[3]/scale,relative[7]/scale,relative[11]/scale},{},false))continue;
#endif
                    const float d=relative[3]*relative[3]+relative[7]*relative[7]+relative[11]*relative[11];
                    if(d<nearest){nearest=d;hit=int(i);}
                }
            }
    }
    if(sizing&&valid&&!releaseGuard){
        if(pressed){
            if(selected>=0){
                if(SaveEquipmentGrabSettings(grabPreview)){grabSaved=grabPreview;InterlockedExchange(&sEquipmentCalibrationStatus,7);}
                else{grabPreview=grabSaved;InterlockedExchange(&sEquipmentCalibrationStatus,8);}
                selected=-1;
            }else selected=hit;
            InterlockedExchange(&sEquipmentGrabSelected,selected);
            for(auto& r:repeat)r=EquipmentGrab::Repeat{};
            if(sVRSystem&&sChargerInputLeftIndex<vr::k_unMaxTrackedDeviceCount)
                sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,1500);
        }
        if(selected>=0){
            const float axes[3]={width,height,depth};const auto now=GetTickCount64();
            for(unsigned a=0;a<3;++a){const int step=repeat[a].Step(axes[a],now);
                float& v=grabPreview.scale[selected][a];v=max(.25f,min(4.f,v+step*.05f));}
        }
    }
    AcquireSRWLockExclusive(&sEquipmentGrabLock);sEquipmentGrabSettings=grabPreview;ReleaseSRWLockExclusive(&sEquipmentGrabLock);
    EquipmentLayout::Layout preview=saved;
    if(drag.Update(grip,active&&valid&&!sizing,hit,snapshot.body,snapshot.left,saved,preview)){
        if(SaveEquipmentLayout(preview)){saved=preview;InterlockedExchange(&sEquipmentCalibrationStatus,1);}
        else{preview=saved;InterlockedExchange(&sEquipmentCalibrationStatus,2);}
        if(sVRSystem&&sChargerInputLeftIndex<vr::k_unMaxTrackedDeviceCount)
            sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,1500);
    }
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);sEquipmentLayout=preview;ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
}

#include "EquipmentGrabBoxes.inl"
