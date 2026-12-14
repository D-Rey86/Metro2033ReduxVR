#include "../ThirdParty/3Dmigoto/DirectX11/NativeBodyTurnIntent.h"
#include "../ThirdParty/3Dmigoto/DirectX11/AlternateEyeTurn.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
static void Check(bool value) {
    ++checks;
    if (!value) { fprintf(stderr, "FAIL %u\n", checks); exit(1); }
}
static void TestAlternateEyeTurn()
{
    using namespace AlternateEyeTurn;
    constexpr float dead = 0.33f;
    Check(SmoothUnits(dead, dead, 1.0 / 90) == 0.0f);
    Check(SmoothUnits(1.0f, dead, 0.0) == 0.0f);
    Check(SmoothUnits(1.0f, dead, 0.1) == 30.0f);
    Check(SmoothUnits(1.0f, dead, 1.0 / 90) == 10.0f);
    Check(SmoothUnits(-1.0f, dead, 1.0 / 120) == -7.5f);
    Check(SmoothUnits(dead + 0.01f, dead, 1.0 / 90) < 0.2f);
    Check(SmoothUnits(0.75f, dead, 1.0 / 72) * 72 == SmoothUnits(0.75f, dead, 1.0 / 144) * 144);
    NativeBodyTurn::Intent input;
    input.Publish(-7.5f, true, false);
    Check(input.Take() == -7.5f && input.Take() == 0.0f);

    const float first[9] = {0,0,-1, 0,1,0, 1,0,0};
    float second[9] = {1,0,0, 0,0.8f,-0.6f, 0,0.6f,0.8f};
    Heading heading;
    Check(GetHeading(first, &heading));
    MatchHeading(second, heading);
    Check(std::fabs(second[6] - 0.8f) < 0.0001f && std::fabs(second[8]) < 0.0001f);
    Check(second[1] == 0.0f && second[4] == 0.8f && second[7] == 0.6f);
    const float vertical[9] = {1,0,0, 0,0,-1, 0,1,0};
    Check(!GetHeading(vertical, &heading));
}
int main() {
    NativeBodyTurn::Intent intent;
    Check(intent.Take() == 0);
    intent.Publish(30, true, false);
    Check(intent.Take() == 30);
    Check(intent.Take() == 0); // repeated native update cannot duplicate input
    intent.Publish(30, true, false);
    intent.Publish(-15, true, false);
    Check(intent.Take() == -15); // newest intent, not a stale 30-15 backlog
    intent.Publish(30, true, false);
    intent.Publish(0, false, false);
    Check(intent.Take() == 0); // release before consumption
    intent.Publish(30, true, false);
    intent.Clear();
    Check(intent.Take() == 0); // menu, tracking loss, toggle, recenter
    intent.Publish(494, true, true);
    intent.Publish(0, true, true);
    Check(intent.Take() == 494); // preserve one snap across latched polls
    for (unsigned i = 0; i < 100; ++i) {
        intent.Publish(0, true, true);
        Check(intent.Take() == 0); // holding cannot repeat the snap
    }
    intent.Publish(0, false, true);
    intent.Publish(-494, true, true);
    Check(intent.Take() == -494);
    intent.Publish(494, true, true);
    intent.Publish(10, true, false);
    Check(intent.Take() == 10); // mode change cannot replay a snap
    intent.Publish(30, true, false);
    (void)intent.Take(); // blocked native ownership consumes/discards request
    Check(intent.Take() == 0); // no catch-up turn on return
    for (unsigned i = 0; i < 10000; ++i) intent.Publish(30, true, false);
    Check(intent.Take() == 30); // producer-only stall remains bounded
    Check(intent.Take() == 0);
    bool snap = true;
    intent.Publish(0.5235988f, true, true);
    intent.Publish(0, true, true);
    Check(intent.Take(&snap) == 0.5235988f && snap);
    Check(intent.Take(&snap) == 0 && !snap);
    intent.Publish(-0.5235988f, true, true);
    intent.Publish(-5, true, false);
    Check(intent.Take(&snap) == -5 && !snap);
    intent.Publish(-0.5235988f, true, true);
    intent.Clear();
    Check(intent.Take(&snap) == 0 && !snap);
    TestAlternateEyeTurn();
    printf("PASS: %u native body-turn intent checks\n", checks);
    return 0;
}
