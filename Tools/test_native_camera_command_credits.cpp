#include "../ThirdParty/3Dmigoto/DirectX11/NativeCameraCommandCredits.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRMenu.h"
#include <stdio.h>
#include <stdlib.h>

using namespace NativeCameraCredits;
static Commands commands;
static Replay replay, nested;
static unsigned checks;
static void Check(bool value) {
    ++checks;
    if (!value) { fprintf(stderr, "FAILED check %u\n", checks); exit(1); }
}
static Credit Make(uint64_t generation, float yaw, bool valid = true) {
    Credit c = {};
    c.epoch = 1; c.generation = generation; c.yaw = yaw; c.valid = valid;
    c.nativeView[0] = c.nativeView[5] = c.nativeView[10] = c.nativeView[15] = 1;
    return c;
}
static void TestShotCut() {
    const ShotSample pan{1,2,100,0,{-8.6628f,-2.47296f,-14.34664f},{-1.f,-2.98e-8f,-1.192e-7f}};
    const ShotSample bed{1,3,101,1,{-7.94771f,-3.48169f,-16.70929f},{.966353f,.157316f,.203504f}};
    float wall[16] = {}, room[16] = {};
    for (int k=0;k<3;++k) {
        wall[4*k+2] = pan.forward[k];
        room[4*k+2] = bed.forward[k];
    }
    ShotHistory named;
    Check(!named.HunterCut(true, room));
    Check(!named.HunterCut(false, wall));
    Check(!named.HunterCut(true, room));
    Check(!named.HunterCut(true, wall));
    Check(!named.HunterCut(false, room));
    Check(!named.HunterCut(true, wall));
    named = {};
    Check(!named.HunterCut(true, room));
    for (int k=0;k<3;++k) {
        Check(!named.HunterCut(true, wall));
        room[4*k+2] += .001f;
        Check(!named.HunterCut(true, room));
        room[4*k+2] = bed.forward[k];
        Check(!named.HunterCut(true, room));
    }
    Check(!named.HunterCut(true, wall));
    Check(!named.HunterCut(true, wall));
    Check(named.HunterCut(true, room));
    Check(!named.HunterCut(true, room));
    ShotHistory held;
    for (unsigned frame = 94; frame <= 100; ++frame) {
        auto sample = pan;
        sample.frame = frame;
        sample.position[2] -= (100-frame)*.001f;
        Check(!held.Update(sample));
    }
    auto history = held;
    Check(history.Update(bed));
    Check(!history.Update(bed));
    auto stand = bed;
    stand.frame++;
    stand.motion++;
    Check(!history.Update(stand));
    for (int i=0; i<11; ++i) {
        auto next = bed;
        history = held;
        switch (i) {
        case 0: next.actor++; break;
        case 1: next.motion = pan.motion; break;
        case 2: next.state = pan.state; break;
        case 3: next.motion = 0; break;
        case 4: next.frame++; break;
        case 5: next.position[0] = pan.position[0]; next.position[1] = pan.position[1];
                next.position[2] = pan.position[2]; break;
        case 6: next.forward[0] = -.96f; break;
        case 7: history = {}; break;
        case 8: history.previous.forward[1] = 1.f; next.forward[0] = .001f; break;
        case 9: history.previous.state = 1; break;
        case 10: history = {}; for (int j=0;j<8;++j) history.Update(pan); break;
        }
        Check(!history.Update(next));
    }
    FreeLookHeading heading;
    heading.Enter(-1.570796f);
    heading.Enter(atan2f(bed.forward[0],bed.forward[2]),held.Update(bed));
    const float facing = heading.body;
    Check(fabsf(facing - 1.36324f)<.0001f);
    heading.Enter(-.5f);
    Check(heading.body==facing);
    const float credit = heading.Gameplay(1.51f,.1f);
    Check(fabsf(1.51f-credit-facing)<1e-5f);
}

static void TestSceneEntry() {
    FreeLookHeading h;
    const float approach = 1.39035f;
    ShotSample hatch = {0,0,0,0,{}, {.63340962f,-.62256569f,-.45956936f},true};
    h.Gameplay(approach,0);
    h.EnterScene(approach,false,hatch);
    const float entry = atan2f(hatch.forward[0],hatch.forward[2]);
    Check(h.body==entry && h.active);
    hatch.forward[0] = -1;
    h.EnterScene(-2.f,false,hatch);
    Check(h.body==entry);
    h.EnterScene(-2.f,false,{});
    Check(h.body==entry);
    h = {};
    h.Gameplay(approach,0);
    hatch.entryDirection = false;
    h.EnterScene(0,false,hatch);
    Check(h.body==approach);
    h.EnterScene(.7f,true,hatch);
    Check(h.body==.7f);
    const float invalid[] = {0.f, NAN};
    for (float x : invalid) {
        h = {};
        h.Gameplay(approach,0);
        hatch.entryDirection = true;
        hatch.forward[0] = x;
        hatch.forward[2] = 0;
        h.EnterScene(0,false,hatch);
        Check(h.body==approach);
    }
}

static void TestGameplayBlend() {
    FreeLookHeading h;
    const float rad = .01745329252f;
    const float body = 83.67f * rad;
    const float first = -69.94f * rad;
    GameplayBlend blend{1,.009f,.2f,sinf(first),0,cosf(first)};
    Check(!h.UseGameplayTarget(blend,first));
    h.Enter(body);
    Check(h.UseGameplayTarget(blend,first));
    const float credit = h.Gameplay(first,7.f*rad);
    Check(fabsf(sinf(h.body-body))<1e-5f);
    Check(h.UseGameplayTarget(blend,first));
    Check(h.Gameplay(first,credit)==credit);
    blend.elapsed += .004f;
    Check(h.UseGameplayTarget(blend,first));
    const float tracked = 30.f*rad;
    h.Gameplay(body+tracked,tracked);
    Check(fabsf(h.body-body)<1e-5f);
    h.Gameplay(body+tracked+.3f,tracked);
    Check(fabsf(h.body-body-.3f)<1e-5f);
    for (int i=0;i<9;++i) {
        h.Enter(body);
        Check(h.UseGameplayTarget(blend,first));
        h.Gameplay(first,0);
        auto changed = blend;
        if (i==0) changed.camera = 2;
        if (i==1) changed.duration = .4f;
        if (i==2) changed.elapsed = 0;
        if (i==3) changed.elapsed = blend.duration;
        if (i==4) changed.x = NAN;
        if (i==5) changed.duration = INFINITY;
        if (i==6) changed.x = changed.z = 0;
        if (i==7) changed.camera = 0;
        if (i==8) changed.elapsed = NAN;
        Check(!h.UseGameplayTarget(changed,first));
        Check(!h.UseGameplayTarget(blend,first));
    }
    h.Enter(body);
    Check(h.UseGameplayTarget(blend,first));
    h.Enter(body);
    Check(!h.returning.camera);
    Check(h.UseGameplayTarget(blend,first));
    h.Gameplay(first,0);
    blend.elapsed = blend.duration;
    Check(h.UseGameplayTarget(blend,first+.3f));
    blend.elapsed += .004f;
    Check(!h.UseGameplayTarget(blend,first+6.2831853f));
    Check(!h.UseGameplayTarget(blend,first+.3f));
    h.Enter(body);
    Check(!h.UseGameplayTarget(blend,first+.3f));
}

int main() {
    TestGameplayBlend();
    const float native[16] = {1,0,0,0,0,0,1,0,0,-1,0,0,0,0,0,1};
    const float identity[9] = {1,0,0,0,1,0,0,0,1};
    float follow[9];
    FollowView(native,identity,follow);
    Check(follow[7]==1 && follow[5]==-1 && follow[0]==1);
    const float right[9]={0,0,1,0,1,0,-1,0,0};
    FollowView(native,right,follow);
    Check(follow[6]==1 && follow[7]==0 && follow[5]==-1);
    TestSceneEntry();
    TestShotCut();
    for (int saved=-1;saved<=5;++saved) {
        const auto view=VRMenu::SavedSceneView(saved);
        Check(int(view)==(saved==3 || saved==4 ? saved : 0));
        Check(VRMenu::TracksSceneView(view)==(saved==3 || saved==4));
        Check(VRMenu::NextSceneView(VRMenu::NextSceneView(view,true),false)==view);
    }
    FreeLookHeading heading;
    heading.Gameplay(2.9f,.2f);
    heading.Enter(-1.9f);
    heading.Enter(0.5f);
    Check(fabsf(heading.body-2.7f)<1e-5f);
    const float released = heading.Gameplay(-2.6f,.2f);
    Check(fabsf(sinf(-2.6f-released)-sinf(2.7f))<1e-5f);
    Check(!heading.active && heading.Gameplay(.15f,.5f)==.5f);
    heading = {};
    heading.Enter(-.7f);
    Check(heading.body==-.7f);
    const float pole[9]={1,0,0,0,0,1,0,-1,0};
    float view[9];
    FreeLookView(.7f,pole,view);
    Check(view[7]==1 && view[6]==0 && view[8]==0);
    Check(fabsf(view[2]+sinf(.7f))<1e-6f);
    for(int n=-180;n<=180;n+=5) {
        const float yaw=n*.01745329252f,c=cosf(yaw),s=sinf(yaw);
        const float head[9]={c,0,s,0,1,0,-s,0,c};
        FreeLookView(heading.body,head,view);
        Check(fabsf(view[6]-sinf(yaw-.7f))<1e-5f);
        Check(fabsf(view[8]-cosf(yaw-.7f))<1e-5f);
    }
    Credit a = Make(1, .1f), b = Make(2, .4f), out = {};
    Check(commands.Record(0x1000, 16, a));
    Check(commands.TakeReplay(0x1000, &replay));
    const uint64_t firstSerial = replay.serial;
    // Native buffer reused while an independent replay snapshot remains alive.
    Check(commands.Record(0x1000, 16, b));
    Check(commands.TakeReplay(0x1000, &nested));
    Check(nested.serial != firstSerial);
    Check(replay.Consume(a.nativeView, 1, &out) && out.generation == 1);
    Check(nested.Consume(b.nativeView, 1, &out) && out.generation == 2);
    Check(replay.Complete() && nested.Complete());

    commands.Clear();
    Credit unknown = Make(3, 0, false);
    Check(commands.Record(0x2000, 16, unknown));
    Check(commands.Record(0x2000, 96, a));
    Check(commands.TakeReplay(0x2000, &replay));
    Check(!replay.Complete());
    Check(!replay.Consume(unknown.nativeView, 1, &out) && !replay.poisoned);
    Check(replay.Consume(a.nativeView, 1, &out));
    Check(!replay.Consume(a.nativeView, 1, &out) && replay.poisoned);

    commands.Clear();
    Check(commands.Record(0x2000, 16, a));
    Check(commands.Record(0x2000, 96, b));
    Check(commands.TakeReplay(0x2000, &replay));
    Credit other = a; other.nativeView[12] = 5;
    Check(!replay.Consume(other.nativeView, 1, &out) && replay.poisoned);
    Check(!replay.Consume(b.nativeView, 1, &out)); // no search-ahead recovery

    commands.Clear();
    Check(commands.Record(0x1000, 16, a));
    Check(commands.TakeReplay(0x1000, &replay));
    Check(!replay.Consume(a.nativeView, 2, &out)); // old epoch
    Check(commands.TakeReplay(0x9999, &replay) && replay.count == 0);
    Check(!replay.Consume(a.nativeView, 1, &out));

    commands.Clear();
    Check(commands.Record(0x1000, 16, a));
    Check(!commands.Record(0x1000, 16, b)); // unobserved reuse
    Check(commands.Failed());
    Check(!commands.TakeReplay(0x1000, &replay));
    commands.Clear();
    Check(!commands.Record(0x1000, kBufferBytes - 48, a));
    commands.Clear();
    Check(!commands.Record(0x1000, 17, a));

    commands.Clear();
    for (unsigned i = 0; i < kBuffers; ++i)
        Check(commands.Record(0x1000 + i * 0x10000, 16, a));
    Check(!commands.Record(0xFFFF0000, 16, b));
    Check(commands.Failed());
    commands.Clear();
    Check(!commands.TakeReplay(0, &replay));
    printf("PASS: %u native command-credit checks (optimized C++)\n", checks);
    return 0;
}
