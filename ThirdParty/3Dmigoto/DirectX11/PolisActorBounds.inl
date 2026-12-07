// The Polis balcony group excludes the helper's live model bounds. Fit the
// existing sphere at its two visibility checks and keep the native predicates.
namespace PolisActorBounds {
using Predicate = bool (*)(const void *, const float *);

static BYTE *image = nullptr;
static SRWLOCK boundsLock = SRWLOCK_INIT;
static const BYTE *cachedRegistry = nullptr;
static const BYTE *cachedEntries = nullptr;
static const BYTE *cachedActor = nullptr;
static unsigned cachedEntryCount = 0;
static unsigned cachedActorIndex = 0;
static unsigned cachedFrame = ~0u;
static bool cachedBoundsValid = false;
static float cachedBounds[4] = {};

static bool Named(const BYTE *name, const char *text, unsigned length)
{
    return name && *reinterpret_cast<const unsigned *>(name + 0xc) == length
        && memcmp(name + 0x14, text, length) == 0;
}

static const BYTE *Pointer(const BYTE *address)
{
    return *reinterpret_cast<const BYTE *const *>(address);
}

static bool ReadActorBounds(unsigned frame, float bounds[4])
{
    const auto *world = Pointer(image + 0xd01ea8);
    constexpr char level[] = "2033\\l23_polis";
    if (!world || !Named(Pointer(world + 0x130), level, sizeof(level) - 1)) {
        cachedRegistry = nullptr;
        cachedBoundsValid = false;
        return false;
    }

    const auto *registry = Pointer(image + 0xd022d0);
    if (!registry)
        return false;
    const auto *entries = Pointer(registry + 0x10);
    const auto count = *reinterpret_cast<const unsigned short *>(registry + 0x1a);
    if (!entries)
        return false;
    const bool actorRemoved = cachedActor && (cachedActorIndex >= count
        || Pointer(entries + 16 * cachedActorIndex + 8) != cachedActor);
    if (registry != cachedRegistry || entries != cachedEntries || actorRemoved
        || (!cachedActor && count != cachedEntryCount)) {
        cachedRegistry = registry;
        cachedEntries = entries;
        cachedEntryCount = count;
        cachedActor = nullptr;
        cachedFrame = ~0u;
        constexpr char actorName[] = "helper";
        for (unsigned index = 0; index < count; ++index) {
            const auto *actor = Pointer(entries + 16 * index + 8);
            if (actor && Pointer(actor) == image + 0xa102c0
                && Named(Pointer(actor + 0x1b0), actorName, sizeof(actorName) - 1)) {
                cachedActor = actor;
                cachedActorIndex = index;
                break;
            }
        }
    }
    if (!cachedActor)
        return false;
    if (cachedFrame != frame) {
        cachedFrame = frame;
        cachedBoundsValid = false;
        const auto *model = Pointer(cachedActor + 0x100);
        if (!model)
            return false;
        const auto *low = reinterpret_cast<const float *>(model + 0x30);
        const auto *high = reinterpret_cast<const float *>(model + 0x40);
        const auto *localToWorld = reinterpret_cast<const float *>(cachedActor + 0xc0);
        float center[3], halfSize[3];
        for (unsigned axis = 0; axis < 3; ++axis) {
            center[axis] = (low[axis] + high[axis]) * .5f;
            halfSize[axis] = (high[axis] - low[axis]) * .5f;
            if (!(halfSize[axis] >= 0.f) || !std::isfinite(center[axis]))
                return false;
        }
        for (unsigned axis = 0; axis < 3; ++axis)
            cachedBounds[axis] = localToWorld[12 + axis] + center[0] * localToWorld[axis]
                + center[1] * localToWorld[4 + axis] + center[2] * localToWorld[8 + axis];
        float radiusSquared = 0.f;
        for (unsigned corner = 0; corner < 8; ++corner) {
            float offset[3];
            for (unsigned axis = 0; axis < 3; ++axis)
                offset[axis] = (corner & (1u << axis)) ? halfSize[axis] : -halfSize[axis];
            float distanceSquared = 0.f;
            for (unsigned axis = 0; axis < 3; ++axis) {
                const float delta = offset[0] * localToWorld[axis]
                    + offset[1] * localToWorld[4 + axis] + offset[2] * localToWorld[8 + axis];
                distanceSquared += delta * delta;
            }
            radiusSquared = (std::max)(radiusSquared, distanceSquared);
        }
        cachedBounds[3] = std::sqrt(radiusSquared);
        cachedBoundsValid = cachedBounds[3] > 0.f && cachedBounds[3] < 5.f
            && std::isfinite(cachedBounds[0]) && std::isfinite(cachedBounds[1])
            && std::isfinite(cachedBounds[2]);
    }
    if (cachedBoundsValid)
        memcpy(bounds, cachedBounds, sizeof(cachedBounds));
    return cachedBoundsValid;
}

static __declspec(noinline) bool TestWithActorBounds(
    const void *frustum, const float *sphere, Predicate native)
{
    if (native(frustum, sphere))
        return true;
    if (!std::isfinite(sphere[3]) || !(sphere[3] > 0.f))
        return false;

    float actor[4];
    bool valid = false;
    AcquireSRWLockExclusive(&boundsLock);
    __try {
        valid = ReadActorBounds(G->frame_no, actor);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        cachedRegistry = nullptr;
        cachedActor = nullptr;
        cachedBoundsValid = false;
    }
    ReleaseSRWLockExclusive(&boundsLock);
    if (!valid)
        return false;
    const float x = actor[0] - sphere[0], y = actor[1] - sphere[1], z = actor[2] - sphere[2];
    const float distance = std::sqrt(x * x + y * y + z * z);
    if (distance + actor[3] <= sphere[3])
        return false;
    if (distance + sphere[3] <= actor[3]) {
        alignas(16) float fitted[4] = {actor[0], actor[1], actor[2], actor[3]};
        return native(frustum, fitted);
    }
    const float radius = (distance + sphere[3] + actor[3]) * .5f;
    const float shift = (radius - sphere[3]) / distance;
    alignas(16) float fitted[4] = {sphere[0] + x * shift, sphere[1] + y * shift,
        sphere[2] + z * shift, radius};
    return native(frustum, fitted);
}

static bool Test(const void *frustum, const float *sphere, Predicate native)
{
    // Stable center of the faulty native group. Its radius varies with animation.
    constexpr float groupCenter[] = {2.969180107116699f, 0.8996236324310303f, -19.6987361907959f};
    if (memcmp(sphere, groupCenter, sizeof(groupCenter)) == 0 && G)
        return TestWithActorBounds(frustum, sphere, native);
    return native(frustum, sphere);
}

static void Install()
{
    static bool attempted = false;
    if (attempted)
        return;
    attempted = true;
    auto *base = reinterpret_cast<BYTE *>(GetModuleHandleW(nullptr));
    if (!base)
        return;
    auto *workerCall = base + 0xe10ff;
    auto *sectorCall = base + 0x802d16;
    constexpr BYTE workerBytes[] = {0xff, 0x90, 0xf0, 0x01, 0, 0};
    constexpr BYTE sectorBytes[] = {0x41, 0xff, 0x90, 0x90, 0x01, 0, 0};
    if (memcmp(workerCall, workerBytes, sizeof(workerBytes)) != 0
        || memcmp(sectorCall, sectorBytes, sizeof(sectorBytes)) != 0)
        return;
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base
        + reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew);
    const auto moduleBase = reinterpret_cast<DWORD64>(base);
    auto *code = AllocNearModule(moduleBase, moduleBase + nt->OptionalHeader.SizeOfImage);
    if (!code)
        return;

    // Forward the original indirect predicate as the third Windows x64 argument.
    constexpr BYTE workerRelay[] = {0x4c, 0x8b, 0x80, 0xf0, 0x01, 0, 0};
    constexpr BYTE sectorRelay[] = {0x4d, 0x8b, 0x80, 0x90, 0x01, 0, 0};
    constexpr BYTE jump[] = {0xff, 0x25, 0, 0, 0, 0};
    const auto target = reinterpret_cast<DWORD64>(&Test);
    auto fillRelay = [&](BYTE *relay, const BYTE *instructions) {
        memcpy(relay, instructions, sizeof(workerRelay));
        memcpy(relay + sizeof(workerRelay), jump, sizeof(jump));
        memcpy(relay + sizeof(workerRelay) + sizeof(jump), &target, sizeof(target));
    };
    fillRelay(code, workerRelay);
    fillRelay(code + 32, sectorRelay);
    const auto workerDelta = reinterpret_cast<INT_PTR>(code) - reinterpret_cast<INT_PTR>(workerCall + 5);
    const auto sectorDelta = reinterpret_cast<INT_PTR>(code + 32) - reinterpret_cast<INT_PTR>(sectorCall + 5);
    DWORD previous = 0, workerProtection = 0, sectorProtection = 0;
    if (workerDelta != static_cast<LONG>(workerDelta) || sectorDelta != static_cast<LONG>(sectorDelta)
        || !VirtualProtect(code, 64, PAGE_EXECUTE_READ, &previous)
        || !VirtualProtect(workerCall, sizeof(workerBytes), PAGE_EXECUTE_READWRITE, &workerProtection)) {
        VirtualFree(code, 0, MEM_RELEASE);
        return;
    }
    if (!VirtualProtect(sectorCall, sizeof(sectorBytes), PAGE_EXECUTE_READWRITE, &sectorProtection)) {
        VirtualProtect(workerCall, sizeof(workerBytes), workerProtection, &previous);
        VirtualFree(code, 0, MEM_RELEASE);
        return;
    }
    FlushInstructionCache(GetCurrentProcess(), code, 64);
    image = base;
    BYTE workerRedirect[] = {0xe8, 0, 0, 0, 0, 0x90};
    BYTE sectorRedirect[] = {0xe8, 0, 0, 0, 0, 0x90, 0x90};
    const auto workerRel32 = static_cast<LONG>(workerDelta);
    const auto sectorRel32 = static_cast<LONG>(sectorDelta);
    memcpy(workerRedirect + 1, &workerRel32, sizeof(workerRel32));
    memcpy(sectorRedirect + 1, &sectorRel32, sizeof(sectorRel32));
    memcpy(workerCall, workerRedirect, sizeof(workerRedirect));
    memcpy(sectorCall, sectorRedirect, sizeof(sectorRedirect));
    FlushInstructionCache(GetCurrentProcess(), workerCall, sizeof(workerRedirect));
    FlushInstructionCache(GetCurrentProcess(), sectorCall, sizeof(sectorRedirect));
    VirtualProtect(workerCall, sizeof(workerRedirect), workerProtection, &previous);
    VirtualProtect(sectorCall, sizeof(sectorRedirect), sectorProtection, &previous);
}
}
