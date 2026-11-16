#pragma once

#include "AlternateEyeActorCommands.h"

namespace AlternateEyeActors {

static constexpr unsigned kPaletteBytes = 3856;

struct PoseKey {
    Owner owner;
    uint64_t shader;
    unsigned indexCount, startIndex;
    int baseVertex;

    bool operator==(const PoseKey &other) const
    {
        return owner == other.owner && shader == other.shader && indexCount == other.indexCount &&
            startIndex == other.startIndex && baseVertex == other.baseVertex;
    }

    uint64_t Hash() const
    {
        // Mesh ranges and the instance/section pair distinguish shared models
        // and the palette variants of a single animated model.
        uint64_t hash = (owner.model >> 4) ^ ((owner.section >> 4) * 0x9e3779b97f4a7c15ull);
        hash ^= shader ^ (uint64_t(startIndex) << 32) ^ uint32_t(baseVertex);
        hash ^= hash >> 33;
        hash *= 0xff51afd7ed558ccdull;
        return hash ^ (hash >> 33);
    }
};

struct Pose {
    float world[12];
    unsigned char palette[kPaletteBytes];
};

// One render context and one active eye pair. Fixed storage avoids churn in
// busy scenes. A full table leaves additional draws on their native pose.
class History {
    static constexpr unsigned kEntries = 256;
    struct Slot {
        unsigned generation;
        PoseKey key;
        Pose pose;
    };
    Slot slots_[kEntries] = {};
    unsigned frame_ = ~0u, generation_ = 0;

    void Advance(unsigned frame)
    {
        frame_ = frame;
        if (++generation_ == 0) {
            for (Slot &slot : slots_) slot.generation = 0;
            ++generation_;
        }
    }

public:
    void Clear() { Advance(~0u); }

    void Save(unsigned frame, const PoseKey &key, const float world[12], const void *palette)
    {
        if (frame_ != frame || !generation_) Advance(frame);
        const unsigned first = static_cast<unsigned>(key.Hash()) & (kEntries - 1);
        for (unsigned step = 0; step < kEntries; ++step) {
            Slot &slot = slots_[(first + step) & (kEntries - 1)];
            if (slot.generation == generation_ && !(slot.key == key)) continue;
            slot.generation = generation_;
            slot.key = key;
            memcpy(slot.pose.world, world, sizeof(slot.pose.world));
            memcpy(slot.pose.palette, palette, kPaletteBytes);
            return;
        }
    }

    const Pose *Find(unsigned firstFrame, unsigned currentFrame, const PoseKey &key) const
    {
        if (!generation_ || frame_ != firstFrame || firstFrame == ~0u || currentFrame != firstFrame + 1)
            return nullptr;
        const unsigned first = static_cast<unsigned>(key.Hash()) & (kEntries - 1);
        for (unsigned step = 0; step < kEntries; ++step) {
            const Slot &slot = slots_[(first + step) & (kEntries - 1)];
            if (slot.generation != generation_) return nullptr;
            if (slot.key == key) return &slot.pose;
        }
        return nullptr;
    }
};

} // namespace AlternateEyeActors
