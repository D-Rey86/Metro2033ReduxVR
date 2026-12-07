// Included after ImmersivePickupNative. Only a guarded practice session
// owns these native entities and can change their attachment groups.
#if defined(METRO_PHYSICAL_THROWABLES) && defined(METRO_WEAPON_HOLSTER)
bool StashPracticeItem(BYTE* entity)
{
    using namespace ImmersivePickup;
    if (Resolve(Pointer(entity + 0x118)))
        return true;
    auto pose = Transform(entity);
    pose.m[3] = sPracticeBooth[0];
    pose.m[7] = sPracticeBooth[1] - 64.f;
    pose.m[11] = sPracticeBooth[2];
    if (!Move(entity, pose))
        return false;
    api.suspendBody(entity);
    return true;
}

bool sPracticeDepotReady = false;

bool PreparePracticeDepot()
{
    if (sPracticeDepotReady)
        return true;
    using namespace ImmersivePickup;
    if (!Initialize())
        return false;
    auto* registry = Pointer(api.image + 0xd022d0);
    auto* lock = registry ? reinterpret_cast<volatile LONG*>(registry + 8) : nullptr;
    if (!lock || InterlockedCompareExchange(lock, -1, 0))
        return false;

    void* items[128]{};
    unsigned count = 0;
    unsigned assetCount = 0;
    __try {
        const auto* entries = *reinterpret_cast<const Entry* const*>(registry + 0x10);
        const auto size = *reinterpret_cast<const WORD*>(registry + 0x1a);
        for (unsigned i = 0; entries && i < size && count < sizeof(items) / sizeof(*items); ++i) {
            const int id = entries[i].id;
            auto* entity = entries[i].entity;
            if (!entity || id < PracticeRange::FirstWeaponId || id >= 0x3700)
                continue;
            const auto* name = Pointer(entity + 0x1b0);
            const auto* table = Pointer(entity);
            const int weapon = id - PracticeRange::FirstWeaponId;
            if (weapon < PracticeRange::WeaponCount) {
                const auto& expected = PracticeRange::Weapons[weapon];
                if (table != api.image + expected.table || !NativeEntityNameEquals(name, expected.entity, strlen(expected.entity)))
                    continue;
            } else {
                constexpr char prefix[] = "vr_practice_part_";
                if ((table != api.image + 0xaa85e0 && table != api.image + 0xaab4c0) ||
                        !name || *reinterpret_cast<const DWORD*>(name + 0xc) < sizeof(prefix) - 1 ||
                        memcmp(name + 0x14, prefix, sizeof(prefix) - 1))
                    continue;
            }
            ++assetCount;
            if (!Resolve(Pointer(entity + 0x118)))
                api.assign(&items[count++], entity);
        }
    } __finally {
        InterlockedExchange(lock, 0);
    }

    __try {
        constexpr unsigned auxiliary = 3; // Linked Quad hammer and the two Bigun bell parts.
        sPracticeDepotReady = assetCount == PracticeRange::WeaponCount + PracticeRange::AttachmentCount + auxiliary;
        if (!sPracticeDepotReady)
            return false;
        for (unsigned i = 0; i < count; ++i) {
            auto* entity = Resolve(items[i]);
            if (entity && !StashPracticeItem(entity))
                sPracticeDepotReady = false;
        }
    } __finally {
        for (unsigned i = 0; i < count; ++i)
            api.assign(&items[i], nullptr);
    }
    return sPracticeDepotReady;
}

void* PinPracticeAttachment(unsigned short id, unsigned table, unsigned config)
{
    using namespace ImmersivePickup;
    auto* registry = Pointer(api.image + 0xd022d0);
    auto* lock = registry ? reinterpret_cast<volatile LONG*>(registry + 8) : nullptr;
    if (!lock || InterlockedCompareExchange(lock, -1, 0))
        return nullptr;
    void* reference = nullptr;
    __try {
        const auto* entries = *reinterpret_cast<const Entry* const*>(registry + 0x10);
        const auto count = *reinterpret_cast<const WORD*>(registry + 0x1a);
        for (unsigned i = 0; entries && i < count; ++i) {
            if (entries[i].id != id)
                continue;
            auto* entity = entries[i].entity;
            const auto* data = entity ? Pointer(entity + 0x1b8) : nullptr;
            if (data && Pointer(entity) == api.image + table && *reinterpret_cast<const unsigned*>(data + 4) == config)
                api.assign(&reference, entity);
            break;
        }
    } __finally {
        InterlockedExchange(lock, 0);
    }
    return reference;
}

bool IsPracticeAttachmentGroup(const BYTE* part, int weapon, PracticeRange::AttachmentSlot slot)
{
    using namespace ImmersivePickup;
    const auto id = *reinterpret_cast<const WORD*>(part + 0x108);
    for (const auto& entry : PracticeRange::Attachments) {
        if (entry.weapon == weapon && entry.slot == slot &&
                (entry.entity == id || entry.companion == id))
            return true;
    }
    return false;
}

bool PracticeAttachmentMounted(BYTE* gun, BYTE* part)
{
    using namespace ImmersivePickup;
    if (Resolve(Pointer(part + 0x118)) != gun)
        return false;
    const auto count = *reinterpret_cast<const WORD*>(gun + 0xb82);
    const auto* list = reinterpret_cast<BYTE* const*>(Pointer(gun + 0xb78));
    if (!list || count > 32)
        return false;
    for (unsigned i = 0; i < count; ++i) {
        if (list[i] == part)
            return true;
    }
    return false;
}

void PublishPracticeFittedParts(BYTE* gun, int weapon)
{
    using namespace ImmersivePickup;
    std::uint64_t fitted[(PracticeRange::AttachmentCount + 63) / 64]{};
    const auto count = *reinterpret_cast<const WORD*>(gun + 0xb82);
    const auto* parts = reinterpret_cast<BYTE* const*>(Pointer(gun + 0xb78));
    if (parts && count <= 32) {
        for (unsigned slot = 0; slot < count; ++slot) {
            if (!parts[slot]) continue;
            const auto entity = *reinterpret_cast<const WORD*>(parts[slot] + 0x108);
            for (int part = 0; part < PracticeRange::AttachmentCount; ++part) {
                const auto& choice = PracticeRange::Attachments[part];
                if (choice.weapon == weapon && choice.entity == entity) {
                    fitted[part / 64] |= std::uint64_t(1) << (part % 64);
                    break;
                }
            }
        }
    }
    for (unsigned word = 0; word < sizeof(fitted) / sizeof(fitted[0]); ++word)
        sPracticeFittedParts[word].store(fitted[word], std::memory_order_release);
    sPracticeFittedRevision.fetch_add(1, std::memory_order_release);
}

std::uint64_t PracticeAttachmentOptions(BYTE* part, std::uint64_t preferred)
{
    using namespace ImmersivePickup;
    const auto* config = Pointer(part + 0x1b8);
    if (!config)
        return 0;
    const auto count = *reinterpret_cast<const WORD*>(config + 0x2aa);
    const auto* options = reinterpret_cast<const WORD*>(Pointer(config + 0x2a0));
    constexpr BYTE signature[] = {0x0f, 0xb7, 0xc1, 0x48, 0xc7, 0x44, 0x24, 0x10};
    if (!options || count > 16 || memcmp(api.image + 0x2af930, signature, sizeof(signature)))
        return 0;
    using Option = std::uint64_t (*)(WORD);
    const auto option = reinterpret_cast<Option>(api.image + 0x2af930);
    std::uint64_t fallback = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto bit = option(options[i]);
        if (preferred & bit)
            return bit;
        if (!fallback)
            fallback = bit;
    }
    return fallback;
}

bool SetPracticeAttachmentOptions(BYTE* gun, std::uint64_t options)
{
    using namespace ImmersivePickup;
    constexpr unsigned getter = 0x1ce384;
    constexpr BYTE signature[] = {0x48, 0x8b, 0x81, 0xa8, 0x0b, 0x00, 0x00};
    const auto* table = Pointer(gun);
    if (Pointer(table + 0x1278) != api.image + getter ||
            memcmp(api.image + getter, signature, sizeof(signature)))
        return false;
    // The level reader writes this per-weapon mask before native mounting.
    // The general upgrade setter also schedules a rebuild that deletes the
    // practice depot's reusable entities. Change only the private instance's
    // mask here and use the engine's normal mount callbacks for the parts.
    *reinterpret_cast<std::uint64_t*>(gun + 0xba8) = options;
    return true;
}

bool PracticeAttachmentEnabled(BYTE* gun, BYTE* part)
{
    using namespace ImmersivePickup;
    constexpr BYTE signature[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10};
    if (!PracticeAttachmentMounted(gun, part) ||
            memcmp(api.image + 0x2d0bb0, signature, sizeof(signature)))
        return false;
    using Qualified = bool (*)(BYTE*, int);
    return reinterpret_cast<Qualified>(api.image + 0x2d0bb0)(part, 1);
}

const char* ChangePracticeAttachment(BYTE* player, int index)
{
    using namespace ImmersivePickup;
    if (index < 0 || index >= PracticeRange::AttachmentCount || !Initialize())
        return "ATTACHMENT IS UNAVAILABLE";
    const auto& selected = PracticeRange::Attachments[index];
    WeaponNativeSnapshot native{};
    if (selected.weapon != sPracticeEquippedWeapon.load(std::memory_order_relaxed) ||
            !ReadWeaponNative(player, &native, api.image) || !native.settled || native.state != 1)
        return "DRAW THE SELECTED WEAPON FIRST";
    auto* gun = ReadPrimaryWeapon(native, native.kind);
    const auto& weapon = PracticeRange::Weapons[selected.weapon];
    if (!gun || Pointer(gun) != api.image + weapon.table ||
            !NativeEntityNameEquals(Pointer(gun + 0x1b0), weapon.entity, strlen(weapon.entity)))
        return "DRAW THE SELECTED WEAPON FIRST";

    void* incoming = nullptr;
    void* companion = nullptr;
    void* rail = nullptr;
    void* previous[8]{};
    void* retained[32]{};
    unsigned count = 0;
    unsigned retainedCount = 0;
    bool committed = false;
    bool changed = false;
    bool installing = false;
    const auto originalOptions = *reinterpret_cast<const std::uint64_t*>(gun + 0xba8);
    std::uint64_t removedOptions = 0;
    std::uint64_t retainedOptions = 0;
    __try {
        incoming = PinPracticeAttachment(selected.entity, selected.table, selected.config);
        auto* part = Resolve(incoming);
        if (!part)
            return "ATTACHMENT IS UNAVAILABLE";
        auto* owner = Resolve(Pointer(part + 0x118));
        if (owner == gun && selected.installedByDefault && PracticeAttachmentEnabled(gun, part))
            return "STANDARD PART INSTALLED";
        if (owner && owner != gun)
            return "ATTACHMENT IS UNAVAILABLE";
        installing = owner != gun || selected.installedByDefault;
        if (installing && selected.companion) {
            companion = PinPracticeAttachment(selected.companion, 0xaa85e0, 0x1c011d41);
            auto* paired = Resolve(companion);
            if (!paired || Resolve(Pointer(paired + 0x118)))
                return "ATTACHMENT COMPONENT IS UNAVAILABLE";
        }
        if (installing && selected.slot == PracticeRange::AttachmentSlot::Sight) {
            for (const auto& entry : PracticeRange::Attachments) {
                if (entry.weapon != selected.weapon || entry.slot != PracticeRange::AttachmentSlot::Rail)
                    continue;
                rail = PinPracticeAttachment(entry.entity, entry.table, entry.config);
                auto* mount = Resolve(rail);
                auto* mountOwner = mount ? Resolve(Pointer(mount + 0x118)) : nullptr;
                if (!mount || (mountOwner && mountOwner != gun))
                    return "THE REQUIRED OPTIC RAIL IS UNAVAILABLE";
                if (mountOwner == gun)
                    api.assign(&rail, nullptr);
                break;
            }
        }

        const auto installed = *reinterpret_cast<const WORD*>(gun + 0xb82);
        auto** parts = reinterpret_cast<BYTE**>(Pointer(gun + 0xb78));
        if (installed > 32 || (installed && !parts))
            return "WEAPON ATTACHMENTS COULD NOT BE READ";
        for (unsigned i = 0; i < installed; ++i) {
            auto* existing = parts[i];
            if (!existing)
                continue;
            const bool qualified = PracticeAttachmentEnabled(gun, existing);
            if (!installing && selected.slot == PracticeRange::AttachmentSlot::Rail && qualified &&
                    IsPracticeAttachmentGroup(existing, selected.weapon, PracticeRange::AttachmentSlot::Sight))
                return "REMOVE THE SIGHT BEFORE REMOVING ITS RAIL";
            const bool opticRail = installing && selected.slot == PracticeRange::AttachmentSlot::Sight &&
                IsPracticeAttachmentGroup(existing, selected.weapon, PracticeRange::AttachmentSlot::Rail);
            const auto bit = PracticeAttachmentOptions(existing,
                opticRail ? PracticeAttachmentOptions(part, originalOptions) : originalOptions);
            if (!IsPracticeAttachmentGroup(existing, selected.weapon, selected.slot)) {
                retainedOptions |= bit;
                if (qualified)
                    api.assign(&retained[retainedCount++], existing);
                continue;
            }
            removedOptions |= bit;
            if (count == sizeof(previous) / sizeof(*previous))
                return "TOO MANY ACTIVE ATTACHMENTS";
            api.assign(&previous[count++], existing);
        }
        // Removing an upgrade restores the standard part in that group when
        // the original weapon uses a magazine, stock, or tank there.
        if (!installing) {
            for (const auto& fallback : PracticeRange::Attachments) {
                if (fallback.weapon != selected.weapon || fallback.slot != selected.slot || !fallback.installedByDefault)
                    continue;
                api.assign(&incoming, nullptr);
                incoming = PinPracticeAttachment(fallback.entity, fallback.table, fallback.config);
                part = Resolve(incoming);
                if (!part || Resolve(Pointer(part + 0x118)))
                    return "STANDARD PART IS UNAVAILABLE";
                break;
            }
        }
        const bool keepReplacement = installing ||
            (part && *reinterpret_cast<const WORD*>(part + 0x108) != selected.entity);
        auto options = (originalOptions & ~removedOptions) | retainedOptions;
        if (keepReplacement)
            options |= PracticeAttachmentOptions(part, originalOptions);
        if (auto* paired = Resolve(companion))
            options |= PracticeAttachmentOptions(paired, originalOptions);
        if (auto* mount = Resolve(rail))
            options |= PracticeAttachmentOptions(mount, options);
        changed = true;
        for (unsigned i = 0; i < count; ++i) {
            auto* existing = Resolve(previous[i]);
            if (!existing)
                return "ATTACHMENT IS UNAVAILABLE";
            Parent(existing, nullptr, 0);
            if (Resolve(Pointer(existing + 0x118)) == gun)
                return "ATTACHMENT COULD NOT BE REMOVED";
            StashPracticeItem(existing);
        }
        if (!SetPracticeAttachmentOptions(gun, options))
            return "WEAPON OPTIONS COULD NOT BE APPLIED";
        if (auto* mount = Resolve(rail)) {
            Parent(mount, gun, 0);
            if (!PracticeAttachmentEnabled(gun, mount))
                return "THE REQUIRED OPTIC RAIL COULD NOT BE FITTED";
        }
        if (keepReplacement) {
            Parent(part, gun, 0);
            if (!PracticeAttachmentEnabled(gun, part))
                return "ATTACHMENT COULD NOT BE FITTED";
        }
        if (auto* paired = Resolve(companion)) {
            Parent(paired, gun, 0);
            if (!PracticeAttachmentEnabled(gun, paired))
                return "ATTACHMENT COMPONENT COULD NOT BE FITTED";
        }
        for (unsigned i = 0; i < retainedCount; ++i) {
            auto* part = Resolve(retained[i]);
            if (!part || !PracticeAttachmentEnabled(gun, part))
                return "INCOMPATIBLE WITH THE FITTED ATTACHMENTS";
        }
        committed = true;
    } __finally {
        if (changed && !committed) {
            for (const auto ref : {companion, incoming, rail}) {
                if (auto* part = Resolve(ref)) {
                    if (Resolve(Pointer(part + 0x118)) == gun) {
                        Parent(part, nullptr, 0);
                        StashPracticeItem(part);
                    }
                }
            }
            SetPracticeAttachmentOptions(gun, originalOptions);
        }
        for (unsigned i = 0; i < retainedCount; ++i) {
            if (changed && !committed) {
                if (auto* part = Resolve(retained[i])) {
                    if (!Resolve(Pointer(part + 0x118)))
                        Parent(part, gun, 0);
                }
            }
            api.assign(&retained[i], nullptr);
        }
        for (unsigned i = 0; i < count; ++i) {
            if (changed && !committed) {
                if (auto* part = Resolve(previous[i])) {
                    if (!Resolve(Pointer(part + 0x118)))
                        Parent(part, gun, 0);
                }
            }
            api.assign(&previous[i], nullptr);
        }
        api.assign(&incoming, nullptr);
        api.assign(&companion, nullptr);
        api.assign(&rail, nullptr);
    }
    return installing ? "ATTACHMENT FITTED" : "ATTACHMENT REMOVED";
}
#endif
