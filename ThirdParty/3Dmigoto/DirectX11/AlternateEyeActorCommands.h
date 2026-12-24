#pragma once

#include <stdint.h>
#include <string.h>

namespace AlternateEyeActors {

enum class HandSuit : unsigned char { None, Basic, Stealth, Ranger, Heavy, Soldier };
enum class HandReplacement : unsigned char { None, Both, Right };
enum class HandScene : unsigned char { None, DryOpening, BlackStationSurrender, DeadCity };

enum HandPart : unsigned char { HandSectionOne = 1, HandSectionTwo = 2, BothHands = HandSectionOne | HandSectionTwo };

// The Black Station control lock also plays during the vision. Restrict
// boarding to the measured res_drezina_use location, including the step
// from the platform to the seat. Coordinates are in Metro world metres.
inline bool AtBlackStationTrolley(const float player[3])
{
    const float x = player[0] + 141.57709f, y = player[1] - 7.63464f, z = player[2] - 68.11893f;
    return x*x + y*y + z*z <= 2.f*2.f;
}

// The prologue finale parks the ordinary Heavy grip even when the animated
// Ranger actor is culled. Do not require both meshes in the same replay.
inline bool HideParkedPlayerHands(HandSuit player, bool viewmodel, bool finale)
{
    return finale && viewmodel && player == HandSuit::Heavy;
}

inline bool NearbyScriptedHandRoot(const float actor[3], const float player[3])
{
    // The grate rig reaches forward from the player. The live animation
    // put its root up to 1.04 m away horizontally in replay, while the
    // parked rig was over 36 m away. Both can be in the command buffer.
    constexpr float horizontalRange = 1.10f;
    const float x = actor[0] - player[0], y = actor[1] - player[1], z = actor[2] - player[2];
    return x*x + z*z <= horizontalRange*horizontalRange && y >= 0.f && y <= 2.2f;
}

struct Owner {
    uintptr_t model, section, boneRemap;
    unsigned bones;
    bool detachedScriptedHands = false;
    HandSuit playerHands = HandSuit::None;
    HandSuit replacesPlayerHands = HandSuit::None;
    bool requiresScriptedCamera = false;
    HandPart replacementPart = BothHands;
    HandReplacement handReplacement = HandReplacement::Both;
    bool replacesLeftHand = false;
    HandScene handScene = HandScene::None;
    bool preserveNativeHandPose = false;
    HandPart playerMeshParts = BothHands;
    HandPart replacedMeshParts = BothHands;
    uintptr_t detachedHandParent = 0;
    uintptr_t handCell = 0;

    bool AllowsScriptedHands(bool scriptedCamera, bool trolleyOpening, HandScene activeScene) const
    {
        return (handScene == HandScene::None || handScene == activeScene)
            && (!requiresScriptedCamera || scriptedCamera || (detachedScriptedHands && trolleyOpening));
    }

    bool operator==(const Owner &other) const
    {
        return model == other.model && section == other.section &&
            boneRemap == other.boneRemap && bones == other.bones;
    }
};

// A partial submission can contradict continuity, but cannot establish it.
struct HandEvidence {
    const Owner *pair = nullptr;
    uintptr_t model = 0;
    bool conflict = false;

    void Observe(const Owner &owner)
    {
        if (model && model != owner.model)
            conflict = true;
        model = owner.model;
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
        HandReplacement ScriptedHandsAfter(uintptr_t packetAddress, HandSuit suit,
            bool scriptedCamera, bool trolleyOpening = false, HandScene activeScene = HandScene::None,
            HandPart meshParts = BothHands, HandEvidence *evidence = nullptr) const
        {
            if (evidence) *evidence = {};
            if (invalid_ || packetAddress < stream_ ||
                packetAddress - stream_ > kStreamBytes - Packet::kBytes)
                return HandReplacement::None;
            const auto eligible = [&](const Entry &entry) {
                const auto &owner = entry.owner;
                const auto address = stream_ + entry.offset;
                return address > packetAddress && owner.replacesPlayerHands == suit &&
                    (owner.replacedMeshParts & meshParts) == meshParts &&
                    owner.AllowsScriptedHands(scriptedCamera, trolleyOpening, activeScene) &&
                    !memcmp(entry.packet.words, reinterpret_cast<const void *>(address), Packet::kBytes);
            };
            for (unsigned i = count_; i > 0; --i) {
                const Entry &entry = entries_[i - 1];
                if (stream_ + entry.offset <= packetAddress)
                    break;
                const auto &owner = entry.owner;
                if (!eligible(entry))
                    continue;
                if (evidence) evidence->Observe(owner);
                if (owner.replacementPart == BothHands)
                    return owner.handReplacement;
                // Unrelated or incomplete assemblies may interleave with a
                // complete rig. Pair two distinct sections of the same model.
                for (unsigned j = i - 1; owner.model && j > 0; --j) {
                    const Entry &other = entries_[j - 1];
                    if (stream_ + other.offset <= packetAddress)
                        break;
                    const auto &part = other.owner;
                    if (part.model == owner.model &&
                        part.replacementPart != owner.replacementPart && part.replacementPart != BothHands &&
                        part.handReplacement == owner.handReplacement && eligible(other)) {
                        if (evidence && owner.handCell && part.handCell == owner.handCell)
                            evidence->pair = &owner;
                        return (owner.replacesLeftHand || part.replacesLeftHand)
                            ? HandReplacement::Both : owner.handReplacement;
                    }
                }
            }
            return HandReplacement::None;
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
