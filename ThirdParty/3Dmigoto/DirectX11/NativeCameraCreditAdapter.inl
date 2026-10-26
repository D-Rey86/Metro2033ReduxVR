// Included inside VRPose after native-look ownership state is declared.
// Camera-credit integration. Native arguments, camera matrices and commands
// are always passed through unchanged. Only the render cancellation consumes
// this sidecar. No heap allocation, GPU reads or periodic file output.
namespace CameraCreditAdapter {
using NativeCameraCredits::Credit;
using NativeCameraCredits::Replay;
static NativeCameraCredits::Commands commands;
static SRWLOCK lock = SRWLOCK_INIT;
static Credit slots[3] = {};
static DWORD_PTR slotRvas[3] = { 0xD076F0, 0xD23230, 0xD22EE0 };
static DWORD_PTR replayCallerRva = 0x7EEAE4;
static BYTE *module = NULL;
static volatile LONG ready = 0, epoch = 1;
static uint64_t generation = 0;
static __declspec(thread) Replay *replay = NULL;
static __declspec(thread) Replay replayStack[8];
static __declspec(thread) Credit current = {};
static __declspec(thread) unsigned depth = 0;
typedef void *(__fastcall *BuildFn)(float *, const float *, const float *, const float *);
typedef void *(__fastcall *CopyFn)(void *, const void *);
typedef uintptr_t (__fastcall *CameraFn)(void *, const float *);
typedef void (__fastcall *ExecuteFn)(void *);
static BuildFn build = NULL;
static CopyFn copy = NULL;
static CameraFn record = NULL, setCamera = NULL;
static ExecuteFn execute = NULL;
static LONG Epoch();
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
typedef uintptr_t (__fastcall *FrustumFn)(void *, const float *, unsigned);
typedef const float *(*VisibilitySelector)(const void *, const float *, unsigned, float *);
static FrustumFn frustum = NULL;
static VisibilitySelector nextGenVisibility = NULL;
static NativeCameraIdentityPackets::Packets previousCommands;
static __declspec(thread) NativeCameraIdentityPackets::Replay previousReplayStack[8];
static __declspec(thread) NativeCameraIdentityPackets::Replay *previousReplay = NULL;
static __declspec(thread) uintptr_t replayBuffer = 0;
static __declspec(thread) Credit previousCredit = {};
static CameraFn previousRecord = NULL;
extern "C" void *MetroNextGenUniformTrampoline = NULL;
extern "C" void MetroNextGenUniformBridge();

extern "C" void MetroNextGenTemporalObserver(void *, unsigned id,
    const float *matrix, const void *cursor, const void *caller)
{
    if ((id & 255) != 61) return;
    previousCredit = {};
    if (!InterlockedCompareExchange(&ready, 0, 0) ||
        caller != module + 0x842FA5 || !previousReplay || !replayBuffer) return;
    const uintptr_t payload = (uintptr_t)cursor - 64;
    if (payload < replayBuffer || payload - replayBuffer > NativeCameraCredits::kBufferBytes - 64)
        return;
    previousReplay->FindIdentity((unsigned)(payload - replayBuffer), matrix, Epoch(), &previousCredit);
}
#endif

static int Slot(const void *p, unsigned offset = 0)
{
    for (int i = 0; i < 3; ++i)
        if (p == module + slotRvas[i] + offset) return i;
    return -1;
}
static LONG Epoch() { return InterlockedCompareExchange(&epoch, 0, 0); }
static void RecordingFault()
{
    AcquireSRWLockExclusive(&lock);
    commands.Fail();
    ReleaseSRWLockExclusive(&lock);
}

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
// Next-Gen inlines both view builders. Their existing frustum calls occur
// after the complete view/projection/VP writes; early-out paths never call
// this boundary. Observe only the two proven producer tuples, then carry the
// same immutable native view through Copy/Record/Execute as on legacy.
static uintptr_t __fastcall NextGenFrustum(void *out, const float *vp, unsigned mask)
{
    const void *caller = _ReturnAddress();
    const bool producer = (caller == module + 0x6C3893 || caller == module + 0x6C4FEF)
        && out == module + 0xFC1270 && vp == (float *)(module + 0xFC1230) && mask == 0x3F;
    Credit value = {};
    if (producer) {
        value.epoch = Epoch();
        value.valid = InterlockedCompareExchange(&ready, 0, 0)
            && NativeStateFollowSelected()
            && !InterlockedCompareExchange(&sUpstreamCameraYieldingToScript, 0, 0);
        if (value.valid) {
            value.yaw = GetCullingCancellation();
            value.pitch = GetCullingCancellationPitch();
        }
    }
    __declspec(align(16)) float widened[16];
    const float *selected = nextGenVisibility
        ? nextGenVisibility(caller, vp, mask, widened) : vp;
    const uintptr_t result = frustum(out, selected, mask);
    if (producer) {
        memcpy(value.nativeView, module + 0xFC11B0, sizeof(value.nativeView));
        AcquireSRWLockExclusive(&lock);
        value.generation = ++generation;
        value.identified = value.epoch == (uint64_t)Epoch();
        if (!value.identified) value.valid = false;
        slots[0] = value;
        ReleaseSRWLockExclusive(&lock);
    }
    return result;
}
#endif

static void *__fastcall Build(float *out, const float *position,
    const float *forward, const float *up)
{
    const void *caller = _ReturnAddress();
    if (!InterlockedCompareExchange(&ready, 0, 0)) return build(out, position, forward, up);
    const int slot = Slot(out, 0x40);
    Credit value = {};
    value.epoch = Epoch();
    value.valid = slot == 0 && (caller == module + 0x69BB54 || caller == module + 0x69CF4A)
        && NativeStateFollowSelected() &&
        !InterlockedCompareExchange(&sUpstreamCameraYieldingToScript, 0, 0);
    if (value.valid) {
        value.yaw = GetCullingCancellation();
        value.pitch = GetCullingCancellationPitch();
    }
    void *result = build(out, position, forward, up);
    if (slot >= 0) {
        memcpy(value.nativeView, out, sizeof(value.nativeView));
        AcquireSRWLockExclusive(&lock);
        value.generation = ++generation;
        if (value.epoch != (uint64_t)Epoch()) value.valid = false;
        slots[slot] = value;
        ReleaseSRWLockExclusive(&lock);
    }
    return result;
}

static void *__fastcall Copy(void *destination, const void *source)
{
    if (!InterlockedCompareExchange(&ready, 0, 0)) return copy(destination, source);
    const int dst = Slot(destination), src = Slot(source);
    Credit value = {};
    if (dst >= 0 && src >= 0) {
        AcquireSRWLockShared(&lock);
        value = slots[src];
        if (!NativeCameraCredits::SameNativeView(value.nativeView,
            (const float *)((const BYTE *)source + 0x40))) {
            value.valid = false; value.identified = false;
        }
        ReleaseSRWLockShared(&lock);
    }
    void *result = copy(destination, source);
    if (dst >= 0) {
        const float *matrix = (const float *)((const BYTE *)destination + 0x40);
        AcquireSRWLockExclusive(&lock);
        if (src < 0 || value.generation != slots[src].generation ||
            !NativeCameraCredits::SameNativeView(value.nativeView, matrix) ||
            value.epoch != (uint64_t)Epoch()) {
            value.valid = false; value.identified = false;
        }
        memcpy(value.nativeView, matrix, sizeof(value.nativeView));
        slots[dst] = value;
        ReleaseSRWLockExclusive(&lock);
    }
    return result;
}

static uintptr_t __fastcall Record(void *recorder, const float *matrix)
{
    if (!InterlockedCompareExchange(&ready, 0, 0)) return record(recorder, matrix);
    Credit value = {};
    const int slot = Slot(matrix, 0x40);
    AcquireSRWLockShared(&lock);
    if (slot >= 0) value = slots[slot];
    if (!NativeCameraCredits::SameNativeView(value.nativeView, matrix)) {
        value.valid = false; value.identified = false;
    }
    memcpy(value.nativeView, matrix, sizeof(value.nativeView));
    ReleaseSRWLockShared(&lock);
    // The original may flush/execute old commands. Never hold our lock here.
    const uintptr_t result = record(recorder, matrix);
    BYTE *buffer = *(BYTE **)((BYTE *)recorder + 0x10);
    const unsigned cursor = *(unsigned *)((BYTE *)recorder + 0x18);
    if (!buffer || cursor < 17 || cursor > 0x2000) { RecordingFault(); return result; }
    const unsigned offset = (cursor - 16) * 4;
    const unsigned viewOpcode = NativeGameBuild::ExperimentalNextGen() ? 0x70000015 : 0x70000014;
    if (*(unsigned *)(buffer + offset - 4) != viewOpcode ||
        !NativeCameraCredits::SameNativeView(value.nativeView, (float *)(buffer + offset))) {
        RecordingFault(); return result;
    }
    AcquireSRWLockExclusive(&lock);
    commands.Record((uintptr_t)buffer, offset, value);
    ReleaseSRWLockExclusive(&lock);
    return result;
}

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
static uintptr_t __fastcall RecordPrevious(void *recorder, const float *matrix)
{
    Credit value = {};
    const int slot = Slot(matrix, 0x40);
    const bool source = _ReturnAddress() == module + 0x83C0EC && slot == 2;
    if (source) {
        AcquireSRWLockShared(&lock);
        value = slots[2];
        ReleaseSRWLockShared(&lock);
        if (!NativeCameraCredits::SameNativeView(value.nativeView, matrix)) value.identified = false;
    }
    const uintptr_t result = previousRecord(recorder, matrix);
    BYTE *buffer = *(BYTE **)((BYTE *)recorder + 0x10);
    const unsigned cursor = *(unsigned *)((BYTE *)recorder + 0x18);
    AcquireSRWLockExclusive(&lock);
    if (!buffer || cursor < 18 || cursor > 0x2000) {
        previousCommands.Fail();
    } else {
        const unsigned offset = (cursor - 16) * 4;
        if (*(unsigned *)(buffer + offset - 8) != 0x70000017 ||
            *(unsigned *)(buffer + offset - 4) != 61 ||
            (source && (!NativeCameraCredits::SameNativeView(value.nativeView,
                (float *)(buffer + offset)) || value.generation != slots[2].generation ||
                value.epoch != (uint64_t)Epoch()))) value.identified = false;
        // Unknown sources retain an exact offset but cannot publish identity.
        previousCommands.Record((uintptr_t)buffer, offset, value);
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}
#endif

static void __fastcall Execute(void *buffer)
{
    if (!InterlockedCompareExchange(&ready, 0, 0)) { execute(buffer); return; }
    if (depth >= 8) {
        Replay *outer = replay;
        replay = NULL;
        current.valid = false;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        current.identified = previousCredit.identified = false;
        const uintptr_t outerBuffer = replayBuffer;
        replayBuffer = 0;
#endif
        execute(buffer);
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        replayBuffer = outerBuffer;
#endif
        replay = outer;
        current.valid = false;
        return;
    }
    Replay &local = replayStack[depth];
    AcquireSRWLockExclusive(&lock);
    commands.TakeReplay((uintptr_t)buffer, &local);
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    NativeCameraIdentityPackets::Replay &previousLocal = previousReplayStack[depth];
    if (NativeGameBuild::ExperimentalNextGen())
        previousCommands.TakeReplay((uintptr_t)buffer, &previousLocal);
#endif
    ReleaseSRWLockExclusive(&lock);
    Replay *outer = replay;
    replay = &local;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    NativeCameraIdentityPackets::Replay *previousOuter = previousReplay;
    const uintptr_t outerBuffer = replayBuffer;
    previousReplay = &previousLocal;
    replayBuffer = (uintptr_t)buffer;
#endif
    ++depth;
    execute(buffer);
    --depth;
    replay = outer;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    previousReplay = previousOuter;
    replayBuffer = outerBuffer;
#endif
    if (!local.Complete()) { current.valid = false; current.identified = false; }
    // The engine's last camera persists across batches; so does its credit.
    // Do not restore an earlier camera merely because nested replay returned.
}

static uintptr_t __fastcall SetCamera(void *camera, const float *matrix)
{
    if (InterlockedCompareExchange(&ready, 0, 0)) {
        current.valid = false;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        current.identified = false;
#endif
        if (_ReturnAddress() == module + replayCallerRva && replay) {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
            if (NativeGameBuild::ExperimentalNextGen()) {
                if (!replay->ConsumeIdentity(matrix, Epoch(), &current)) current = {};
            } else
#endif
            if (!replay->Consume(matrix, Epoch(), &current)) current.valid = false;
        }
    }
    return setCamera(camera, matrix);
}
} // namespace CameraCreditAdapter

static void ResetNativeCameraCreditEpoch()
{
    using namespace CameraCreditAdapter;
    AcquireSRWLockExclusive(&lock);
    // Keep queued opcode order; old epochs cannot supply cancellation.
    InterlockedIncrement(&epoch);
    ReleaseSRWLockExclusive(&lock);
}

bool GetNativeCameraRenderCredit(const float *view, float *yaw, float *pitch)
{
    using namespace CameraCreditAdapter;
    if (!InterlockedCompareExchange(&ready, 0, 0) || !NativeStateFollowSelected() ||
        InterlockedCompareExchange(&sUpstreamCameraYieldingToScript, 0, 0)) return false;
    bool valid = current.valid && current.epoch == (uint64_t)Epoch();
    for (unsigned row = 0; row < 3 && valid; ++row)
        for (unsigned col = 0; col < 4; ++col)
            if (!isfinite(view[row * 4 + col]) ||
                fabsf(view[row * 4 + col] - current.nativeView[col * 4 + row]) > 0.0001f)
                valid = false;
    if (!valid) return false;
    *yaw = current.yaw;
    *pitch = current.pitch;
    return true;
}

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
const void *GetNextGenNativeCommandPacket()
{
    using namespace CameraCreditAdapter;
    return NativeGameBuild::ExperimentalNextGen() && ready && depth && replayBuffer
        ? reinterpret_cast<const void *>(replayBuffer) : nullptr;
}

bool CopyNextGenNativeBoneConstants(void *currentBones,void *previousBones,unsigned rows)
{
    using namespace CameraCreditAdapter;
    if(!currentBones||!previousBones||(rows!=24&&rows!=108&&rows!=120&&rows!=126&&rows!=138)
        ||!NativeGameBuild::ExperimentalNextGen()||!ready||!depth||!replayBuffer) return false;
    // Exact backend CPU constant arrays, observed at the native draw boundary.
    // GPU comparisons establish consumed rows/prefixes; unused GPU tails may
    // retain older writes. Never register the recycled handles for snapshots.
    __try {
        const BYTE* backend=*reinterpret_cast<const BYTE* const*>(module+0xFBD978);
        if(!backend||*reinterpret_cast<const unsigned*>(backend+0xA0)!=241
            ||*reinterpret_cast<const unsigned*>(backend+0xF0)!=243) return false;
        const BYTE* currentSource=*reinterpret_cast<const BYTE* const*>(backend+0x98);
        const BYTE* previousSource=*reinterpret_cast<const BYTE* const*>(backend+0xE8);
        if(!currentSource||!previousSource) return false;
        for(unsigned lane=0;lane<4;++lane)
            if(reinterpret_cast<const unsigned*>(currentSource)[lane]!=rows) return false;
        memcpy(currentBones,currentSource,3856);memcpy(previousBones,previousSource,3888);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}

bool CopyNextGenNativeLighterBones(float current[36])
{
    using namespace CameraCreditAdapter;
    if(!current||!NativeGameBuild::ExperimentalNextGen()||!ready||!depth||!replayBuffer)return false;
    // Exact nine-row lighter palette: CPU/GPU consumed prefixes compared in
    // opening, active and closing captures. No recycled resource registration.
    __try{
        const BYTE*backend=*reinterpret_cast<const BYTE*const*>(module+0xFBD978);
        if(!backend||*reinterpret_cast<const unsigned*>(backend+0xA0)!=241
            ||*reinterpret_cast<const unsigned*>(backend+0xF0)!=243)return false;
        const BYTE*source=*reinterpret_cast<const BYTE*const*>(backend+0x98);if(!source)return false;
        for(unsigned lane=0;lane<4;++lane)if(reinterpret_cast<const unsigned*>(source)[lane]!=9)return false;
        memcpy(current,source+16,144);return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

bool GetNextGenNativeCommandShaders(uint64_t effect, unsigned variant, void **vs, void **ps)
{
    using namespace CameraCreditAdapter;
    if (!NativeGameBuild::ExperimentalNextGen() || !module || !effect || variant) return false;
    // The measured native effect permutation selects a 24-byte shader-set
    // index; +0x81DA9B selects its 224-byte backend record. Its first two
    // pointers are exactly the VSSetShader/PSSetShader arguments below.
    __try {
        const BYTE *set = *reinterpret_cast<const BYTE *const *>(effect + 0x20);
        if (!set) return false;
        const BYTE *entries = *reinterpret_cast<const BYTE *const *>(set + 0xD0);
        if (!entries) return false;
        const unsigned index = *reinterpret_cast<const unsigned *>(entries + 8);
        const BYTE *records = *reinterpret_cast<const BYTE *const *>(module + 0xF4C430 + 0x2A0);
        if (!records || index >= 65536) return false;
        *vs = *reinterpret_cast<void *const *>(records + index * 0xE0);
        *ps = *reinterpret_cast<void *const *>(records + index * 0xE0 + 8);
        return *vs && *ps;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool GetNativeCameraTemporalIdentity(const float *view, bool previous,
    uint64_t *outEpoch, uint64_t *outGeneration)
{
    using namespace CameraCreditAdapter;
    if (!NativeGameBuild::ExperimentalNextGen() || !InterlockedCompareExchange(&ready, 0, 0))
        return false;
    const Credit &value = previous ? previousCredit : current;
    if (!value.identified || !value.generation || value.epoch != (uint64_t)Epoch()) return false;
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned col = 0; col < 4; ++col)
            if (!isfinite(view[row * 4 + col]) ||
                view[row * 4 + col] != value.nativeView[col * 4 + row]) return false;
    *outEpoch = value.epoch;
    *outGeneration = value.generation;
    return true;
}
#endif

static void InstallNativeCameraCreditAdapter()
{
    using namespace CameraCreditAdapter;
    module = (BYTE *)GetModuleHandleA(NULL);
    struct Hook { DWORD_PTR rva; const BYTE *bytes; unsigned length; LPVOID *original; LPVOID replacement; };
    static const BYTE b[] = {0x48,0x83,0xEC,0x38,0x41,0x0F,0x28,0x21};
    static const BYTE c[] = {0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
    static const BYTE r[] = {0x40,0x53,0x48,0x83,0xEC,0x20,0x0F,0x28,0x02};
    static const BYTE e[] = {0x48,0x8B,0xC4,0x55,0x53,0x41,0x56,0x41,0x57};
    static const BYTE s[] = {0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9};
    Hook hooks[] = {
        {0xD560,b,sizeof(b),(LPVOID *)&build,(LPVOID)Build},
        {0xD5350,c,sizeof(c),(LPVOID *)&copy,(LPVOID)Copy},
        {0xD6BE0,r,sizeof(r),(LPVOID *)&record,(LPVOID)Record},
        {0x7EE2E0,e,sizeof(e),(LPVOID *)&execute,(LPVOID)Execute},
        {0x7E44D0,s,sizeof(s),(LPVOID *)&setCamera,(LPVOID)SetCamera}
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        ,{},{}
#endif
    };
    unsigned hookCount = 5;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if (NativeGameBuild::ExperimentalNextGen()) {
        static const BYTE f[] = {0x48,0x81,0xEC,0x88,0x00,0x00,0x00,
            0x0F,0x29,0x74,0x24,0x70,0x45,0x33,0xC9};
        static const BYTE nr[] = {0x40,0x53,0x48,0x83,0xEC,0x30,0x0F,0x29,0x74,0x24,0x20};
        hooks[0] = {0x939910,f,sizeof(f),(LPVOID *)&frustum,(LPVOID)NextGenFrustum};
        hooks[1].rva = 0xEE640;
        hooks[2] = {0xEFB90,nr,sizeof(nr),(LPVOID *)&record,(LPVOID)Record};
        hooks[3].rva = 0x842640;
        hooks[4].rva = 0x81F760;
        // Validate both producer calls and the replay dispatch as well as
        // function entries. A different compiler layout fails closed.
        const DWORD_PTR calls[] = {0x6C388E, 0x6C4FEA};
        for (unsigned i = 0; i < _countof(calls); ++i) {
            const BYTE *call = module + calls[i];
            if (call[0] != 0xE8 || call + 5 + *(const INT32 *)(call + 1)
                != module + 0x939910) return;
        }
        static const BYTE dispatch[] = {0xFF,0x50,0x18};
        if (memcmp(module + 0x842F1B, dispatch, sizeof(dispatch))) return;
        slotRvas[0] = 0xFC1170; slotRvas[1] = 0xFD70E0; slotRvas[2] = 0xFD6D90;
        replayCallerRva = 0x842F1E;
        static const BYTE pr[] = {0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
        static const BYTE uniform[] = {0x41,0x0F,0x10,0x28,0x41,0x0F,0x10,0x50,0x20,0x0F,0x28,0xE5};
        static const BYTE uniformDispatch[] = {0xFF,0x50,0x28};
        if (memcmp(module + 0x842FA2, uniformDispatch, sizeof(uniformDispatch))) return;
        hooks[5] = {0xF5120,pr,sizeof(pr),(LPVOID *)&previousRecord,(LPVOID)RecordPrevious};
        hooks[6] = {0x81F1E0,uniform,sizeof(uniform),&MetroNextGenUniformTrampoline,
            (LPVOID)MetroNextGenUniformBridge};
        hookCount = 7;
    }
#endif
    for (unsigned i = 0; i < hookCount; ++i)
        if (!module || memcmp(module + hooks[i].rva, hooks[i].bytes, hooks[i].length)) {
            LogInfo("VRPose camera-credit integration: signature rejected at +%llx; disabled\n",
                (unsigned long long)hooks[i].rva); return;
        }
    for (unsigned i = 0; i < hookCount; ++i) {
        SIZE_T id = 0;
        const DWORD error = cHookMgr.Hook(&id, hooks[i].original,
            module + hooks[i].rva, hooks[i].replacement);
        if (error || !*hooks[i].original) {
            LogInfo("VRPose camera-credit integration: install failed; disabled\n"); return;
        }
    }
    InterlockedExchange(&ready, 1);
    LogInfo("VRPose camera-credit integration: generation/copy/command/replay adapters installed\n");
}
