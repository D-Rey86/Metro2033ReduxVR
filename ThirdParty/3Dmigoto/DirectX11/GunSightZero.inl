// Per-gun sight zero (2026-12-10). Included inside namespace VRPose after
// NativeWeaponLocomotion.inl, whose CWeaponHUD hook records the held gun's
// HUD model.
//
// Each row is the full model-frame yaw/pitch (degrees) of one gun's sight
// line relative to the native view-model barrel axis that
// GetWeaponRotationDelta produces. It replaces the single global trim
// (kModelBarrelYaw 0.27 deg, pitch 0), which put impacts and the reticle
// 0.2-0.8 deg away from most guns' iron sights.
//
// sight -1 = iron sights (rear-sight centre to front-sight tip). 0, 1, 2 =
// the collimated REFLEX, COMPACT REFLEX and NIGHT VISION sights of
// CollimatedReticle::kSights: their dots sit 0.1-0.5 deg from the iron line,
// so while one of them is drawn on the held gun its own direction is used.
// 3, 4, 5 = the collimated 2X, 4X and Tikhar 2X SCOPE crosshairs.
// A gun or sight without a row keeps the global trim.
//
// Measured in the xr-sim OpenXR runtime: iron sights by stereo triangulation
// of their tritium dots and bars, collimated dots directly (they sit at
// infinity), both against the mod reticle, several hand poses per gun
// (Builds/iron-sights-20261210/measurements.md). +yaw is right, +pitch up.
namespace GunSightZero {

struct Entry { const char* model; int sight; float yawDegrees, pitchDegrees; };

static const Entry kEntries[] = {
#include "GunSightZeroTable.h"
};

// The held gun's HUD model name, resolved once per HUD/model object. The HUD
// hook runs on the game thread; shots and the reticle read it from other
// threads, so the cached result is guarded.
static SRWLOCK lock = SRWLOCK_INIT;
static const void* resolvedHud = nullptr;
static const void* resolvedModel = nullptr;
static const char* resolvedName = nullptr; // a kEntries model string, or null

// The collimated sight most recently drawn on the held gun (render thread).
static volatile LONG sightKind = -1;
static volatile LONG sightFrame = -1;
static const unsigned kSightHoldFrames = 90;

static const char* ResolveModel(const void* model) {
    char name[96] = {};
    __try {
        const auto* resource = *reinterpret_cast<const BYTE* const*>(static_cast<const BYTE*>(model) + 8);
        const auto* visual = resource ? *reinterpret_cast<const BYTE* const*>(resource + 0x40) : nullptr;
        const auto* token = visual ? *reinterpret_cast<const BYTE* const*>(visual + 0x10) : nullptr;
        if (!token) return nullptr;
        unsigned i = 0;
        for (; i + 1 < sizeof(name); ++i) {
            const BYTE ch = token[0x14 + i];
            if (!ch) break;
            if (ch < 32 || ch > 126) return nullptr;
            name[i] = ch == '\\' ? '/' : char(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
        }
        if (i + 1 >= sizeof(name)) return nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    const char* found = nullptr;
    for (const auto& entry : kEntries)
        if (!strcmp(name, entry.model)) { found = entry.model; break; }
#if defined(METRO_SIGHT_CAPTURE)
    LogInfo("VRPose sight zero: held model '%s'%s\n", name, found ? "" : " (no zero, global trim)");
#endif
    return found;
}

}

void NoteCollimatedSightDraw(int sight)
{
    InterlockedExchange(&GunSightZero::sightKind, sight);
    InterlockedExchange(&GunSightZero::sightFrame, LONG(G->frame_no));
}

// Only resolve the held receiver on a HUD asset change. Attachments and
// other members of the Kalash family keep their original proportions.
static void RefreshGunSizeFactor(const void* model)
{
    const char* name = GunSightZero::ResolveModel(model);
    const float factor = name && !strcmp(name, "dynamic/hud/weapon/ak/ak") ? 1.12f
        : name && !strcmp(name, "dynamic/hud/weapon/tihar/tihar") ? 0.90f : 1.f;
    sGunSizeFactor.store(factor, std::memory_order_relaxed);
}

static const char* CurrentHudSightModel()
{
    using namespace GunSightZero;
    const void* hud = WeaponLocomotionNative::cache[1].hud;
    const void* model = WeaponLocomotionNative::cache[1].model;
    if (!hud || !model) return nullptr;
    const char* name;
    AcquireSRWLockShared(&lock);
    const bool cached = resolvedHud == hud && resolvedModel == model;
    name = resolvedName;
    ReleaseSRWLockShared(&lock);
    if (!cached) {
        name = ResolveModel(model);
        AcquireSRWLockExclusive(&lock);
        resolvedHud = hud;
        resolvedModel = model;
        resolvedName = name;
        ReleaseSRWLockExclusive(&lock);
    }
    return name;
}

static bool CurrentRevolverIrons() {
    using namespace GunSightZero;
    const LONG drawn=InterlockedCompareExchange(&sightFrame,0,0);
    if(drawn>=0 && unsigned(G->frame_no)-unsigned(drawn)<kSightHoldFrames)return false;
    const char* name=CurrentHudSightModel();
    return name&&!strcmp(name,"dynamic/hud/weapon/revolver/a_revolver");
}

static bool CurrentGunSightZero(float &yaw, float &pitch, HipReference* ref)
{
    using namespace GunSightZero;
    const LONG drawn = InterlockedCompareExchange(&sightFrame, 0, 0);
    const int sight = drawn >= 0 && unsigned(G->frame_no) - unsigned(drawn) < kSightHoldFrames
        ? int(InterlockedCompareExchange(&sightKind, 0, 0)) : -1;
#if defined(METRO_WEAPON_HOLSTER)
    if (sight == 4 && IsAiming() && GetRequestedScopeMagnification() > 3.f) {
        AcquireSRWLockShared(&sNativeWeaponAffineLock);
        const bool live = sHellbreathLens.valid && sNativeWeaponAffineValid
            && sHellbreathLens.generation == sNativeWeaponAffineGeneration
            && unsigned(G->frame_no) - sHellbreathLens.frame <= 2;
        if (live) {
            yaw = sHellbreathLens.yaw;
            pitch = sHellbreathLens.pitch;
            // Each lens magnifies that eye's own image about the optical axis.
            // Shift the native group to that pupil, preserving individual offsets.
            const auto& view = ref && ref->grouped ? ref->draw : sTrackedView;
            if (ref && ref->sighted && view.Current(G->frame_no)) {
                static const float identity[12] = {1,0,0,0, 0,1,0,0, 0,0,1,0};
                ref->Resolve(G->vrEyeOffsetView[sHellbreathLens.eye], identity,
                    view.matrix, view.eye, true);
            }
        }
        ReleaseSRWLockShared(&sNativeWeaponAffineLock);
        if (live) return true;
    }
#endif
    const char* name=CurrentHudSightModel();
    if (!name) return false;
    // A magnifying scope (kSights 3-5) without its own row keeps the gun's
    // iron-sight row, as before the scopes were collimated.
    bool haveSightRow = false;
    for (const auto& entry : kEntries)
        if (entry.model == name && entry.sight == sight) { haveSightRow = true; break; }
    const int rowSight = sight >= 3 && !haveSightRow ? -1 : sight;
    for (const auto& entry : kEntries) {
        if (entry.model != name || entry.sight != rowSight) continue;
        static const float kDegreesToRadians = 0.01745329252f;
        yaw = entry.yawDegrees * kDegreesToRadians;
        pitch = entry.pitchDegrees * kDegreesToRadians;
        return true;
    }
    return false;
}
