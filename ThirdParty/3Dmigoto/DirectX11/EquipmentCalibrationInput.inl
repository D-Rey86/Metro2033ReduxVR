// Contact geometry is already measured by the renderer. Reuse the free hand's
// oriented volume, or the native right palm bounds when a weapon is equipped.
static bool RightCalibrationBox(const EquipmentSnapshot& snapshot,float box[12],EquipmentBody::Point& half){
    if(!snapshot.rightValid)return false;
#if METRO_SHARED_BODY_GRAB
    if(SharedRightHandBox(snapshot,box,half))return true;
#endif
    AcquireSRWLockShared(&sHealingRightLock);
    float bounds[6];memcpy(bounds,sHealingRightBounds,sizeof(bounds));
    const bool valid=sHealingRightKnown&&snapshot.frame-sHealingRightFrame<=1
        &&snapshot.body.epoch==sHealingRightEpoch&&snapshot.recenter==sHealingRightRecenter
        &&sHealingRightDevice==sHealingInputRightIndex;
    ReleaseSRWLockShared(&sHealingRightLock);
    if(!valid)return false;
    float local[12]={1,0,0,(bounds[0]+bounds[3])*.5f,0,1,0,(bounds[1]+bounds[4])*.5f,
        0,0,1,(bounds[2]+bounds[5])*.5f};
    half={(bounds[3]-bounds[0])*.5f,(bounds[4]-bounds[1])*.5f,(bounds[5]-bounds[2])*.5f};
    NativeVisualReplay::MountMultiply(snapshot.right,local,box);
    return NativeVisualReplay::MountFinite(box,12)&&EquipmentBody::Finite(half);
}
static int FindRightCalibrationPickup(const EquipmentSnapshot& snapshot,bool sizing=false){
    float box[12];EquipmentBody::Point half;
    const float scale=TrackingWorldScale();
    if(!std::isfinite(scale)||scale<=0||!RightCalibrationBox(snapshot,box,half))return -1;
    bool ready[EquipmentLayout::Count]={true,
        InterlockedCompareExchange(&sGasMaskVisualReady,0,0)!=0,
        InterlockedCompareExchange(&sFilterVisualReady,0,0)!=0,
        InterlockedCompareExchange(&sHealingVisualReady,0,0)!=0,
        InterlockedCompareExchange(&sLighterVisualReady,0,0)!=0};
#if METRO_SHARED_BODY_GRAB
    for(unsigned i=EquipmentLayout::Knife;i<EquipmentLayout::ThrowableLayoutCount;++i)
        ready[i]=InterlockedCompareExchange(&sThrowableVisualReady,0,0)!=0;
#if defined(METRO_PHYSICAL_THROWABLES)
    ready[EquipmentLayout::MeleeKnife]=InterlockedCompareExchange(&sMeleeVisualReady,0,0)!=0;
#endif
#if defined(METRO_MANUAL_RELOAD)
    ready[EquipmentLayout::AmmoPouch]=ManualReloadShoulder::UseWaistPouch&&VRMenu::ManualReloadActive()&&InterlockedCompareExchange(&sReloadPouchVisualReady,0,0)!=0;
#endif
#endif
    int hit=-1;float nearest=1e9f;
    for(unsigned i=0;i<EquipmentLayout::Count;++i)if(ready[i]){
#if defined(METRO_SHARED_BODY_GRAB)
        if(!BodyCalibrationItem(i))continue;
#endif
        const unsigned slots=i==EquipmentLayout::Syringes?5:1;
        for(unsigned slot=0;slot<slots;++slot){
            float item[12],inverse[12],relative[12];
            const auto anchor=i==EquipmentLayout::Syringes?HealingVisual::Anchor(slot):EquipmentLayout::Anchor(i);
            if(!EquipmentMount(i,snapshot.body,anchor,item)||!NativeVisualReplay::MountInverse(item,inverse))continue;
            NativeVisualReplay::MountMultiply(inverse,box,relative);
            // Same native visual units and SAT policy as right-hand syringe pickup.
            for(float& v:relative)v*=scale;
            if(i<EquipmentLayout::Knife||i==EquipmentLayout::AmmoPouch||sizing){if(!EquipmentGrabHit(i,relative,half))continue;}
#if METRO_SHARED_BODY_GRAB
            else if(!BodyThrowableGeometry::Near({relative[3]/scale,relative[7]/scale,relative[11]/scale},{},false))continue;
#endif
            float distance=0;const auto bounds=EquipmentGrab::Base(i,scale);
            for(unsigned r=0;r<3;++r){const float d=relative[r*4+3]-(i>=EquipmentLayout::Knife?(bounds.low[r]+bounds.high[r])*.5f:0.f);distance+=d*d;}
            if(distance<nearest){nearest=distance;hit=int(i);}
        }
    }
    return hit;
}
#include "ArmShoulderCalibration.inl"
static bool sEquipmentCalibrationOwnsInput=false;
static void UpdateEquipmentCalibration(bool grip,bool rightGrip,float width,float height,float depth){
    const bool grips[2]={grip,rightGrip};
    static EquipmentLayout::Layout saved=LoadEquipmentLayout();
    #if !defined(METRO_SHARED_BODY_GRAB)
    static EquipmentLayout::TwoHandDrag drag;
#endif
    static EquipmentGrab::Settings grabSaved=LoadEquipmentGrabSettings(),grabPreview=grabSaved;
    static EquipmentGrab::Repeat repeat[3];
    static bool previousGrips[2]={};static int sizingHand=-1;
    static unsigned long long grabEpoch=0;
    const bool pressed[2]={grip&&!previousGrips[0],rightGrip&&!previousGrips[1]};
    previousGrips[0]=grip;previousGrips[1]=rightGrip;
    static unsigned recenter=~0u,device=~0u,rightDevice=~0u;
    static bool releaseGuard=false;
    static bool initialized=false;
    if(!initialized){
        AcquireSRWLockExclusive(&sEquipmentLayoutLock);sEquipmentLayout=saved;
#if defined(METRO_SHARED_BODY_GRAB)
        sEquipmentSavedLayout=saved;
#endif
        ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
        AcquireSRWLockExclusive(&sEquipmentGrabLock);sEquipmentGrabSettings=grabSaved;ReleaseSRWLockExclusive(&sEquipmentGrabLock);
        initialized=true;
    }
#if defined(METRO_SHARED_BODY_GRAB)
    const int armHaptic=ConsumeEquipmentPlacement();
    if(armHaptic>=0){const unsigned index=armHaptic?sHealingInputRightIndex:sChargerInputLeftIndex;
        if(sVRSystem&&index<vr::k_unMaxTrackedDeviceCount)sVRSystem->TriggerHapticPulse(index,0,1500);}
#endif
    const LONG command=InterlockedExchange(&sEquipmentCalibrationCommand,0);
    bool active=IsEquipmentCalibrationActive();
    if(!active&&!command&&!releaseGuard){
#if defined(METRO_SHARED_BODY_GRAB)
        CancelEquipmentPlacement(grips);
#endif
        sEquipmentCalibrationOwnsInput=false;return;
    }
    EquipmentSnapshot snapshot{};
    const bool valid=IsGameplayModeActive()&&!IsPauseMenuActive()&&!VRMenu::IsOpen()
        &&!VRMenu::GetSettings().gamepadMode&&GetEquipmentSnapshot(snapshot);
    if(command){
#if defined(METRO_SHARED_BODY_GRAB)
        CancelEquipmentPlacement(grips);
#endif
#if !defined(METRO_SHARED_BODY_GRAB)
        drag.Cancel(grips);
#endif
        releaseGuard=true;
        grabPreview=grabSaved;InterlockedExchange(&sEquipmentGrabSelected,-1);
        for(auto& r:repeat)r=EquipmentGrab::Repeat{};
        if(command==2){auto defaults=DefaultEquipmentLayout();
#if defined(METRO_SHARED_BODY_GRAB)
            AcquireSRWLockShared(&sEquipmentLayoutLock);
            for(unsigned id=0;id<EquipmentLayout::Count;++id){
                const auto current=sEquipmentSavedLayout.targets[id];
                if(current==EquipmentLayout::Backpack||EquipmentLayout::FittedBackpackPoint(id))
                    defaults.targets[id]=current;
                memcpy(defaults.backpackMounts[id],sEquipmentSavedLayout.backpackMounts[id],
                    sizeof(defaults.backpackMounts[id]));
            }
            ReleaseSRWLockShared(&sEquipmentLayoutLock);
#endif
            if(SaveEquipmentLayout(defaults)){saved=defaults;InterlockedExchange(&sEquipmentCalibrationStatus,4);
#if defined(METRO_SHARED_BODY_GRAB)
                AcquireSRWLockExclusive(&sEquipmentLayoutLock);sEquipmentSavedLayout=sEquipmentLayout=defaults;ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
                InterlockedIncrement(&sArmKnifeRevision);
#endif
            }
            else InterlockedExchange(&sEquipmentCalibrationStatus,2);
        }else if(command==4){EquipmentGrab::Settings defaults;
            if(SaveEquipmentGrabSettings(defaults)){grabSaved=grabPreview=defaults;InterlockedExchange(&sEquipmentCalibrationStatus,9);}
            else InterlockedExchange(&sEquipmentCalibrationStatus,8);
        }else if(active&&InterlockedCompareExchange(&sEquipmentCalibrationKind,0,0)==(command==3?1:0)){active=false;}
        else if(IsChargerVisualActive()||IsLighterBodyRecentlyActive()||IsJournalPresented()
            ||IsJournalLighterRecentlyActive())InterlockedExchange(&sEquipmentCalibrationStatus,3);
        else{active=true;InterlockedExchange(&sEquipmentCalibrationKind,command==3?1:0);InterlockedExchange(&sEquipmentCalibrationStatus,0);}
        InterlockedExchange(&sEquipmentCalibrationActive,active?1:0);
    }
    if(!grip&&!rightGrip)releaseGuard=false;
    sEquipmentCalibrationOwnsInput=active||releaseGuard;
    // Move exactly with the cached controller. A recenter, device change or
    // menu cancels the preview; it never writes an interrupted pose to disk.
    const bool poseReset=recenter!=snapshot.recenter||device!=sChargerInputLeftIndex||rightDevice!=sHealingInputRightIndex;
    if(poseReset){
#if defined(METRO_SHARED_BODY_GRAB)
        CancelEquipmentPlacement(grips);
#else
        drag.Cancel(grips);
#endif
    }
    recenter=snapshot.recenter;device=sChargerInputLeftIndex;rightDevice=sHealingInputRightIndex;
    const bool sizing=IsEquipmentGrabCalibrationActive();
    int selected=int(InterlockedCompareExchange(&sEquipmentGrabSelected,0,0));
    if(!sizing||!valid||(!snapshot.leftValid&&!snapshot.rightValid)
        ||(sizingHand==0&&!snapshot.leftValid)||(sizingHand==1&&!snapshot.rightValid)
        ||poseReset||grabEpoch!=snapshot.body.epoch){
        grabPreview=grabSaved;selected=-1;InterlockedExchange(&sEquipmentGrabSelected,-1);
        sizingHand=-1;
        for(auto& r:repeat)r=EquipmentGrab::Repeat{};
    }
    grabEpoch=snapshot.body.epoch;
    int hit=-1;float nearest=1e9f;
#if defined(METRO_SHARED_BODY_GRAB)
    const bool wants[2]={EquipmentPlacementWantsPickup(0,grip),EquipmentPlacementWantsPickup(1,rightGrip)};
#else
    const bool wants[2]={drag.WantsPickup(0,grip),drag.WantsPickup(1,rightGrip)};
#endif
    if(active&&valid&&snapshot.leftValid&&!releaseGuard&&(sizing?(pressed[0]&&selected<0):wants[0])){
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
        const bool throwableContact=InterlockedCompareExchange(&sThrowableVisualReady,0,0)
            &&contact.valid&&snapshot.frame-contact.frame<=1&&contact.epoch==snapshot.body.epoch
            &&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex
            &&std::isfinite(scale)&&scale>0;
        for(unsigned i=EquipmentLayout::Knife;i<EquipmentLayout::ThrowableLayoutCount;++i)touches[i]=throwableContact;
#if defined(METRO_PHYSICAL_THROWABLES)
        touches[EquipmentLayout::MeleeKnife]=throwableContact&&InterlockedCompareExchange(&sMeleeVisualReady,0,0)!=0;
#endif
#if defined(METRO_MANUAL_RELOAD)
        touches[EquipmentLayout::AmmoPouch]=ManualReloadShoulder::UseWaistPouch&&throwableContact
            &&VRMenu::ManualReloadActive()&&InterlockedCompareExchange(&sReloadPouchVisualReady,0,0)!=0;
#endif
#endif
        float controller[12];
        if(NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller))
            for(unsigned i=0;i<EquipmentLayout::Count;++i)if(touches[i]){
#if defined(METRO_SHARED_BODY_GRAB)
                if(!BodyCalibrationItem(i))continue;
#endif
                float item[12],mount[12],relative[12];
                if(EquipmentMount(i,snapshot.body,EquipmentLayout::Anchor(i),item)
                    &&NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,mount)
                    &&ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,mount,contact.eyeOffset,relative,contact.prologue)){
#if METRO_SHARED_BODY_GRAB
                    if(i>=EquipmentLayout::Knife){
                        if(sizing||i==EquipmentLayout::AmmoPouch){if(!EquipmentGrabHit(i,relative,ChargerHandleGrab::ContactHalfSize(contact.prologue)))continue;}
                        else if(!BodyThrowableGeometry::Near({relative[3]/scale,relative[7]/scale,relative[11]/scale},{},false))continue;
                    }
#endif
                    float d=0;const auto bounds=EquipmentGrab::Base(i,scale);
                    for(unsigned r=0;r<3;++r){const float delta=relative[r*4+3]-(i>=EquipmentLayout::Knife?(bounds.low[r]+bounds.high[r])*.5f:0.f);d+=delta*delta;}
                    if(d<nearest){nearest=d;hit=int(i);}
                }
            }
    }
    int resizePressHand=pressed[0]&&snapshot.leftValid?0:pressed[1]&&snapshot.rightValid?1:-1;
    if(sizing&&valid&&!releaseGuard){
        if(resizePressHand>=0){
            if(selected>=0){
                if(SaveEquipmentGrabSettings(grabPreview)){grabSaved=grabPreview;InterlockedExchange(&sEquipmentCalibrationStatus,7);}
                else{grabPreview=grabSaved;InterlockedExchange(&sEquipmentCalibrationStatus,8);}
                selected=-1;sizingHand=-1;
            }else{selected=resizePressHand?FindRightCalibrationPickup(snapshot,true):hit;
                sizingHand=selected>=0?resizePressHand:-1;}
            InterlockedExchange(&sEquipmentGrabSelected,selected);
            for(auto& r:repeat)r=EquipmentGrab::Repeat{};
            const auto resizeDevice=resizePressHand?sHealingInputRightIndex:sChargerInputLeftIndex;
            if(sVRSystem&&resizeDevice<vr::k_unMaxTrackedDeviceCount)sVRSystem->TriggerHapticPulse(resizeDevice,0,1500);
        }
        if(selected>=0){
            const float axes[3]={width,height,depth};const auto now=GetTickCount64();
            for(unsigned a=0;a<3;++a){const int step=repeat[a].Step(axes[a],now);
                float& v=grabPreview.scale[selected][a];v=max(.25f,min(4.f,v+step*.05f));}
        }
    }
    AcquireSRWLockExclusive(&sEquipmentGrabLock);sEquipmentGrabSettings=grabPreview;ReleaseSRWLockExclusive(&sEquipmentGrabLock);
    int hits[2]={hit,-1};
    if(active&&valid&&!sizing&&!releaseGuard&&wants[1])hits[1]=FindRightCalibrationPickup(snapshot);
#if defined(METRO_WEAPON_HOLSTER)
    if(active&&valid&&!sizing&&!releaseGuard&&(wants[0]||wants[1])&&StowedRevolverForPlacement()){
        for(unsigned hand=0;hand<2;++hand){
            if(!wants[hand]||hits[hand]>=0||!(hand?snapshot.rightValid:snapshot.leftValid))continue;
            const auto* pose=hand?snapshot.right:snapshot.left;
            auto point=snapshot.body.ToLocal({pose[3],pose[7],pose[11]});
            if(VRMenu::LeftHandedActive())point.x=-point.x;
            const auto hip=WeaponHolster::Mount::Hip;
            if(WeaponHolster::AtBodyMount(hip,RelativeToHipGrip(hip,point)))hits[hand]=EquipmentLayout::Revolver;
        }
    }
#endif
#if defined(METRO_SHARED_BODY_GRAB)
    const bool tracked[2]={snapshot.leftValid,snapshot.rightValid};
    StageEquipmentPlacement(snapshot,grips,tracked,hits,active&&valid&&!sizing&&!releaseGuard);
#else
    bool handValid[2]={active&&valid&&!sizing&&!releaseGuard&&snapshot.leftValid,active&&valid&&!sizing&&!releaseGuard&&snapshot.rightValid};
    EquipmentLayout::Layout preview=saved;const float* const controllers[2]={snapshot.left,snapshot.right};
    const int placed=drag.Update(grips,handValid,hits,snapshot.body,controllers,saved,preview);
    if(placed>=0){
        if(SaveEquipmentLayout(preview)){saved=preview;InterlockedExchange(&sEquipmentCalibrationStatus,1);}
        else{preview=saved;InterlockedExchange(&sEquipmentCalibrationStatus,2);}
        const unsigned deviceIndex=placed?sHealingInputRightIndex:sChargerInputLeftIndex;
        if(sVRSystem&&deviceIndex<vr::k_unMaxTrackedDeviceCount)sVRSystem->TriggerHapticPulse(deviceIndex,0,1500);
    }
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);sEquipmentLayout=preview;ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
#endif
}

#include "EquipmentGrabBoxes.inl"
