#pragma once

#include <cmath>
#include <cstdint>

namespace VestHaptics {

enum class Panel { Unknown, Front, Back };
enum class Direction { Unknown, Front, FrontLeft, FrontRight, Back, BackLeft, BackRight, Left, Right };
enum class Hit { Unknown, Pistol, Automatic, Rifle, Shotgun, Heavy, Pneumatic, Energy };
enum class Damage { None, Contact, Burn, Suffocation, Radiation, Other };
enum class NativeHit : unsigned {
    Burn = 0, Shock = 1, Wound = 3, FireWound = 5, Suffocation = 7,
    PhysicsShock = 8, MassScaled = 9, Radiation = 10, Trap = 11, Water = 12
};
enum class Channel { Impact, Recoil, World, Equipment, Heartbeat, NearMiss, Anomaly, Horde, RailRide, Count };

struct Frame {
    std::uint32_t front = 0, back = 0;
    unsigned intensity = 0, duration = 0;
    Channel channel = Channel::Impact;
};

constexpr std::uint32_t AllMotors = (1u << 20) - 1;
constexpr std::uint32_t Chest = (1u << 5) | (1u << 6) | (1u << 9) | (1u << 10);
constexpr std::uint32_t Lower = (1u << 9) | (1u << 10) | (1u << 13) | (1u << 14);
constexpr std::uint32_t Heart = (1u << 5) | (1u << 9);

struct RailRideSample {
    const void* vehicle = nullptr;
    std::uint32_t time = 0;
    float x = 0.f, y = 0.f, z = 0.f;
};

class RailRide {
    RailRideSample previous_{};
    std::uint32_t lastPulse_ = 0;
    bool pulsing_ = false, accent_ = false;

public:
    void Reset() { *this = {}; }

    Frame Tick(const RailRideSample& sample)
    {
        const auto previous = previous_;
        if (!sample.vehicle || previous.vehicle != sample.vehicle) {
            previous_ = sample;
            pulsing_ = accent_ = false;
            return {};
        }

        const auto elapsed = sample.time - previous.time;
        if (!elapsed) return {};
        previous_ = sample;
        const float dx = sample.x - previous.x, dy = sample.y - previous.y, dz = sample.z - previous.z;
        const float speed = std::sqrt(dx * dx + dy * dy + dz * dz) * 1000.f / elapsed;
        // A stalled frame or a streamed transform jump starts a fresh cadence.
        if (elapsed > 250 || !std::isfinite(speed) || speed < .6f || speed > 45.f) {
            pulsing_ = accent_ = false;
            return {};
        }

        const float pace = speed > 16.f ? 16.f : speed;
        const auto gap = static_cast<unsigned>(480.f - 16.f * pace);
        if (pulsing_ && sample.time - lastPulse_ < gap) return {};
        const auto intensity = static_cast<unsigned>(13.f + .75f * pace) + (accent_ ? 5u : 0u);
        const unsigned duration = accent_ ? 95 : 70;
        lastPulse_ = sample.time;
        pulsing_ = true;
        accent_ = !accent_;
        return {Lower, Lower, intensity, duration, Channel::RailRide};
    }
};

class Heartbeat {
    std::uint64_t cycle_ = 0, last_ = 0;
    bool active_ = false, second_ = false;

public:
    void Reset() { *this = {}; }

    Frame Tick(float health, std::uint64_t now)
    {
        if (!std::isfinite(health) || health <= 0.f || health > .25f) {
            Reset();
            return {};
        }
        if (!active_ || now < last_ || now - cycle_ >= 500) {
            cycle_ = last_ = now;
            active_ = true;
            second_ = false;
            return {Heart, 0, 45, 80, Channel::Heartbeat};
        }
        last_ = now;
        const auto elapsed = now - cycle_;
        if (!second_ && elapsed >= 120) {
            second_ = true;
            // Skip an overdue beat rather than playing both after a stall.
            if (elapsed <= 250) return {Heart, 0, 30, 60, Channel::Heartbeat};
        }
        return {};
    }
};

inline Panel Locate(float facingX, float facingZ, float sourceX, float sourceZ)
{
    const auto facing = std::hypot(facingX, facingZ);
    const auto source = std::hypot(sourceX, sourceZ);
    if (!std::isfinite(facing) || !std::isfinite(source) || facing < 0.0001f || source < 0.0001f)
        return Panel::Unknown;
    return facingX * sourceX + facingZ * sourceZ >= 0 ? Panel::Front : Panel::Back;
}

inline Direction LocateDirection(float facingX, float facingZ, float sourceX, float sourceZ)
{
    if (std::hypot(facingX, facingZ) < .0001f || std::hypot(sourceX, sourceZ) < .0001f)
        return Direction::Unknown;
    const float forward = facingX * sourceX + facingZ * sourceZ;
    const float right = facingZ * sourceX - facingX * sourceZ;
    if (!std::isfinite(forward) || !std::isfinite(right)) return Direction::Unknown;
    constexpr float diagonal = .41421356f; // tan(22.5 degrees)
    if (std::abs(right) <= std::abs(forward) * diagonal)
        return forward >= 0.f ? Direction::Front : Direction::Back;
    if (std::abs(forward) <= std::abs(right) * diagonal)
        return right < 0.f ? Direction::Left : Direction::Right;
    if (forward >= 0.f) return right < 0.f ? Direction::FrontLeft : Direction::FrontRight;
    return right < 0.f ? Direction::BackLeft : Direction::BackRight;
}

inline Frame Directional(Direction direction, std::uint32_t center,
    std::uint32_t left, std::uint32_t right, unsigned intensity, unsigned duration)
{
    switch (direction) {
    case Direction::Front:      return {center, 0, intensity, duration};
    case Direction::FrontLeft:  return {left, 0, intensity, duration};
    case Direction::FrontRight: return {right, 0, intensity, duration};
    case Direction::Back:       return {0, center, intensity, duration};
    case Direction::BackLeft:   return {0, left, intensity, duration};
    case Direction::BackRight:  return {0, right, intensity, duration};
    case Direction::Left:       return {left, left, intensity, duration};
    case Direction::Right:      return {right, right, intensity, duration};
    default: return {};
    }
}

inline Hit WeaponHit(unsigned nativeType)
{
    switch (nativeType) {
    case 0xa7a460: return Hit::Pistol; // Revolver
    case 0xa41b90: return Hit::Automatic; // Bastard
    case 0xa454a0: case 0xa5d970: case 0xa4ff50: return Hit::Rifle; // Kalash, Kalash 2012, VSV
    case 0xa769f0: case 0xa72fe0: case 0xa7dd60: return Hit::Shotgun;
    case 0xa1cfa0: return Hit::Heavy; // Mounted machine gun
    case 0xa64450: case 0xa67ec0: return Hit::Pneumatic;
    case 0xa81990: return Hit::Energy;
    default: return Hit::Unknown;
    }
}

inline Frame Incoming(Hit hit, Direction direction, unsigned sequence)
{
    constexpr unsigned spots[] = {5, 6, 9, 10, 13, 14};
    std::uint32_t center = 1u << spots[sequence % 6];
    std::uint32_t left = 1u << (4 + 4 * (sequence % 3));
    std::uint32_t right = left << 3;
    unsigned intensity = 0, duration = 0;
    switch (hit) {
    case Hit::Pistol: intensity = 42; duration = 75; break;
    case Hit::Automatic: intensity = 42; duration = 55; break;
    case Hit::Rifle: intensity = 78; duration = 130; break;
    case Hit::Shotgun:
        center = Chest | (1u << 14);
        left = (3u << 4) | (3u << 8) | (1u << 13);
        right = (12u << 4) | (12u << 8) | (1u << 14);
        intensity = 82;
        duration = 140;
        break;
    case Hit::Heavy: center = Chest | Lower; intensity = 90; duration = 140; break;
    case Hit::Pneumatic: intensity = 58; duration = 110; break;
    case Hit::Energy: center = Chest; intensity = 62; duration = 90; break;
    case Hit::Unknown: center = Chest; intensity = 33; duration = 62; break;
    }
    if (hit == Hit::Heavy || hit == Hit::Energy || hit == Hit::Unknown) {
        left = (3u << 4) | (3u << 8);
        right = left << 2;
    }
    return Directional(direction, center, left, right, intensity, duration);
}

inline Frame Explosion(float distance, Direction direction)
{
    if (!std::isfinite(distance) || distance < 0.f || distance >= 15.f) return {};
    if (distance <= 3.f) return {AllMotors, AllMotors, 95, 200};
    const float remaining = (15.f - distance) / 12.f;
    const auto intensity = unsigned(16.f + 64.f * remaining);
    const auto duration = unsigned(85.f + 90.f * remaining);
    if (direction == Direction::Unknown) return {Lower, Lower, intensity, duration};
    constexpr auto left = (3u << 8) | (3u << 12);
    return Directional(direction, Lower, left, left << 2, intensity, duration);
}

inline Frame NearMiss(float distanceSquared, Direction direction)
{
    if (!std::isfinite(distanceSquared) || distanceSquared < 0.f || distanceSquared >= 4.f)
        return {};
    const auto intensity = unsigned(17.f + 13.f * (1.f - distanceSquared / 4.f));
    auto frame = Directional(direction, 1u << 6, 1u << 4, 1u << 7, intensity, 55);
    frame.channel = Channel::NearMiss;
    return frame;
}

class AnomalySweep {
    std::uint64_t start_ = 0;
    unsigned step_ = 0;
    bool active_ = false;
public:
    bool Active() const { return active_; }

    Frame Tick(bool playing, std::uint64_t now)
    {
        if (!playing) {
            active_ = false;
            return {};
        }
        if (!active_) {
            active_ = true;
            start_ = now;
            step_ = 0;
        }
        constexpr unsigned times[] = {0, 90, 180};
        constexpr std::uint32_t left = (1u << 4) | (1u << 8);
        constexpr std::uint32_t right = left << 3;
        constexpr Frame steps[] = {
            {left, left, 31, 105, Channel::Anomaly},
            {Chest, Chest, 45, 115, Channel::Anomaly},
            {right, right, 29, 105, Channel::Anomaly}
        };
        if (step_ >= 3 || now - start_ < times[step_]) return {};
        while (step_ + 1 < 3 && now - start_ >= times[step_ + 1]) ++step_;
        return steps[step_++];
    }
};

constexpr Frame Suffocation()
{
    return {Chest | Lower, 0, 29, 170};
}

constexpr Damage NonGunfireKind(NativeHit type)
{
    switch (type) {
    case NativeHit::Wound: return Damage::Contact;
    case NativeHit::Burn: return Damage::Burn;
    case NativeHit::Suffocation: return Damage::Suffocation;
    case NativeHit::Radiation: return Damage::Radiation;
    case NativeHit::Shock: case NativeHit::PhysicsShock: case NativeHit::MassScaled:
    case NativeHit::Trap: case NativeHit::Water:
        return Damage::Other;
    default: return Damage::None; // Collision and explosion have their own cues.
    }
}

inline Frame NonGunfire(Damage damage, Panel panel, float loss)
{
    if (!std::isfinite(loss) || loss <= 0.f) return {};
    const auto directed = [panel](std::uint32_t mask, unsigned strength, unsigned duration) -> Frame {
        return {panel == Panel::Back ? 0u : mask, panel == Panel::Back ? mask : 0u, strength, duration};
    };
    switch (damage) {
    case Damage::None:
        return {};
    case Damage::Contact:
        return directed(Chest | Lower, loss >= .15f ? 72 : 55, 105);
    case Damage::Burn:
        return {(1u << 8) | (1u << 11) | (1u << 12) | (1u << 15),
            (1u << 8) | (1u << 11), 34, 55};
    case Damage::Suffocation:
        return Suffocation();
    case Damage::Radiation:
        // The native radiation script delivers damage at irregular intervals.
        return {(1u << 13) | (1u << 14), 0, loss >= .15f ? 37u : 27u, 70, Channel::World};
    case Damage::Other:
        return directed(Chest, loss >= .15f ? 46 : 28, 75);
    }
    return {};
}

inline Frame Recoil(unsigned pulse, unsigned duration)
{
    if (!pulse || !duration) return {};
    const auto shoulders = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 3);
    return {shoulders, 0, pulse * 55 / 3999, duration + 20, Channel::Recoil};
}

inline Frame World(unsigned intensity, unsigned duration)
{
    return {Lower, Lower, intensity, duration, Channel::World};
}

class AuthoredSingleMotor {
    float previous_ = 0.f;
    std::uint64_t last_ = 0;

public:
    Frame Tick(bool active, float left, float right, std::uint64_t now)
    {
        if (!active || !std::isfinite(left) || !std::isfinite(right)) {
            *this = {};
            return {};
        }
        const auto low = left < right ? left : right;
        const auto high = left < right ? right : left;
        const auto level = high > 1.f ? 1.f : high > 0.f ? high : 0.f;
        const auto rise = level - previous_;
        previous_ = level;
        // The existing two-motor accent handles shared motor rises.
        if (low >= .06f || level < .15f || rise < .10f || (last_ && now - last_ < 160))
            return {};
        last_ = now;
        return World(24 + unsigned(36.f * level), 100 + unsigned(150.f * level));
    }
};

inline Frame VehiclePass(Direction direction)
{
    if (direction == Direction::Unknown) return World(42, 200);
    return Directional(direction, Chest | Lower, (1u << 4) | (1u << 8) | (1u << 12),
        (1u << 7) | (1u << 11) | (1u << 15), 52, 200);
}

inline Frame Shove(Panel panel)
{
    return {panel == Panel::Back ? 0u : Chest | Lower,
        panel == Panel::Back ? Chest | Lower : 0u, 63, 115};
}

inline Frame Knockdown()
{
    return {Lower, Chest | Lower, 76, 175, Channel::World};
}

inline Frame VehicleCrash()
{
    return {AllMotors, AllMotors, 87, 245, Channel::World};
}

class HordeRumble {
    std::uint64_t next_ = 0;
    bool heavy_ = false;

public:
    Frame Tick(bool active, std::uint64_t now)
    {
        if (!active) {
            *this = {};
            return {};
        }
        if (now < next_) return {};
        const auto strength = heavy_ ? 23u : 17u;
        next_ = now + (heavy_ ? 410u : 285u);
        heavy_ = !heavy_;
        return {Lower, Lower, strength, 145, Channel::Horde};
    }
};

void Configure(bool enabled, unsigned strength);
bool Enabled();
bool Connected();
void Stop();
void Submit(Frame frame);

}
