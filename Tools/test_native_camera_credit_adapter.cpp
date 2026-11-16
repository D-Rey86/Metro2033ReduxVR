// Executes the actual adapter implementation with mocked native functions.
// This verifies wiring/order without claiming the real engine ABI is proven.
#include <windows.h>
#include <intrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>
#include "../ThirdParty/3Dmigoto/DirectX11/AlternateEyeActorCommands.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeCameraCommandCredits.h"
static unsigned checks;
static void Check(bool v) { ++checks; if (!v) { fprintf(stderr, "FAIL %u\n", checks); exit(1); } }
static void *mockCaller;
static void *TestReturnAddress() { return mockCaller; }
#define _ReturnAddress TestReturnAddress
static bool selected = true;
static LONG sUpstreamCameraYieldingToScript = 0;
static float mockYaw = .1f, mockPitch = .02f;
static bool NativeStateFollowSelected() { return selected; }
static float GetCullingCancellation() { return mockYaw; }
static float GetCullingCancellationPitch() { return mockPitch; }
static void LogInfo(const char *, ...) {}
static bool scriptedHandAssembly;
static bool NativeScriptedHandAssemblyActive() { return scriptedHandAssembly; }
static bool scriptedHandPerformance;
static bool ScriptedHandPerformanceActive() { return scriptedHandPerformance; }
static bool scriptedCamera;
static bool NativeScriptedReplacementCameraActive() { return scriptedCamera; }
template<size_t N>
static bool NativeEntityNameEquals(const BYTE *name, const char (&expected)[N])
{
    return name && *reinterpret_cast<const DWORD *>(name + 0xC) == N - 1
        && memcmp(name + 0x14, expected, N - 1) == 0;
}
struct MockHookManager {
    DWORD Hook(SIZE_T *, LPVOID *, LPVOID, LPVOID) { return 1; }
} cHookMgr;
#include "../ThirdParty/3Dmigoto/DirectX11/AlternateEyeActorAdapter.inl"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeCameraCreditAdapter.inl"
#undef _ReturnAddress

static BYTE image[0xE00000];
static __declspec(align(16)) BYTE stream[0x8000];
static float produced[16];
static unsigned consumed;
static bool flushInsideRecord;
static bool validResults[8];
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
    Check(consumed < 8);
    validResults[consumed] = GetNativeCameraRenderCredit(view, &y, &p);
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
        Check(!IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
        Check(!FindAlternateEyeActorOwner(image + 0x7e294e, drawStack, draw, &actual));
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
    Owner animated = {0x1200, 0x2200, 0x3200, 59, false, HandSuit::None, HandSuit::Basic};
    memcpy(stream + Packet::kBytes, &packet, sizeof(packet));
    ActorCommandAdapter::commands.Record(address, 0, packet, expected);
    ActorCommandAdapter::commands.Record(address, Packet::kBytes, packet, animated);
    {
        ReplayScope scope(stream);
        Check(IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
        scriptedHandAssembly = false;
        Check(!IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
        scriptedHandAssembly = true;
        stream[Packet::kBytes] ^= 1;
        Check(!IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
    }
    memcpy(stream + Packet::kBytes, &packet, sizeof(packet));
    animated.requiresScriptedCamera = true;
    ActorCommandAdapter::commands.Record(address, 0, packet, expected);
    ActorCommandAdapter::commands.Record(address, Packet::kBytes, packet, animated);
    {
        ReplayScope scope(stream);
        Check(!IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
        scriptedCamera = true;
        Check(IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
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
        Check(!IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
        scriptedHandAssembly = true;
        Check(!IsRedundantScriptedHandDraw(image + 0x7e294f, drawStack, draw));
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

    const float pose[] = {.40f, 1.70f, -.1f};
    memcpy(actor + 0xf0, pose, sizeof(pose));
    Owner local = {1, 2, 3, 46};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 17784, local);
    Check(local.replacesPlayerHands == HandSuit::Heavy && local.replacementPart == BothHands);
    *reinterpret_cast<float *>(actor + 0xf0) = 31.f;
    Owner distant = {1, 2, 3, 46};
    ActorCommandAdapter::ClassifyScriptedHands(actor, visual, 17784, distant);
    Check(distant.replacesPlayerHands == HandSuit::None);
    *reinterpret_cast<BYTE **>(image + 0xd01ea8) = nullptr;
}

int main() {
    Init(); Publish(); BufferCamera();
    Recorder rec = {}; rec.buffer = stream;
    Check(CameraCreditAdapter::Record(&rec, Previous()) == 123);
    // Advance both native state and its buffers before replaying old commands.
    mockYaw = .4f; Publish(); BufferCamera();
    CameraCreditAdapter::Execute(stream);
    Check(consumed == 1 && validResults[0] && yawResults[0] == .1f);
    rec.cursor = 0; consumed = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    CameraCreditAdapter::Execute(stream);
    Check(validResults[0] && yawResults[0] == .4f);

    Init(); Publish(); BufferCamera(); rec.cursor = 0;
    CameraCreditAdapter::Record(&rec, Previous());
    ResetNativeCameraCreditEpoch();
    CameraCreditAdapter::Execute(stream);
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
    view[3] = .00011f;
    Check(!GetNativeCameraRenderCredit(view, &testYaw, &testPitch));
    Check(testYaw == -999 && testPitch == -999);
    view[0] = 1.01f;
    Check(!GetNativeCameraRenderCredit(view, &testYaw, &testPitch));
    view[0] = 1; view[3] = .00009f;
    Check(GetNativeCameraRenderCredit(view, &testYaw, &testPitch));
    view[3] = .00011f;
    for (unsigned i = 0; i < 80; ++i) {
        Check(!GetNativeCameraRenderCredit(view, &testYaw, &testPitch));
    }
    TestActorReplayScope();
    TestAuthoredHandsInTrueStereo();
    TestNearbyCrossSuitReplacement();
    printf("PASS: %u native adapter checks (mocked engine, actual C++ adapters)\n", checks);
    return 0;
}
