unsigned GetEquipmentGrabBoxes(EquipmentGrabBox* boxes,unsigned capacity){
    if(!boxes||capacity<EquipmentGrab::MaxBoxes||!IsEquipmentGrabCalibrationActive()||VRMenu::IsOpen()||IsPauseMenuExpected()||!IsGameplayModeActive())return 0;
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
        const auto bounds=EquipmentGrab::Bounds(id,scale,settings);
        const unsigned slots=id==EquipmentLayout::Syringes?5:1;
        for(unsigned slot=0;slot<slots;++slot){float item[12];auto& b=boxes[count];
            const auto anchor=id==EquipmentLayout::Syringes?HealingVisual::Anchor(slot):EquipmentLayout::Anchor(id);
            const bool mounted=EquipmentMount(id,snapshot.body,anchor,item,true);
            if(!mounted
                ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,b.mount))continue;
            memcpy(b.low,bounds.low,sizeof(b.low));memcpy(b.high,bounds.high,sizeof(b.high));
            b.item=id;b.selected=selected==int(id);++count;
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
        if(NativeVisualReplay::TrackingItemToHead(snapshot.head,rightBox,scale,b.mount)){
            b.low[0]=-rightHalf.x;b.low[1]=-rightHalf.y;b.low[2]=-rightHalf.z;
            b.high[0]=rightHalf.x;b.high[1]=rightHalf.y;b.high[2]=rightHalf.z;
            b.item=EquipmentGrab::HandBoxItem;b.selected=false;++count;
        }
    }
    return count;
}
