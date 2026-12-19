#pragma once
#include <cstdint>

namespace GripInteract {
constexpr unsigned NoDevice = ~0u;

struct Hand {
    unsigned device;
    bool down;
    bool empty;
    // Only the native Use prompt can admit a fresh weapon-hand squeeze
    // while carrying a gun. Physical claims still revoke it immediately.
    bool prompted = false;
    bool available = false;
};

// The render input thread reserves a squeeze until the native game thread
// has resolved world contact. A late result belongs only to that squeeze.
struct WorldPress {
    unsigned device=NoDevice;
    std::uint32_t sequence=0;
    bool armed=false, reserved=false;

    bool Update(Hand hand, bool eligible) {
        if (device!=hand.device) {
            device=hand.device;
            armed=reserved=false;
        }
        if(device==NoDevice) {
            armed=reserved=false;
        } else if(!hand.down) {
            armed=true;
            reserved=false;
        } else if(armed) {
            armed=false;
            reserved=hand.empty&&eligible;
            if(reserved&&++sequence==0)++sequence;
        }
        return reserved;
    }
    std::uint32_t Current()const { return reserved?sequence:0; }
    bool SuppressesBody(std::uint32_t passed)const {return reserved&&sequence!=passed;}
};

enum class WorldOutcome { Pending, Passed, Claimed };

// The native resolver publishes the latest finished sequence and its recent
// claims together. A sequence skipped between input snapshots had no contact.
class WorldPressResults {
    std::uint64_t value_;

    std::uint32_t Latest() const { return static_cast<std::uint32_t>(value_); }
    std::uint32_t Claims() const { return static_cast<std::uint32_t>(value_ >> 32); }
public:
    explicit WorldPressResults(std::uint64_t value=0) : value_(value) {}

    std::uint64_t Finish(std::uint32_t sequence, bool claimed) const {
        if(!sequence)return value_;
        const auto distance=sequence-Latest();
        if(!distance||distance>=0x80000000u)return value_;
        const auto history=distance<32?Claims()<<distance:0u;
        return (std::uint64_t(history|std::uint32_t(claimed))<<32)|sequence;
    }

    WorldOutcome Get(std::uint32_t sequence) const {
        if(!sequence)return WorldOutcome::Passed;
        const auto distance=Latest()-sequence;
        if(distance>=0x80000000u)return WorldOutcome::Pending;
        if(distance>=32||(Claims()&(1u<<distance)))return WorldOutcome::Claimed;
        return WorldOutcome::Passed;
    }
};

class Button {
    struct Press {
        unsigned device = NoDevice;
        bool armed = false;
        bool active = false;
        bool promptHold = false;

        bool Update(Hand hand) {
            if (hand.device == NoDevice || device != hand.device) {
                *this = {};
                device = hand.device;
            }
            if (device == NoDevice)
                return false;
            if (!hand.down) {
                armed = true;
                active = promptHold = false;
            } else {
                // This squeeze can acquire the native button only once. An
                // item released mid-squeeze cannot turn a grab into a Use.
                // A prompt can disappear as soon as Metro starts timing
                // the hold. Keep that press until release or ownership loss.
                promptHold = hand.available && (armed ? hand.prompted : promptHold);
                active = (hand.empty || promptHold) && (armed || active);
                armed = false;
            }
            return active;
        }
    };

    Press support_, weapon_;

public:
    void Cancel() { *this = {}; }

    unsigned UpdateHands(bool allowed, Hand support, Hand weapon) {
        if (!allowed) {
            Cancel();
            return 0;
        }
        const bool supportDown = support_.Update(support);
        const bool weaponDown = weapon_.Update(weapon);
        return (supportDown ? 1u : 0u) | (weaponDown ? 2u : 0u);
    }

    bool Update(bool allowed, Hand support, Hand weapon) {
        return UpdateHands(allowed, support, weapon) != 0;
    }
};
}
