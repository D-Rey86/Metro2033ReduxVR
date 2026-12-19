// Shares the published torso/controller sample with the worn equipment.
static std::atomic<bool> sBackpackVisualReady{false};
static std::atomic<unsigned> sBackpackHands{0};
static SRWLOCK sBackpackLock = SRWLOCK_INIT;
static BackpackCarry::Carry sBackpackCarry;
static BackpackCarry::Sample sBackpackSample;
static unsigned sBackpackFrame = ~0u;
static unsigned long long sBackpackEpoch = 0;
static std::atomic<bool> sBackpackJournalVisualReady{false};
static std::atomic<int> sBackpackJournalRole{-1};
static BackpackJournal::Hold sBackpackJournalHold;
static BackpackAmmo::PageTurn sJournalPageTurn;
static std::atomic<bool> sJournalAmmoPage{false};

bool JournalAmmoPage()
{
    return sJournalAmmoPage.load(std::memory_order_relaxed);
}
static bool BackpackEquipmentTakesGrip(const EquipmentSnapshot& snapshot,unsigned role,
    const BackpackCarry::Sample& pack,const float palm[12]);
#if defined(METRO_GAS_MASK_VISUAL)
static bool FilterTakesGrip(const EquipmentSnapshot& snapshot,bool rightHand,bool backpackOnly=false);
static bool RightChargerContact(const EquipmentSnapshot& snapshot);
#endif

void SetBackpackJournalVisualReady(bool ready)
{
    sBackpackJournalVisualReady.store(ready, std::memory_order_relaxed);
}

int BackpackJournalHand()
{
    return sBackpackJournalRole.load(std::memory_order_acquire);
}

void SetBackpackVisualReady(bool ready)
{
    sBackpackVisualReady.store(ready, std::memory_order_relaxed);
}

static bool BackpackAvailable()
{
    return sBackpackVisualReady.load(std::memory_order_relaxed);
}

static void ResetBackpackInput()
{
    sJournalPageTurn.Release();
    sBackpackHands.store(0, std::memory_order_relaxed);
    AcquireSRWLockExclusive(&sBackpackLock);
    sBackpackJournalHold.Reset();
    sBackpackJournalRole.store(-1, std::memory_order_release);
    if (sBackpackEpoch) {
        sBackpackCarry.Reset();
        sBackpackSample = {};
        sBackpackFrame = ~0u;
        sBackpackEpoch = 0;
    }
    ReleaseSRWLockExclusive(&sBackpackLock);
}

static BackpackCarry::Sample UpdateBackpackInput(unsigned free, const unsigned (&devices)[2],
    const bool (&grips)[2], bool blocked)
{
    EquipmentSnapshot snapshot{};
    const bool nativeJournal = IsJournalPresented();
    const int journalOwner = sBackpackJournalHold.Owner();
    if (blocked || nativeJournal || !GetEquipmentSnapshot(snapshot)) {
        ResetBackpackInput();
        return {};
    }
    const int supportSide = VRMenu::LeftHandedActive() ? 1 : -1;
    const BackpackCarry::Hand hands[] = {
        {snapshot.leftValid ? snapshot.left : nullptr, devices[0], grips[0], (free & 1) != 0, supportSide},
        {snapshot.rightValid ? snapshot.right : nullptr, devices[1], grips[1], (free & 2) != 0, -supportSide}
    };
    BackpackCarry::Hand carryHands[] = {hands[0], hands[1]};
    if (journalOwner >= 0) carryHands[journalOwner].empty = false;
#if defined(METRO_CONTROLLER_GRIP_POSES)
    float palms[2][12];
#endif
    AcquireSRWLockExclusive(&sBackpackLock);
    const int previousOwner=sBackpackEpoch==snapshot.body.epoch?sBackpackSample.owner:-1;
    const unsigned second=previousOwner>=0?1u-unsigned(previousOwner):0u;
    if(previousOwner>=0&&grips[previousOwner]&&!(sBackpackSample.consumed&(1u<<second)))
        carryHands[second].deferClaim=true;
#if defined(METRO_CONTROLLER_GRIP_POSES)
    for (unsigned role = 0; role < 2; ++role) {
        auto& hand = carryHands[role];
        if (hand.pose && sBackpackCarry.WantsGripPose(role, hand)
            && ReadControllerAttachmentPose(role == 0, ControllerGripPose::Space::HandModel, palms[role]))
            hand.palm = palms[role];
    }
#endif
    auto result = sBackpackCarry.Update(snapshot.body, carryHands, GetTickCount64());
    const bool pending=sBackpackCarry.PendingSecondGrip(second,carryHands[second]);
    sBackpackSample = result;
    sBackpackFrame = snapshot.frame;
    sBackpackEpoch = snapshot.body.epoch;
    ReleaseSRWLockExclusive(&sBackpackLock);
    if(pending){
        // Item collision uses the pack's current pose, which is published
        // before the shell can take this press.
        const float* grip=carryHands[second].palm?carryHands[second].palm:carryHands[second].pose;
        if(!BackpackEquipmentTakesGrip(snapshot,second,result,grip)){
            AcquireSRWLockExclusive(&sBackpackLock);
            if(sBackpackFrame==snapshot.frame&&sBackpackEpoch==snapshot.body.epoch
                &&sBackpackCarry.PendingSecondGrip(second,carryHands[second])){
                sBackpackCarry.ClaimSecondGrip(second,carryHands,result);
                sBackpackSample=result;
            }
            ReleaseSRWLockExclusive(&sBackpackLock);
        }
    }
#if defined(METRO_PHYSICAL_THROWABLES)
    const bool canGrabJournal = journalOwner < 0
        && sBackpackJournalVisualReady.load(std::memory_order_relaxed);
    const auto journalTip = VRTutorials::Tip::BackpackJournal;
    if (canGrabJournal && result.visible && result.owner >= 0 && !TutorialSeen(journalTip)) {
        sBackpackJournalTutorialAt.store(GetTickCount64(), std::memory_order_relaxed);
        QueueTutorial(journalTip);
    }
    BackpackCarry::Hand journalHands[] = {hands[0], hands[1]};
    float palm[12];
    if(canGrabJournal&&result.owner>=0){
        const unsigned role=unsigned(1-result.owner);
        auto& hand=journalHands[role];
        if(hand.empty&&hand.down&&sBackpackJournalHold.WantsPress(role)&&!(result.consumed&(1u<<role))){
            PhysicalThrowables::HandFrame frame;
            if(GetPhysicalThrowableHand(role!=0,&frame)&&frame.referenceValid){
                NativeVisualReplay::MountMultiply(frame.trackingFromModel,frame.modelFromReference,palm);
                hand.palm=palm;
            }
#if defined(METRO_GAS_MASK_VISUAL)
            const bool filterContact=FilterTakesGrip(snapshot,role!=0,true);
            const bool chargerContact=role==1&&RightChargerContact(snapshot);
            if (filterContact||chargerContact) {
                float inverse[12];
                const bool measured=NativeVisualReplay::MountInverse(result.pose.m,inverse);
                const bool onPage=measured&&(filterContact
                    ? !BackpackJournal::OnFilterBeforePage(inverse,hand.palm)
                    : BackpackJournal::Touch(inverse,hand.palm,true));
                if (!onPage) hand.empty=false;
            }
#endif
        }
    }
    AcquireSRWLockExclusive(&sBackpackLock);
    const bool acquired=sBackpackJournalHold.Update(snapshot.body.epoch,result,journalHands,canGrabJournal);
    const int heldRole = sBackpackJournalHold.Owner();
    sBackpackJournalRole.store(heldRole,std::memory_order_release);
    ReleaseSRWLockExclusive(&sBackpackLock);
    if(acquired)QueueInteractionHaptic(unsigned(heldRole),GameplayHaptics::Interaction::Grip);
    sBackpackHands.store(result.consumed | (heldRole < 0 ? 0u : 1u << heldRole), std::memory_order_relaxed);
#else
    sBackpackHands.store(result.consumed,std::memory_order_relaxed);
#endif
    return result;
}

static bool GetBackpackSample(const EquipmentBody::Frame& body, BackpackCarry::Sample& out)
{
    AcquireSRWLockShared(&sBackpackLock);
    const bool current = sBackpackFrame == G->frame_no && sBackpackEpoch == body.epoch
        && sBackpackSample.visible;
    if (current) out = sBackpackSample;
    ReleaseSRWLockShared(&sBackpackLock);
    return current;
}

bool ConstrainBackpackCarryHand(bool right,float hand[12],float* watch,const float modelGrip[12],bool submitted)
{
    if((sBackpackHands.load(std::memory_order_relaxed)&3)!=3)return false;
    EquipmentSnapshot snapshot;
    BackpackCarry::Sample pack;
    if(!GetEquipmentSnapshot(snapshot)||!GetBackpackSample(snapshot.body,pack)||!pack.twoHanded)return false;
    using namespace NativeVisualReplay;
    float inverse[12],grip[12];
    if(!MountInverse(snapshot.head,inverse))return false;
    const auto point=pack.grips[right?1:0];
    const float scale=TrackingWorldScale(),*eye=G->vrEyeOffsetView[PrimaryRenderEye()];
    float target[3];
    for(unsigned r=0;r<3;++r){
        const unsigned i=4*r;
        target[r]=(inverse[i]*point.x+inverse[i+1]*point.y+inverse[i+2]*point.z+inverse[i+3])
            *scale*(r==2?-1.f:1.f)-eye[r];
    }
    if(submitted){
        if(!MountInverse(G->vrViewCorrection3x4,inverse))return false;
        const float wanted[3]={target[0],target[1],target[2]};
        for(unsigned r=0;r<3;++r){
            const unsigned i=4*r;
            target[r]=inverse[i]*wanted[0]+inverse[i+1]*wanted[1]+inverse[i+2]*wanted[2]+inverse[i+3];
        }
    }
    MountMultiply(hand,modelGrip,grip);
    for(unsigned r=0;r<3;++r){
        const unsigned i=4*r+3;
        const float delta=target[r]-grip[i];
        hand[i]+=delta;
        if(watch)watch[i]+=delta;
    }
    return true;
}

#if defined(METRO_PHYSICAL_THROWABLES)
bool GetBackpackJournalHeldPose(float out[12])
{
    const int role=BackpackJournalHand();
    if(role<0)return false;
    PhysicalThrowables::HandFrame hand;
    if(!GetPhysicalThrowableHand(role!=0,&hand)||!hand.referenceValid)return false;
    float palm[12];
    NativeVisualReplay::MountMultiply(hand.submittedFromModel,hand.modelFromReference,palm);
    AcquireSRWLockShared(&sBackpackLock);
    const bool valid=sBackpackJournalHold.Owner()==role&&sBackpackJournalHold.Pose(palm,hand.epoch,out);
    ReleaseSRWLockShared(&sBackpackLock);
    return valid;
}

static unsigned long long sBackpackGuideEpoch = 0;
static ULONGLONG sBackpackGuideTime = 0;
static float sBackpackGuideDirection[3] = {};

using ReadBackpackGuide = bool (__fastcall *)(const void*, float*);
static bool SampleBackpackGuide(ReadBackpackGuide read, const void* player, float direction[4])
{
    __try { return read(player, direction) && NativeVisualReplay::MountFinite(direction, 3); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void RefreshBackpackCompass()
{
    static thread_local ULONGLONG nextSample = 0;
    const auto now = GetTickCount64();
    if (!G || now < nextSample || !IsGameplayModeActive() || IsJournalPresented()
        || !sBackpackJournalVisualReady.load(std::memory_order_relaxed))
        return;
    AcquireSRWLockShared(&sBackpackLock);
    const auto epoch = sBackpackEpoch;
    const bool open = (sBackpackJournalHold.Owner() >= 0 || sBackpackSample.owner >= 0) && sBackpackSample.visible
        && G->frame_no - sBackpackFrame <= 2;
    ReleaseSRWLockShared(&sBackpackLock);
    if (!open)
        return;
    nextSample = now + 33;

    // This is the same read used by Metro's native journal update. Dispatch
    // here on the input thread so its sector routing can take native references.
    static const auto read = []() -> ReadBackpackGuide {
        const auto* base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
        constexpr BYTE signature[] = {0x4c,0x8b,0xdc,0x55,0x41,0x57,0x48,0x83,0xec,0x68};
        const auto* function = base ? base + 0x1f8130 : nullptr;
        return function && !std::memcmp(function, signature, sizeof(signature))
            ? reinterpret_cast<ReadBackpackGuide>(function) : nullptr;
    }();
    if (!read)
        return;
    void* player = nullptr;
    alignas(16) float direction[4] = {};
    const bool valid = ResolveMetroPlayer(&player) && player && SampleBackpackGuide(read, player, direction);
    AcquireSRWLockExclusive(&sBackpackLock);
    if (sBackpackEpoch == epoch) {
        sBackpackGuideEpoch = epoch;
        sBackpackGuideTime = valid ? now : 0;
        std::memcpy(sBackpackGuideDirection, direction, sizeof(sBackpackGuideDirection));
    }
    ReleaseSRWLockExclusive(&sBackpackLock);
}

bool GetBackpackCompassPose(const float submitted[12], float out[12])
{
    float direction[3] = {};
    AcquireSRWLockShared(&sBackpackLock);
    const bool current = (sBackpackJournalHold.Owner() >= 0 || sBackpackSample.owner >= 0)
        && sBackpackGuideEpoch == sBackpackEpoch
        && GetTickCount64() - sBackpackGuideTime <= 150;
    if (current)
        std::memcpy(direction, sBackpackGuideDirection, sizeof(direction));
    ReleaseSRWLockShared(&sBackpackLock);
    if (!current)
        return false;

    float world[16];
    if (!PhysicalThrowables::SubmittedItemToWorld(G->vrCachedView3x4,
        G->vrViewCorrection3x4, submitted, world, nullptr, true))
        return false;
    float local[3];
    for (unsigned axis = 0; axis < 3; ++axis)
        local[axis] = world[axis * 4] * direction[0] + world[axis * 4 + 2] * direction[2];
    return BackpackCompass::DialTransform(local, out);
}
#endif

bool GetBackpackVisualTransform(float out[12], bool* held)
{
    EquipmentSnapshot snapshot{};
    BackpackCarry::Sample pack;
    if (IsEquipmentCalibrationActive() || !BackpackAvailable()
        || !GetEquipmentSnapshot(snapshot) || !GetBackpackSample(snapshot.body,pack)) return false;
    if (held) *held = pack.owner >= 0;
    return NativeVisualReplay::TrackingModelToHead(snapshot.head, pack.pose.m, TrackingWorldScale(), out);
}

static bool GetAccessibleBackpack(const EquipmentBody::Frame& body,float out[12])
{
    BackpackCarry::Sample pack;
    if (IsEquipmentCalibrationActive() || !GetBackpackSample(body,pack) || pack.owner < 0) return false;
    memcpy(out,pack.pose.m,sizeof(pack.pose.m));
    return true;
}
