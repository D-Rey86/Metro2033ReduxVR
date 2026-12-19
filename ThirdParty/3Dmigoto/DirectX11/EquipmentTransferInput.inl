// Transfer an item that the ordinary gameplay route already owns. Its use,
// arm, throw and native inventory paths continue to run while it is carried.
static EquipmentTransfer::Release sStorageRelease;
static std::atomic<unsigned> sStorageCueFrame{~0u};
static SRWLOCK sStorageCueLock=SRWLOCK_INIT;
static EquipmentGrabBox sStorageCue;

bool GetEquipmentTransferCue(EquipmentGrabBox& box)
{
    if(sStorageCueFrame.load(std::memory_order_acquire)!=G->frame_no)return false;
    AcquireSRWLockShared(&sStorageCueLock);
    box=sStorageCue;
    ReleaseSRWLockShared(&sStorageCueLock);
    return true;
}

static void PublishStorageCue(const EquipmentSnapshot& snapshot, const EquipmentTransfer::Destination& destination,
    unsigned item)
{
    EquipmentGrabBox box{};
    if(!NativeVisualReplay::TrackingModelToHead(snapshot.head,destination.pose,TrackingWorldScale(),box.mount))return;
    box.item=item;
    constexpr float halfWidth=.035f;
    box.low[0]=box.low[1]=-halfWidth;box.high[0]=box.high[1]=halfWidth;
    box.low[2]=-.015f;box.high[2]=.015f;
    AcquireSRWLockExclusive(&sStorageCueLock);
    sStorageCue=box;
    sStorageCueFrame.store(snapshot.frame,std::memory_order_release);
    ReleaseSRWLockExclusive(&sStorageCueLock);
}

static int HeldStorageItem(unsigned role, bool trigger)
{
    using namespace EquipmentLayout;
    if(sFilterVisualHeld&&sFilterHandRight==(role!=0))return trigger?-1:Filter;
    if(sHealingHeld>=0&&sHealingHandRight==(role!=0))return trigger?-1:Syringes;
    if(sGasMaskVisualHeld&&!sGasMaskVisualWorn&&sGasMaskHandRight==(role!=0))return Mask;
    if(sLighterVisualKnown&&sLighterVisualOut&&IsLighterHeldInDominantHand()==(role!=0))return trigger?-1:Lighter;
    if((IsChargerVisualActive()||sChargerAttachedSession)&&IsChargerHeldInDominantHand()==(role!=0))
        return trigger?-1:Charger;
    if(MeleeOwnsHand(role))return EquipmentLayout::MeleeKnife;
    if(sHeadAimedThrowInteraction.Owner()!=int(role)||sHeadAimedThrowInteraction.Pending())return -1;
    const int item=sHeadAimedThrowInteraction.HeldItem();
    if(item<0||item>3||(item&&(trigger||sHeadAimedThrowInteraction.Armed())))return -1;
    return Knife+item;
}

struct StorageChange {
    int item=-1;
    unsigned from=EquipmentLayout::TargetCount, target=EquipmentLayout::TargetCount;
    float local[12]={};
};

static bool ApplyStorageChange(const StorageChange& change)
{
    using namespace EquipmentLayout;
    if(change.item<0||!BackpackItem(unsigned(change.item)))return false;
    AcquireSRWLockShared(&sEquipmentLayoutLock);
    Layout candidate=sEquipmentSavedLayout;
    ReleaseSRWLockShared(&sEquipmentLayoutLock);
    if(candidate.targets[change.item]!=change.from)return false;
    candidate.targets[change.item]=change.target;
    if(change.target==Backpack)
        memcpy(candidate.backpackMounts[change.item],change.local,sizeof(change.local));
    if(!SaveEquipmentLayout(candidate))return false;
    AcquireSRWLockExclusive(&sEquipmentLayoutLock);
    sEquipmentSavedLayout=sEquipmentLayout=candidate;
    ReleaseSRWLockExclusive(&sEquipmentLayoutLock);
    InterlockedIncrement(&sArmKnifeRevision);
    return true;
}

struct PendingStorageChange {
    StorageChange change;
    void* player=nullptr;
    unsigned long long epoch=0, deadline=0;
    unsigned role=0;
};
static PendingStorageChange sPendingStorageChange;

static bool RequestStorageStow(StorageChange change,unsigned role, void* player,
    unsigned long long epoch,unsigned long long now)
{
    bool out=false;
    if(change.item==EquipmentLayout::Charger){
        if(!QueryNativeChargerOut(player,&out,nullptr)||!out
            ||InterlockedCompareExchange(&sPendingNativeChargerAction,NativeChargerInput::Stow,0)!=0)return false;
    }else{
        bool available=false;
        if(!ReadLighterOut(player,&out,&available)||!out||!available
            ||InterlockedCompareExchangePointer(&sLighterRequestedPlayer,nullptr,nullptr))return false;
        InterlockedExchange(&sLighterRequestedDirection,0);
        InterlockedExchange(&sLighterRequestedRight,LONG(role));
        InterlockedExchangePointer(&sLighterRequestedPlayer,player);
    }
    sPendingStorageChange={change,player,epoch,now+1500,role};
    return true;
}

static void FinishStorageStow(void* player,unsigned long long epoch,unsigned long long now)
{
    auto& pending=sPendingStorageChange;
    if(!pending.player)return;
    if(pending.player!=player||pending.epoch!=epoch||now>=pending.deadline){pending={};return;}
    bool out=true;
    const bool known=pending.change.item==EquipmentLayout::Charger
        ?QueryNativeChargerOut(player,&out,nullptr):ReadLighterOut(player,&out);
    if(!known||out)return;
    if(ApplyStorageChange(pending.change))QueueInteractionHaptic(pending.role,GameplayHaptics::Interaction::Collect);
    pending={};
}

// A successful unarmed throwable/knife transfer must take ownership of its
// release before the existing throw path can dispatch a native projectile.
// Change-only compatibility-log trace of storage transfers (one line when the
// stage, item, hand, pack owner or destination changes, and on each release).
static void TraceStorageTransfer(const char* stage,int item,int role,int owner,int target,
    const EquipmentTransfer::FindTrace* find=nullptr)
{
    static char last[96]={};
    char key[96];
    const int bodyCm=find&&find->toBody>=0.f?int(find->toBody*100.f+.5f):-1;
    const bool withinRadius=find&&find->toBody>=0.f&&find->toBody<=find->radius;
    _snprintf_s(key,sizeof(key),_TRUNCATE,"%s|%d|%d|%d|%d|%d|%d",stage,item,role,owner,target,
        find?find->stage:-1,withinRadius?1:0);
    static unsigned lines=0;
    if(!strcmp(key,last)||lines>=600)return;  // bounded: a flapping state cannot flood the log
    strcpy_s(last,key);++lines;
    if(find)
        CompatibilityLog("storage_transfer stage=%s item=%d hand_role=%d pack_owner=%d target=%d find_stage=%d "
            "hand_to_body_cm=%d hand_to_source_cm=%d radius_cm=%d\n",stage,item,role,owner,target,find->stage,bodyCm,
            find->toSource>=0.f?int(find->toSource*100.f+.5f):-1,int(find->radius*100.f+.5f));
    else
        CompatibilityLog("storage_transfer stage=%s item=%d hand_role=%d pack_owner=%d target=%d\n",
            stage,item,role,owner,target);
}

static unsigned UpdateStorageTransfer(const BackpackCarry::Sample& pack,const unsigned (&devices)[2],
    const bool (&grips)[2],const bool (&triggers)[2],bool allowed)
{
    using namespace EquipmentLayout;
    sStorageCueFrame.store(~0u,std::memory_order_relaxed);
    if(!allowed){sStorageRelease.Reset();sPendingStorageChange={};return 0;}
    // With no pack held, only a held Mask can move, and only to its body
    // mount (face or pack to hip, either hand).
    int looseRole=-1;
    if(pack.owner<0&&!sPendingStorageChange.player){
        for(unsigned r=0;r<2&&looseRole<0;++r)
            if(devices[r]!=GripInteract::NoDevice&&HeldStorageItem(r,triggers[r])==Mask)looseRole=int(r);
        if(looseRole<0){TraceStorageTransfer("idle",-1,-1,pack.owner,-1);sStorageRelease.Reset();return 0;}
    }
    EquipmentSnapshot snapshot{};
    auto* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    if(!player||!sGasMaskVisualKnown||!GetEquipmentSnapshot(snapshot)||snapshot.frame-sGasMaskVisualFrame>1){
        TraceStorageTransfer("not_ready",-1,-1,pack.owner,-1);
        sStorageRelease.Reset();sPendingStorageChange={};return 0;
    }
    const auto now=GetTickCount64();
    FinishStorageStow(player,snapshot.body.epoch,now);
    if(sPendingStorageChange.player||(pack.owner<0&&looseRole<0)){sStorageRelease.Reset();return 0;}
    const unsigned role=pack.owner<0?unsigned(looseRole):unsigned(1-pack.owner);
    if((pack.consumed&(1u<<role))||devices[role]==GripInteract::NoDevice){
        TraceStorageTransfer((pack.consumed&(1u<<role))?"hand_consumed":"hand_untracked",-1,int(role),pack.owner,-1);
        sStorageRelease.Reset();return 0;}
    const int item=HeldStorageItem(role,triggers[role]);
    if(item<0){TraceStorageTransfer("no_item",-1,int(role),pack.owner,-1);sStorageRelease.Reset();return 0;}
    const float* hand=role?snapshot.right:snapshot.left;
    const EquipmentBody::Point center={hand[3],hand[7],hand[11]};
    EquipmentAttachment::Context context;
    context.body=snapshot.body;
    context.backpackAvailable=context.backpackValid=true;
    memcpy(context.backpack,pack.pose.m,sizeof(context.backpack));
    context.frame=snapshot.frame;context.recenter=snapshot.recenter;
    context.armsEnabled=ArmKnifeAttachmentEnabled();
    context.tracked[0]=snapshot.leftValid;context.tracked[1]=snapshot.rightValid;
    context.generation=unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    AcquireSRWLockShared(&sEquipmentLayoutLock);
    auto layout=sEquipmentSavedLayout;
    for(unsigned h=0;h<2;++h)context.arms[h]=sEquipmentMountState.arms[h];
    ReleaseSRWLockShared(&sEquipmentLayoutLock);
    const int retained=sStorageRelease.RetainedSlot(item,role,devices[role],snapshot.body.epoch);
    EquipmentTransfer::FindTrace findTrace;
    auto destination=EquipmentTransfer::Find(layout,unsigned(item),context,center,retained,
        sBackpackJournalVisualReady.load(std::memory_order_relaxed),&findTrace);
    if(pack.owner<0&&(item!=Mask||destination.target!=Body))destination=EquipmentTransfer::Destination{};
    bool entered=false;
    const bool place=sStorageRelease.Update(item,role,devices[role],snapshot.body.epoch,
        grips[role],destination,now,entered);
    if(grips[role]&&destination)PublishStorageCue(snapshot,destination,unsigned(item));
    TraceStorageTransfer(grips[role]?"held":"released",item,int(role),pack.owner,
        destination?int(destination.target):-1,&findTrace);
    if(entered)QueueInteractionHaptic(role,GameplayHaptics::Interaction::Grip);
    if(!place)return 0;
    StorageChange change;change.item=item;change.from=layout.targets[item];change.target=destination.target;
    if(!EquipmentTransfer::Place(layout,unsigned(item),context,destination))return 0;
    std::memcpy(change.local,layout.backpackMounts[item],sizeof(change.local));
    if(item==Charger||item==Lighter){
        RequestStorageStow(change,role,player,snapshot.body.epoch,now);
        return 0;
    }
    if(!ApplyStorageChange(change))return 0;
    QueueInteractionHaptic(role,GameplayHaptics::Interaction::Collect);
    return 1u<<role;
}
