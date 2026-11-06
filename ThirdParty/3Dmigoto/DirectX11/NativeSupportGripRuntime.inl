namespace NativeSupportGripRuntime {
using namespace NativeVisualReplay;

struct Receiver {
    const BYTE* weapon = nullptr;
    const BYTE* resource = nullptr;
    unsigned frame = ~0u;
    unsigned generation = 0;
    unsigned recenter = 0;
    unsigned kind = ~0u;
    bool idle = false;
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
    unsigned generation = 0;
    unsigned recenter = 0;
    unsigned left = ~0u;
    unsigned right = ~0u;
    unsigned kind = ~0u;
    std::uint64_t epoch = 0;
    float trackingPoint[3] = {};
};

static Receiver receiver;
static Pose pose;
static SRWLOCK contactLock = SRWLOCK_INIT;
static Contact contact;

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
    if (!native.quiet || native.kind > 2 || native.kind != native.pendingKind
        || native.state != 1 || native.pendingState != 1)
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
        const unsigned root = Root(std::uintptr_t(table) - std::uintptr_t(base), resource[0x89]);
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
        out.generation = StereoTwin::gViewGeneration;
        out.recenter = GetControllerRecenterGeneration();
        out.idle = !weapon[0x708] && !(weapon[0x70a] & 127) && !(weapon[0x70b] & 127);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static bool SameWeapon(const Receiver& a, const Receiver& b)
{
    return a.weapon == b.weapon && a.resource == b.resource && a.kind == b.kind
        && a.generation == b.generation && a.recenter == b.recenter;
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
}

void ObserveNativeSupportHand(unsigned family, const float hand[12], const float* palette)
{
    using namespace NativeSupportGripRuntime;
    receiver = {};
    if (!ReadReceiver(receiver)) return;
    if (!SameWeapon(pose.owner, receiver) || pose.family != family) pose = {};
    if (pose.ready || !receiver.idle || !ControllerGripPose::Rigid(hand)) return;
    const unsigned palmRows[] = {51, 51, 57, 54};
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
    return receiver.frame == G->frame_no && pose.ready && pose.family == family;
}

bool ApplyNativeSupportHand(unsigned family, const float weaponAffine[12], float* palette, float out[12])
{
    using namespace NativeSupportGripRuntime;
    if (!HasNativeSupportHand(family)) return false;
    EquipmentSnapshot snapshot;
    if (!GetEquipmentSnapshot(snapshot, 1) || !snapshot.leftValid || !snapshot.rightValid)
        return false;
    float hand[12], grip[12];
    MountMultiply(receiver.root, pose.receiverFromHand, hand);
    MountMultiply(weaponAffine, hand, hand);
    MountMultiply(hand, pose.modelGrip, grip);
    const float units = GetTrackingWorldScale();
    if (!MountFinite(grip, 12) || !std::isfinite(units) || units <= 0.f) return false;
    float point[3];
    for (unsigned r = 0; r < 3; ++r)
        point[r] = (grip[r * 4 + 3] + G->vrEyeOffsetView[0][r]) / (r == 2 ? -units : units);
    Contact next;
    next.weapon = receiver.weapon;
    next.kind = receiver.kind;
    next.frame = receiver.frame;
    next.generation = receiver.generation;
    next.recenter = snapshot.recenter;
    next.epoch = snapshot.body.epoch;
    next.left = sChargerInputLeftIndex;
    next.right = sHealingInputRightIndex;
    TrackingPoint(snapshot.head, point, next.trackingPoint);
    AcquireSRWLockExclusive(&contactLock);
    contact = next;
    ReleaseSRWLockExclusive(&contactLock);
    if (InterlockedCompareExchangePointer(&sTwoHandGripWeapon, nullptr, nullptr) != receiver.weapon)
        return false;
    memcpy(out, hand, 48);
    memcpy(palette + 4, pose.palette, pose.rows * 4 * sizeof(float));
    return true;
}

static void UpdateNativeSupportGrip(bool held, bool pressed, bool blocked)
{
    using namespace NativeSupportGripRuntime;
    const auto active = InterlockedCompareExchangePointer(&sTwoHandGripWeapon, nullptr, nullptr);
    if (held && !blocked && (pressed || active)) {
        Contact sample;
        AcquireSRWLockShared(&contactLock);
        sample = contact;
        ReleaseSRWLockShared(&contactLock);
        EquipmentSnapshot snapshot;
        if (sample.weapon && G->frame_no - sample.frame <= 1
            && sample.generation == StereoTwin::gViewGeneration
            && GetEquipmentSnapshot(snapshot) && snapshot.leftValid && snapshot.rightValid
            && sample.epoch == snapshot.body.epoch && sample.recenter == snapshot.recenter
            && sample.left == sChargerInputLeftIndex && sample.right == sHealingInputRightIndex
            && StillEquipped(sample)) {
            if (active == sample.weapon) return;
            float grip[12];
            if (pressed && ReadWeaponGraspPose(true, grip)) {
                const float local[] = {grip[3], grip[7], grip[11]};
                float point[3];
                TrackingPoint(snapshot.head, local, point);
                if (ControllerWeaponMount::SupportContact(point, sample.trackingPoint)) {
                    InterlockedExchangePointer(&sTwoHandGripWeapon, const_cast<BYTE*>(sample.weapon));
                    InterlockedIncrement(&sTwoHandGripGeneration);
                    return;
                }
            }
        }
    }
    if (active) InterlockedExchangePointer(&sTwoHandGripWeapon, nullptr);
}
