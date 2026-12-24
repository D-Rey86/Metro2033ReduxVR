// Included inside VRPose. Reuse the camera adapter's native replay boundary
// to associate skinned draw packets with the engine's model instance.
static bool ScriptedHandTrackCurrent(LONG frame)
{
    return G && frame != -1 && G->frame_no - unsigned(frame) <= 1;
}

bool NativeDryOpeningHandTrackActive()
{
    return ScriptedHandTrackCurrent(sDryOpeningHandsFrame);
}

bool NativeDeadCityHandTrackActive()
{
    return ScriptedHandTrackCurrent(sDeadCityHandsFrame);
}

namespace ActorCommandAdapter {
using namespace AlternateEyeActors;

static BYTE *module = nullptr;
static std::atomic<bool> installed{false};
static std::atomic<unsigned> recordingEpoch{0};
static SRWLOCK lock = SRWLOCK_INIT;
static CommandQueue commands;
static thread_local const CommandQueue::Replay *currentReplay = nullptr;
static thread_local unsigned replacedHandsFrame = ~0u;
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

template<size_t N>
static bool IsNumberedHandEffect(const BYTE *name,const char (&prefix)[N])
{
    if(!name||*reinterpret_cast<const DWORD *>(name+0xc)!=N+3||memcmp(name+0x14,prefix,N-1))
        return false;
    const auto *digits=name+0x14+N-1;
    return digits[0]>='0'&&digits[0]<='9'&&digits[1]>='0'&&digits[1]<='9'
        &&digits[2]>='0'&&digits[2]<='9'&&digits[3]>='0'&&digits[3]<='9';
}

static bool RailcarLeftHandReachesForward(const BYTE *actor, uintptr_t model, bool *valid = nullptr)
{
    const auto *instance = *reinterpret_cast<const BYTE *const *>(actor + 0x100);
    if (!instance || reinterpret_cast<uintptr_t>(instance) != model)
        return false;
    const auto *skin = *reinterpret_cast<const BYTE *const *>(instance + 0x100);
    if (!skin || skin[0x89] != 96)
        return false;
    const auto *pose = *reinterpret_cast<const BYTE *const *>(skin + 0x50);
    if (!pose)
        return false;

    // The shared Ranger cutscene skeleton stores bip01_l_hand at bone 25.
    // Its model-space Z is -4.795 m at rest and about -3.96 m on the rail.
    // The first sampled overlap was already forward of -4.55 m. Earlier
    // parked poses were behind that point and needed the player's left arm.
    constexpr unsigned leftHandBone = 25, poseStride = 144, zTranslation = 11 * sizeof(float);
    const float z = *reinterpret_cast<const float *>(pose + leftHandBone * poseStride + zTranslation);
    if (valid) *valid = std::isfinite(z);
    return std::isfinite(z) && z > -4.55f;
}

static const BYTE *ManagedHandActor(const BYTE *cell)
{
    const auto *payload = cell ? *reinterpret_cast<const BYTE *const *>(cell) : nullptr;
    return payload && *reinterpret_cast<const BYTE *const *>(payload) == cell
        ? payload - 0xa0 : nullptr;
}

// A complete pair establishes ownership. Culling can remove either section
// on later frames. Keep the binding, never the previous arm visibility mask.
struct HandBinding {
    const BYTE *player, *actor, *parent, *focus, *camera;
    uintptr_t cell, model;
    unsigned mode, joint, epoch;
    HandSuit suit;
    HandScene scene;
    bool rail;

    bool Matches(const HandBinding &b) const
    {
        return player == b.player && actor == b.actor && parent == b.parent &&
            focus == b.focus && camera == b.camera && cell == b.cell && model == b.model &&
            mode == b.mode && joint == b.joint && epoch == b.epoch && suit == b.suit &&
            scene == b.scene && rail == b.rail;
    }
};
static thread_local HandBinding binding = {};
static thread_local unsigned bindingFrame = ~0u;

static bool LocalCutsceneHandRig(const BYTE *entity);

static HandReplacement ContinueHands(const HandEvidence &evidence, HandSuit suit,
    HandReplacement decision, bool replacementCamera, HandScene activeScene)
{
    const auto previous = binding;
    binding = {};
    const auto *pair = evidence.pair;
    const bool learn = decision != HandReplacement::None;
    if (!G || evidence.conflict || (learn ? (!pair ||
            (pair->handScene != HandScene::None && pair->handScene != HandScene::DeadCity))
        : (!previous.cell || previous.suit != suit || G->frame_no - bindingFrame > 1 ||
           (evidence.model && evidence.model != previous.model))))
        return decision;

    __try {
        HandBinding now = {};
        now.epoch = Epoch();
        now.suit = suit;
        // Dead City interleaves the scripted sections with the two player
        // draws. Only bridge that gap while the original track still owns them.
        now.scene = learn ? pair->handScene : previous.scene;
        if (now.scene != HandScene::None && now.scene != activeScene)
            return decision;
        now.cell = learn ? pair->handCell : previous.cell;
        now.model = learn ? pair->model : previous.model;
        now.rail = learn ? pair->handReplacement == HandReplacement::Right : previous.rail;
        const auto *root = *reinterpret_cast<const BYTE *const *>(module + 0xd01ea8);
        if (!root) return decision;
        now.player = *reinterpret_cast<const BYTE *const *>(root + 0x38);
        now.actor = ManagedHandActor(reinterpret_cast<const BYTE *>(now.cell));
        if (!now.player || !now.actor || now.actor == now.player ||
            *reinterpret_cast<const BYTE *const *>(now.player) != module + 0xA28E70 ||
            *reinterpret_cast<const uintptr_t *>(now.actor + 0x100) != now.model)
            return decision;
        now.parent = ManagedHandActor(*reinterpret_cast<const BYTE *const *>(now.actor + 0x118));
        now.camera = *reinterpret_cast<const BYTE *const *>(now.player + 0x640);
        if (!now.camera ||
            *reinterpret_cast<const BYTE *const *>(now.camera + 0x30) != now.player)
            return decision;
        now.mode = *reinterpret_cast<const unsigned *>(now.camera + 0x68);
        if (now.mode != 0 && now.mode != 5) return decision;
        const auto *ctl = *reinterpret_cast<const BYTE *const *>(now.camera + 0x38 + now.mode * 8);
        if (!ctl || *reinterpret_cast<const BYTE *const *>(ctl) != module + 0xB44E40)
            return decision;
        now.joint = *reinterpret_cast<const unsigned short *>(ctl + 0xf8);
        now.focus = ManagedHandActor(*reinterpret_cast<const BYTE *const *>(ctl + 0xf0));
        if (now.joint == 0xffff || !now.focus || now.focus == now.player ||
            (!learn && !now.Matches(previous)))
            return decision;
        HandReplacement live = HandReplacement::Both;
        if (!now.parent) {
            // Depository animates an unparented pair beside a camera dummy.
            // Recheck the live distance and camera attachment even when the
            // renderer culled one section. Never carry this onto another rig.
            if (now.rail || suit != HandSuit::Stealth || now.mode != 0 || now.joint != 0 ||
                !NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(now.focus + 0x1b0), "ent_cam_fin") ||
                !NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(now.actor + 0x1b0), "players_hands_0012") ||
                !LocalCutsceneHandRig(now.actor))
                return decision;
        } else if (now.rail) {
            // The rail and camera have different parents. The replacement
            // camera releases during the vision, even while the rig animates.
            if (!replacementCamera || now.mode != 5 || suit != HandSuit::Ranger)
                return decision;
            bool valid = false;
            if (!RailcarLeftHandReachesForward(now.actor, now.model, &valid))
                live = HandReplacement::Right;
            if (!valid) return decision;
        } else if (now.parent != now.focus) {
            return decision;
        }
        binding = now;
        bindingFrame = G->frame_no;
        return learn ? decision : live;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return decision; }
}

static bool LocalCutsceneHandRig(const BYTE *entity)
{
    // The canonical split rig can be used by many chapters. Require a live
    // player performance and its native interaction or camera binding.
    if (!NativeScriptedHandAssemblyActive())
        return false;
    const auto *root = *reinterpret_cast<const BYTE *const *>(module + 0xd01ea8);
    const auto *player = root ? *reinterpret_cast<const BYTE *const *>(root + 0x38) : nullptr;
    if (!player || *reinterpret_cast<const BYTE *const *>(player) != module + 0xA28E70)
        return false;
    const auto *parent = ManagedHandActor(*reinterpret_cast<const BYTE *const *>(entity + 0x118));
    const auto *target = ManagedHandActor(*reinterpret_cast<const BYTE *const *>(player + 0xf78));
    if (parent && parent == target)
        return true;

    const auto *camera = *reinterpret_cast<const BYTE *const *>(player + 0x640);
    if (!camera || *reinterpret_cast<const BYTE *const *>(camera + 0x30) != player)
        return false;
    const auto mode = *reinterpret_cast<const unsigned *>(camera + 0x68);
    if (mode != 0 && mode != 5)
        return false;
    const auto *controller = *reinterpret_cast<const BYTE *const *>(camera + 0x38 + mode * 8);
    if (!controller || *reinterpret_cast<const BYTE *const *>(controller) != module + 0xB44E40 ||
        *reinterpret_cast<const unsigned short *>(controller + 0xf8) == 0xffff)
        return false;
    const auto *focus = ManagedHandActor(*reinterpret_cast<const BYTE *const *>(controller + 0xf0));
    if (!focus || focus == player)
        return false;
    if (parent)
        return parent == focus;

    // Paired world-space hands can follow the same animation as a separate
    // native camera dummy, as on the Cursed ladder. Their roots stay together
    // while the animation moves both away from the player's gameplay capsule.
    const auto *focusType = *reinterpret_cast<const BYTE *const *>(focus);
    if (focusType != module + 0xABEFA0) {
        // Black Station boards a moving trolley. The camera follows its
        // seat while the unparented hands follow the player, not the origin
        // of the vehicle. Only accept the local boarding rig during the reach.
        if (focusType == module + 0xA102C0 && mode == 0 &&
            *reinterpret_cast<const unsigned short *>(controller + 0xf8) == 20 &&
            NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(entity + 0x1b0), "stealth_suit_hands") &&
            NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(focus + 0x1b0), "drezina") &&
            NearbyScriptedHandRoot(reinterpret_cast<const float *>(entity + 0xf0),
                reinterpret_cast<const float *>(player + 0xf0)))
            return true;
        // The seated Polis camera is bound to a static dummy. Its two
        // authored hand sections follow that dummy without being its children.
        const auto *visual = *reinterpret_cast<const BYTE *const *>(focus + 0x100);
        if (focusType != module + 0xA102C0 || !visual ||
            *reinterpret_cast<const BYTE *const *>(visual) != module + 0xC0C310 ||
            !NativeEntityNameEquals(*reinterpret_cast<const BYTE *const *>(visual + 0x70),
                "dynamic\\objects\\box\\dummy_01"))
            return false;
    }
    const auto *rigRoot = reinterpret_cast<const float *>(entity + 0xf0);
    const auto *cameraRoot = reinterpret_cast<const float *>(focus + 0xf0);
    const float x = rigRoot[0] - cameraRoot[0], y = rigRoot[1] - cameraRoot[1], z = rigRoot[2] - cameraRoot[2];
    return x*x + y*y + z*z <= .25f;
}

static void ClassifyScriptedHands(const BYTE *entity, const BYTE *visual,
    unsigned indexCount, Owner &owner)
{
    __try {
        if (!entity)
            return;
        const auto *type = *reinterpret_cast<const BYTE *const *>(entity);
        if (type != module + 0xA28E70 && type != module + 0xABEFA0 &&
            type != module + 0xABFD90 && type != module + 0xA175B0 &&
            !(type == module + 0xA102C0 && (indexCount == 6630 || indexCount == 11820)))
            return;
        const auto *name = *reinterpret_cast<const BYTE *const *>(entity + 0x1b0);
        const auto *asset = *reinterpret_cast<const BYTE *const *>(visual + 0x70);
        if (type != module + 0xA28E70)
            owner.handCell = *reinterpret_cast<const uintptr_t *>(entity + 0xa0);
        const bool player = type == module + 0xA28E70 && NativeEntityNameEquals(name, "player");
        if ((indexCount == 6576 && owner.bones == 8 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\basic_suit:1")) ||
            (indexCount == 12132 && owner.bones == 36 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\basic_suit:2"))) {
            // These two native meshes contain sleeves and hands respectively.
            // An authored copy of either mesh owns just that geometry.
            const auto meshPart = indexCount == 6576 ? HandSectionOne : HandSectionTwo;
            if (player) {
                owner.playerHands = HandSuit::Basic;
                owner.playerMeshParts = meshPart;
            } else if (type == module + 0xABEFA0 && LocalCutsceneHandRig(entity)) {
                // Some performances reuse the ordinary mesh on a separate
                // rig. The same camera attachment proves its ownership.
                owner.replacesPlayerHands = HandSuit::Basic;
                owner.replacedMeshParts = meshPart;
            } else if (type == module + 0xABEFA0 && NativeEntityNameEquals(name, "fake_hands")) {
                owner.replacesPlayerHands = HandSuit::Basic;
                owner.replacementPart = meshPart;
                owner.handScene = HandScene::DryOpening;
            } else if (meshPart == HandSectionTwo && type == module + 0xABEFA0 &&
                NativeEntityNameEquals(name, "eff_fake_hand") &&
                IsDeadCityWorld()) {
                // The detached effect can be submitted during gameplay. The
                // skin shares the controller mesh but owns its authored pose.
                owner.preserveNativeHandPose = true;
            } else if ((type == module + 0xABEFA0 && (IsNumberedHandEffect(name, "eff_pl_hands_") ||
                IsNumberedHandEffect(name, "fake_hands_") || NativeEntityNameEquals(name, "player_hands_soldier"))) ||
                (type == module + 0xABFD90 && IsNumberedHandEffect(name, "player_hands_fake_"))) {
                owner.replacesPlayerHands = HandSuit::Basic;
                owner.replacedMeshParts = meshPart;
            }
        } else if (indexCount == 21762 && owner.bones == 40 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\stealth_suit:1")) {
            if (player)
                owner.playerHands = HandSuit::Stealth;
            else if (owner.detachedScriptedHands) {
                // Front Line uses this actor in its authored camera state.
                // Trolley also uses the actor, including during the gun ride.
                owner.replacesPlayerHands = HandSuit::Stealth;
                owner.requiresScriptedCamera = true;
                owner.detachedHandParent = reinterpret_cast<uintptr_t>(
                    ManagedHandActor(*reinterpret_cast<const BYTE *const *>(entity + 0x118)));
            } else if (type == module + 0xABEFA0 &&
                NativeEntityNameEquals(name, "hands_csn_0000")) {
                // Church's authored hands are from the earlier outfit.
                owner.replacesPlayerHands = HandSuit::Ranger;
            } else if (type == module + 0xABEFA0 && LocalCutsceneHandRig(entity)) {
                owner.replacesPlayerHands = HandSuit::Stealth;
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
                    && (ScriptedHandTrackCurrent(sPrologueFinaleHandsFrame) ||
                        NearbyScriptedHandRoot(reinterpret_cast<const float *>(entity + 0xF0),
                            reinterpret_cast<const float *>(local + 0xF0))))
                    owner.replacesPlayerHands = HandSuit::Heavy;
            } else if (type == module + 0xABEFA0 && LocalCutsceneHandRig(entity)) {
                owner.replacesPlayerHands = HandSuit::Ranger;
            }
        } else if (player && indexCount == 21252 && ((owner.bones == 42 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\34_hand_heavy\\hud_hand_heavy:1")) ||
            (owner.bones == 40 && NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\heavy_suit:1")))) {
            owner.playerHands = HandSuit::Heavy;
        } else if (player && indexCount == 16734 && owner.bones == 46 &&
            NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\soldier_suit:1")) {
            owner.playerHands = HandSuit::Soldier;
        } else if ((indexCount == 6630 || indexCount == 11820) &&
            ((type == module + 0xA102C0 && NativeEntityNameEquals(name, "zlovistni_ruki_bez_tulubu")) ||
             (type == module + 0xABEFA0 && LocalCutsceneHandRig(entity)))) {
            // Cave and the D6 crane submit both Ranger sections. In the
            // crane the hand rig is parented to the active camera's cabin.
            if (indexCount == 6630 && owner.bones == 31 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\ranger_suit_cs:1")) {
                owner.replacesPlayerHands = HandSuit::Ranger;
                owner.replacementPart = HandSectionOne;
            } else if (indexCount == 11820 && owner.bones == 67 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\ranger_suit_cs:2")) {
                owner.replacesPlayerHands = HandSuit::Ranger;
                owner.replacementPart = HandSectionTwo;
            }
        } else if (type == module + 0xA175B0) {
            const bool namedRig = NativeEntityNameEquals(name, "players_hands_0012");
            if ((indexCount == 6576 && owner.bones == 26 &&
                    NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\basic_suit_cs:1")) ||
                (indexCount == 12240 && owner.bones == 60 &&
                    NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\basic_suit_cs:2"))) {
                const bool deadCity = namedRig && NativeDeadCityHandTrackActive();
                if (!deadCity && !LocalCutsceneHandRig(entity))
                    return;
                // Each section is required before replacing either gameplay draw.
                owner.replacesPlayerHands = HandSuit::Basic;
                owner.replacementPart = indexCount == 6576 ? HandSectionOne : HandSectionTwo;
                if (deadCity)
                    owner.handScene = HandScene::DeadCity;
            } else if ((indexCount == 8112 && owner.bones == 28 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\stealth_suit_cs:1")) ||
                (indexCount == 12132 && owner.bones == 68 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\stealth_suit_cs:2"))) {
                const bool surrender = namedRig && ScriptedHandTrackCurrent(sBlackStationSurrenderHandsFrame);
                if (!surrender && !LocalCutsceneHandRig(entity))
                    return;
                owner.replacesPlayerHands = HandSuit::Stealth;
                owner.replacementPart = indexCount == 8112 ? HandSectionOne : HandSectionTwo;
                if (surrender)
                    owner.handScene = HandScene::BlackStationSurrender;
            } else if (owner.bones == 44 && ((indexCount == 10638 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\34_hand_heavy\\cut_hand_heavy:1")) ||
                (indexCount == 10614 && NativeEntityNameEquals(asset, "dynamic\\hud\\34_hand_heavy\\cut_hand_heavy:2")))) {
                if (!namedRig && !LocalCutsceneHandRig(entity))
                    return;
                owner.replacesPlayerHands = HandSuit::Heavy;
                owner.replacementPart = indexCount == 10638 ? HandSectionOne : HandSectionTwo;
            } else if ((indexCount == 3486 && owner.bones == 33 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\heavy_suit_cs:1")) ||
                (indexCount == 9204 && owner.bones == 60 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\heavy_suit_cs:2"))) {
                if (!LocalCutsceneHandRig(entity))
                    return;
                owner.replacesPlayerHands = HandSuit::Heavy;
                owner.replacementPart = indexCount == 3486 ? HandSectionOne : HandSectionTwo;
            } else if ((indexCount == 5514 && owner.bones == 30 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\soldier_suit_cs:1")) ||
                (indexCount == 12456 && owner.bones == 69 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\soldier_suit_cs:2"))) {
                if (!LocalCutsceneHandRig(entity))
                    return;
                owner.replacesPlayerHands = HandSuit::Soldier;
                owner.replacementPart = indexCount == 5514 ? HandSectionOne : HandSectionTwo;
            } else if ((indexCount == 6630 && owner.bones == 31 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\ranger_suit_cs:1")) ||
                (indexCount == 11820 && owner.bones == 67 &&
                NativeEntityNameEquals(asset, "dynamic\\hud\\hand\\ranger_suit_cs:2"))) {
                const bool bound = !(namedRig && IsConnectedCampaignWorld("2033\\l30_darkstar"))
                    && LocalCutsceneHandRig(entity);
                if (!bound && !namedRig)
                    return;
                owner.replacesPlayerHands = HandSuit::Ranger;
                owner.replacementPart = indexCount == 6630 ? HandSectionOne : HandSectionTwo;
                if (bound)
                    return;
                // Dark Star's railcar rig holds the rail with its right arm,
                // then briefly reaches up with its left as the car jolts.
                // Both mesh sections share the same pose. Read it once.
                owner.requiresScriptedCamera = true;
                owner.handReplacement = HandReplacement::Right;
                if (owner.replacementPart == HandSectionOne)
                    owner.replacesLeftHand = RailcarLeftHandReachesForward(entity, owner.model);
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

static void ObserveOpeningLadderPose(const BYTE *entry, const BYTE *visual, uintptr_t model)
{
    // This writer owns Metro's sampled draw poses. One sample covers any
    // number of ladder mesh sections and both eyes.
    static thread_local unsigned epoch = ~0u, lastFrame = ~0u;
    static thread_local uintptr_t ladderModel = 0;
    static thread_local VestHaptics::LadderMotion motion;
    const auto currentEpoch = sVestLadderEpoch.load(std::memory_order_relaxed);
    if (epoch != currentEpoch) {
        epoch = currentEpoch;
        lastFrame = ~0u;
        ladderModel = 0;
        motion = {};
    }
    if (!G || G->frame_no == lastFrame || !model || (ladderModel && model != ladderModel))
        return;
    __try {
        if (!ladderModel) {
            const auto *asset = *reinterpret_cast<const BYTE *const *>(visual + 0x70);
            if (!WorldCollisionNative::ModelPrefix(asset, "dynamic\\objects\\stairs\\l_00:"))
                return;
            const auto *payload = *reinterpret_cast<const BYTE *const *>(entry + 8);
            if (!payload || !NativeEntityNameEquals(
                    *reinterpret_cast<const BYTE *const *>(payload - 0x60 + 0x1b0), "start_scene_ladder_0000"))
                return;
            ladderModel = model;
        }
        if (!ScriptedHapticsAllowed())
            return;
        const auto *skin = *reinterpret_cast<const BYTE *const *>(model + 0x100);
        const auto *pose = skin ? *reinterpret_cast<const float *const *>(skin + 0x50) : nullptr;
        if (!pose)
            return;
        // The root, joint 1 and joint 8 jolt separately. Joint 5 tips as the
        // first rail breaks away. This is the ladder's actual presented pose.
        constexpr unsigned joints[] = {0, 1, 8, 5};
        float displacementSquared[4] = {};
        for (unsigned i = 0; i < 4; ++i) {
            const unsigned column = i == 0 ? 0 : 1;
            const auto *basis = pose + joints[i] * 36 + column;
            const float x = basis[0] - (column == 0 ? 1.f : 0.f);
            const float y = basis[4] - (column == 1 ? 1.f : 0.f);
            const float z = basis[8];
            displacementSquared[i] = x*x + y*y + z*z;
            if (!std::isfinite(displacementSquared[i]))
                return;
        }
        lastFrame = G->frame_no;
        const auto beat = motion.Tick(displacementSquared, GetTickCount64());
        if (beat.duration)
            VestHaptics::Submit(beat);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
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
    if (sVestLadderTrack.load(std::memory_order_relaxed))
        ObserveOpeningLadderPose(entry, visual, owner.model);
    const auto *mesh = *reinterpret_cast<const BYTE *const *>(visual + 0x78);
    const unsigned triangles = mesh ? *reinterpret_cast<const unsigned *>(mesh + 0x24) : 0;
    const bool handMesh = (bones == 36 && triangles == 12132 / 3) ||
        (triangles == 6576 / 3 && (bones == 8 || bones == 26)) ||
        (bones == 60 && triangles == 12240 / 3) ||
        (bones == 28 && triangles == 8112 / 3) || (bones == 68 && triangles == 12132 / 3) ||
        (bones == 40 && triangles == 21762 / 3) || (bones == 46 && triangles == 17784 / 3) ||
        ((bones == 40 || bones == 42) && triangles == 21252 / 3) ||
        (bones == 46 && triangles == 16734 / 3) ||
        (bones == 30 && triangles == 5514 / 3) || (bones == 69 && triangles == 12456 / 3) ||
        (bones == 33 && triangles == 3486 / 3) || (bones == 60 && triangles == 9204 / 3) ||
        (bones == 44 && (triangles == 10614 / 3 || triangles == 10638 / 3)) ||
        (bones == 31 && triangles == 6630 / 3) || (bones == 67 && triangles == 11820 / 3);
    if (handMesh) {
        const auto *payload = *reinterpret_cast<const BYTE *const *>(entry + 8);
        const auto *entity = payload ? payload - 0x60 : nullptr;
        if (triangles == 21762 / 3)
            owner.detachedScriptedHands = IsDetachedScriptedHands(entity);
        ClassifyScriptedHands(entity, visual, triangles * 3, owner);
    }
    const bool handOwnership = owner.playerHands != HandSuit::None ||
        owner.replacesPlayerHands != HandSuit::None || owner.preserveNativeHandPose;
    if (!(epoch & 1) && !owner.detachedScriptedHands && !handOwnership)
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
    if (handOwnership && (packet.words[1] & 0xffffffu) != triangles)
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

static uintptr_t GetAlternateEyeActorPacket(const void *caller, const void *returnSlot,
    bool allowWrappedDraw = false)
{
    using namespace ActorCommandAdapter;
    if (!currentReplay || (!allowWrappedDraw && caller != module + 0x7e294f)) return 0;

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

bool SuppressMountedHandDuplicate(const void *caller, const void *returnSlot,
    const AlternateEyeActors::Draw &draw)
{
    const auto packet = GetAlternateEyeActorPacket(caller, returnSlot, true);
    AlternateEyeActors::Owner owner = {};
    return packet && ActorCommandAdapter::currentReplay->Find(packet, draw, &owner)
        && owner.detachedScriptedHands && owner.detachedHandParent
        && MountedTurretOwnsDetachedHandRig(reinterpret_cast<const void*>(owner.detachedHandParent));
}

AlternateEyeActors::HandReplacement ScriptedHandReplacementForDraw(const void *caller, const void *returnSlot,
    const AlternateEyeActors::Draw &draw,bool viewmodel,bool *nativeHands)
{
    using AlternateEyeActors::HandReplacement;
    using AlternateEyeActors::HandSuit;
    using AlternateEyeActors::HandScene;
    // A draw wrapper can replace the immediate return address. The native
    // dispatcher and the matching packet in this replay still own the draw.
    const auto packet = GetAlternateEyeActorPacket(caller, returnSlot, true);
    if (!packet)
        return HandReplacement::None;
    AlternateEyeActors::Owner owner = {};
    const auto &replay = *ActorCommandAdapter::currentReplay;
    if (!replay.Find(packet, draw, &owner))
        return HandReplacement::None;
    // Suppress the local sleeves and hands together, including the player
    // copy if the animated pair is outside the headset's field of view.
    if ((owner.replacesPlayerHands == HandSuit::Basic || owner.playerHands == HandSuit::Basic)
        && HunterPhotoCameraActive())
        return HandReplacement::Both;
    if (owner.preserveNativeHandPose) {
        *nativeHands = true;
        return HandReplacement::None;
    }
    const bool authoredAssembly = NativeScriptedHandAssemblyActive();
    const bool replacementCamera = NativeScriptedReplacementCameraActive();
    // Trolley Combat animates effect_hands while the native camera is in
    // gameplay mode. The actor remains in the level after the animation.
    const LONG trolleyFrame = sTrolleyOpeningHandsFrame;
    const bool trolleyOpening = authoredAssembly && ScriptedHandTrackCurrent(trolleyFrame);
    const auto activeScene = NativeDryOpeningHandTrackActive() ? HandScene::DryOpening :
        ScriptedHandTrackCurrent(sBlackStationSurrenderHandsFrame) ? HandScene::BlackStationSurrender :
        NativeDeadCityHandTrackActive() ? HandScene::DeadCity : HandScene::None;
    if (owner.replacesPlayerHands != HandSuit::None &&
        (authoredAssembly || replacementCamera) && owner.AllowsScriptedHands(replacementCamera, trolleyOpening, activeScene)) {
        *nativeHands = true;
        return HandReplacement::None;
    }
    if (!viewmodel || owner.playerHands == HandSuit::None)
        return HandReplacement::None;
    if ((owner.playerHands == HandSuit::Stealth && ScriptedHandTrackCurrent(sBlackStationBoardingFrame)) ||
        (owner.playerHands == HandSuit::Stealth && authoredAssembly && ScriptedHandTrackCurrent(sBlackStationDreamFrame)) ||
        AlternateEyeActors::HideParkedPlayerHands(owner.playerHands, viewmodel,
            ScriptedHandTrackCurrent(sPrologueFinaleHandsFrame)) || NativeCameraUsesSeparateHands()) {
        ActorCommandAdapter::replacedHandsFrame = G->frame_no;
        return HandReplacement::Both;
    }
    // The opening animation starts before the camera enters its authored
    // state. Its complete replacement rig supplies the additional proof.
    const bool ownsHands = authoredAssembly ||
        (owner.playerHands == HandSuit::Heavy && ScriptedHandPerformanceActive());
    if (!authoredAssembly)
        ActorCommandAdapter::binding = {};
    if (!ownsHands)
        return HandReplacement::None;
    AlternateEyeActors::HandEvidence evidence;
    auto replacement = replay.ScriptedHandsAfter(packet, owner.playerHands,
        replacementCamera, trolleyOpening, activeScene, owner.playerMeshParts, &evidence);
    if (authoredAssembly && (evidence.pair || ActorCommandAdapter::binding.cell))
        replacement = ActorCommandAdapter::ContinueHands(evidence, owner.playerHands,
            replacement, replacementCamera, activeScene);
    // Still learn the rig during the opening so the following animation
    // can bridge interleaved sleeves without extending the opening cue.
    if (authoredAssembly && owner.playerHands == HandSuit::Basic &&
        ScriptedHandTrackCurrent(sDeadCityRescueStartFrame))
        replacement = HandReplacement::Both;
    if (replacement == HandReplacement::Both && owner.playerMeshParts != AlternateEyeActors::HandSectionOne)
        ActorCommandAdapter::replacedHandsFrame = G->frame_no;
    return replacement;
}

bool ScriptedHandReplacementActiveThisFrame()
{
    return ActorCommandAdapter::replacedHandsFrame == G->frame_no;
}
