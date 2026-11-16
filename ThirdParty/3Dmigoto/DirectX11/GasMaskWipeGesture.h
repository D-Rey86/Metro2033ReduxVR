#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace GasMaskWipe {

// Controller snapshots use gameplay roles: support, then primary.
using AvailableHands = std::array<bool, 2>;

struct Point {
    float x, y, z;
};

class Swipe {
public:
    void Reset() { *this = {}; }

    // Head and hand are the same standing-space tracking sample, in metres.
    bool Update(const float head[12], Point hand, std::uint64_t now)
    {
        const Point delta{hand.x - head[3], hand.y - head[7], hand.z - head[11]};
        const Point local{
            head[0]*delta.x + head[4]*delta.y + head[8]*delta.z,
            head[1]*delta.x + head[5]*delta.y + head[9]*delta.z,
            head[2]*delta.x + head[6]*delta.y + head[10]*delta.z
        };
        // The band surrounds the visor ahead of the headset and excludes the
        // temples, chest and reaching distance. OpenVR forward is negative Z.
        if (!(std::fabs(local.x) <= .22f && local.y >= -.12f && local.y <= .10f
            && local.z >= -.26f && local.z <= -.055f)) {
            Reset();
            return false;
        }

        if (latched)
            return false;

        const auto elapsed = now - started;
        if (!side || elapsed > 650 || now - previous > 150) {
            side = local.x <= -.08f ? -1 : (local.x >= .08f ? 1 : 0);
            started = now;
            startX = local.x;
            startHand = hand;
            startRight = {head[0], head[4], head[8]};
        }
        previous = now;
        if (!side || now - started < 50 || side * local.x > -.055f
            || side * (startX - local.x) < .15f)
            return false;

        // Require actual lateral hand travel as well as apparent movement in
        // head space, so looking past a stationary hand cannot wipe the visor.
        const float handTravel = startRight.x * (hand.x - startHand.x)
            + startRight.y * (hand.y - startHand.y)
            + startRight.z * (hand.z - startHand.z);
        if (-side * handTravel < .10f)
            return false;

        latched = true;
        return true;
    }

private:
    Point startHand{}, startRight{};
    std::uint64_t started = 0, previous = 0;
    float startX = 0;
    int side = 0;
    bool latched = false;
};

}
