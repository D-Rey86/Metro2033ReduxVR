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
    bool duplet = false;
    float dupletFromHead[12] = {};
};

static Receiver receiver;
static Pose pose;
static Receiver scopedGripOwner;
static float scopedReceiverGrip[3];
static bool scopedRecovering = false;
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

static const BYTE* EquippedWeapon(const WeaponNativeSnapshot& native)
{
    if (native.kind > 2 || native.kind != native.pendingKind ||
        native.state != 1 || native.pendingState != 1 ||
        (!native.quiet && !PracticeAllowsHeldWeapon(native)))
        return nullptr;
    const unsigned pools[] = {1, 2, 16};
    const auto equipment = static_cast<const BYTE*>(native.equipment);
    const unsigned pool = pools[native.kind];
    const auto item = *reinterpret_cast<const BYTE* const*>(equipment + 0x38 + 8 * pool);
    return item && item[0xaa] == pool ? item - 0x430 : nullptr;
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
        const auto weapon = EquippedWeapon(native);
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
        return native.kind == sample.kind && EquippedWeapon(native) == sample.weapon;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void TrackingPoint(const float head[12], const float local[3], float point[3])
{
    for (unsigned r = 0; r < 3; ++r)
        point[r] = head[r * 4] * local[0] + head[r * 4 + 1] * local[1]
            + head[r * 4 + 2] * local[2] + head[r * 4 + 3];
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

void ObserveNativeSupportHand(unsigned family, const float hand[12], const float* palette,
    float primaryPalm[12])
{
    using namespace NativeSupportGripRuntime;
    receiver = {};
    if (!ReadReceiver(receiver)) {
        scopedGripOwner = {};
        scopedRecovering = false;
        return;
    }
    // Metro's scope firing clip can send the right palm to its hip-fire
    // location while the scoped receiver stays in place. Anchor the mount
    // to the grip relative to the receiver, keeping its live recoil and pose.
    constexpr BYTE scopedIdle = 3, scopedFire = 7;
    const bool scoped = InterlockedCompareExchange(&sVisualScopeADSActive, 0, 0) != 0;
    const bool sameGrip = SameWeapon(scopedGripOwner, receiver)
        && receiver.frame - scopedGripOwner.frame <= 1;
    if (scoped && (receiver.action == scopedIdle || receiver.action == scopedFire)) {
        scopedRecovering = sameGrip && (scopedRecovering || receiver.action == scopedFire);
        float inverse[12], grip[12];
        const bool haveGrip = MountInverse(receiver.root, inverse);
        if (haveGrip) {
            MountMultiply(inverse, primaryPalm, grip);
            // A return to the idle state precedes the palm blending back
            // onto the grip. Keep the established point across that blend.
            if (scopedRecovering && receiver.action == scopedIdle) {
                float error = 0.f;
                for (unsigned i = 0; i < 3; ++i) {
                    const float delta = grip[4*i+3] - scopedReceiverGrip[i];
                    error += delta*delta;
                }
                scopedRecovering = error > .006f*.006f;
            }
        }
        if (scopedRecovering) {
            for (unsigned i = 0; i < 3; ++i)
                primaryPalm[4*i+3] = receiver.root[4*i+3] + receiver.root[4*i]*scopedReceiverGrip[0]
                    + receiver.root[4*i+1]*scopedReceiverGrip[1] + receiver.root[4*i+2]*scopedReceiverGrip[2];
            scopedGripOwner.frame = receiver.frame;
        } else if (receiver.action == scopedIdle && haveGrip) {
            for (unsigned i = 0; i < 3; ++i)
                scopedReceiverGrip[i] = grip[4*i+3];
            scopedGripOwner = receiver;
        }
    } else {
        scopedGripOwner = {};
        scopedRecovering = false;
    }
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

bool ApplyNativeSupportHand(unsigned family, const float weaponAffine[12], float* palette, float out[12])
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
                    const float local[] = {grip[3], grip[7], grip[11]};
                    float point[3];
                    TrackingPoint(snapshot.head, local, point);
                    touching = ControllerWeaponMount::SupportContact(point, sample.trackingPoint);
                }
            }
            if (touching && StillEquipped(sample)
#if defined(METRO_MANUAL_RELOAD)
                && (!sample.duplet || !VRMenu::ManualReloadActive() || !DupletActionOpen(sample.weapon))
#endif
                ) {
                if (active != sample.weapon) {
                    InterlockedExchangePointer(&sTwoHandGripWeapon, const_cast<BYTE*>(sample.weapon));
                    InterlockedIncrement(&sTwoHandGripGeneration);
                }
                return;
            }
        }
    }
    if (active) InterlockedExchangePointer(&sTwoHandGripWeapon, nullptr);
}
