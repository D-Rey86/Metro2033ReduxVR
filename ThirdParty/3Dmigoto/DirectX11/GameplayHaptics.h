#pragma once

#include <cmath>
#include <cstdint>

namespace GameplayHaptics {

enum class EventKind : std::uint8_t {
    WeaponFire, Explosion, PlayerDamage, SupportInteraction, WeaponInteraction,
    Landing, ScriptedImpact, Count
};

// Both hands are expressed in gameplay roles. Support receives recoil only
// while it is bracing the same weapon, or while gripping a mounted gun.
struct Pattern {
    std::uint16_t weaponUs;
    std::uint16_t supportUs;
    std::uint16_t durationMs;
};

constexpr unsigned MaxPulseUs = 3999;

enum class Interaction : std::uint8_t { Grip, Collect, Swap, DryFire, FilterTwist, Injection, PumpStroke };

inline Pattern HandPattern(unsigned role, std::uint16_t peak, std::uint16_t duration) {
    return {role == 1 ? peak : std::uint16_t(0), role == 0 ? peak : std::uint16_t(0), duration};
}

inline Pattern InteractionPattern(unsigned role, Interaction event) {
    switch (event) {
    case Interaction::Grip: return HandPattern(role, 720, 22);
    case Interaction::Collect: return HandPattern(role, 1450, 34);
    case Interaction::Swap: return HandPattern(role, 2100, 49);
    case Interaction::DryFire: return HandPattern(role, 970, 25);
    // Replacing the filter can delay the next render update during the native transition.
    case Interaction::FilterTwist: return HandPattern(role, 1240, 85);
    case Interaction::Injection: return HandPattern(role, 1090, 48);
    case Interaction::PumpStroke: return HandPattern(role, 810, 48);
    }
    return {};
}

inline bool ChargeIncreased(float before, float after) {
    return std::isfinite(before) && std::isfinite(after) && before >= 0.f && after > before;
}

struct PumpCredit {
    float before = -1.f;

    bool Pending() const { return before >= 0.f; }
    void Start(float pressure) { before = pressure; }

    bool Observe(float current, bool inFlight) {
        const bool credited = Pending() && ChargeIncreased(before, current);
        if (credited || !inFlight) before = -1.f;
        return credited;
    }
};

inline Pattern ContactPattern(unsigned role, float speed) {
    if (!std::isfinite(speed) || speed < .65f) return {};
    const float strength = speed < 2.5f ? (speed - .65f) / 1.85f : 1.f;
    return HandPattern(role, static_cast<std::uint16_t>(650.f + strength * 950.f),
        static_cast<std::uint16_t>(22.f + strength * 14.f));
}

struct ContactCue {
    unsigned clearFrames = 0;
    std::uint64_t lastImpact = 0;

    Pattern Observe(unsigned role, std::uint64_t now, bool contact, float inwardSpeed) {
        if (!contact) {
            if (clearFrames < 2) ++clearFrames;
            return {};
        }
        const bool onset = clearFrames == 2;
        clearFrames = 0;
        if (!onset || (lastImpact && now - lastImpact < 120)) return {};
        const auto pattern = ContactPattern(role, inwardSpeed);
        if (pattern.durationMs) lastImpact = now;
        return pattern;
    }
};

inline Pattern WeaponPattern(unsigned nativeType, bool bigun = false) {
    switch (nativeType) {
    case 0xa7a460: return {3300, 1400, 46};  // Revolver
    case 0xa41b90: return {2200, 1000, 28};  // Bastard
    case 0xa454a0: return {3000, 1450, 36};  // Kalash
    case 0xa5d970: return {2550, 1250, 34};  // Kalash 2012
    case 0xa4ff50: return {2300, 1150, 32};  // VSV
    case 0xa769f0: return {3900, 2350, 66};  // Duplet
    case 0xa72fe0: return bigun ? Pattern{3850, 2400, 69} : Pattern{3700, 2000, 57};
    case 0xa7dd60: return {3900, 2650, 53};  // Abzats
    case 0xa64450: return {1850, 850, 27};   // Tikhar
    case 0xa67ec0: return {1450, 750, 34};   // Helsing
    case 0xa81990: return {3750, 1950, 74};  // Hellbreath
    case 0xa6f4b0: return {1550, 900, 44};   // Flamethrower
    default: return {};
    }
}

inline Pattern ExplosionPattern(float distanceMetres) {
    constexpr float rangeMetres = 15.f;
    if (!std::isfinite(distanceMetres) || distanceMetres < 0.f || distanceMetres >= rangeMetres) return {};
    const float fraction = distanceMetres / rangeMetres;
    const float strength = 1.f - fraction * fraction;
    const auto pulse = static_cast<std::uint16_t>(MaxPulseUs * strength);
    return {pulse, pulse, static_cast<std::uint16_t>(120.f + 230.f * strength)};
}

inline Pattern DamagePattern(float before, float after) {
    if (!std::isfinite(before) || !std::isfinite(after) || before <= 0.f || before > 1.f)
        return {};
    const float damage = before - (after > 0.f ? after : 0.f);
    // Fractional health bookkeeping and healing should stay silent.
    if (damage < .004f) return {};
    const float severity = damage < .25f ? std::sqrt(damage / .25f) : 1.f;
    const auto pulse = static_cast<std::uint16_t>(800.f + severity * 2700.f);
    return {pulse, pulse, static_cast<std::uint16_t>(32.f + severity * 62.f)};
}

inline Pattern LandingPattern(float airSeconds) {
    if (!std::isfinite(airSeconds) || airSeconds < .32f) return {};
    const float strength = airSeconds < .85f ? (airSeconds - .32f) / .53f : 1.f;
    const auto peak = static_cast<std::uint16_t>(950.f + 1700.f * strength);
    return {peak, peak, static_cast<std::uint16_t>(38.f + 40.f * strength)};
}

struct ScriptedImpactCue {
    float previous = 0.f;
    std::uint64_t lastImpact = 0;
    bool pending = false;

    Pattern Observe(std::uint64_t now, float left, float right) {
        if (!std::isfinite(left) || !std::isfinite(right)) return {};
        // Repeated samples sustain the native rumble. Add an accent to a
        // sharp rise shared by both motors, such as an authored camera jolt.
        const float shared = left < right ? left : right;
        const float level = shared > 1.f ? 1.f : shared > 0.f ? shared : 0.f;
        const float increase = level - previous;
        previous = level;
        if (level < .12f) pending = false;
        else if (increase >= .10f) pending = true;
        if (!pending || (lastImpact && now - lastImpact < 260)) return {};
        const auto peak = static_cast<std::uint16_t>(850.f + 3000.f * level);
        return {peak, peak, static_cast<std::uint16_t>(108.f + 175.f * level)};
    }

    void Played(std::uint64_t now) { pending = false; lastImpact = now; }
};

inline float OpenXRAmplitude(unsigned pulseUs) {
    return static_cast<float>(pulseUs) / MaxPulseUs;
}

struct Motors {
    unsigned leftUs = 0;
    unsigned rightUs = 0;
    bool Active() const { return leftUs || rightUs; }
};

struct Envelope {
    std::uint64_t start = 0;
    Pattern pattern{};

    Motors Sample(std::uint64_t now, bool leftHanded) const {
        const auto duration = pattern.durationMs;
        if (!duration || now < start || now - start >= duration) return {};
        const auto elapsed = unsigned(now - start);
        // Start with a short, sharp impulse and taper the following pulses.
        const auto remaining = elapsed * 2 <= duration
            ? unsigned(duration) : 2 * (duration - elapsed);
        const auto weapon = (pattern.weaponUs * remaining) / duration;
        const auto support = (pattern.supportUs * remaining) / duration;
        return leftHanded ? Motors{weapon, support} : Motors{support, weapon};
    }
};

inline unsigned Strongest(unsigned a, unsigned b) {
    const auto peak = a > b ? a : b;
    return peak > MaxPulseUs ? MaxPulseUs : peak;
}

inline Motors Mix(Motors a, Motors b) {
    return {Strongest(a.leftUs,b.leftUs), Strongest(a.rightUs,b.rightUs)};
}

inline Motors NativeMotors(std::uint32_t packed) {
    return {(packed & 0xFFFFu) * MaxPulseUs / 65535u,
        (packed >> 16) * MaxPulseUs / 65535u};
}

} // namespace GameplayHaptics
