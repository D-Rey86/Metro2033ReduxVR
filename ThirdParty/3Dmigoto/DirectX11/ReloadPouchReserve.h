#pragma once
#include "ManualReload.h"
#include "NativeVisualMount.h"
#include <cmath>

namespace ReloadPouchReserve {

constexpr unsigned MaxCarrierSlots = 21;

struct Contents {
    unsigned full = 0;
    unsigned partial = 0;
};

inline Contents Split(unsigned reserve, unsigned capacity)
{
    return capacity ? Contents{reserve / capacity, reserve % capacity} : Contents{};
}

struct Carrier {
    unsigned columns = 0;
    unsigned rows = 0;
    float spacing = 0;
    float drop = 0;
    float step = 0;

    unsigned Slots() const { return columns * rows; }
    void Slot(unsigned index, float& x, float& y, float& z) const
    {
        // Fill from the calibrated grab position outward. Empty cells stay
        // put when ammo is taken, so the visible supply never resizes.
        const unsigned column = index % columns, row = index / columns;
        const int offset = int((column + 1) / 2) * (column % 2 ? -1 : 1);
        x = spacing * (float(offset) + (columns % 2 ? 0.f : .5f));
        y = -float(row) * drop;
        z = float(row) * step;
    }
};

inline Carrier Arrange(float width, float depth, float height, float modelScale, bool loose)
{
    if (!(width > 0 && depth > 0 && height > 0 && modelScale > 0))
        return {};
    const float spacing = width + .006f * modelScale;
    const unsigned limit = loose ? 7u : 5u;
    const float span = (loose ? .27f : .22f) * modelScale;
    const unsigned columns = (std::max)(1u, (std::min)(limit, unsigned(span / spacing)));
    // Stepped tiers remain visible from above. Wide specialty magazines use
    // one tier rather than extending farther off the body.
    return {columns, loose ? 3u : 1u, spacing,
        loose ? height * .48f : 0.f, loose ? depth * 1.12f : 0.f};
}

struct GrabVolume {
    float mount[12] = {};
    float low[3] = {}, high[3] = {};
    bool valid = false;

    bool Contains(const float reference[12], float padding) const
    {
        using namespace NativeVisualReplay;
        if (!valid || !MountFinite(reference, 12) || !std::isfinite(padding) || padding < 0)
            return false;
        float inverse[12];
        if (!MountInverse(mount, inverse))
            return false;
        for (unsigned row = 0; row < 3; ++row) {
            const float point = inverse[row * 4] * reference[3]
                + inverse[row * 4 + 1] * reference[7]
                + inverse[row * 4 + 2] * reference[11] + inverse[row * 4 + 3];
            if (point < low[row] - padding || point > high[row] + padding)
                return false;
        }
        return true;
    }
};

inline unsigned Available(const ManualReload::Ammo& ammo, ManualReload::Stock stock,
    const ManualReload::Session& session, const ManualReload::Owner& owner)
{
    if (ammo.unlimited || !session.Bound() || session.Identity() != owner)
        return stock.reserve;

    // The engine debits this unit when it is loaded, so held and seated
    // rounds still appear in native reserve until that transfer is confirmed.
    const auto phase = session.State();
    const bool outside = phase == ManualReload::Phase::Held || phase == ManualReload::Phase::Inserting
        || phase == ManualReload::Phase::NeedsCycle || phase == ManualReload::Phase::AwaitLoad;
    const auto& unit = session.Carried();
    return outside && unit.stock == stock.item
        ? stock.reserve - (std::min)(stock.reserve, unit.amount)
        : stock.reserve;
}

} // namespace ReloadPouchReserve
