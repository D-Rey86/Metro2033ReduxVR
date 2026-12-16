#pragma once

// Camera metadata only. Never writes a Metro camera or a command buffer.
// The native adapter must serialize Record/TakeReplay and assign epochs at
// actual ownership transitions. No locks are held while executing Metro code.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

namespace NativeCameraCredits {

// Shared by gameplay camera damping and the world-list visibility bound.
constexpr float MaxShake = 0.10f;

struct Credit {
    uint64_t epoch;
    uint64_t generation;
    float nativeView[16];
    float yaw;
    float pitch;
    bool valid;
    bool authored;
    bool addTrackedPitch;
    bool trackPitchOnly;
    bool freeLook;
    bool followScene;
    float freeLookYaw;
    int32_t snapSerial;
    float snapRadians;
};

struct Command {
    unsigned payloadOffset;
    Credit credit;
};

// Only compare opaque motion records. No game pointer is retained for dereference.
struct ShotSample {
    uintptr_t actor, motion;
    unsigned frame;
    unsigned char state;
    float position[3], forward[3];
    bool entryDirection;
};

inline bool HunterPhotoView(const float* v)
{
    return fabsf(v[2] + 1.f) < 1e-5f && fabsf(v[6]) < 1e-5f && fabsf(v[10]) < 1e-5f;
}

// A pan may travel a long way. A scripted turn may face backwards. Neither
// alone is a cut. Require a locked outgoing shot, the same camera attachment,
// a native motion and state change, and a simultaneous teleport and reversal.
struct ShotHistory {
    ShotSample previous = {};
    unsigned locked = 0;
    bool hunterPhoto = false;

    // Metro sometimes recycles the motion record in place. Only the named
    // Hunter opening has a verified pair of native directions in this case.
    bool HunterCut(bool opening, const float* v)
    {
        const bool fromPhoto = hunterPhoto;
        hunterPhoto = opening && HunterPhotoView(v);
        return fromPhoto && opening && fabsf(v[2] - .96635294f) < 1e-5f
            && fabsf(v[6] - .15731585f) < 1e-5f && fabsf(v[10] - .20350361f) < 1e-5f;
    }

    bool Update(const ShotSample& next)
    {
        const bool adjacent = next.actor && next.motion && previous.motion
            && next.actor == previous.actor && next.frame - previous.frame <= 1;
        bool cut = false;
        if (adjacent && locked >= 3 && !previous.state && next.state == 1
            && next.motion != previous.motion) {
            const float* a = previous.forward;
            const float* b = next.forward;
            const float horizontal = a[0]*b[0] + a[2]*b[2];
            const float dx = next.position[0] - previous.position[0];
            const float dy = next.position[1] - previous.position[1];
            const float dz = next.position[2] - previous.position[2];
            cut = dx*dx + dy*dy + dz*dz > 1.f && horizontal < 0.f
                && horizontal + a[1]*b[1] < 0.f;
        }
        if (!adjacent || previous.motion != next.motion || previous.state != next.state
            || memcmp(previous.forward, next.forward, sizeof(next.forward)) != 0)
            locked = 0;
        else if (next.frame != previous.frame && locked < 3)
            ++locked;
        previous = next;
        return cut;
    }
};

// At detach Metro updates the gameplay forward vector before blending it
// into the published view. Keep only the identity and timing of that blend.
struct GameplayBlend {
    uintptr_t camera;
    float elapsed, duration;
    float x, y, z;

    bool Valid() const
    {
        const float norm = x*x + y*y + z*z;
        return camera && elapsed >= 0 && isfinite(elapsed) && duration > 0 && isfinite(duration)
            && fabsf(norm - 1.f) < .001f && x*x + z*z > 1e-10f;
    }
};

// Hold the gameplay basis through continuous animation and on release.
// A confirmed shot boundary supplies its own level heading exactly once.
struct FreeLookHeading {
    float body = 0;
    bool ready = false;
    bool active = false;
    GameplayBlend returning = {};

    void Enter(float sourceYaw, bool cut = false)
    {
        returning = {};
        if (!ready || cut) body = sourceYaw;
        ready = active = true;
    }

    // The attachment can already face the action while the camera is
    // blending from gameplay. Use its heading once, never its pitch.
    void EnterScene(float sourceYaw, bool cut, const ShotSample& shot)
    {
        if (!active && shot.entryDirection) {
            const float x = shot.forward[0], z = shot.forward[2];
            if (isfinite(x) && isfinite(z) && x*x + z*z > 1e-10f) {
                Enter(atan2f(x, z), true);
                return;
            }
        }
        Enter(sourceYaw, cut);
    }

    // Start only on the first gameplay publication following Free Look.
    // Duplicate publications can share a timestamp. Never resume a lost blend.
    bool UseGameplayTarget(const GameplayBlend& next, float publishedYaw)
    {
        // Armory can still be integrating head motion at the nominal end.
        // While the same native blend is present, allow its output to
        // converge to the target before handing back to the regular view.
        const bool continuing = returning.camera && next.camera == returning.camera
            && next.duration == returning.duration && next.elapsed >= returning.elapsed;
        if (next.Valid() && (active || continuing) && (next.elapsed < next.duration
            || (continuing && fabsf(remainderf(atan2f(next.x,next.z)-publishedYaw,6.28318530718f)) > 1e-4f))) {
            returning = next;
            return true;
        }
        returning = {};
        return false;
    }

    float Gameplay(float sourceYaw, float credit)
    {
        if (active) {
            const float delta = sourceYaw - body;
            credit = atan2f(sinf(delta), cosf(delta));
        }
        body = sourceYaw - credit;
        active = false;
        ready = true;
        return credit;
    }
};

// Transpose the headset's camera-to-world pose, then rotate its rows
// about world up. No Euler decomposition, including at vertical pitch.
inline void FreeLookView(float yaw, const float* head, float* view)
{
    const float c = cosf(yaw), s = sinf(yaw);
    for (unsigned i = 0; i < 3; ++i) {
        view[3*i]   = c*head[i] + s*head[i+6];
        view[3*i+1] = head[i+3];
        view[3*i+2] = c*head[i+6] - s*head[i];
    }
}

// The culling view is column-major. Match the existing eye composition
// transpose(head) * nativeView, including straight up and down.
inline void FollowView(const float* native, const float* head, float* view)
{
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned col = 0; col < 3; ++col)
            view[3*row+col] = head[row]*native[4*col] + head[3+row]*native[4*col+1]
                + head[6+row]*native[4*col+2];
}

struct AuthoredHeading {
    unsigned lastFrame = ~0u;
    unsigned trackingOrigin = ~0u;
    float origin = 0.0f;
    float relative = 0.0f;
    unsigned basisFrame = ~0u;
    bool nativeBasis = false;

    bool KeepNativeBasis(unsigned frame, bool sceneVisible, bool nearPole,
        bool trackedPitchOnly = false)
    {
        if (!sceneVisible || trackedPitchOnly) {
            basisFrame = ~0u;
            return nearPole && !trackedPitchOnly;
        }
        if (basisFrame == ~0u || frame - basisFrame > 2)
            nativeBasis = false;
        basisFrame = frame;
        nativeBasis = nativeBasis || nearPole;
        return nativeBasis;
    }

    float RelativeAngle(float headAngle, unsigned frame, unsigned recenter,
        bool referenceReady, bool sceneVisible, bool directionReady = true)
    {
        if (!referenceReady || !sceneVisible) {
            lastFrame = ~0u;
            return 0.0f;
        }
        const bool newOrigin = lastFrame == ~0u || frame - lastFrame > 2
            || trackingOrigin != recenter;
        if (!directionReady) {
            lastFrame = newOrigin ? ~0u : frame;
            return newOrigin ? 0.0f : relative;
        }
        if (newOrigin) {
            origin = headAngle;
            trackingOrigin = recenter;
        }
        lastFrame = frame;
        relative = headAngle - origin;
        return relative;
    }
};

// Metro's observed command storage limit is 0x2000 DWORDs. Even without
// alignment padding, at most floor(0x8000 / 68) camera commands fit.
static const unsigned kBufferBytes = 0x8000;
static const unsigned kCommands = kBufferBytes / 68;
static const unsigned kBuffers = 64;

inline bool SameNativeView(const float *a, const float *b)
{
    for (unsigned i = 0; i < 16; ++i)
        if (!isfinite(a[i]) || !isfinite(b[i]) || a[i] != b[i]) return false;
    return true;
}

// Replay storage belongs to the caller's invocation, not to the reusable
// native buffer. Nested replay needs a separate instance per nesting level.
struct Replay {
    uint64_t serial;
    unsigned count;
    unsigned next;
    bool poisoned;
    Command commands[kCommands];

    void Clear() { serial = 0; count = next = 0; poisoned = false; }
    bool Complete() const { return !poisoned && next == count; }

    bool Consume(const float *nativeView, uint64_t epoch, Credit *out)
    {
        if (poisoned || next == count) {
            poisoned = true;
            return false;
        }
        const Credit &value = commands[next++].credit;
        // Every camera opcode must have an entry, including untracked views.
        // Never search ahead for a similar matrix: equal pictures can have
        // different body/head decomposition and cancellation credit.
        if (!SameNativeView(value.nativeView, nativeView)) {
            poisoned = true;
            return false;
        }
        if (!value.valid || value.epoch != epoch) return false;
        *out = value;
        return true;
    }
};

struct Buffer {
    uintptr_t address;
    uint64_t serial;
    unsigned count;
    bool poisoned;
    Command commands[kCommands];
};

class Commands {
    Buffer buffers[kBuffers];
    uint64_t nextSerial;
    bool failed;
public:
    Commands() : nextSerial(0), failed(false) { Clear(); }
    void Clear()
    {
        for (unsigned i = 0; i < kBuffers; ++i) buffers[i].address = 0;
        failed = false;
        // Serial deliberately stays monotonic across Clear/epoch changes.
    }
    bool Failed() const { return failed; }
    void Fail() { failed = true; }

    bool Record(uintptr_t buffer, unsigned payloadOffset, const Credit &credit)
    {
        if (failed) return false;
        if (!buffer || payloadOffset < 4 || payloadOffset > kBufferBytes - 64 ||
            (payloadOffset & 15)) {
            failed = true;
            return false;
        }
        Buffer *slot = NULL, *freeSlot = NULL;
        for (unsigned i = 0; i < kBuffers; ++i) {
            if (buffers[i].address == buffer) { slot = &buffers[i]; break; }
            if (!buffers[i].address && !freeSlot) freeSlot = &buffers[i];
        }
        if (!slot) {
            if (!freeSlot) { failed = true; return false; }
            slot = freeSlot;
            slot->address = buffer;
            slot->serial = ++nextSerial;
            slot->count = 0;
            slot->poisoned = false;
        }
        // Reuse without an observed replay/retirement is NOT a new lifetime
        // we can safely guess. Keep it unknown until the adapter resets.
        if (slot->count == kCommands || (slot->count &&
            payloadOffset < slot->commands[slot->count - 1].payloadOffset + 68)) {
            failed = true;
            slot->poisoned = true;
            return false;
        }
        Command &cmd = slot->commands[slot->count++];
        cmd.payloadOffset = payloadOffset;
        cmd.credit = credit;
        return true;
    }

    bool TakeReplay(uintptr_t buffer, Replay *replay)
    {
        replay->Clear();
        if (!buffer) { replay->poisoned = true; return false; }
        if (failed) { replay->poisoned = true; return false; }
        for (unsigned i = 0; i < kBuffers; ++i) {
            Buffer &slot = buffers[i];
            if (slot.address != buffer) continue;
            replay->serial = slot.serial;
            replay->count = slot.count;
            replay->poisoned = slot.poisoned;
            memcpy(replay->commands, slot.commands, slot.count * sizeof(Command));
            slot.address = 0;
            return !replay->poisoned;
        }
        // A batch with no camera commands is legal. The caller retains its
        // existing camera state; an unexpected camera setter poisons Consume.
        return true;
    }
};

} // namespace NativeCameraCredits
