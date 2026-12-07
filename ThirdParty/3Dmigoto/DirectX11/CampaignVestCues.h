#pragma once

#include "VestHaptics.h"
#include <cstring>

namespace CampaignVest {

enum class Cue { None, Gate, Breach, Rockfall, Metal, ElevatorJolt, HeavyImpact, Ice, Wingbeat, Shove, Thunder };

struct Resource {
    const char* name;
    std::size_t length;
    Cue cue;
    template<std::size_t N> constexpr Resource(const char (&key)[N], Cue kind) : name(key), length(N-1), cue(kind) {}
};

// Stock sound groups and their packaged variants in lexical order.
constexpr Resource Resources[] = {
    {"ambients\\l12_circus\\cir_timbering_fall", Cue::Breach},
    {"ambients\\thunder\\c_thunder_1", Cue::Thunder},
    {"ambients\\thunder\\c_thunder_2", Cue::Thunder},
    {"ambients\\thunder\\indoor_thunder", Cue::Thunder},
    {"ambients\\thunder\\indoor_thunder_1", Cue::Thunder},
    {"ambients\\thunder\\indoor_thunder_2", Cue::Thunder},
    {"ambients\\thunder\\indoor_thunder_3", Cue::Thunder},
    {"ambients\\thunder\\thunder", Cue::Thunder},
    {"ambients\\thunder\\thunder_1", Cue::Thunder},
    {"ambients\\thunder\\thunder_2", Cue::Thunder},
    {"ambients\\thunder\\thunder_3", Cue::Thunder},
    {"anomaly\\ghost_train_crash", Cue::HeavyImpact},
    {"anomaly\\junk_crash_01", Cue::Metal},
    {"anomaly\\stones_fall", Cue::Rockfall},
    {"anomaly\\stones_fall_1", Cue::Rockfall},
    {"anomaly\\stones_fall_2", Cue::Rockfall},
    {"anomaly\\stones_fall_3", Cue::Rockfall},
    {"cutscenes\\l14_bridge_2\\l14_demon_flap", Cue::Wingbeat},
    {"cutscenes\\l20_d6_defense\\l20_metal_crash1", Cue::Metal},
    {"cutscenes\\m33_l24_alley\\m33_l24_door_library_close", Cue::Gate},
    {"cutscenes\\m33_l24_alley\\m33_l24_door_library_open", Cue::Gate},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_fall", Cue::ElevatorJolt},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_heavy_hit", Cue::HeavyImpact},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_heavy_hit_1", Cue::HeavyImpact},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_heavy_hit_2", Cue::HeavyImpact},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_hit", Cue::ElevatorJolt},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_hit_1", Cue::ElevatorJolt},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_hit_2", Cue::ElevatorJolt},
    {"cutscenes\\m33_l36_ostankino\\m33_l36_elevator_hit_3", Cue::ElevatorJolt},
    {"material_new\\bricks\\bricks_crash_large", Cue::Rockfall},
    {"material_new\\bricks\\bricks_crash_large_1", Cue::Rockfall},
    {"material_new\\bricks\\bricks_crash_large_2", Cue::Rockfall},
    {"material_new\\wood\\big\\door_crash_large_1", Cue::Breach},
    {"material_new\\wood\\big\\wood_crash_large", Cue::Breach},
    {"material_new\\wood\\big\\wood_crash_large_1", Cue::Breach},
    {"objects\\anomalies\\anomaly_door_crash", Cue::Breach},
    {"objects\\door\\door_crash_large", Cue::Breach},
    {"objects\\door\\door_heavy_close", Cue::Gate},
    {"objects\\door\\door_heavy_open", Cue::Gate},
    {"objects\\door\\door_metal_doorhandle\\door_metal_doorhandle_fast_open_kick_noise", Cue::Breach},
    {"objects\\door\\door_metal_doorhandle\\door_metal_doorhandle_fast_open_kick_noise1", Cue::Breach},
    {"objects\\door\\door_metal_doorhandle\\door_metal_doorhandle_fast_open_kick_noise2", Cue::Breach},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_closed", Cue::Gate},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_closed1", Cue::Gate},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_fast_open_kick_noise", Cue::Gate},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_fast_open_kick_noise1", Cue::Gate},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_fast_open_kick_noise2", Cue::Gate},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_hit", Cue::Gate},
    {"objects\\door\\door_metal_heavy\\door_metal_heavy_hit1", Cue::Gate},
    {"objects\\door\\door_metal_regular\\door_metal_regular_fast_open_kick_noise", Cue::Breach},
    {"objects\\door\\door_metal_regular\\door_metal_regular_fast_open_kick_noise1", Cue::Breach},
    {"objects\\door\\door_metal_regular\\door_metal_regular_fast_open_kick_noise2", Cue::Breach},
    {"objects\\door\\door_wicket\\door_wicket_fast_open_kick_noise", Cue::Breach},
    {"objects\\door\\door_wicket\\door_wicket_fast_open_kick_noise1", Cue::Breach},
    {"objects\\germozatvor\\vorota_close", Cue::Gate},
    {"objects\\germozatvor\\vorota_hand_close", Cue::Gate},
    {"objects\\germozatvor\\vorota_hand_open", Cue::Gate},
    {"objects\\germozatvor\\vorota_open", Cue::Gate},
    {"objects\\ice_elements\\ice_cracking", Cue::Ice},
    {"objects\\ice_elements\\icicle_fall_big", Cue::Rockfall},
    {"objects\\metal_element\\big_crash", Cue::Metal},
    {"objects\\metal_element\\fall_lyustra", Cue::Metal},
    {"objects\\metal_element\\huge_crash", Cue::Metal},
    {"objects\\metal_element\\huge_crash_2", Cue::Metal},
    {"objects\\metal_element\\l02_escape_falling_metal", Cue::Metal},
    {"objects\\metal_element\\metal_crash", Cue::Metal},
    {"objects\\metal_element\\metal_crash_1", Cue::Metal},
    {"objects\\metal_element\\metal_crash_2", Cue::Metal},
    {"objects\\metal_element\\metal_crash_3", Cue::Metal},
    {"objects\\metal_element\\metal_crash_4", Cue::Metal},
    {"objects\\metal_element\\metal_crash_5", Cue::Metal},
    {"objects\\metal_element\\pipe_falldown_1", Cue::Metal},
    {"objects\\stone_elements\\huge_fall", Cue::Rockfall},
    {"objects\\stone_elements\\stone_fall", Cue::Rockfall},
    {"objects\\stone_elements\\stone_fall_1", Cue::Rockfall},
    {"objects\\stone_elements\\stone_fall_2", Cue::Rockfall},
    {"objects\\stone_elements\\stone_fall_3", Cue::Rockfall},
    {"objects\\stone_elements\\stone_fall_4", Cue::Rockfall},
    {"scenario\\d6\\objects\\germozatvor\\zatvor_open_01", Cue::Gate},
    {"scenario\\l01_vdnh\\germogate\\left_close", Cue::Gate},
    {"scenario\\l01_vdnh\\germogate\\left_open", Cue::Gate},
    {"scenario\\l01_vdnh\\germogate\\right_close", Cue::Gate},
    {"scenario\\l01_vdnh\\germogate\\right_open", Cue::Gate},
    {"scenario\\market\\l04_box_push", Cue::Shove},
};

inline Cue Identify(const char* name, std::size_t size)
{
    if (!name || size == 0 || size > 110) return Cue::None;
    if (size > 5 && std::memcmp(name, "2033\\", 5) == 0) { name += 5; size -= 5; }
    std::size_t first = 0, end = sizeof(Resources) / sizeof(Resources[0]);
    while (first < end) {
        const auto middle = first + (end - first) / 2;
        const auto& entry = Resources[middle];
        int order = std::memcmp(name, entry.name, size < entry.length ? size : entry.length);
        if (!order) {
            if (size == entry.length) return entry.cue;
            order = size < entry.length ? -1 : 1;
        }
        if (order < 0) end = middle;
        else first = middle + 1;
    }
    return Cue::None;
}

struct Pattern {
    float radius;
    unsigned strength, duration, row;
};

inline Pattern Profile(Cue cue)
{
    switch (cue) {
    case Cue::Gate:        return {16, 30, 170, 12};
    case Cue::Breach:      return {13, 43, 100, 8};
    case Cue::Rockfall:    return {20, 45, 230, 12};
    case Cue::Metal:       return {18, 39, 145, 8};
    case Cue::ElevatorJolt:return {16, 43, 195, 12};
    case Cue::HeavyImpact: return {24, 61, 240, 12};
    case Cue::Ice:         return {6, 24, 75, 12};
    case Cue::Wingbeat:    return {10, 32, 150, 0};
    case Cue::Shove:       return {5, 22, 140, 12};
    case Cue::Thunder:     return {90, 38, 410, 8};
    default:               return {};
    }
}

inline VestHaptics::Frame Impact(Cue cue, float distance, VestHaptics::Direction from)
{
    using namespace VestHaptics;
    const auto p = Profile(cue);
    if (!(distance >= 0.f && distance < p.radius)) return {};
    const auto strength = static_cast<unsigned>(p.strength * std::fmin(1.f, 1.25f * (1.f - distance / p.radius)));
    if (strength < 5) return {};
    const auto left = 0x11u << p.row, right = left << 3;
    Frame result;
    if (from != Direction::Unknown)
        result = Directional(from, (left | right), left, right, strength, p.duration);
    else if (distance < 1.5f)
        result = {left | right, left | right, strength, p.duration};
    result.channel = cue == Cue::Thunder ? Channel::Thunder : Channel::CampaignImpact;
    return result;
}

// Door leaves and falling debris can fire several authored sounds in one impact.
struct Burst {
    std::uint64_t last = 0;
    unsigned strength = 0;
    bool Accept(std::uint64_t now, unsigned next)
    {
        if (strength && now - last < 260 && next <= strength + 8) return false;
        last = now;
        strength = next;
        return true;
    }
};


// RMS of the authored bass band (25-180 Hz) in successive 200 ms windows.
// Both sounds are single mixed tracks; individual scrapes and the fire front
// do not trigger additional native sound-start events.
enum class Sequence : unsigned {
    None, CaveGate, CursedFire, TowerElevator, CaveMonorailApproach, AlleyCollapse, DepositoryElevator
};

enum class MonorailSound { None, Departure, Approach, Brake };

inline MonorailSound IdentifyMonorailSound(const char* name, std::size_t size)
{
    constexpr char folder[] = "scenario\\d6\\objects\\monorail\\d6_mono_";
    if (!name) return MonorailSound::None;
    if (size > 5 && std::memcmp(name, "2033\\", 5) == 0) { name += 5; size -= 5; }
    if (size <= sizeof(folder)-1 || std::memcmp(name, folder, sizeof(folder)-1)) return MonorailSound::None;
    name += sizeof(folder)-1;
    size -= sizeof(folder)-1;
    if (size == 5 && !std::memcmp(name, "start", 5)) return MonorailSound::Departure;
    if (size == 3 && !std::memcmp(name, "run", 3)) return MonorailSound::Approach;
    if (size == 4 && !std::memcmp(name, "stop", 4)) return MonorailSound::Brake;
    return MonorailSound::None;
}

inline VestHaptics::Frame SequenceFrame(Sequence cue,unsigned step) {
    static constexpr unsigned char gate[]={1,0,0,1,0,1,1,4,1,1,1,1,0,0,0,0,7,0,1,4,5,1,9,1,0,3,3,1,0,0,0,0,0,1,3,1,0,13,1,0,1,1,9,8,5,5,5,4,8,6,11,11,13,15,28,28,56,60,55,37,34,33,20,6,5,0,1,1,3,0,0,1,0,2,0,3,0,0};
    static constexpr unsigned char fire[]={27,27,34,40,47,37,25,37,19,37,30,30,42,39,41,39,41,40,42,39,39,34,44,39,28,21,25,25,21,22,18,21,24,14,15,12,11,12,10,9,8,8,5,5,3,2,2,1,1,1,0,0,0};
    using namespace VestHaptics;
    // Relative to the initial crumble emitter. The large slabs land in a
    // staggered burst after the initial particle sound has already played.
    if (cue == Sequence::AlleyCollapse) {
        constexpr unsigned strength[] = {38, 72, 57, 65, 50, 38, 33, 26, 20, 14};
        constexpr unsigned firstImpact = 17;
        if (step >= firstImpact && step < firstImpact + sizeof(strength) / sizeof(strength[0]))
            return {Chest | Lower, Lower, strength[step - firstImpact], 200, Channel::CampaignImpact};
    }
    // The knockdown, roar and elevator are in the same mixed cutscene cue.
    // The landing, free fall and touchdown steps follow the native lift path.
    if (cue == Sequence::DepositoryElevator) {
        if (step >= 79 && step <= 90) {
            constexpr unsigned breath[] = {10, 14, 19, 26, 32, 37, 35, 30, 25, 21, 15, 10};
            return {Chest | (1u << 1) | (1u << 2), 0, breath[step - 79], 200, Channel::CampaignImpact};
        }
        if (step >= 117 && step < 134) {
            constexpr unsigned shake[] = {77, 49, 37, 51, 30, 40, 28, 38, 25, 36, 25, 35, 29, 23, 28, 22, 19};
            return {Chest | Lower, Chest | Lower, shake[step - 117], 200, Channel::MachineryRide};
        }
        if (step >= 134 && step < 141)
            return {Lower, Chest | Lower, 29u + (step - 134) * 6u, 200, Channel::MachineryRide};
        if (step == 141)
            return {Chest | Lower, Chest | Lower, 94, 360, Channel::CampaignImpact};
        if (step == 143)
            return {Lower, Lower, 47, 270, Channel::CampaignImpact};
    }
    // Cave's platform approach sound lasts 4.95 seconds. Use a softer
    // growing rumble while the player waits outside the carriage.
    if(cue==Sequence::CaveMonorailApproach && step<25)
        return {Lower, Lower, 11u + step/2u, 200, Channel::RailRoll};
    if(cue==Sequence::TowerElevator && (step%2)==0)
        return {Lower,Lower|Chest,static_cast<unsigned>(step%4 ? 15 : 18),400,Channel::MachineryRide};
    if(cue==Sequence::CaveGate && step<sizeof(gate)){
        const unsigned strength=gate[step];
        if(strength<3)return {};
        return {strength>=20 ? Chest|Lower : 0,Lower|Chest,strength,200,Channel::CampaignImpact};
    }
    if(cue==Sequence::CursedFire && step<sizeof(fire) && fire[step]>=4)
        return {Chest|Lower,step>=10?Chest|Lower:Lower,fire[step],200,Channel::ScriptedBlast};
    return {};
}
} // namespace CampaignVest
