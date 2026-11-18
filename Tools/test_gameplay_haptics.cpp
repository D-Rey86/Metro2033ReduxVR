#include "../ThirdParty/3Dmigoto/DirectX11/GameplayHaptics.h"

#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    using namespace GameplayHaptics;
    const auto rifle = WeaponPattern(0xa454a0);
    const auto shotgun = WeaponPattern(0xa769f0);
    assert(shotgun.weaponUs > rifle.weaponUs && shotgun.durationMs > rifle.durationMs);
    assert(WeaponPattern(0xa67ec0).weaponUs < rifle.weaponUs);
    assert(WeaponPattern(0xa72fe0, true).durationMs > WeaponPattern(0xa72fe0).durationMs);

    const Envelope recoil{100, rifle};
    assert(!recoil.Sample(99, false).Active());
    assert(!recoil.Sample(100 + rifle.durationMs, false).Active());
    const auto rightHanded = recoil.Sample(100, false);
    const auto leftHanded = recoil.Sample(100, true);
    assert(rightHanded.leftUs == rifle.supportUs && rightHanded.rightUs == rifle.weaponUs);
    assert(leftHanded.leftUs == rightHanded.rightUs && leftHanded.rightUs == rightHanded.leftUs);
    assert(recoil.Sample(100 + rifle.durationMs - 1, false).rightUs < rifle.weaponUs);

    const auto nearBlast = ExplosionPattern(3.f);
    const auto remoteBlast = ExplosionPattern(12.f);
    assert(nearBlast.weaponUs == nearBlast.supportUs && nearBlast.weaponUs > remoteBlast.weaponUs);
    assert(nearBlast.durationMs > remoteBlast.durationMs);
    assert(!ExplosionPattern(15.f).durationMs);
    assert(!ExplosionPattern(std::numeric_limits<float>::quiet_NaN()).durationMs);
    const auto mixed = Mix(NativeMotors(0xFFFF0000u), Envelope{100, nearBlast}.Sample(100, false));
    assert(mixed.leftUs == nearBlast.supportUs && mixed.rightUs == MaxPulseUs);
    assert(!NativeMotors(0).Active());

    const auto smallHit = DamagePattern(1.f, .98f);
    const auto hardHit = DamagePattern(.80f, .55f);
    assert(smallHit.weaponUs == smallHit.supportUs && smallHit.weaponUs > 0);
    assert(hardHit.weaponUs > smallHit.weaponUs && hardHit.durationMs > smallHit.durationMs);
    assert(hardHit.durationMs < nearBlast.durationMs);
    assert(!DamagePattern(.4f, .7f).durationMs && !DamagePattern(1.f, .999f).durationMs);
    assert(!DamagePattern(0.f, -.1f).durationMs);
    assert(DamagePattern(.1f, -2.f).weaponUs == DamagePattern(.1f, 0.f).weaponUs);
    assert(OpenXRAmplitude(0) == 0.f && OpenXRAmplitude(MaxPulseUs) == 1.f);
    assert(OpenXRAmplitude(rifle.weaponUs) > OpenXRAmplitude(rifle.supportUs));

    const auto grip = InteractionPattern(0, Interaction::Grip);
    const auto deposit = InteractionPattern(0, Interaction::Collect);
    const auto swap = InteractionPattern(0, Interaction::Swap);
    assert(!grip.weaponUs && grip.supportUs < deposit.supportUs && deposit.supportUs < swap.supportUs);
    assert(InteractionPattern(1, Interaction::DryFire).weaponUs < rifle.weaponUs);
    const auto filter = InteractionPattern(1, Interaction::FilterTwist);
    const auto injection = InteractionPattern(0, Interaction::Injection);
    const auto pump = InteractionPattern(0, Interaction::PumpStroke);
    assert(filter.weaponUs > injection.supportUs && injection.supportUs > pump.supportUs);
    assert(!filter.supportUs && !injection.weaponUs && !pump.weaponUs);
    assert(Envelope({100, filter}).Sample(100, true).leftUs == filter.weaponUs);
    assert(Envelope({100, pump}).Sample(100, true).rightUs == pump.supportUs);

    PumpCredit credit;
    assert(!credit.Observe(.7f, true));
    credit.Start(.7f);
    assert(!credit.Observe(.7f, true) && credit.Pending());
    assert(credit.Observe(.71f, true) && !credit.Pending());
    assert(!credit.Observe(.72f, true));
    credit.Start(1.f);
    assert(!credit.Observe(1.f, false) && !credit.Pending());
    assert(!credit.Observe(1.1f, true));
    assert(!ChargeIncreased(.9f, std::numeric_limits<float>::infinity()));
    ContactCue contact;
    assert(!contact.Observe(0, 100, true, 3.f).durationMs);
    contact.Observe(0, 110, false, 0.f);
    contact.Observe(0, 120, false, 0.f);
    assert(!contact.Observe(0, 130, true, .5f).durationMs);
    contact.Observe(0, 180, false, 0.f);
    contact.Observe(0, 190, false, 0.f);
    assert(contact.Observe(0, 200, true, 1.8f).supportUs > grip.supportUs);
    assert(!contact.Observe(0, 350, true, 2.f).durationMs);
    assert(!LandingPattern(.15f).durationMs);
    assert(LandingPattern(.8f).weaponUs > LandingPattern(.55f).weaponUs);
    ScriptedImpactCue script;
    const auto jolt = script.Observe(100, .15f, .15f);
    assert(jolt.weaponUs == jolt.supportUs && jolt.durationMs > LandingPattern(.8f).durationMs);
    assert(script.Observe(270, .15f, .15f).durationMs == jolt.durationMs);
    script.Played(270);
    assert(!script.Observe(450, .15f, .15f).durationMs);
    assert(!script.Observe(500, 0.f, .9f).durationMs);
    assert(script.Observe(540, .7f, .7f).weaponUs > jolt.weaponUs);
    std::puts("PASS: recoil, blast, damage, interaction, contact, landing and scripted rumble");
}
