// Executes the actual adapter implementation with mocked native functions.
// This verifies wiring/order without claiming the real engine ABI is proven.
#include <windows.h>
#include <intrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>
#include <cmath>
#include "../ThirdParty/3Dmigoto/DirectX11/AlternateEyeActorCommands.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeCameraCommandCredits.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VestHaptics.h"
static unsigned checks;
static void Check(bool v) { ++checks; if (!v) { fprintf(stderr, "FAIL %u\n", checks); exit(1); } }
static void *mockCaller;
static void *TestReturnAddress() { return mockCaller; }
#define _ReturnAddress TestReturnAddress
static bool selected = true;
static LONG sUpstreamCameraYieldingToScript = 0;
static bool authoredRenderCamera;
static bool trolleyDismountTracksPitch;
static float mockYaw = .1f, mockPitch = .02f;
static bool NativeStateFollowSelected() { return selected; }
static float GetCullingCancellation() { return mockYaw; }
static float GetCullingCancellationPitch() { return mockPitch; }
static bool HasNativeAuthoredRenderCamera() { return authoredRenderCamera; }
static bool TrolleyDismountUsesTrackedPitch() { return trolleyDismountTracksPitch; }
static bool craneCameraActive;
static bool CraneGameplayCameraActive() { return craneCameraActive; }
static void LogInfo(const char *, ...) {}
static bool scriptedHandAssembly;
static bool NativeScriptedHandAssemblyActive() { return scriptedHandAssembly; }
static bool scriptedHandPerformance;
static bool ScriptedHandPerformanceActive() { return scriptedHandPerformance; }
static bool scriptedCamera;
static bool NativeScriptedReplacementCameraActive() { return scriptedCamera; }
static LONG sDryOpeningHandsFrame = -1, sDeadCityHandsFrame = -1;
static LONG sPrologueFinaleHandsFrame = -1;
static LONG sBlackStationSurrenderHandsFrame = -1, sTrolleyOpeningHandsFrame = -1;
static LONG sBlackStationBoardingFrame = -1, sBlackStationDreamFrame = -1;
static LONG sDeadCityRescueStartFrame = -1;
static const char *connectedLevel = "";
template<size_t N> static bool IsConnectedCampaignWorld(const char (&level)[N]) {
    return strcmp(level, connectedLevel) == 0;
}
static bool IsDeadCityWorld() { return IsConnectedCampaignWorld("2033\\l09_dead_city_1"); }
static bool separatePerformanceHands;
static bool NativeCameraUsesSeparateHands() { return separatePerformanceHands; }
static const void *mountedHandParent;
static bool MountedTurretOwnsDetachedHandRig(const void *parent) {
    return parent && parent == mountedHandParent;
}
static struct { unsigned frame_no; } mockGlobals;
static auto *const G = &mockGlobals;
static std::atomic<bool> sVestLadderTrack{false};
static std::atomic<unsigned> sVestLadderEpoch{0};
static bool ScriptedHapticsAllowed() { return false; }
namespace WorldCollisionNative {
template<size_t N> bool ModelPrefix(const BYTE *, const char (&)[N]) { return false; }
}
void VestHaptics::Submit(VestHaptics::Frame) {}
template<size_t N>
static bool NativeEntityNameEquals(const BYTE *name, const char (&expected)[N])
{
    return name && *reinterpret_cast<const DWORD *>(name + 0xC) == N - 1
        && memcmp(name + 0x14, expected, N - 1) == 0;
}
struct MockHookManager {
    DWORD Hook(SIZE_T *, LPVOID *, LPVOID, LPVOID) { return 1; }
} cHookMgr;
static bool hunterOpening;
static bool HunterOpeningTrackActive() { return hunterOpening; }
static bool HunterPhotoCameraActive();
#include "../ThirdParty/3Dmigoto/DirectX11/AlternateEyeActorAdapter.inl"
enum class FreeLookAction { Ignore, Scene };
static FreeLookAction FreeLookPolicy(const NativeCameraCredits::Credit&) { return FreeLookAction::Ignore; }
static NativeCameraCredits::ShotSample ReadFreeLookShot(const float*, const float*) { return {}; }
static void PrepareFreeLookCredit(NativeCameraCredits::Credit&, const float*, FreeLookAction,
    const NativeCameraCredits::ShotSample&) {}
#include "../ThirdParty/3Dmigoto/DirectX11/NativeCameraCreditAdapter.inl"
#undef _ReturnAddress

static BYTE image[0xE00000];
static __declspec(align(16)) BYTE stream[0x8000];
static float produced[16];
static unsigned consumed;
static bool flushInsideRecord;
static bool validResults[8];
static bool trackedPitchResults[8];
static bool trackedPitchOnlyResults[8];
static float yawResults[8];
struct Recorder { BYTE pad[16]; BYTE *buffer; unsigned cursor; };
static void *FakeBuild(float *out, const float *, const float *, const float *) {
    memcpy(out, produced, sizeof(produced)); return out;
}
static void *FakeCopy(void *dst, const void *src) { memcpy(dst, src, 0x350); return dst; }
static uintptr_t FakeRecord(void *r, const float *matrix) {
    Recorder *rec = (Recorder *)r;
    float saved[16]; memcpy(saved, matrix, sizeof(saved));
    if (flushInsideRecord) {
        flushInsideRecord = false;
        CameraCreditAdapter::Execute(rec->buffer);
        rec->cursor = 0;
    }
    const unsigned aligned = (rec->cursor + 4) & ~3u;
    unsigned *data = (unsigned *)rec->buffer;
    while (rec->cursor + 1 < aligned) data[rec->cursor++] = 0x70000001;
    data[rec->cursor++] = 0x70000014;
    memcpy(data + rec->cursor, saved, 64);
    rec->cursor += 16;
    data[rec->cursor] = 0x70000000;
    return 123;
}
static uintptr_t FakeSet(void *, const float *matrix) {
    float view[12];
    for (unsigned r = 0; r < 3; ++r)
        for (unsigned c = 0; c < 4; ++c) view[r*4+c] = matrix[c*4+r];
    float y = -999, p = -999;
    bool authored = false;
    Check(consumed < 8);
    validResults[consumed] = GetNativeCameraRenderCredit(view, &y, &p, &authored,
        &trackedPitchResults[consumed], &trackedPitchOnlyResults[consumed], nullptr, nullptr, nullptr);
    yawResults[consumed++] = y;
    return 456;
}
static void FakeExecute(void *buffer) {
    unsigned *p = (unsigned *)buffer;
    while (*p != 0x70000000) {
        if (*p == 0x70000001) { ++p; continue; }
        Check(*p++ == 0x70000014);
        void *saved = mockCaller;
        mockCaller = image + 0x7EEAE4;
        Check(CameraCreditAdapter::SetCamera(NULL, (float *)p) == 456);
        mockCaller = saved;
        p += 16;
    }
}
static void Init() {
    using namespace CameraCreditAdapter;
    module = image; build = FakeBuild; copy = FakeCopy;
    record = FakeRecord; execute = FakeExecute; setCamera = FakeSet;
    ready = 1; epoch = 1; generation = 0;
    depth = 0; replay = NULL; current.valid = false;
    commands.Clear(); memset(slots, 0, sizeof(slots));
    memset(produced, 0, sizeof(produced));
    produced[0] = produced[5] = produced[10] = produced[15] = 1;
    consumed = 0; selected = true; sUpstreamCameraYieldingToScript = 0;
    authoredRenderCamera = false;
    craneCameraActive = false;
    trolleyDismountTracksPitch = false;
    flushInsideRecord = false;
    mockYaw = .1f;
}
static float *Global() { return (float *)(image + 0xD07730); }
static float *Previous() { return (float *)(image + 0xD22F20); }
static void Publish() {
    mockCaller = image + 0x69BB54;
    Check(CameraCreditAdapter::Build(Global(), NULL, NULL, NULL) == Global());
}
static void BufferCamera() {
    using namespace CameraCreditAdapter;
    Copy(image + 0xD23230, image + 0xD076F0);
    Copy(image + 0xD22EE0, image + 0xD23230);
}

static AlternateEyeActors::HandReplacement CheckPlayerHandDraw(const void *caller, const void *returnSlot,
    const AlternateEyeActors::Draw& draw)
{
    bool nativeHands = false;
    const auto result = ScriptedHandReplacementForDraw(caller, returnSlot, draw, true, &nativeHands);
    Check(!nativeHands);
    return result;
}

static void TestActorReplayScope()
{
    using namespace AlternateEyeActors;
    using namespace ActorCommandAdapter;
    ActorCommandAdapter::module = image;
    const Packet packet = {{Packet::kOpcode, 0x840025fe, 895352, 5544, 2656524, 6528, 0x00400001}};
    const uintptr_t address = reinterpret_cast<uintptr_t>(stream);
    memcpy(stream, &packet, sizeof(packet));
    const Owner expected = {0x1100, 0x2100, 0x3100, 59, false, HandSuit::Basic};
    const Draw draw = {29178, 2656524, 6528, 895352};
    uintptr_t drawStack[10] = {};
    drawStack[8] = reinterpret_cast<uintptr_t>(image + 0x7ee9d9);
    drawStack[9] = address + Packet::kBytes;
    Owner actual = {};
    SetRecording(true);
    ActorCommandAdapter::commands.Record(address, 0, packet, expected);
    {
        ReplayScope scope(stream);
        Check(FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual) && actual == expected);
        scriptedHandAssembly = true;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        Check(!ScriptedHandReplacementActiveThisFrame());
        Check(!FindAlternateEyeActorOwner(image + 0x7e294e, drawStack, draw, &actual));
        separatePerformanceHands = true;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Both);
        separatePerformanceHands = false;
        ++mockGlobals.frame_no;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        Check(!ScriptedHandReplacementActiveThisFrame());
        ++drawStack[8];
        Check(!FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual));
        --drawStack[8];
        {
            ReplayScope nested(stream + 64);
            Check(!FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual));
        }
        Check(FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual));
    }
    {
        ReplayScope recycled(stream);
        Check(!FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual));
    }
    // Exercise the local grip even when the animated pair is outside the view.
    // The camera track may lead replay by one frame. It must not leak into play.
    auto checkTrack = [&](LONG& track, HandSuit suit, bool needsAssembly) {
        Owner local = expected;
        local.playerHands = suit;
        ActorCommandAdapter::commands.Record(address, 0, packet, local);
        ReplayScope scope(stream);
        track = LONG(++mockGlobals.frame_no);
        scriptedHandAssembly = false;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) ==
            (needsAssembly ? HandReplacement::None : HandReplacement::Both));
        scriptedHandAssembly = true;
        for (int age = 0; age < 2; ++age, ++mockGlobals.frame_no) {
            Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Both);
            bool native = false;
            Check(ScriptedHandReplacementForDraw(image + 0x7e294f, drawStack, draw,
                false, &native) == HandReplacement::None);
        }
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        Check(!ScriptedHandReplacementActiveThisFrame());
        track = -1;
    };
    checkTrack(sBlackStationBoardingFrame, HandSuit::Stealth, false);
    checkTrack(sBlackStationDreamFrame, HandSuit::Stealth, true);
    checkTrack(sDeadCityRescueStartFrame, HandSuit::Basic, true);
    Owner animated = {0x1200, 0x2200, 0x3200, 59, false, HandSuit::None, HandSuit::Basic};
    memcpy(stream + Packet::kBytes, &packet, sizeof(packet));
    ActorCommandAdapter::commands.Record(address, 0, packet, expected);
    ActorCommandAdapter::commands.Record(address, Packet::kBytes, packet, animated);
    {
        ReplayScope scope(stream);
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Both);
        Check(ScriptedHandReplacementActiveThisFrame());
        bool nativeHands = false;
        drawStack[9] += Packet::kBytes;
        Check(ScriptedHandReplacementForDraw(image + 0x7e294f, drawStack, draw, false,
            &nativeHands) == HandReplacement::None && nativeHands);
        auto& camera = CameraCreditAdapter::current;
        const auto saved = camera;
        camera = {};
        camera.epoch = CameraCreditAdapter::Epoch();
        camera.valid = camera.authored = true;
        camera.nativeView[2] = -1.f;
        camera.nativeView[6] = -2.98e-8f;
        camera.nativeView[10] = -1.192e-7f;
        Check(!HunterPhotoCameraActive());
        hunterOpening = true;
        nativeHands = false;
        Check(ScriptedHandReplacementForDraw(image + 0x7e294f, drawStack, draw, false,
            &nativeHands) == HandReplacement::Both && !nativeHands);
        drawStack[9] -= Packet::kBytes;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Both);
        drawStack[9] += Packet::kBytes;
        ++camera.epoch;
        Check(!HunterPhotoCameraActive());
        --camera.epoch;
        camera.valid = false;
        Check(!HunterPhotoCameraActive());
        camera.valid = true;
        camera.nativeView[2] = .966353f;
        camera.nativeView[6] = .157316f;
        camera.nativeView[10] = .203504f;
        Check(ScriptedHandReplacementForDraw(image + 0x7e294f, drawStack, draw, false,
            &nativeHands) == HandReplacement::None && nativeHands);
        camera = saved;
        hunterOpening = false;
        scriptedHandAssembly = false;
        nativeHands = false;
        Check(ScriptedHandReplacementForDraw(image + 0x7e294f, drawStack, draw, false,
            &nativeHands) == HandReplacement::None && !nativeHands);
        scriptedHandAssembly = true;
        drawStack[9] -= Packet::kBytes;
        ++mockGlobals.frame_no;
        Check(!ScriptedHandReplacementActiveThisFrame());
        scriptedHandAssembly = false;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        scriptedHandAssembly = true;
        stream[Packet::kBytes] ^= 1;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
    }
    memcpy(stream + Packet::kBytes, &packet, sizeof(packet));
    animated.requiresScriptedCamera = true;
    ActorCommandAdapter::commands.Record(address, 0, packet, expected);
    ActorCommandAdapter::commands.Record(address, Packet::kBytes, packet, animated);
    {
        ReplayScope scope(stream);
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        scriptedCamera = true;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Both);
    }
    scriptedCamera = false;
    scriptedHandAssembly = false;
    Owner stealth = expected;
    stealth.playerHands = HandSuit::Stealth;
    ActorCommandAdapter::commands.Record(address, 0, packet, stealth);
    {
        ReplayScope scope(stream);
        scriptedCamera = true;
        scriptedHandPerformance = true;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        scriptedHandAssembly = true;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
    }
    ++mockGlobals.frame_no;
    Owner ranger = expected;
    ranger.playerHands = HandSuit::Ranger;
    Owner railcar = animated;
    railcar.replacesPlayerHands = HandSuit::Ranger;
    railcar.replacementPart = HandSectionOne;
    railcar.handReplacement = HandReplacement::Right;
    railcar.requiresScriptedCamera = true;
    Owner railcarSecond = railcar;
    railcarSecond.replacementPart = HandSectionTwo;
    memcpy(stream + 2 * Packet::kBytes, &packet, sizeof(packet));
    ActorCommandAdapter::commands.Record(address, 0, packet, ranger);
    ActorCommandAdapter::commands.Record(address, Packet::kBytes, packet, railcar);
    ActorCommandAdapter::commands.Record(address, 2 * Packet::kBytes, packet, railcarSecond);
    {
        ReplayScope scope(stream);
        scriptedCamera = false;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        scriptedCamera = true;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Right);
        Check(!ScriptedHandReplacementActiveThisFrame());
        stream[2 * Packet::kBytes] ^= 1;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
    }
    memcpy(stream + 2 * Packet::kBytes, &packet, sizeof(packet));
    railcar.replacesLeftHand = true;
    ActorCommandAdapter::commands.Record(address, 0, packet, ranger);
    ActorCommandAdapter::commands.Record(address, Packet::kBytes, packet, railcar);
    ActorCommandAdapter::commands.Record(address, 2 * Packet::kBytes, packet, railcarSecond);
    {
        ReplayScope scope(stream);
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::Both);
        Check(ScriptedHandReplacementActiveThisFrame());
        ++mockGlobals.frame_no;
        stream[2 * Packet::kBytes] ^= 1;
        Check(CheckPlayerHandDraw(image + 0x7e294f, drawStack, draw) == HandReplacement::None);
        Check(!ScriptedHandReplacementActiveThisFrame());
    }
    scriptedCamera = false;
    scriptedHandPerformance = false;
    scriptedHandAssembly = false;
    SetRecording(false);
}

static unsigned FakeWriteHandsPacket(void *, const BYTE *)
{
    const AlternateEyeActors::Packet packet = {{0x7000000e, 0x84001c56,
        22096, 4193, 130725, 5248, 0x00400001}};
    memcpy(stream, &packet, sizeof(packet));
    *reinterpret_cast<BYTE **>(image + 0xd22920) = stream;
    *reinterpret_cast<unsigned *>(image + 0xd22928) = 7;
    return 7;
}

static void TestAuthoredHandsInTrueStereo()
{
    using namespace AlternateEyeActors;
    using namespace ActorCommandAdapter;
    alignas(8) BYTE batch[0x808] = {}, entry[0x18] = {}, visual[0xa0] = {};
    alignas(8) BYTE mesh[0x28] = {}, entity[0x1b8] = {}, name[0x28] = {};
    *reinterpret_cast<BYTE **>(batch) = entry;
    *reinterpret_cast<uint16_t *>(batch + 0x800) = 1;
    *reinterpret_cast<BYTE **>(entry) = visual;
    *reinterpret_cast<BYTE **>(entry + 8) = entity + 0x60;
    visual[0x60] = 5;
    *reinterpret_cast<BYTE **>(visual + 0x78) = mesh;
    *reinterpret_cast<uintptr_t *>(visual + 0x80) = 0x1100;
    *reinterpret_cast<uintptr_t *>(visual + 0x90) = 0x3100;
    *reinterpret_cast<uint16_t *>(visual + 0x9a) = 40;
    *reinterpret_cast<unsigned *>(mesh + 0x24) = 7254;
    *reinterpret_cast<BYTE **>(entity) = image + 0xabefa0;
    *reinterpret_cast<BYTE **>(entity + 0x1b0) = name;
    *reinterpret_cast<unsigned *>(name + 0xc) = 12;
    memcpy(name + 0x14, "effect_hands", 12);

    ActorCommandAdapter::module = image;
    writePacket = FakeWriteHandsPacket;
    SetRecording(false);
    uintptr_t drawStack[10] = {};
    drawStack[8] = reinterpret_cast<uintptr_t>(image + 0x7ee9d9);
    drawStack[9] = reinterpret_cast<uintptr_t>(stream) + Packet::kBytes;
    const Draw draw = {21762, 130725, 5248, 22096};
    Owner actual = {};
    Check(Write(nullptr, batch) == 7);
    {
        ReplayScope scope(stream);
        Check(FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual) &&
            actual.detachedScriptedHands);
    }
    name[0x14] = 'x';
    Check(Write(nullptr, batch) == 7);
    {
        ReplayScope scope(stream);
        Check(!FindAlternateEyeActorOwner(image + 0x7e294f, drawStack, draw, &actual));
    }
}

static void TestNearbyCrossSuitReplacement()
{
    using namespace AlternateEyeActors;
    alignas(8) BYTE playerRoot[0x40] = {}, player[0x1b8] = {}, actor[0x1b8] = {}, visual[0xa0] = {};
    alignas(8) BYTE name[0x28] = {}, asset[0x38] = {};
    *reinterpret_cast<BYTE **>(image + 0xd01ea8) = playerRoot;
    *reinterpret_cast<BYTE **>(playerRoot + 0x38) = player;
    *reinterpret_cast<BYTE **>(player) = image + 0xa28e70;
    *reinterpret_cast<BYTE **>(actor) = image + 0xabefa0;
    *reinterpret_cast<BYTE **>(actor + 0x1b0) = name;
    *reinterpret_cast<BYTE **>(visual + 0x70) = asset;
    const char effectName[] = "fake_hand", assetName[] = "dynamic\\hud\\hand\\ranger_suit:1";
    *reinterpret_cast<DWORD *>(name + 0xc) = sizeof(effectName) - 1;
    *reinterpret_cast<DWORD *>(asset + 0xc) = sizeof(assetName) - 1;
    memcpy(name + 0x14, effectName, sizeof(effectName));
    memcpy(asset + 0x14, assetName, sizeof(assetName));

    const float pose[] = {.987f, 1.71f, .305f};
    memcpy(actor + 0xf0, pose, sizeof(pose));
    Owner local = {1, 2, 3, 46};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 17784, local);
    Check(local.replacesPlayerHands == HandSuit::Heavy && local.replacementPart == BothHands);
    const float parkedPose[] = {-34.85f, .24f, 10.26f};
    memcpy(actor + 0xf0, parkedPose, sizeof(parkedPose));
    Owner distant = {1, 2, 3, 46};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 17784, distant);
    Check(distant.replacesPlayerHands == HandSuit::None);
    *reinterpret_cast<BYTE **>(image + 0xd01ea8) = nullptr;
}

static void TestRailcarLeftHandPose()
{
    using namespace AlternateEyeActors;
    alignas(8) BYTE actor[0x1b8] = {}, visual[0xa0] = {};
    alignas(8) BYTE instance[0x108] = {}, skin[0x90] = {};
    alignas(8) BYTE name[0x28] = {}, asset[0x48] = {};
    float pose[26 * 36] = {};
    *reinterpret_cast<BYTE **>(actor) = image + 0xa175b0;
    *reinterpret_cast<BYTE **>(actor + 0x100) = instance;
    *reinterpret_cast<BYTE **>(actor + 0x1b0) = name;
    *reinterpret_cast<BYTE **>(visual + 0x70) = asset;
    *reinterpret_cast<BYTE **>(instance + 0x100) = skin;
    *reinterpret_cast<float **>(skin + 0x50) = pose;
    skin[0x89] = 96;
    const char actorName[] = "players_hands_0012", assetName[] = "dynamic\\hud\\hand\\ranger_suit_cs:1";
    *reinterpret_cast<DWORD *>(name + 0xc) = sizeof(actorName) - 1;
    *reinterpret_cast<DWORD *>(asset + 0xc) = sizeof(assetName) - 1;
    memcpy(name + 0x14, actorName, sizeof(actorName));
    memcpy(asset + 0x14, assetName, sizeof(assetName));
    const uintptr_t model = reinterpret_cast<uintptr_t>(instance);

    pose[25 * 36 + 11] = -4.7946f;
    Owner parked = {model, 2, 3, 31};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 6630, parked);
    Check(parked.handReplacement == HandReplacement::Right && !parked.replacesLeftHand);

    pose[25 * 36 + 11] = -3.9637f;
    Owner bracing = {model, 2, 3, 31};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 6630, bracing);
    Check(bracing.handReplacement == HandReplacement::Right && bracing.replacesLeftHand);

    Owner wrongModel = {1, 2, 3, 31};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 6630, wrongModel);
    Check(!wrongModel.replacesLeftHand);
    skin[0x89] = 48;
    Owner wrongSkeleton = {model, 2, 3, 31};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 6630, wrongSkeleton);
    Check(!wrongSkeleton.replacesLeftHand);
}

int main() {
    NativeCameraCredits::AuthoredHeading heading;
    Check(heading.RelativeAngle(1.5f, 3, 2, true, true) == 0.0f);
    Check(heading.RelativeAngle(1.0f, 4, 2, true, true) == -.5f);
    // The generation may advance one draw before the new pose is ready.
    Check(heading.RelativeAngle(1.0f, 5, 3, false, true) == 0.0f);
    Check(heading.RelativeAngle(0.0f, 5, 3, true, true) == 0.0f);
    Check(heading.RelativeAngle(.5f, 6, 3, true, true) == .5f);
    Check(heading.RelativeAngle(1.5f, 7, 3, true, false) == 0.0f);
    Check(heading.RelativeAngle(.5f, 8, 3, true, true) == 0.0f);
    Check(heading.RelativeAngle(0.0f, 9, 3, true, true) == -.5f);
    Check(heading.RelativeAngle(0.0f, 10, 3, true, true, false) == -.5f);
    Check(heading.RelativeAngle(0.0f, 11, 4, true, true, false) == 0.0f);
    Check(heading.RelativeAngle(1.0f, 12, 4, true, true) == 0.0f);
    Check(!heading.KeepNativeBasis(13, true, false));
    Check(heading.KeepNativeBasis(14, true, true));
    Check(heading.KeepNativeBasis(15, true, false));
    Check(!heading.KeepNativeBasis(18, true, false));
    Check(heading.KeepNativeBasis(19, true, true));
    Check(heading.KeepNativeBasis(20, false, true));
    Check(!heading.KeepNativeBasis(21, true, false));
    Check(heading.KeepNativeBasis(22, true, true));
    Check(!heading.KeepNativeBasis(23, true, true, true));
    Check(!heading.KeepNativeBasis(24, true, false));
    Init(); Publish(); BufferCamera();
    Recorder rec = {}; rec.buffer = stream;
    Check(CameraCreditAdapter::Record(&rec, Previous()) == 123);
    // Advance both native state and its buffers before replaying old commands.
    CameraCreditAdapter::QueueSnap(-.5f);
    mockYaw = .4f; Publish(); BufferCamera();
    CameraCreditAdapter::Execute(stream);
    Check(consumed == 1 && validResults[0] && yawResults[0] == .1f);
    Check(!CameraCreditAdapter::TakeRenderedSnap());
    rec.cursor = 0; consumed = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    CameraCreditAdapter::Execute(stream);
    Check(validResults[0] && yawResults[0] == .4f);

    Check(CameraCreditAdapter::TakeRenderedSnap());
    Check(!CameraCreditAdapter::TakeRenderedSnap());

    Init(); CameraCreditAdapter::QueueSnap(-.5f); Publish(); BufferCamera(); rec.cursor = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    ResetNativeCameraCreditEpoch();
    CameraCreditAdapter::Execute(stream);
    Check(!CameraCreditAdapter::TakeRenderedSnap() && !CameraCreditAdapter::pendingSnap);
    Check(!validResults[0]);

    Init(); Publish(); BufferCamera(); rec.cursor = 0;
    // Untracked camera has the identical matrix, but MUST NOT borrow credit.
    CameraCreditAdapter::Record(&rec, produced);
    CameraCreditAdapter::Record(&rec, Previous());
    CameraCreditAdapter::Execute(stream);
    Check(consumed == 2 && !validResults[0] && validResults[1]);

    Init(); Publish(); BufferCamera(); rec.cursor = 0;
    Previous()[12] += 1; // native rewrite not observed by sidecar
    CameraCreditAdapter::Record(&rec, Previous());
    CameraCreditAdapter::Execute(stream);
    Check(!validResults[0]);

    Init(); Publish(); BufferCamera(); rec.cursor = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    CameraCreditAdapter::depth = 8;
    CameraCreditAdapter::Execute(stream);
    Check(!validResults[0] && !CameraCreditAdapter::current.valid);

    Init(); Publish(); BufferCamera(); rec.cursor = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    mockYaw = .4f; Publish(); BufferCamera();
    flushInsideRecord = true;
    CameraCreditAdapter::Record(&rec, Previous());
    Check(consumed == 1 && validResults[0] && yawResults[0] == .1f);
    CameraCreditAdapter::Execute(stream);
    Check(consumed == 2 && validResults[1] && yawResults[1] == .4f);

    // Verify the acceptance rule and repeated rejection after diagnostic removal.
    float view[12] = { 1,0,0,0, 0,1,0,0, 0,0,1,0 };
    float testYaw = -999, testPitch = -999;
    bool authored = false;
    bool trackedPitch = false;
    bool trackedPitchOnly = false;
    float snapAngle = 0;
    const auto readCredit = [&]{ return GetNativeCameraRenderCredit(view, &testYaw, &testPitch, &authored,
        &trackedPitch, &trackedPitchOnly, nullptr, nullptr, &snapAngle); };
    view[3] = .00011f;
    Check(!readCredit());
    Check(testYaw == -999 && testPitch == -999);
    view[0] = 1.01f;
    Check(!readCredit());
    CameraCreditAdapter::QueueSnap(-.5f);
    Check(!CameraCreditAdapter::TakeRenderedSnap());
    const auto prior = CameraCreditAdapter::current;
    Publish();
    const auto snapped = CameraCreditAdapter::slots[0];
    Check(snapped.snapSerial != 0);
    CameraCreditAdapter::current = snapped;
    Check(!readCredit() && !CameraCreditAdapter::TakeRenderedSnap());
    CameraCreditAdapter::current = prior;
    view[0] = 1; view[3] = .00009f;
    Check(readCredit() && !CameraCreditAdapter::TakeRenderedSnap() && snapAngle == 0);
    CameraCreditAdapter::current = snapped;
    Check(readCredit() && CameraCreditAdapter::TakeRenderedSnap() && snapAngle == -.5f);
    Check(readCredit() && !CameraCreditAdapter::TakeRenderedSnap() && snapAngle == 0);
    CameraCreditAdapter::current = prior;
    Check(readCredit());
    view[3] = .00011f;
    for (unsigned i = 0; i < 80; ++i) {
        Check(!readCredit());
    }
    authoredRenderCamera = true;
    Check(!readCredit());
    sUpstreamCameraYieldingToScript = 1;
    Check(readCredit());
    Check(authored && testYaw == 0.0f && testPitch == 0.0f);
    view[3] = 0;
    Check(readCredit());
    Check(!authored && testYaw == .4f && testPitch == .02f);
    authoredRenderCamera = false;
    view[3] = .00011f;
    Check(!readCredit());

    Init();
    authoredRenderCamera = true;
    trolleyDismountTracksPitch = true;
    Publish();
    BufferCamera();
    rec.cursor = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    authoredRenderCamera = false;
    trolleyDismountTracksPitch = false;
    CameraCreditAdapter::Execute(stream);
    view[3] = 0;
    Check(consumed == 1 && readCredit());
    Check(authored && testYaw == 0.0f && testPitch == 0.0f);
    Check(trackedPitch && trackedPitchResults[0] && trackedPitchOnly && trackedPitchOnlyResults[0]);
    view[3] = .00011f;
    Check(!readCredit());
    Check(!trackedPitch && !trackedPitchOnly);
    authoredRenderCamera = true;
    sUpstreamCameraYieldingToScript = 1;
    craneCameraActive = true;
    Check(readCredit() && authored && trackedPitch && !trackedPitchOnly);
    craneCameraActive = false;
    Check(readCredit() && authored && !trackedPitch);
    TestActorReplayScope();
    TestAuthoredHandsInTrueStereo();
    TestNearbyCrossSuitReplacement();
    TestRailcarLeftHandPose();
    printf("PASS: %u native adapter checks (mocked engine, actual C++ adapters)\n", checks);
    return 0;
}
