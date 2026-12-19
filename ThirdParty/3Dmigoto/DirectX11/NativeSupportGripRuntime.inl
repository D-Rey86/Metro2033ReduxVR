namespace NativeSupportGripRuntime {
using namespace NativeVisualReplay;

struct Receiver {
    const BYTE* weapon = nullptr;
    const BYTE* resource = nullptr;
    unsigned frame = ~0u;
    unsigned recenter = 0;
    unsigned kind = ~0u;
    BYTE action = 0;
    bool idle = false;
    bool duplet = false;
    bool longGun = false;
    float root[12] = {};
    float anchor[3] = {};
    bool anchorValid = false;
    bool bastard = false;
};

struct Pose {
    Receiver owner;
    unsigned family = ~0u;
    unsigned rows = 0;
    bool ready = false;
    float receiverFromHand[12] = {};
    float modelGrip[12] = {};
    float palette[72 * 4] = {};
};

struct Contact {
    const BYTE* weapon = nullptr;
    unsigned frame = ~0u;
    unsigned recenter = 0;
    unsigned left = ~0u;
    unsigned right = ~0u;
    unsigned kind = ~0u;
    std::uint64_t epoch = 0;
    float trackingPoint[3] = {};
    bool revolver = false;
    bool duplet = false;
    float dupletFromHead[12] = {};
};

static Receiver receiver;
static Pose pose;
static constexpr unsigned palmRows[] = {51, 51, 57, 54};
static SRWLOCK contactLock = SRWLOCK_INIT;
static Contact contact;
static LONG dupletGripGeneration = -1;
static float dupletGrip[12];

static unsigned Root(std::uintptr_t table, unsigned bones)
{
    switch (table) {
    case 0xa454a0: return bones == 52 ? 0u : ~0u; // Kalash, extended, AKSU
    case 0xa41b90: return bones == 42 ? 37u : ~0u; // Bastard
    case 0xa4ff50: return bones == 41 ? 0u : ~0u; // VSV
    case 0xa5d970: return bones == 61 ? 55u : ~0u; // Kalash 2012
    case 0xa769f0: return bones == 27 ? 20u : ~0u; // Duplet
    case 0xa7a460: return bones == 26 ? 22u : ~0u; // Revolver
    case 0xa72fe0: return bones == 24 ? 23u : bones == 25 ? 21u : ~0u; // Shambler, Bigun
    case 0xa7dd60: return bones == 23 ? 18u : ~0u; // Abzats
    case 0xa64450: return bones == 28 ? 0u : ~0u; // Tikhar
    case 0xa67ec0: return bones == 17 ? 0u : ~0u; // Helsing
    case 0xa81990: return bones == 32 ? 0u : ~0u; // Hellbreath
    case 0xa6f4b0: return bones == 37 ? 29u : ~0u; // Flamethrower
    default: return ~0u;
    }
}

static const BYTE* EquippedWeapon(const WeaponNativeSnapshot& native, const BYTE* player)
{
    if (native.kind > 2 || native.kind != native.pendingKind ||
        native.state != 1 || native.pendingState != 1 || !native.settled)
        return nullptr;
    const unsigned pools[] = {1, 2, 16};
    const auto equipment = static_cast<const BYTE*>(native.equipment);
    const unsigned pool = pools[native.kind];
    const auto item = *reinterpret_cast<const BYTE* const*>(equipment + 0x38 + 8 * pool);
    if (!item || item[0xaa] != pool) return nullptr;
    const auto weapon = item - 0x430;
    if (native.quiet || PracticeAllowsHeldWeapon(native)) return weapon;
    const auto base = WeaponLocomotionNative::base;
    if (native.kind == 0 && ExhibitionTrainingPair(base, player, native)) return weapon;
    // The original training loan also works before the pair is complete.
    return native.kind == 1 && base && *reinterpret_cast<const BYTE* const*>(weapon) == base + 0xa41b90
        && *reinterpret_cast<const WORD*>(weapon + 0x108) == 64777 && weapon[0xbe0]
        && TrainingAllowsHeldModel(base, player, equipment, *reinterpret_cast<const WORD*>(equipment + 0x6a0))
        ? weapon : nullptr;
}

// The HUD meshes use signed vertex coordinates with 12 game units per
// 32768 steps. These are centres of the measured front sections in bind
// space. The paired model uses the midpoint of both sections. Root() must
// have matched the native type and rig before a sample is admitted.
static bool ModelAnchor(unsigned bones, const BYTE* model, const float gun[12],
    const float* skin, Receiver& out)
{
    const float* transform = out.root;
    float special[12];
    float x, y, z;
    switch (bones) {
    case 52: {
        // Both variants share a skeleton and a native type. Resolve only
        // when the same HUD model cache used by the sight code changes.
        if (model != WeaponLocomotionNative::cache[1].model) return false;
        const char* id=CurrentHudSightModel();
        if (!id) return false;
        if (!strcmp(id,"dynamic/hud/weapon/ak/ak")) z=1298;
        else if (!strcmp(id,"dynamic/hud/weapon/aksu/aksu")) z=747;
        else return false;
        x=-.5f; y=14; break;
    }
    case 61: x=-.5f; y=2.5f; z=1090; break;
    case 41: x=-1.5f; y=69; z=1412; break;
    case 42: x=-.5f; y=-1; z=1339; break;
    case 26: x=-.5f; y=274; z=513; break;
    case 27: x=-.5f; y=271; z=1383; break;
    case 24: x=0; y=212; z=1616; break;
    case 25:
        // This portion of the animated Bigun mesh uses a separate joint.
        if (!ControllerGripPose::Rigid(skin + 22*36 + 12)) return false;
        MountMultiply(gun,skin + 22*36 + 12,special);
        transform=special;
        x=-.5f; y=177; z=1191; break;
    case 23: x=-.5f; y=116; z=2462; break;
    case 28: x=-1.5f; y=-72.5f; z=2179; break;
    case 17: x=2.5f; y=197; z=1442; break;
    case 32: x=-.5f; y=163.5f; z=2472; break;
    case 37: x=2.5f; y=126.5f; z=2920; break;
    default: return false;
    }
    constexpr float unit=3.f/8192.f;
    const float local[]={x*unit,y*unit,z*unit};
    TrackedLaserOrigin::Point(transform,local,out.anchor);
    return MountFinite(out.anchor,3);
}

static bool ReadReceiver(Receiver& out)
{
    void* player = nullptr;
    WeaponNativeSnapshot native = {};
    const auto base = WeaponLocomotionNative::base;
    if (!base || !G->vrCachedViewValid || !ResolveMetroPlayer(&player)
        || !ReadWeaponNative(player, &native, base))
        return false;
    __try {
        const auto weapon = EquippedWeapon(native, static_cast<const BYTE*>(player));
        if (!weapon) return false;
        const auto hud = static_cast<const BYTE*>(WeaponLocomotionNative::cache[1].hud);
        if (!hud || *reinterpret_cast<const BYTE* const*>(hud + 0x110) != weapon + 8
            || (*reinterpret_cast<const BYTE* const* const*>(hud))[0x68 / 8] != base + 0x2b4070)
            return false;
        const auto ref = *reinterpret_cast<const BYTE* const*>(hud + 8);
        const auto model = ref ? *reinterpret_cast<const BYTE* const*>(ref) : nullptr;
        const auto resource = model ? *reinterpret_cast<const BYTE* const*>(model + 8) : nullptr;
        if (!resource) return false;
        const auto table = *reinterpret_cast<const BYTE* const*>(weapon);
        const auto weaponType = std::uintptr_t(table) - std::uintptr_t(base);
        const unsigned root = Root(weaponType, resource[0x89]);
        const auto skin = *reinterpret_cast<const float* const*>(resource + 0x50);
        if (root == ~0u || !skin || !ControllerGripPose::Rigid(skin + root * 36 + 12))
            return false;
        float world[12], inverse[12], nativeView[12], gun[12];
        const auto nativeWorld = reinterpret_cast<const float*>(hud + 0x80);
        for (unsigned r = 0; r < 3; ++r)
            for (unsigned c = 0; c < 4; ++c)
                world[r * 4 + c] = nativeWorld[c * 4 + r];
        if (!MountInverse(G->vrViewCorrection3x4, inverse)) return false;
        MountMultiply(inverse, G->vrCachedView3x4, nativeView);
        MountMultiply(nativeView, world, gun);
        MountMultiply(gun, skin + root * 36 + 12, out.root);
        if (!ControllerGripPose::Rigid(out.root)) return false;
        out.weapon = weapon;
        out.resource = resource;
        out.anchorValid = ModelAnchor(resource[0x89],model,gun,skin,out);
        out.bastard = resource[0x89] == 42; // type and rig validated by Root above
        out.kind = native.kind;
        out.frame = G->frame_no;
        out.recenter = GetControllerRecenterGeneration();
        out.action = weapon[0x708];
        out.idle = !out.action && !(weapon[0x70a] & 127) && !(weapon[0x70b] & 127);
        out.duplet = weaponType == 0xa769f0;
        out.longGun = weaponType != 0xa7a460;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static bool SameWeapon(const Receiver& a, const Receiver& b)
{
    // The idle pose is receiver-relative. Stereo view allocations can change
    // every frame while this weapon and its native model stay equipped.
    return a.weapon == b.weapon && a.resource == b.resource && a.kind == b.kind
        && a.recenter == b.recenter;
}

static bool StillEquipped(const Contact& sample)
{
    void* player = nullptr;
    WeaponNativeSnapshot native = {};
    if (!ResolveMetroPlayer(&player) || !ReadWeaponNative(player, &native, WeaponLocomotionNative::base))
        return false;
    __try {
        return native.kind == sample.kind && EquippedWeapon(native, static_cast<const BYTE*>(player)) == sample.weapon;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void TrackingPoint(const float head[12], const float local[3], float point[3])
{
    for (unsigned r = 0; r < 3; ++r)
        point[r] = head[r * 4] * local[0] + head[r * 4 + 1] * local[1]
            + head[r * 4 + 2] * local[2] + head[r * 4 + 3];
}

static bool ControllerGrip(bool left, float grip[12])
{
    return GetControllerAttachmentPoseHeadRelative(left, ControllerGripPose::Space::OpenXRGrip, grip)
        || GetControllerAttachmentPoseHeadRelative(left, ControllerGripPose::Space::HandGrip, grip);
}

static bool SupportPoint(const Contact& sample, const EquipmentSnapshot& snapshot, const float grip[12])
{
    const float local[] = {grip[3], grip[7], grip[11]};
    float point[3];
    TrackingPoint(snapshot.head, local, point);
    return ControllerWeaponMount::SupportContact(point, sample.trackingPoint);
}

static bool PalmOnSupport(const EquipmentSnapshot& snapshot, const void* weapon)
{
    Contact sample;
    AcquireSRWLockShared(&contactLock);
    sample = contact;
    ReleaseSRWLockShared(&contactLock);
    if (!weapon || sample.weapon != weapon || sample.duplet || G->frame_no - sample.frame > 1
        || sample.epoch != snapshot.body.epoch || sample.recenter != snapshot.recenter
        || sample.left != sChargerInputLeftIndex || sample.right != sHealingInputRightIndex)
        return false;
    float grip[12];
    return ReadWeaponGraspPose(true, grip) && SupportPoint(sample, snapshot, grip);
}

static DupletGraspContact DupletPoint(const Contact& sample, const float grip[12])
{
    const float units = GetTrackingWorldScale();
    const auto* local = sample.dupletFromHead;
    const float inHead[] = {grip[3] * units, grip[7] * units, -grip[11] * units};
    DupletGraspContact grasp;
    for (unsigned r = 0; r < 3; ++r)
        grasp.point[r] = local[r * 4] * inHead[0] + local[r * 4 + 1] * inHead[1]
            + local[r * 4 + 2] * inHead[2] + local[r * 4 + 3];
    const float inverseScale = std::sqrt(local[0] * local[0] + local[1] * local[1] + local[2] * local[2]);
    grasp.unitsPerMetre = units * inverseScale;
    if (!MountFinite(grasp.point, 3) || !std::isfinite(grasp.unitsPerMetre) || grasp.unitsPerMetre <= 0.f)
        return {};
    grasp.weapon = sample.weapon;
    return grasp;
}
}

// Called on the render thread immediately after ObserveNativeSupportHand.
// A missing or rejected HUD draw must not reuse a previous model's position.
static bool ObservedModelAnchor(float out[3]) {
    const auto& current = NativeSupportGripRuntime::receiver;
    if (!current.anchorValid || current.frame!=G->frame_no) return false;
    memcpy(out,current.anchor,sizeof(current.anchor));
    return true;
}

bool GetBastardCoolingTranslation(float delta[3])
{
    const auto& current = NativeSupportGripRuntime::receiver;
    if (!current.bastard || !current.anchorValid || current.frame != G->frame_no) return false;
    MuzzleParticleProfile::CoolingTranslation(current.root, current.anchor, delta);
    return true;
}

void ObserveNativeSupportHand(unsigned family, const float hand[12], const float* palette)
{
    using namespace NativeSupportGripRuntime;
    receiver = {};
    if (!ReadReceiver(receiver)) return;
    if (!SameWeapon(pose.owner, receiver) || pose.family != family) pose = {};
    if (receiver.duplet || pose.ready || !receiver.idle || !ControllerGripPose::Rigid(hand)) return;
    const unsigned leftRows[] = {54, 60, 69, 63};
    if (family >= ARRAYSIZE(palmRows)) return;
    Pose next;
    next.owner = receiver;
    next.family = family;
    next.rows = leftRows[family];
    float inverse[12];
    if (!MountInverse(receiver.root, inverse)
        || !ControllerHandMount::ModelFromGrip(palette, 964, palmRows[family], true, next.modelGrip))
        return;
    MountMultiply(inverse, hand, next.receiverFromHand);
    if (!ControllerGripPose::Rigid(next.receiverFromHand)) return;
    memcpy(next.palette, palette + 4, next.rows * 4 * sizeof(float));
    // Two coherent idle samples reject the first frame of a draw or holster.
    if (pose.family == family && G->frame_no - pose.owner.frame == 1) {
        float before[12], after[12];
        MountMultiply(pose.receiverFromHand, pose.modelGrip, before);
        MountMultiply(next.receiverFromHand, next.modelGrip, after);
        next.ready = ControllerWeaponMount::SupportPoseSettled(before, after);
    }
    pose = next;
}

bool HasNativeSupportHand(unsigned family)
{
    using namespace NativeSupportGripRuntime;
    return receiver.frame == G->frame_no && (receiver.duplet || (pose.ready && pose.family == family));
}

bool ApplyNativeSupportHand(unsigned family, const float weaponAffine[12], float gunScale, float* palette, float out[12])
{
    using namespace NativeSupportGripRuntime;
    if (!HasNativeSupportHand(family)) return false;
    EquipmentSnapshot snapshot;
    if (!GetEquipmentSnapshot(snapshot, 1) || !snapshot.leftValid || !snapshot.rightValid)
        return false;
    const float units = GetTrackingWorldScale();
    if (!std::isfinite(units) || units <= 0.f) return false;
    const auto* eye = G->vrEyeOffsetView[VRPose::PrimaryRenderEye()];
    Contact next;
    next.weapon = receiver.weapon;
    next.revolver = !receiver.longGun;
    next.kind = receiver.kind;
    next.frame = receiver.frame;
    next.recenter = snapshot.recenter;
    next.epoch = snapshot.body.epoch;
    next.left = sChargerInputLeftIndex;
    next.right = sHealingInputRightIndex;
    float hand[12];
    float dupletReceiver[12];
    if (receiver.duplet) {
        float inHead[12];
        MountMultiply(weaponAffine, receiver.root, dupletReceiver);
        memcpy(inHead, dupletReceiver, sizeof(inHead));
        for (unsigned r = 0; r < 3; ++r)
            inHead[r * 4 + 3] += eye[r];
        if (!MountInverse(inHead, next.dupletFromHead)) return false;
        next.duplet = true;
    } else {
        float grip[12], point[3];
        MountMultiply(receiver.root, pose.receiverFromHand, hand);
        MountMultiply(weaponAffine, hand, hand);
        MountMultiply(hand, pose.modelGrip, grip);
        if (!MountFinite(grip, 12)) return false;
        for (unsigned r = 0; r < 3; ++r)
            point[r] = (grip[r * 4 + 3] + eye[r]) / (r == 2 ? -units : units);
        TrackingPoint(snapshot.head, point, next.trackingPoint);
    }
    AcquireSRWLockExclusive(&contactLock);
    contact = next;
    ReleaseSRWLockExclusive(&contactLock);
    if (receiver.longGun) QueueTutorial(VRTutorials::Tip::SupportGrip);
    if (InterlockedCompareExchangePointer(&sTwoHandGripWeapon, nullptr, nullptr) != receiver.weapon)
        return false;
    if (next.duplet) {
        float modelGrip[12], inverseGrip[12];
        if (family >= ARRAYSIZE(palmRows) || !ControllerHandMount::ModelFromGrip(palette, 964, palmRows[family], true, modelGrip)
            || !MountInverse(modelGrip, inverseGrip)) return false;
        const LONG generation = InterlockedCompareExchange(&sTwoHandGripGeneration, 0, 0);
        if (dupletGripGeneration != generation) {
            float inverseReceiver[12], renderedGrip[12];
            if (!MountInverse(dupletReceiver, inverseReceiver)) return false;
            MountMultiply(out, modelGrip, renderedGrip);
            MountMultiply(inverseReceiver, renderedGrip, dupletGrip);
            if (!MountFinite(dupletGrip, 12)) return false;
            // Preserve the wrist angle at contact. Pin the anatomical grip to
            // the fore-end while the user's tracked finger pose is still live.
            const auto* centre = ManualReloadDuplet::ForeEndGrip();
            for (unsigned r = 0; r < 3; ++r) dupletGrip[r * 4 + 3] = centre[r];
            dupletGripGeneration = generation;
        }
        MountMultiply(dupletReceiver, dupletGrip, hand);
        MountMultiply(hand, inverseGrip, out);
        return true;
    }
    if (UsesOriginalLeftHandWeaponOrientation() && !ReversesWinding(hand))
        ReflectLocalX(hand, pose.modelGrip[3]);
    // The authored support hand inherits the receiver scale. Keep its
    // socket and animation, but restore hand size around the same palm.
    // Duplet above already captures the scaled tracked hand at contact.
    const auto& size = VRMenu::GetSettings();
    if (size.handScale != gunScale)
        ControllerWeaponMount::ResizeAtPalm(hand,pose.modelGrip[3],pose.modelGrip[7],
            pose.modelGrip[11],size.handScale/gunScale);
    memcpy(out, hand, 48);
    memcpy(palette + 4, pose.palette, pose.rows * 4 * sizeof(float));
    return true;
}

static DupletGraspContact ReadDupletGraspContact()
{
    using namespace NativeSupportGripRuntime;
    Contact sample;
    AcquireSRWLockShared(&contactLock);
    sample = contact;
    ReleaseSRWLockShared(&contactLock);
    if (!sample.duplet || !sample.weapon || G->frame_no - sample.frame > 1
        || sample.left != sChargerInputLeftIndex || sample.right != sHealingInputRightIndex) return {};
    EquipmentSnapshot snapshot;
    float grip[12];
    return GetEquipmentSnapshot(snapshot) && snapshot.leftValid && snapshot.rightValid
        && sample.epoch == snapshot.body.epoch && sample.recenter == snapshot.recenter
        && ReadWeaponGraspPose(true, grip) ? DupletPoint(sample, grip) : DupletGraspContact{};
}

static void UpdateNativeSupportGrip(bool held, bool pressed, bool blocked, const DupletGraspContact& dupletGrasp)
{
    using namespace NativeSupportGripRuntime;
    const auto active = InterlockedCompareExchangePointer(&sTwoHandGripWeapon, nullptr, nullptr);
    if (held && !blocked) {
        Contact sample;
        AcquireSRWLockShared(&contactLock);
        sample = contact;
        ReleaseSRWLockShared(&contactLock);
        EquipmentSnapshot snapshot;
        if (sample.weapon && G->frame_no - sample.frame <= 1
            && GetEquipmentSnapshot(snapshot) && snapshot.leftValid && snapshot.rightValid
            && sample.epoch == snapshot.body.epoch && sample.recenter == snapshot.recenter
            && sample.left == sChargerInputLeftIndex && sample.right == sHealingInputRightIndex) {
            // The squeeze and the palm contact can arrive on different frames.
            // Keep checking an unclaimed held grip against the live socket.
            bool touching = active == sample.weapon;
            if (!touching) {
                float grip[12];
                if (sample.duplet) {
                    auto grasp = dupletGrasp;
                    if (!pressed && ReadWeaponGraspPose(true, grip))
                        grasp = DupletPoint(sample, grip);
                    touching = grasp.weapon == sample.weapon
                        && ManualReloadDuplet::NearForeEndGrip(grasp.point,
                            ControllerWeaponMount::DupletSupportReach * grasp.unitsPerMetre);
                } else if (ReadWeaponGraspPose(true, grip)) {
                    touching = SupportPoint(sample, snapshot, grip);
                    // Rotating a controller offsets its rendered palm from its
                    // grip centre. Accept either, comparing like spaces only.
                    float dominant[12];
                    if (!touching && sample.revolver && ReadWeaponGraspPose(false, dominant))
                        touching = ControllerWeaponMount::AdjacentPalms(grip, dominant);
                    if (!touching && ControllerGrip(true, grip)) {
                        touching = SupportPoint(sample, snapshot, grip)
                            || (sample.revolver && ControllerGrip(false, dominant)
                                && ControllerWeaponMount::AdjacentPalms(grip, dominant));
                    }
                }
            }
            if (touching && StillEquipped(sample)
#if defined(METRO_MANUAL_RELOAD)
                && (!sample.duplet || !VRMenu::ManualReloadActive() || !DupletActionOpen(sample.weapon))
#endif
                ) {
                if (active != sample.weapon) {
                    sSupportVisualOnly.store(sample.revolver, std::memory_order_release);
                    InterlockedExchangePointer(&sTwoHandGripWeapon, const_cast<BYTE*>(sample.weapon));
                    InterlockedIncrement(&sTwoHandGripGeneration);
                }
                return;
            }
        }
    }
    if (active) InterlockedExchangePointer(&sTwoHandGripWeapon, nullptr);
}
