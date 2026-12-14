#pragma once

#include <cstdint>

namespace ManualReload {
// Match the release to the native owner sampled by each manual handler.
inline bool ManualButton(bool stick, const void* tap, std::uintptr_t owner)
{
    return stick || (tap && reinterpret_cast<std::uintptr_t>(tap) == owner);
}

class FaceGesture {
public:
    static constexpr std::uint64_t HoldMilliseconds = 400;

    struct Result {
        const void* dropMagazine = nullptr;
        const void* nativeReload = nullptr;
    };

    bool Tracking() const { return weapon_ != nullptr; }

    void Cancel() { *this = {}; }

    Result Update(bool down, bool valid, unsigned device, unsigned view, const void* weapon,
        std::uint64_t now)
    {
        if (!valid || (Tracking() && (device_ != device || view_ != view || weapon_ != weapon))) {
            Cancel();
            return {};
        }

        const bool pressed = down && !down_;
        const bool released = !down && down_;
        down_ = down;
        if (pressed) {
            weapon_ = weapon;
            device_ = device;
            view_ = view;
            started_ = now;
            nativeUntil_ = 0;
        }
        if (!Tracking()) return {};

        // Metro commits on release. Publish one brief native press while
        // the physical button can remain held, then wait for a real release.
        if (!nativeUntil_ && now - started_ >= HoldMilliseconds)
            nativeUntil_ = now + 75;
        if (nativeUntil_ && now < nativeUntil_) return {nullptr, weapon_};

        const auto* drop = released && !nativeUntil_ ? weapon_ : nullptr;
        if (!down) weapon_ = nullptr;
        return {drop, nullptr};
    }

private:
    bool down_ = true;
    unsigned device_ = 0;
    unsigned view_ = 0;
    const void* weapon_ = nullptr;
    std::uint64_t started_ = 0;
    std::uint64_t nativeUntil_ = 0;
};
}
