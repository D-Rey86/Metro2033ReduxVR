#include <assert.h>
#include <d3d11_1.h>
#include <stdio.h>
#include "../ThirdParty/3Dmigoto/DirectX11/AlternateEyeActorHistory.h"

using namespace AlternateEyeActors;

static void TestPacketOwnership()
{
    static CommandQueue queue;
    Packet native[3] = {
        {{Packet::kOpcode, 0x840025fe, 895352, 5544, 2656524, 6528, 0x00400001}},
        {{Packet::kOpcode, 0x840025fe, 895352, 5544, 2656524, 6592, 0x00400001}},
        {{Packet::kOpcode, 0x840025fe, 895352, 5544, 2656524, 6656, 0x00400002}}
    };
    const uintptr_t stream = reinterpret_cast<uintptr_t>(native);
    const Owner first = {0x1100, 0x2100, 0x3100, 59};
    const Owner second = {0x1200, 0x2200, 0x3100, 59};
    const Draw draw1 = {29178, 2656524, 6528, 895352};
    const Draw draw2 = {29178, 2656524, 6592, 895352};
    assert(native[0].Matches(draw1) && native[1].Matches(draw2) && !native[2].IsSingleSkinnedDraw());
    queue.Record(stream, 0, native[0], first);
    queue.Record(stream, Packet::kBytes, native[1], second);
    auto *replay = queue.Take(stream);
    assert(replay && !queue.Take(stream));
    Owner result = {};
    assert(replay->Find(stream, draw1, &result) && result == first);
    assert(replay->Find(stream + Packet::kBytes, draw2, &result) && result == second);
    assert(!replay->Find(stream + Packet::kBytes, draw1, &result));
    assert(!replay->Find(stream - Packet::kBytes, draw1, &result));
    native[0].words[3]++;
    assert(!replay->Find(stream, draw1, &result));
    queue.Release(replay);
    assert(!queue.Take(stream));

    queue.Record(stream, Packet::kBytes, native[1], second);
    queue.Record(stream, 0, native[0], first);
    replay = queue.Take(stream);
    assert(replay && !replay->Find(stream + Packet::kBytes, draw2, &result));
    queue.Release(replay);
    queue.Record(stream, 0, native[0], first);
    queue.DiscardPending();
    assert(!queue.Take(stream));
}

static void TestEyePairHistory()
{
    static History history;
    const PoseKey first = {{0x1100, 0x2100, 0x3100, 59}, 100, 29178, 2656524, 895352};
    PoseKey second = first;
    second.owner.model = 0x1200;
    PoseKey otherSection = first;
    otherSection.owner.boneRemap = 0x3200;
    const float world[12] = {1,0,0,5, 0,1,0,6, 0,0,1,7};
    unsigned char palette[kPaletteBytes] = {};
    palette[kPaletteBytes - 1] = 1;
    history.Save(20, first, world, palette);
    palette[kPaletteBytes - 1] = 2;
    history.Save(20, second, world, palette);
    const Pose *left = history.Find(20, 21, first);
    const Pose *right = history.Find(20, 21, second);
    assert(left && right && left->palette[kPaletteBytes - 1] == 1 && right->palette[kPaletteBytes - 1] == 2);
    assert(!memcmp(world, left->world, sizeof(world)));
    assert(!history.Find(20, 21, otherSection));
    assert(!history.Find(20, 20, first) && !history.Find(20, 22, first));
    history.Save(22, second, world, palette);
    assert(!history.Find(20, 21, first) && !history.Find(22, 23, first));
    history.Clear();
    assert(!history.Find(22, 23, second));
}

static void TestScriptedReplacementSections()
{
    static CommandQueue queue;
    Packet native[3] = {
        {{Packet::kOpcode, 0x80001bac, 0, 0, 0, 0, 0x00400001}},
        {{Packet::kOpcode, 0x80000dda, 0, 0, 0, 64, 0x00400001}},
        {{Packet::kOpcode, 0x80000dd2, 0, 0, 0, 128, 0x00400001}}
    };
    const auto stream = reinterpret_cast<uintptr_t>(native);
    Owner player = {0x1100, 0x2100, 0x3100, 42};
    player.playerHands = HandSuit::Heavy;
    Owner first = {0x1200, 0x2200, 0x3200, 44};
    first.replacesPlayerHands = HandSuit::Heavy;
    first.replacementPart = HandSectionOne;
    first.handCell = 0x4900;
    Owner second = first;
    second.section = 0x2300;
    second.replacementPart = HandSectionTwo;
    const auto record = [&](const Owner &other) {
        queue.Record(stream, 0, native[0], player);
        queue.Record(stream, Packet::kBytes, native[1], first);
        queue.Record(stream, 2 * Packet::kBytes, native[2], other);
        return queue.Take(stream);
    };
    assert(HideParkedPlayerHands(HandSuit::Heavy, true, true));
    assert(!HideParkedPlayerHands(HandSuit::Heavy, true, false));
    assert(!HideParkedPlayerHands(HandSuit::Heavy, false, true));
    assert(!HideParkedPlayerHands(HandSuit::Ranger, true, true));
    assert(!HideParkedPlayerHands(HandSuit::None, true, true));
    const float platform[] = {-141.706f, 7.055f, 67.430f};
    const float seat[] = {-142.228f, 7.286f, 68.775f};
    const float approach[] = {-135.319f, 7.055f, 61.802f};
    const float vision[] = {15.623f, 7.055f, 1.153f};
    assert(AtBlackStationTrolley(platform) && AtBlackStationTrolley(seat));
    assert(!AtBlackStationTrolley(approach) && !AtBlackStationTrolley(vision));
    auto *replay = record(second);
    HandEvidence evidence;
    const auto observe = [&]() {
        return replay->ScriptedHandsAfter(stream, HandSuit::Heavy, false, false,
            HandScene::None, BothHands, &evidence);
    };
    assert(replay && observe() == HandReplacement::Both);
    assert(evidence.pair && evidence.pair->handCell == first.handCell && !evidence.conflict);
    assert(replay->ScriptedHandsAfter(stream + Packet::kBytes, HandSuit::Heavy, false) == HandReplacement::None);
    assert(replay->ScriptedHandsAfter(stream, HandSuit::Stealth, false) == HandReplacement::None);
    native[2].words[4]++;
    assert(replay->ScriptedHandsAfter(stream, HandSuit::Heavy, false) == HandReplacement::None);
    queue.Release(replay);

    second.handCell++;
    replay = record(second);
    assert(replay && observe() == HandReplacement::Both && !evidence.pair);
    queue.Release(replay);
    second.handCell = first.handCell;
    second.model = 0x1300;
    replay = record(second);
    assert(replay && observe() == HandReplacement::None);
    assert(!evidence.pair && evidence.conflict);
    queue.Release(replay);

    player.playerHands = HandSuit::Stealth;
    first.replacesPlayerHands = HandSuit::Stealth;
    first.replacementPart = BothHands;
    first.requiresScriptedCamera = true;
    auto *detached = record(second);
    assert(detached && detached->ScriptedHandsAfter(stream, HandSuit::Stealth, false, true) == HandReplacement::None);
    queue.Release(detached);

    first.detachedScriptedHands = true;
    detached = record(second);
    assert(detached && detached->ScriptedHandsAfter(stream, HandSuit::Stealth, false, false) == HandReplacement::None);
    assert(detached->ScriptedHandsAfter(stream, HandSuit::Stealth, false, true) == HandReplacement::Both);
    assert(detached->ScriptedHandsAfter(stream, HandSuit::Stealth, true, false) == HandReplacement::Both);
    queue.Release(detached);

    first = second;
    first.replacesPlayerHands = HandSuit::Stealth;
    first.replacementPart = HandSectionOne;
    first.handScene = HandScene::BlackStationSurrender;
    second = first;
    second.replacementPart = HandSectionTwo;
    auto *surrender = record(second);
    assert(surrender);
    assert(surrender->ScriptedHandsAfter(stream, HandSuit::Stealth, true, false) == HandReplacement::None);
    assert(surrender->ScriptedHandsAfter(stream, HandSuit::Stealth, false, false,
        HandScene::DryOpening) == HandReplacement::None);
    assert(surrender->ScriptedHandsAfter(stream, HandSuit::Stealth, false, false,
        HandScene::BlackStationSurrender) == HandReplacement::Both);
    queue.Release(surrender);

    second.handScene = HandScene::DryOpening;
    surrender = record(second);
    assert(surrender && surrender->ScriptedHandsAfter(stream, HandSuit::Stealth, false, false,
        HandScene::BlackStationSurrender) == HandReplacement::None);
    queue.Release(surrender);

    // Dead City can submit the animated sleeve before an ordinary player
    // draw. That suffix alone may corroborate a binding, never establish one.
    first.replacesPlayerHands = HandSuit::Basic;
    first.handScene = HandScene::DeadCity;
    second = first;
    second.replacementPart = HandSectionTwo;
    replay = record(second);
    assert(replay && replay->ScriptedHandsAfter(stream, HandSuit::Basic, false, false,
        HandScene::DeadCity, HandSectionOne, &evidence) == HandReplacement::Both);
    assert(evidence.pair && evidence.pair->handScene == HandScene::DeadCity);
    assert(replay->ScriptedHandsAfter(stream + Packet::kBytes, HandSuit::Basic, false, false,
        HandScene::DeadCity, HandSectionOne, &evidence) == HandReplacement::None);
    assert(!evidence.pair && evidence.model == first.model);
    assert(replay->ScriptedHandsAfter(stream, HandSuit::Basic, false, false,
        HandScene::None, HandSectionOne, &evidence) == HandReplacement::None);
    assert(!evidence.pair && !evidence.model);
    queue.Release(replay);
}

static void TestScriptedMeshCoverage()
{
    static CommandQueue queue;
    Packet native[5] = {};
    for (unsigned i = 0; i < 5; ++i)
        native[i] = {{Packet::kOpcode, 0x80000890, 0, 0, 0, i * 64, 0x00400001}};
    const auto stream = reinterpret_cast<uintptr_t>(native);
    const auto record = [&](unsigned i, const Owner &owner) {
        queue.Record(stream, i * Packet::kBytes, native[i], owner);
    };
    Owner player = {0x1100, 0x2100, 0x3100, 8};
    player.playerHands = HandSuit::Basic;
    player.playerMeshParts = HandSectionOne;
    Owner sleeves = {0x1200, 0x2200, 0x3200, 8};
    sleeves.replacesPlayerHands = HandSuit::Basic;
    sleeves.replacedMeshParts = HandSectionOne;
    record(0, player);
    record(1, sleeves);
    auto *replay = queue.Take(stream);
    assert(replay && replay->ScriptedHandsAfter(stream, HandSuit::Basic, false, false,
        HandScene::None, HandSectionOne) == HandReplacement::Both);
    assert(replay->ScriptedHandsAfter(stream, HandSuit::Basic, false, false,
        HandScene::None, HandSectionTwo) == HandReplacement::None);
    queue.Release(replay);

    Owner authored = {0x1300, 0x2300, 0x3300, 31};
    authored.replacesPlayerHands = HandSuit::Ranger;
    authored.replacementPart = HandSectionOne;
    authored.handReplacement = HandReplacement::Right;
    Owner hands = authored;
    hands.section = 0x2400;
    hands.replacementPart = HandSectionTwo;
    Owner parked = hands;
    parked.model = 0x1500;
    const auto recordRigs = [&]() {
        record(0, player);
        record(1, authored);
        record(2, parked);
        record(3, hands);
        record(4, parked);
        return queue.Take(stream);
    };
    replay = recordRigs();
    assert(replay && replay->ScriptedHandsAfter(stream, HandSuit::Ranger, true) == HandReplacement::Right);
    queue.Release(replay);
    authored.replacesLeftHand = true;
    replay = recordRigs();
    assert(replay && replay->ScriptedHandsAfter(stream, HandSuit::Ranger, true) == HandReplacement::Both);
    assert(replay->ScriptedHandsAfter(stream + 3 * Packet::kBytes, HandSuit::Ranger, true) == HandReplacement::None);
    queue.Release(replay);
}

static void TestD3DPaletteRange()
{
    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *baseContext = nullptr;
    const HRESULT created = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &baseContext);
    assert(SUCCEEDED(created));
    ID3D11DeviceContext1 *context = nullptr;
    assert(SUCCEEDED(baseContext->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void **>(&context))));

    D3D11_BUFFER_DESC desc = {};
    desc.ByteWidth = kPaletteBytes;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ID3D11Buffer *palette = nullptr;
    assert(SUCCEEDED(device->CreateBuffer(&desc, nullptr, &palette)));
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    assert(SUCCEEDED(context->Map(palette, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)));
    memset(mapped.pData, 0, kPaletteBytes);
    context->Unmap(palette, 0);
    context->VSSetConstantBuffers(8, 1, &palette);
    UINT first = 1, count = 0;
    ID3D11Buffer *bound = nullptr;
    context->VSGetConstantBuffers1(8, 1, &bound, &first, &count);
    assert(bound == palette && first == 0 && count == D3D11_REQ_CONSTANT_BUFFER_ELEMENT_COUNT);
    bound->Release();
    palette->Release();
    context->Release();
    baseContext->Release();
    device->Release();
}

int main()
{
    TestPacketOwnership();
    TestScriptedReplacementSections();
    TestScriptedMeshCoverage();
    TestEyePairHistory();
    TestD3DPaletteRange();
    puts("AER actor packet ownership, pose pairing, and D3D palette binding passed.");
}
