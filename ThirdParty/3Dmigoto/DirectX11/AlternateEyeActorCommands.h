#pragma once

#include <stdint.h>
#include <string.h>

namespace AlternateEyeActors {

enum class HandSuit : unsigned char { None, Basic, Stealth, Ranger, Heavy };

enum HandPart : unsigned char { HandSectionOne = 1, HandSectionTwo = 2, BothHands = HandSectionOne | HandSectionTwo };

inline bool NearbyScriptedHandRoot(const float actor[3], const float player[3])
{
    // The detached world rig is rooted around the player's upper body while
    // it acts for them. Its dormant draws can be in the same command buffer.
    const float x = actor[0] - player[0], y = actor[1] - player[1], z = actor[2] - player[2];
    return x*x + z*z <= .75f*.75f && y >= 0.f && y <= 2.2f;
}

struct Owner {
    uintptr_t model, section, boneRemap;
    unsigned bones;
    bool detachedScriptedHands = false;
    HandSuit playerHands = HandSuit::None;
    HandSuit replacesPlayerHands = HandSuit::None;
    bool requiresScriptedCamera = false;
    HandPart replacementPart = BothHands;

    bool operator==(const Owner &other) const
    {
        return model == other.model && section == other.section &&
            boneRemap == other.boneRemap && bones == other.bones;
    }
};

struct Draw {
    unsigned count, start, offset;
    int base;
};

struct Packet {
    static constexpr unsigned kOpcode = 0x7000000e;
    static constexpr unsigned kBytes = 7 * sizeof(uint32_t);
    uint32_t words[7];

    bool IsSingleSkinnedDraw() const
    {
        return words[0] == kOpcode && (words[1] & 0x80000000u) && words[6] == 0x00400001;
    }

    bool Matches(const Draw &draw) const
    {
        return IsSingleSkinnedDraw() && (words[1] & 0xffffffu) * 3 == draw.count &&
            words[2] == static_cast<uint32_t>(draw.base) && words[4] == draw.start &&
            words[5] == draw.offset;
    }
};

// A native stream is at most 0x2000 DWORDs. Its pointer can be reused, so
// ownership belongs to one recorded execution, not to the address alone.
static constexpr unsigned kStreamBytes = 0x8000;

class CommandQueue {
    static constexpr unsigned kStreams = 64;
    static constexpr unsigned kEntries = 192;

    struct Entry {
        unsigned offset;
        Owner owner;
        Packet packet;
    };

public:
    class Replay {
        friend class CommandQueue;
        uintptr_t stream_ = 0;
        unsigned count_ = 0;
        bool borrowed_ = false, invalid_ = false;
        Entry entries_[kEntries];

    public:
        bool HasScriptedHandsAfter(uintptr_t packetAddress, HandSuit suit,
            bool scriptedCamera) const
        {
            if (invalid_ || packetAddress < stream_ ||
                packetAddress - stream_ > kStreamBytes - Packet::kBytes)
                return false;
            uintptr_t splitActor = 0;
            unsigned parts = 0;
            for (unsigned i = count_; i > 0; --i) {
                const Entry &entry = entries_[i - 1];
                const auto address = stream_ + entry.offset;
                if (address <= packetAddress)
                    return false;
                const auto &owner = entry.owner;
                if (owner.replacesPlayerHands != suit || (owner.requiresScriptedCamera && !scriptedCamera) ||
                    memcmp(entry.packet.words, reinterpret_cast<const void *>(address), Packet::kBytes))
                    continue;
                if (owner.replacementPart == BothHands)
                    return true;
                // The heavy costume uses two sections of a single animated rig.
                if (!splitActor)
                    splitActor = owner.model;
                if (!splitActor || splitActor != owner.model)
                    continue;
                parts |= owner.replacementPart;
                if (parts == BothHands)
                    return true;
            }
            return false;
        }

        bool Find(uintptr_t packetAddress, const Draw &draw, Owner *owner) const
        {
            if (invalid_ || packetAddress < stream_ ||
                packetAddress - stream_ > kStreamBytes - Packet::kBytes)
                return false;

            const unsigned offset = static_cast<unsigned>(packetAddress - stream_);
            unsigned first = 0, last = count_;
            while (first < last) {
                const unsigned mid = first + (last - first) / 2;
                if (entries_[mid].offset < offset) first = mid + 1;
                else last = mid;
            }
            if (first == count_ || entries_[first].offset != offset)
                return false;
            const Entry &entry = entries_[first];
            if (!entry.packet.Matches(draw) ||
                memcmp(entry.packet.words, reinterpret_cast<const void *>(packetAddress), Packet::kBytes))
                return false;
            *owner = entry.owner;
            return true;
        }
    };

private:
    Replay streams_[kStreams];

public:
    // Caller serializes Record, Take, Release and DiscardPending. A borrowed
    // entry stays immutable and can be read without holding the producer lock.
    void Record(uintptr_t stream, unsigned offset, const Packet &packet, const Owner &owner)
    {
        if (!stream || (offset & 3) || offset > kStreamBytes - Packet::kBytes ||
            !packet.IsSingleSkinnedDraw())
            return;
        Replay *slot = nullptr, *free = nullptr;
        for (Replay &replay : streams_) {
            if (replay.borrowed_) continue;
            if (replay.stream_ == stream) { slot = &replay; break; }
            if (!replay.stream_ && !free) free = &replay;
        }
        if (!slot) {
            if (!free) return;
            slot = free;
            slot->stream_ = stream;
        }
        if (slot->invalid_) return;
        if (slot->count_ == kEntries || (slot->count_ &&
            offset < slot->entries_[slot->count_ - 1].offset + Packet::kBytes)) {
            slot->invalid_ = true;
            return;
        }
        slot->entries_[slot->count_++] = {offset, owner, packet};
    }

    Replay *Take(uintptr_t stream)
    {
        if (!stream) return nullptr;
        for (Replay &replay : streams_)
            if (replay.stream_ == stream && !replay.borrowed_) {
                replay.borrowed_ = true;
                return &replay;
            }
        return nullptr;
    }

    void Release(Replay *replay)
    {
        replay->stream_ = 0;
        replay->count_ = 0;
        replay->borrowed_ = false;
        replay->invalid_ = false;
    }

    void DiscardPending()
    {
        for (Replay &replay : streams_)
            if (!replay.borrowed_) Release(&replay);
    }
};

} // namespace AlternateEyeActors
