// Included inside VRPose. Identifies the native trade/customize camera owner.
namespace VendorCameraOwnerAdapter {
typedef uintptr_t (__fastcall *OwnerEventFn)(void *);
static OwnerEventFn originalActivate = NULL;
static OwnerEventFn originalDeactivate = NULL;
static PVOID volatile activeOwner = NULL;
static const BYTE *moduleBase = NULL;

static void GuardMissingDisplayOnClose(BYTE *base)
{
	// The native close routine walks every displayed row. An empty item
	// reference or a missing render owner must still take the reference
	// release path, but has no preview to clear.
	static constexpr BYTE original[] = {
		0x74,0x1a,0x48,0x8b,0x08,0x48,0x85,0xc9,0x74,0x12,
		0x48,0x81,0xc1,0x60,0xff,0xff,0xff,0x48,0x8b,0x01,
		0xff,0x90,0xe8,0x06,0x00,0x00,0xeb,0x03,0x48,0x8b,0xc5
	};
	static constexpr BYTE guarded[] = {
		0x74,0x4e,0x48,0x8b,0x08,0x48,0x85,0xc9,0x74,0x46,
		0x48,0x81,0xc1,0x60,0xff,0xff,0xff,0x48,0x8b,0x01,
		0xff,0x90,0xe8,0x06,0x00,0x00,0x48,0x85,0xc0,0x74,0x31
	};
	static constexpr BYTE release[] = {0x48,0x8b,0x4c,0x24,0x40,0x48,0x85,0xc9,0x74,0x21};
	auto *site = base + 0x54DECE;
	if (memcmp(site, original, sizeof(original)) ||
		memcmp(base + 0x54DF1E, release, sizeof(release)))
		return;
	DWORD protection;
	if (!VirtualProtect(site, sizeof(guarded), PAGE_EXECUTE_READWRITE, &protection))
		return;
	memcpy(site, guarded, sizeof(guarded));
	FlushInstructionCache(GetCurrentProcess(), site, sizeof(guarded));
	DWORD previous;
	VirtualProtect(site, sizeof(guarded), protection, &previous);
}

static uintptr_t __fastcall Activate(void *owner)
{
	if (InterlockedCompareExchange(&sNativeVendorCameraOwnerInstalled, 0, 0) == 1)
		InterlockedExchangePointer(&activeOwner, owner);
	return originalActivate ? originalActivate(owner) : 0;
}

static uintptr_t __fastcall Deactivate(void *owner)
{
	const uintptr_t result = originalDeactivate ? originalDeactivate(owner) : 0;
	InterlockedCompareExchangePointer(&activeOwner, NULL, owner);
	return result;
}
}

static void *NativeVendorCameraOwnerPointer()
{
	return InterlockedCompareExchangePointer(
		&VendorCameraOwnerAdapter::activeOwner, NULL, NULL);
}

static bool NativeVendorCameraOwnerHasCameraContribution(void *owner)
{
	if (!owner)
		return false;
	__try {
		BYTE *ownerBytes = (BYTE *)owner;
		BYTE *base = (BYTE *)GetModuleHandleA(NULL);
		if (!base || *(void **)ownerBytes != base + 0xB7A760)
			return false;
		// Metro's trade/customize controller uses +0x1534 as the selected
		// slot in its +0x318 enabled-object list. +0x322 is that list's
		// native count. Its own camera-selection methods require this same
		// bounded slot before resolving the selected vendor object.
		const LONG selectedSlot = *(LONG *)(ownerBytes + 0x1534);
		const WORD enabledObjectCount = *(WORD *)(ownerBytes + 0x322);
		const bool standardSelection = selectedSlot >= 0
			&& (unsigned long)selectedSlot < (unsigned long)enabledObjectCount;
		// The opening equipped-weapon customizer has no standard vendor-object
		// list. Metro instead publishes its live per-weapon camera-track handle
		// at +0x1578 and marks that alternate contribution at +0x1571. Both
		// clear on returning to the weapon list and on leaving the vendor, even
		// though this one controller omits its generic deactivation callback.
		const bool equippedWeaponTrack = ownerBytes[0x1571] != 0
			&& *(void **)(ownerBytes + 0x1578) != NULL;
		return standardSelection || equippedWeaponTrack;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

static bool NativeVendorCameraOwnerActive()
{
	if (InterlockedCompareExchange(&sNativeVendorCameraOwnerInstalled, 0, 0) != 1)
		return false;
	return NativeVendorCameraOwnerHasCameraContribution(
		NativeVendorCameraOwnerPointer());
}

static bool NativeVendorMenuInputActive()
{
	if (InterlockedCompareExchange(&sNativeVendorCameraOwnerInstalled, 0, 0) != 1)
		return false;
	const auto *owner = static_cast<const BYTE *>(NativeVendorCameraOwnerPointer());
	if (!owner)
		return false;
	__try {
		const auto *base = VendorCameraOwnerAdapter::moduleBase;
		if (!base || *reinterpret_cast<const BYTE *const *>(owner) != base + 0xB7A760)
			return false;
		const auto *root = *reinterpret_cast<const BYTE *const *>(base + 0xD01E50);
		const auto *input = root ? *reinterpret_cast<const BYTE *const *>(root + 8) : nullptr;
		if (!input)
			return false;
		// The vendor opens one of two native modal interfaces with &owner[0x68].
		// The main seller list owns input before it selects a camera or a weapon.
		const bool alternate = owner[0x1570] != 0;
		const auto *modal = *reinterpret_cast<const BYTE *const *>(input + (alternate ? 0x1D8 : 0x1C8));
		if (!modal)
			return false;
		modal += alternate ? 0 : 8;
		const auto *methods = *reinterpret_cast<const BYTE *const *>(modal);
		return methods && *reinterpret_cast<const BYTE *const *>(methods + 0x48)
				== base + (alternate ? 0x56DD50 : 0x562740)
			&& modal[0xB4] != 0 && *reinterpret_cast<const BYTE *const *>(modal + 0xB8) == owner + 0x68;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

static void InstallNativeVendorCameraOwner()
{
	using namespace VendorCameraOwnerAdapter;
	if (InterlockedCompareExchange(&sNativeVendorCameraOwnerInstalled, 0, 0) != 0)
		return;
	BYTE *base = (BYTE *)GetModuleHandleA(NULL);
	if (!base)
		return;
	BYTE *activate = base + 0x42DDE0;
	BYTE *deactivate = base + 0x42DE3C;
	static const BYTE activatePrologue[] = {
		0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9
	};
	static const BYTE deactivatePrologue[] = {
		0x40,0x53,0x48,0x83,0xEC,0x20,0x80,0x79,0x60,0x01
	};
	// These adjacent vtable entries uniquely tie the two functions to the
	// trade/customize controller that owns trade_camera_track.
	if (memcmp(activate, activatePrologue, sizeof(activatePrologue)) != 0 ||
		memcmp(deactivate, deactivatePrologue, sizeof(deactivatePrologue)) != 0 ||
		*(void **)(base + 0xB7A8D8) != activate ||
		*(void **)(base + 0xB7A8E0) != deactivate) {
		// Metro decrypts/initializes this UI class later than the player-camera
		// code on some starts. Stay inert and retry from the frame update; never
		// hook an unverified address or permanently reject an unavailable class.
		return;
	}
	// Hook release first. A partial installation can then only clear an owner;
	// it cannot latch vendor ownership without a matching release path.
	SIZE_T deactivateId = 0, activateId = 0;
	DWORD error = cHookMgr.Hook(&deactivateId,
		(LPVOID *)&originalDeactivate, deactivate, Deactivate);
	if (!error && originalDeactivate)
		error = cHookMgr.Hook(&activateId,
			(LPVOID *)&originalActivate, activate, Activate);
	const bool installed = !error && originalActivate && originalDeactivate;
	if (installed) {
		moduleBase = base;
		GuardMissingDisplayOnClose(base);
	}
	InterlockedExchange(&sNativeVendorCameraOwnerInstalled, installed ? 1 : -1);
	LogInfo("VRPose vendor camera owner: %s at trade/customize +0x42DDE0/+0x42DE3C\n",
		installed ? "installed" : "install failed");
}
