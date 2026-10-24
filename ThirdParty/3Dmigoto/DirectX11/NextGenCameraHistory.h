#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace NextGenCameraHistory {
struct Eye {
    float viewAndInverse[24];
    float baseProjection[16];
    float correction[12];
};
struct Snapshot {
    uint64_t epoch, generation;
    unsigned frame;
    float native[40];
    Eye eyes[2];
    bool occupied, usable;
};
inline bool SameNativeFamily(const float *a, const float *b)
{
    for (unsigned i = 0; i < 40; ++i) {
        // Native jitter is copied from the actual previous command, not
        // selected from this key or rounded to a nearby history record.
        if (i == 26 || i == 30) continue;
        if (!isfinite(a[i]) || !isfinite(b[i]) || a[i] != b[i]) return false;
    }
    return true;
}
class History {
    static const unsigned kCapacity = 64;
    Snapshot records[kCapacity];
    uint64_t epoch;
    unsigned next;
public:
    History() : epoch(0), next(0) { memset(records, 0, sizeof(records)); }
    void Store(uint64_t newEpoch, uint64_t generation, unsigned frame,
        const float *native, const Eye *eyes)
    {
        if (!newEpoch || !generation || !SameNativeFamily(native, native)) return;
        if (newEpoch != epoch) {
            memset(records, 0, sizeof(records)); next = 0; epoch = newEpoch;
        }
        for (unsigned i = 0; i < kCapacity; ++i) {
            Snapshot &s = records[i];
            if (!s.occupied || s.generation != generation || !SameNativeFamily(s.native, native)) continue;
            // A generation with conflicting VR endpoints has no unique
            // history. Do not let the last equal-picture write win.
            if (s.frame != frame || memcmp(s.eyes, eyes, sizeof(s.eyes))) s.usable = false;
            return;
        }
        Snapshot &s = records[next]; next = (next + 1) % kCapacity;
        s.epoch = newEpoch; s.generation = generation; s.frame = frame;
        memcpy(s.native, native, sizeof(s.native)); memcpy(s.eyes, eyes, sizeof(s.eyes));
        s.occupied = s.usable = true;
    }
    const Snapshot *Find(uint64_t wantedEpoch, uint64_t generation,
        unsigned frame, const float *nativePrevious) const
    {
        if (!wantedEpoch || wantedEpoch != epoch || !generation) return NULL;
        for (unsigned i = 0; i < kCapacity; ++i) {
            const Snapshot &s = records[i];
            if (s.occupied && s.usable && s.generation == generation &&
                frame - s.frame <= 1 && SameNativeFamily(s.native, nativePrevious)) return &s;
        }
        return NULL;
    }
};
}
