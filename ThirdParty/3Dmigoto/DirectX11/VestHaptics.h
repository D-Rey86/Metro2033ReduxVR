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
enum class Channel { Impact, Recoil, World, Equipment, Heartbeat, NearMiss, Anomaly,
    Horde, RailRide, Wind, Thunder, Ladder, RailBrake, RailLanding, RailAnomaly, RailSpark,
    ChaseFall, ChasePass, ChasePursuit, ChasePull, ChaseFlame, Radiation, RailRoll, RailImpact,
    MachineryRide, CraneImpact, GhostTrain, ScriptedBlast, WaterCrossing, CampaignImpact, Count };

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

struct RailRideFrames {
    Frame clack, roll;
};

class MachineryRide {
    RailRideSample previous_{};
    std::uint32_t lastPulse_ = 0;
    bool playing_ = false;

public:
    void Reset() { *this = {}; }

    Frame Tick(const RailRideSample& sample, bool crane)
    {
        if (!sample.vehicle || previous_.vehicle != sample.vehicle) {
            previous_ = sample;
            playing_ = false;
            return {};
        }
        const auto elapsed = sample.time - previous_.time;
        if (!elapsed) return {};
        const float dx = sample.x - previous_.x, dy = sample.y - previous_.y, dz = sample.z - previous_.z;
        const float speed = std::sqrt(dx * dx + dy * dy + dz * dz) * 1000.f / elapsed;
        previous_ = sample;
        if (elapsed > 250 || !std::isfinite(speed) || speed > 12.f || (!crane && speed < .075f)) {
            playing_ = false;
            return {};
        }
        if (playing_ && sample.time - lastPulse_ < 150) return {};
        playing_ = true;
        lastPulse_ = sample.time;
        const unsigned intensity = crane ? (speed >= .075f ? 27u : 12u) : 17u;
        return {Lower, Lower, intensity, 150, Channel::MachineryRide};
    }
};

class RailRide {
    RailRideSample previous_{};
    std::uint32_t lastPulse_ = 0;
    std::uint32_t lastRoll_ = 0;
    bool pulsing_ = false, accent_ = false, rolling_ = false;

public:
    void Reset() { *this = {}; }

    RailRideFrames Tick(const RailRideSample& sample, bool pullingAway = false)
    {
        const auto previous = previous_;
        if (!sample.vehicle || previous.vehicle != sample.vehicle) {
            previous_ = sample;
            pulsing_ = accent_ = rolling_ = false;
            return {};
        }

        const auto elapsed = sample.time - previous.time;
        if (!elapsed) return {};
        previous_ = sample;
        const float dx = sample.x - previous.x, dy = sample.y - previous.y, dz = sample.z - previous.z;
        const float speed = std::sqrt(dx * dx + dy * dy + dz * dz) * 1000.f / elapsed;
        // A stalled frame or a streamed transform jump starts a fresh cadence.
        // While the native wheels start, the handcar moves quite slowly.
        // At other times keep the idle-jitter threshold.
        const float movementFloor = pullingAway ? .015f : .075f;
        if (elapsed > 250 || !std::isfinite(speed) || speed < movementFloor || speed > 45.f) {
            pulsing_ = accent_ = rolling_ = false;
            return {};
        }

        const float pace = speed > 16.f ? 16.f : speed;
        RailRideFrames frames{};
        if (!rolling_ || sample.time - lastRoll_ >= 150) {
            // The bottom back motors carry a soft rolling texture below the
            // existing rail-joint clacks, with a separate vest playback slot.
            constexpr std::uint32_t seat = (1u << 17) | (1u << 18);
            frames.roll = {0, seat, static_cast<unsigned>(9.f + pace * .25f), 150, Channel::RailRoll};
            rolling_ = true;
            lastRoll_ = sample.time;
        }
        const auto gap = static_cast<unsigned>(480.f - 16.f * pace);
        if (pulsing_ && sample.time - lastPulse_ < gap) return frames;
        const auto intensity = static_cast<unsigned>(13.f + .75f * pace) + (accent_ ? 5u : 0u);
        const unsigned duration = accent_ ? 95 : 70;
        lastPulse_ = sample.time;
        pulsing_ = true;
        accent_ = !accent_;
        frames.clack = {Lower, Lower, intensity, duration, Channel::RailRide};
        return frames;
    }
};

inline Frame RailBrake()
{
    return {Chest | Lower, Lower, 48, 320, Channel::RailBrake};
}

struct MonorailFrames {
    Frame roll, transition;
};

inline Frame MonorailDeparture()
{
    return {Lower, Chest | Lower, 38, 230, Channel::RailRide};
}

class MonorailRide {
    RailRideSample previous_{};
    float speed_ = 0.f;
    std::uint32_t lastPulse_ = 0;
    bool moving_ = false, atRest_ = false, braking_ = false;

public:
    void Reset() { *this = {}; }

    MonorailFrames Tick(const RailRideSample& sample)
    {
        const auto previous = previous_;
        if (!sample.vehicle || previous.vehicle != sample.vehicle) {
            Reset();
            previous_ = sample;
            return {};
        }
        const auto elapsed = sample.time - previous.time;
        if (!elapsed) return {};
        const float dx = sample.x - previous.x, dy = sample.y - previous.y, dz = sample.z - previous.z;
        const float speed = std::sqrt(dx * dx + dy * dy + dz * dz) * 1000.f / elapsed;
        if (elapsed > 250 || !std::isfinite(speed) || speed > 45.f) {
            Reset();
            previous_ = sample;
            return {};
        }
        previous_ = sample;
        const float change = (speed - speed_) * elapsed / (elapsed + 160.f);
        speed_ += change;
        if (speed < .08f && speed_ < .18f) {
            atRest_ = true;
            moving_ = braking_ = false;
            return {};
        }
        if (!moving_ && speed_ < .22f) return {};

        MonorailFrames result;
        if (!moving_ && atRest_)
            result.transition = MonorailDeparture();
        const float acceleration = change * 1000.f / elapsed;
        if (moving_ && !braking_ && acceleration < -.6f && speed_ > .5f) {
            braking_ = true;
            result.transition = RailBrake();
        }
        if (!moving_ || sample.time - lastPulse_ >= 125) {
            const auto intensity = static_cast<unsigned>(11.f + 1.6f * std::fmin(speed_, 9.f));
            result.roll = {Lower, Chest | Lower, intensity, 160, Channel::RailRoll};
            lastPulse_ = sample.time;
        }
        moving_ = true;
        return result;
    }
};

inline Frame RailLanding()
{
    return {Lower, Chest | Lower, 54, 180, Channel::RailLanding};
}

inline Frame CraneImpact()
{
    return {Chest | Lower, Lower, 60, 220, Channel::CraneImpact};
}

enum class RailContact { None, Bump, Heavy, Crash };

class RailContactCue {
    const void *vehicle_ = nullptr;
    std::uint32_t time_ = 0;
    RailContact contact_ = RailContact::None;

public:
    Frame Tick(const RailRideSample &ride, RailContact contact)
    {
        if (!ride.vehicle || contact == RailContact::None)
            return {};
        // One collision can start several sound layers. Allow a stronger
        // layer to replace a weaker one in the same playback slot.
        if (ride.vehicle == vehicle_ && ride.time - time_ < 180 && contact <= contact_)
            return {};
        vehicle_ = ride.vehicle;
        time_ = ride.time;
        contact_ = contact;
        if (contact == RailContact::Crash)
            return {Chest | Lower, Chest | Lower, 86, 255, Channel::RailImpact};
        if (contact == RailContact::Heavy)
            return {Chest | Lower, Lower, 70, 175, Channel::RailImpact};
        return {Lower, Lower, 42, 100, Channel::RailImpact};
    }
};

class RailAnomaly {
    std::uint64_t next_ = 0;
public:
    Frame Tick(float distance, std::uint64_t now)
    {
        if (!std::isfinite(distance) || distance < 0.f || distance >= 32.f) {
            next_ = 0;
            return {};
        }
        if (now < next_) return {};
        const auto closeness = 1.f - distance / 32.f;
        next_ = now + static_cast<unsigned>(230.f - 105.f * closeness);
        return {0, Chest | Lower, static_cast<unsigned>(11.f + 38.f * closeness), 95, Channel::RailAnomaly};
    }
};

inline Frame RailSpark()
{
    return {0, Chest | Lower, 62, 110, Channel::RailSpark};
}

inline Frame ChaseFall(bool impact)
{
    return impact ? Frame{Lower, Chest | Lower, 65, 235, Channel::ChaseFall}
        : Frame{Chest, Lower, 39, 215, Channel::ChaseFall};
}

inline Frame ChasePass()
{
    return {Lower, Chest | Lower, 40, 440, Channel::ChasePass};
}

inline Frame ChasePull()
{
    constexpr auto shoulders = (1u << 1) | (1u << 2) | (1u << 5) | (1u << 6);
    return {shoulders, 0, 54, 290, Channel::ChasePull};
}

inline Frame ChaseFlame(bool ignition)
{
    constexpr auto side = (1u << 4) | (1u << 8) | (1u << 12);
    return {side, side, ignition ? 46u : 30u, 155, Channel::ChaseFlame};
}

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

constexpr Frame Resurface()
{
    return {Chest, 0, 21, 135, Channel::WaterCrossing};
}

inline Frame NearbyCarInWater(bool splash, float distance, Direction direction)
{
    constexpr float reach = 18.f;
    if (!(distance >= 0.f && distance < reach)) return {};
    const float proximity = std::fmin(1.f, (reach - distance) / 12.f);
    const unsigned intensity = static_cast<unsigned>((splash ? 44.f : 24.f) * proximity);
    if (!intensity) return {};
    constexpr std::uint32_t left = (1u << 12) | (1u << 16);
    constexpr std::uint32_t right = left << 3;
    auto frame = Directional(direction, left | right, left, right, intensity, splash ? 185u : 280u);
    frame.channel = Channel::WaterCrossing;
    return frame;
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

inline Frame NonGunfire(Damage damage, Panel panel, float loss, std::uint32_t sequence = 0)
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
    case Damage::Radiation: {
        // Scatter each native radiation tick across the vest independently.
        std::uint32_t points = (sequence + 1u) * 0x9e3779b9u;
        points ^= points >> 16;
        points *= 0x7feb352du;
        points ^= points >> 15;
        return {1u << (points % 20), 1u << ((points >> 16) % 20),
            loss >= .15f ? 37u : 27u, 70, Channel::Radiation};
    }
    case Damage::Other:
        return directed(Chest, loss >= .15f ? 46 : 28, 75);
    }
    return {};
}

inline Frame GeigerClick(std::uint32_t sequence)
{
    auto cue = NonGunfire(Damage::Radiation, Panel::Unknown, .15f, sequence);
    const unsigned side = (sequence & 1u) ? 4u : 1u;
    cue.front |= ((cue.front << side) | (cue.front >> (20u - side))) & AllMotors;
    cue.back |= ((cue.back >> side) | (cue.back << (20u - side))) & AllMotors;
    cue.duration = 110;
    return cue;
}

class RadiationAmbience {
    std::uint64_t next = 0;
    std::uint32_t sequence = 0;

public:
    Frame Tick(bool active, std::uint64_t now, std::uint64_t nativePulse)
    {
        if (!active) {
            next = 0;
            return {};
        }
        if (now < next || (nativePulse && now - nativePulse < 280))
            return {};
        next = now + 350;
        return NonGunfire(Damage::Radiation, Panel::Unknown, .01f, sequence++);
    }
};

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

inline Frame LadderBreak()
{
    constexpr auto upper = Chest | (1u << 0) | (1u << 3);
    return {upper, upper, 62, 370, Channel::Ladder};
}

class LadderMotion {
    std::uint64_t started_ = 0;
    unsigned stage_ = 0, lastBeat_ = 4;

public:
    Frame Tick(const float displacementSquared[4], std::uint64_t now)
    {
        // Squared displacement of each tracked pose axis from the clip's
        // neutral basis. These crossings precede the measured impact peaks.
        constexpr float onset[] = {.018f, .029f, .05f, .12f};
        unsigned reached = stage_;
        for (unsigned i = stage_; i < 4; ++i)
            if (displacementSquared[i] > onset[i] * onset[i])
                reached = i + 1;
        if (reached > stage_) {
            stage_ = reached;
            started_ = now;
            lastBeat_ = 4;
            if (stage_ == 4)
                return LadderBreak();
        }
        if (stage_ == 0 || stage_ == 4 || now - started_ >= 256)
            return {};

        const unsigned beat = unsigned((now - started_) / 64);
        if (beat == lastBeat_)
            return {};
        lastBeat_ = beat;
        constexpr std::uint32_t left = (1u << 1) | (1u << 5) | (1u << 9);
        constexpr std::uint32_t right = (1u << 2) | (1u << 6) | (1u << 10);
        constexpr unsigned strength[] = {36, 30, 24, 17};
        const auto side = beat & 1 ? right : left;
        return {side, side, strength[beat] + 2 * stage_, 49, Channel::Ladder};
    }
};

inline Frame LadderCatch()
{
    constexpr auto upper = Chest | (1u << 0) | (1u << 3);
    return {upper, upper, 62, 370, Channel::World};
}

inline Frame GateFall()
{
    return {Lower, Chest | Lower, 74, 240, Channel::World};
}

inline Frame Knockdown()
{
    return {Lower, Chest | Lower, 76, 175, Channel::World};
}

inline Frame VehicleCrash()
{
    return {AllMotors, AllMotors, 87, 245, Channel::World};
}

inline Frame Thunder()
{
    return {Chest | Lower, Chest | Lower, 62, 580, Channel::Thunder};
}

inline Frame TowerVisionPulse()
{
    return {Chest, Chest, 28, 165, Channel::World};
}

inline Frame TowerDemonGrab()
{
    constexpr auto shoulders = (1u << 1) | (1u << 2) | (1u << 5) | (1u << 6);
    return {shoulders, shoulders, 56, 240, Channel::World};
}

class WindGusts {
    std::uint64_t next_ = 0;
    unsigned phase_ = 0;

public:
    static constexpr std::uint64_t OutdoorLeaseMs = 12000;
    static constexpr unsigned MaxIntensity = 15;
    static constexpr unsigned MinGapMs = 940;

    Frame Tick(bool exposed, std::uint64_t now, bool strongWind = false)
    {
        if (!exposed) {
            *this = {};
            return {};
        }
        if (now < next_) return {};
        constexpr unsigned strength[] = {10, MaxIntensity, 11};
        constexpr unsigned duration[] = {80, 115, 90};
        constexpr unsigned gap[] = {MinGapMs, 1420, 1730};
        const unsigned phase = phase_;
        phase_ = (phase_ + 1) % 3;
        if (strongWind) {
            constexpr unsigned gustStrength[] = {28, 39, 32};
            constexpr unsigned gustDuration[] = {360, 520, 410};
            constexpr unsigned gustInterval[] = {560, 720, 890};
            next_ = now + gustInterval[phase];
            return {phase == 1 ? Chest : Lower, phase == 0 ? Chest : Lower,
                gustStrength[phase], gustDuration[phase], Channel::Wind};
        }
        next_ = now + gap[phase];
        constexpr std::uint32_t lowerPair = (1u << 13) | (1u << 14);
        return {lowerPair, phase == 1 ? lowerPair : 0u, strength[phase], duration[phase], Channel::Wind};
    }
};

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
