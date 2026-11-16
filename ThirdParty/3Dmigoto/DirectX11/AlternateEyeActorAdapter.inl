// Included inside VRPose. Reuse the camera adapter's native replay boundary
// to associate skinned draw packets with the engine's model instance.
namespace ActorCommandAdapter {
using namespace AlternateEyeActors;

static BYTE *module = nullptr;
static std::atomic<bool> installed{false};
static std::atomic<unsigned> recordingEpoch{0};
static SRWLOCK lock = SRWLOCK_INIT;
static CommandQueue commands;
static thread_local const CommandQueue::Replay *currentReplay = nullptr;
using WriteFn = unsigned (__fastcall *)(void *, const BYTE *);
static WriteFn writePacket = nullptr;

static unsigned Epoch() { return recordingEpoch.load(std::memory_order_acquire); }

static bool IsDetachedScriptedHands(const BYTE *entity)
{
    static constexpr char name[] = "effect_hands";
    __try {
        if (!entity || *reinterpret_cast<const BYTE *const *>(entity) != module + 0xABEFA0)
            return false;
        const auto *id = *reinterpret_cast<const BYTE *const *>(entity + 0x1b0);
        return id && *reinterpret_cast<const DWORD *>(id + 0xc) == sizeof(name) - 1 &&
            memcmp(id + 0x14, name, sizeof(name) - 1) == 0;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void ClassifyScriptedHands(const BYTE *entity, const BYTE *visual,
    unsigned indexCount, Owner &owner)
{
    __try {
        if (!entity)
            return;
        const auto *type = *reinterpret_cast<const BYTE *const *>(entity);
        if (type != module + 0xA28E70 && type != module + 0xABEFA0 &&
            type != module + 0xABFD90 && type != module + 0xA175B0)
            return;
        const auto *name = *reinterpret_cast<const BYTE *const *>(entity + 0x1b0);
        const auto *asset = *reinterpret_cast<const BYTE *const *>(visual + 0x70);
        const bool player = type == module + 0xA28E70 && NativeEntityNameEquals(name, "player");
        if (indexCount == 12132 && owner.bones == 36 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\basic_suit:2")) {
            if (player)
                owner.playerHands = HandSuit::Basic;
            else if ((type == module + 0xABEFA0 && NativeEntityNameEquals(name, "eff_pl_hands_0000")) ||
                (type == module + 0xABFD90 && NativeEntityNameEquals(name, "player_hands_fake_0000")))
                owner.replacesPlayerHands = HandSuit::Basic;
        } else if (indexCount == 21762 && owner.bones == 40 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\stealth_suit:1")) {
            if (player)
                owner.playerHands = HandSuit::Stealth;
            else if (owner.detachedScriptedHands) {
                // Front Line uses this actor in its authored camera state.
                // Trolley also uses the actor, including during the gun ride.
                owner.replacesPlayerHands = HandSuit::Stealth;
                owner.requiresScriptedCamera = true;
            } else if (type == module + 0xABEFA0 &&
                NativeEntityNameEquals(name, "hands_csn_0000")) {
                // Church's authored hands are from the earlier outfit.
                owner.replacesPlayerHands = HandSuit::Ranger;
            }
        } else if (indexCount == 17784 && owner.bones == 46 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\ranger_suit:1")) {
            if (player) {
                owner.playerHands = HandSuit::Ranger;
            } else if (type == module + 0xABEFA0 && NativeEntityNameEquals(name, "fake_hand")) {
                // The Prologue grate uses a Ranger animation rig over a Heavy
                // player. Check the live local actor before treating it as a
                // replacement. The ordinary two-hands replay checks still apply.
                const auto* root = *reinterpret_cast<const BYTE *const *>(module + 0xD01EA8);
                const auto* local = root ? *reinterpret_cast<const BYTE *const *>(root + 0x38) : nullptr;
                if (local && *reinterpret_cast<const BYTE *const *>(local) == module + 0xA28E70
                    && NearbyScriptedHandRoot(reinterpret_cast<const float *>(entity + 0xF0),
                        reinterpret_cast<const float *>(local + 0xF0)))
                    owner.replacesPlayerHands = HandSuit::Heavy;
            }
        } else if (player && indexCount == 21252 && owner.bones == 42 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\34_hand_heavy\\hud_hand_heavy:1")) {
            owner.playerHands = HandSuit::Heavy;
        } else if (type == module + 0xA175B0 && owner.bones == 44 &&
            NativeEntityNameEquals(name, "players_hands_0012")) {
            if (indexCount == 10638 && NativeEntityNameEquals(asset, "dynamic\\hud\\34_hand_heavy\\cut_hand_heavy:1")) {
                owner.replacesPlayerHands = HandSuit::Heavy;
                owner.replacementPart = HandSectionOne;
            } else if (indexCount == 10614 && NativeEntityNameEquals(asset, "dynamic\\hud\\34_hand_heavy\\cut_hand_heavy:2")) {
                owner.replacesPlayerHands = HandSuit::Heavy;
                owner.replacementPart = HandSectionTwo;
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static void SetRecording(bool enabled)
{
    const unsigned current = Epoch();
    if (current && enabled == bool(current & 1)) return;
    AcquireSRWLockExclusive(&lock);
    const unsigned epoch = Epoch();
    if (!epoch || enabled != bool(epoch & 1)) {
        commands.DiscardPending();
        recordingEpoch.store(epoch ? epoch + 1 : (enabled ? 1u : 2u), std::memory_order_release);
    }
    ReleaseSRWLockExclusive(&lock);
}

static unsigned __fastcall Write(void *renderer, const BYTE *batch)
{
    const unsigned epoch = Epoch();
    if (!epoch || *reinterpret_cast<const uint16_t *>(batch + 0x800) != 1)
        return writePacket(renderer, batch);

    const BYTE *entry = *reinterpret_cast<const BYTE *const *>(batch);
    const BYTE *visual = *reinterpret_cast<const BYTE *const *>(entry);
    const unsigned bones = *reinterpret_cast<const uint16_t *>(visual + 0x9a);
    if ((visual[0x60] & 0x7f) != 5 || bones < 2 || bones > 80)
        return writePacket(renderer, batch);

    // This render-entry reference points 0x60 bytes into the source entity.
    Owner owner = {*reinterpret_cast<const uintptr_t *>(visual + 0x80),
        reinterpret_cast<uintptr_t>(visual), *reinterpret_cast<const uintptr_t *>(visual + 0x90), bones};
    const auto *mesh = *reinterpret_cast<const BYTE *const *>(visual + 0x78);
    const unsigned triangles = mesh ? *reinterpret_cast<const unsigned *>(mesh + 0x24) : 0;
    const bool handMesh = (bones == 36 && triangles == 12132 / 3) ||
        (bones == 40 && triangles == 21762 / 3) || (bones == 46 && triangles == 17784 / 3) ||
        (bones == 42 && triangles == 21252 / 3) ||
        (bones == 44 && (triangles == 10614 / 3 || triangles == 10638 / 3));
    if (handMesh) {
        const auto *payload = *reinterpret_cast<const BYTE *const *>(entry + 8);
        const auto *entity = payload ? payload - 0x60 : nullptr;
        if (triangles == 21762 / 3)
            owner.detachedScriptedHands = IsDetachedScriptedHands(entity);
        ClassifyScriptedHands(entity, visual, triangles * 3, owner);
    }
    const bool scriptedPair = owner.playerHands != HandSuit::None ||
        owner.replacesPlayerHands != HandSuit::None;
    if (!(epoch & 1) && !owner.detachedScriptedHands && !scriptedPair)
        return writePacket(renderer, batch);

    // The writer can flush an earlier batch. Read the command stream after
    // the original returns, when the new draw's seven words are committed.
    const unsigned result = writePacket(renderer, batch);
    const BYTE *stream = *reinterpret_cast<const BYTE *const *>(module + 0xd22920);
    const unsigned words = *reinterpret_cast<const unsigned *>(module + 0xd22928);
    if (!owner.model || !owner.boneRemap || !stream || words < 7 || words > kStreamBytes / 4)
        return result;

    const unsigned offset = words * 4 - Packet::kBytes;
    Packet packet;
    memcpy(&packet, stream + offset, sizeof(packet));
    if (scriptedPair && (packet.words[1] & 0xffffffu) != triangles)
        return result;
    AcquireSRWLockExclusive(&lock);
    if (epoch == Epoch()) commands.Record(reinterpret_cast<uintptr_t>(stream), offset, packet, owner);
    ReleaseSRWLockExclusive(&lock);
    return result;
}

class ReplayScope {
    const CommandQueue::Replay *previous_ = currentReplay;
    CommandQueue::Replay *borrowed_ = nullptr;

public:
    explicit ReplayScope(void *buffer)
    {
        if (Epoch()) {
            AcquireSRWLockExclusive(&lock);
            borrowed_ = commands.Take(reinterpret_cast<uintptr_t>(buffer));
            ReleaseSRWLockExclusive(&lock);
        }
        currentReplay = borrowed_;
    }

    ~ReplayScope()
    {
        currentReplay = previous_;
        if (borrowed_) {
            AcquireSRWLockExclusive(&lock);
            commands.Release(borrowed_);
            ReleaseSRWLockExclusive(&lock);
        }
    }
};

static void Install(BYTE *base)
{
    static const BYTE writer[] = {0x48,0x89,0x4c,0x24,0x08,0x53,0x55,0x56,0x57,0x41,0x55,0x41,0x56,0x41,0x57};
    static const BYTE backend[] = {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x30};
    static const BYTE drawCall[] = {0x41,0xff,0x92,0xa0,0x00,0x00,0x00};
    static const BYTE dispatch[] = {0xff,0x90,0xb0,0x01,0x00,0x00,0xe9,0x35,0xf9,0xff,0xff};
    if (memcmp(base + 0x838240, writer, sizeof(writer)) ||
        memcmp(base + 0x7e28d0, backend, sizeof(backend)) ||
        memcmp(base + 0x7e2948, drawCall, sizeof(drawCall)) ||
        memcmp(base + 0x7ee9d3, dispatch, sizeof(dispatch))) {
        LogInfo("VRPose AER actor poses: native draw signature rejected\n");
        return;
    }

    module = base;
    SIZE_T id = 0;
    if (cHookMgr.Hook(&id, reinterpret_cast<LPVOID *>(&writePacket), base + 0x838240, Write)
        || !writePacket) {
        LogInfo("VRPose AER actor poses: native writer hook unavailable\n");
        return;
    }
    installed.store(true, std::memory_order_release);
    LogInfo("VRPose AER actor poses: native skinned draw ownership installed\n");
}
} // namespace ActorCommandAdapter

static void SetAlternateEyeActorRecording(bool enabled)
{
    if (ActorCommandAdapter::installed.load(std::memory_order_acquire))
        ActorCommandAdapter::SetRecording(enabled);
}

static uintptr_t GetAlternateEyeActorPacket(const void *caller, const void *returnSlot)
{
    using namespace ActorCommandAdapter;
    if (!currentReplay || caller != module + 0x7e294f) return 0;

    // The verified backend saves incoming RBX at entry RSP+8, then pushes
    // RDI, allocates 0x30 bytes and calls D3D. The opcode dispatcher keeps
    // its cursor just past the 28-byte packet in that saved register.
    const uintptr_t drawStack = reinterpret_cast<uintptr_t>(returnSlot);
    const auto dispatcher = *reinterpret_cast<const BYTE *const *>(drawStack + 0x40);
    if (dispatcher != module + 0x7ee9d9) return 0;
    const uintptr_t cursor = *reinterpret_cast<const uintptr_t *>(drawStack + 0x48);
    return cursor - Packet::kBytes;
}

bool FindAlternateEyeActorOwner(const void *caller, const void *returnSlot,
    const AlternateEyeActors::Draw &draw, AlternateEyeActors::Owner *owner)
{
    const auto packet = GetAlternateEyeActorPacket(caller, returnSlot);
    return packet && ActorCommandAdapter::currentReplay->Find(packet, draw, owner);
}

bool IsRedundantScriptedHandDraw(const void *caller, const void *returnSlot,
    const AlternateEyeActors::Draw &draw)
{
    using AlternateEyeActors::HandSuit;
    const auto packet = GetAlternateEyeActorPacket(caller, returnSlot);
    if (!packet)
        return false;
    AlternateEyeActors::Owner owner = {};
    const auto &replay = *ActorCommandAdapter::currentReplay;
    if (!replay.Find(packet, draw, &owner) || owner.playerHands == HandSuit::None)
        return false;
    // The opening animation starts before the camera enters its authored
    // state. Its complete replacement rig supplies the additional proof.
    const bool authoredAssembly = NativeScriptedHandAssemblyActive();
    const bool ownsHands = authoredAssembly ||
        (owner.playerHands == HandSuit::Heavy && ScriptedHandPerformanceActive());
    return ownsHands && replay.HasScriptedHandsAfter(packet, owner.playerHands,
        NativeScriptedReplacementCameraActive());
}
