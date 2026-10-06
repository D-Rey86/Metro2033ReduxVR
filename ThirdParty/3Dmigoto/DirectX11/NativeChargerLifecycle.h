#pragma once
#include <cstdint>

namespace NativeChargerLifecycle {
// Observes only our dispatched pickup. No native writes and no time limit:
// Metro can legitimately keep a draw request pending while other gear stows.
class Pickup {
    std::uintptr_t equipment_ = 0;
public:
    void Reset() { equipment_ = 0; }
    void Dispatched(std::uintptr_t equipment) { equipment_ = equipment; }
    bool Armed() const { return equipment_ != 0; }
    bool ShouldRelease(bool known, std::uintptr_t equipment,
        unsigned current, unsigned requested) const
    {
        if (!Armed() || !known) return false;
        if (equipment != equipment_) return true;
        // +4FA8E0 writes requested=1 on draw; +4FA7D2 cancels to FF.
        // +4FE470 consumes that requested state separately from current.
        // Leave unknown values and every active/transitioning native state alone.
        return current == 0xFF && (requested == 0xFF || requested == 5);
    }
};
}
