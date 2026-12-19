unsigned GetEquipmentGrabBoxes(EquipmentGrabBox* boxes,unsigned capacity){
    // Resizing always shows the areas; the Body option shows them during play.
    // Both read the option flag before any pose or layout work.
    const bool sizing=IsEquipmentGrabCalibrationActive();
    if(!boxes||capacity<EquipmentGrab::MaxBoxes||(!sizing&&!VRMenu::GetSettings().showGrabAreas)
        ||VRMenu::GetSettings().gamepadMode||VRMenu::IsOpen()||IsPauseMenuExpected()||!IsGameplayModeActive())return 0;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return 0;
    AcquireSRWLockShared(&sEquipmentGrabLock);const auto settings=sEquipmentGrabSettings;ReleaseSRWLockShared(&sEquipmentGrabLock);
    const int selected=int(InterlockedCompareExchange(&sEquipmentGrabSelected,0,0));
    const float scale=TrackingWorldScale();unsigned count=0;
    for(unsigned id=0;id<EquipmentGrab::Count;++id){
        if(id==EquipmentLayout::AmmoPouch){
#if defined(METRO_MANUAL_RELOAD)
            if(!ManualReloadShoulder::UseWaistPouch||!VRMenu::ManualReloadActive()
                ||!InterlockedCompareExchange(&sReloadPouchVisualReady,0,0))continue;
#else
            continue;
#endif
        }
#if !defined(METRO_SHARED_BODY_GRAB)
        if(id>=EquipmentLayout::Knife)continue;
#endif
        const auto bounds=EquipmentGrab::ContactBounds(id,scale,settings);
        const unsigned slots=id==EquipmentLayout::Syringes?5:1;
        for(unsigned slot=0;slot<slots;++slot){float item[12];auto& b=boxes[count];
            const auto anchor=id==EquipmentLayout::Syringes?HealingVisual::Anchor(slot):EquipmentLayout::Anchor(id);
            bool onBackpack=false;
            const bool mounted=EquipmentMount(id,snapshot.body,anchor,item,true,nullptr,&onBackpack);
            if(!mounted
                ||!NativeVisualReplay::TrackingModelToHead(snapshot.head,item,scale,b.mount))continue;
            // The filter on the pack is tested as its whole canister against
            // the hand volume (EquipmentGrab::BackpackFilterHit).
            const auto shown=id==EquipmentLayout::Filter&&onBackpack?EquipmentGrab::Base(EquipmentLayout::Filter,0.f):bounds;
            memcpy(b.low,shown.low,sizeof(b.low));memcpy(b.high,shown.high,sizeof(b.high));
            b.item=id;b.selected=sizing&&selected==int(id);++count;
        }
    }
#if defined(METRO_SHARED_BODY_GRAB)
    // The journal on a held pack: BackpackJournal::Touch accepts a palm centre
    // within 7.5 cm of the folded journal, in its pitched frame.
    BackpackCarry::Sample pack;
    if(count<capacity&&sBackpackJournalVisualReady.load(std::memory_order_relaxed)&&BackpackJournalHand()<0
        &&GetBackpackSample(snapshot.body,pack)&&pack.owner>=0){
        using namespace BackpackJournal;
        const float local[12]={1,0,0,Center.x, 0,PitchCos,-PitchSin,Center.y, 0,PitchSin,PitchCos,Center.z};
        float journal[12];NativeVisualReplay::MountMultiply(pack.pose.m,local,journal);
        auto& b=boxes[count];
        if(NativeVisualReplay::TrackingModelToHead(snapshot.head,journal,scale,b.mount)){
            constexpr float reach=.075f;
            b.low[0]=-HalfSize.x-reach;b.low[1]=-HalfSize.y-reach;b.low[2]=-HalfSize.z-reach;
            b.high[0]=HalfSize.x+reach;b.high[1]=HalfSize.y+reach;b.high[2]=HalfSize.z+reach;
            b.item=EquipmentGrab::HandBoxItem+1;b.selected=false;++count;
        }
    }
#endif
    // The charger draw zone at the front waist (InChargerStowArea, body-local,
    // x mirrored left-handed). The charger has no body mount of its own here, so
    // without this box Show Grab Areas never showed where to grab it.
    if(count<capacity&&snapshot.body.valid){
        const float side=VRMenu::LeftHandedActive()?-1.f:1.f;
        auto& b=boxes[count];float zone[12];
        if(snapshot.body.ItemTransform({side*.05f,-.66f,.275f},zone)
            &&NativeVisualReplay::TrackingModelToHead(snapshot.head,zone,scale,b.mount)){
            b.low[0]=-.17f;b.low[1]=-.34f;b.low[2]=-.275f;b.high[0]=.17f;b.high[1]=.34f;b.high[2]=.275f;
            b.item=EquipmentLayout::Charger;b.selected=false;++count;
        }
    }
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    float controller[12],model[12];
    if(snapshot.leftValid&&contact.valid&&snapshot.frame-contact.frame<=1&&contact.epoch==snapshot.body.epoch
        &&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex
        &&NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller)){
        NativeVisualReplay::MountMultiply(controller,contact.controllerFromModel,model);
        for(unsigned r=0;r<3;++r)model[r*4+3]+=contact.eyeOffset[r];
        auto& b=boxes[count];NativeVisualReplay::MountMultiply(model,ChargerHandleGrab::ModelFromContactBox(contact.prologue),b.mount);
        const auto h=ChargerHandleGrab::ContactHalfSize(contact.prologue);
        b.low[0]=-h.x;b.low[1]=-h.y;b.low[2]=-h.z;b.high[0]=h.x;b.high[1]=h.y;b.high[2]=h.z;
        b.item=EquipmentGrab::HandBoxItem;b.selected=false;++count;
    }
    float rightBox[12];EquipmentBody::Point rightHalf;
    if(RightCalibrationBox(snapshot,rightBox,rightHalf)){
        auto& b=boxes[count];
        if(NativeVisualReplay::TrackingModelToHead(snapshot.head,rightBox,scale,b.mount)){
            b.low[0]=-rightHalf.x;b.low[1]=-rightHalf.y;b.low[2]=-rightHalf.z;
            b.high[0]=rightHalf.x;b.high[1]=rightHalf.y;b.high[2]=rightHalf.z;
            b.item=EquipmentGrab::HandBoxItem;b.selected=false;++count;
        }
    }
    return count;
}
