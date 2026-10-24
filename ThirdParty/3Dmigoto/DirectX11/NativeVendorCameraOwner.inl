// Included inside VRPose. Identifies the native trade/customize camera owner.
namespace VendorCameraOwnerAdapter {
typedef uintptr_t (__fastcall *OwnerEventFn)(void *);
static OwnerEventFn originalActivate = NULL;
static OwnerEventFn originalDeactivate = NULL;
static PVOID volatile activeOwner = NULL;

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
		DWORD_PTR ownerVtable = 0xB7A760;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
		if (NativeGameBuild::ExperimentalNextGen()) ownerVtable = 0xBC4958;
#endif
		if (!base || *(void **)ownerBytes != base + ownerVtable)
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
	const BYTE *activateBytes = activatePrologue, *deactivateBytes = deactivatePrologue;
	unsigned activateSize = sizeof(activatePrologue), deactivateSize = sizeof(deactivatePrologue);
	DWORD_PTR activateEntry = 0xB7A8D8, deactivateEntry = 0xB7A8E0;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
	if (NativeGameBuild::ExperimentalNextGen()) {
		static const BYTE na[] = {0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9};
		static const BYTE nd[] = {0x40,0x53,0x48,0x83,0xEC,0x20,0x80,0x79,0x60,0x01};
		activate = base + 0x419584; deactivate = base + 0x4195F4;
		activateBytes = na; activateSize = sizeof(na); deactivateBytes = nd; deactivateSize = sizeof(nd);
		activateEntry = 0xBC4AD0; deactivateEntry = 0xBC4AD8;
	}
#endif
	// These adjacent vtable entries uniquely tie the two functions to the
	// trade/customize controller that owns trade_camera_track.
	if (memcmp(activate, activateBytes, activateSize) != 0 ||
		memcmp(deactivate, deactivateBytes, deactivateSize) != 0 ||
		*(void **)(base + activateEntry) != activate ||
		*(void **)(base + deactivateEntry) != deactivate) {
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
	InterlockedExchange(&sNativeVendorCameraOwnerInstalled, installed ? 1 : -1);
	LogInfo("VRPose vendor camera owner: %s at trade/customize +%llx/+%llx\n",
		installed ? "installed" : "install failed",
		(unsigned long long)(activate - base), (unsigned long long)(deactivate - base));
}
