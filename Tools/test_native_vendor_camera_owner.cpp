#include <windows.h>
#include <Xinput.h>
#include <stdio.h>
#include <stdlib.h>
static BYTE image[0xD02000];
static BYTE *testModule = image;
static HMODULE TestGetModuleHandleA(LPCSTR) { return (HMODULE)testModule; }
static unsigned checks;
static void Check(bool ok) { ++checks; if (!ok) { fprintf(stderr, "FAIL %u\n", checks); exit(1); } }
static void LogInfo(const char *, ...) {}
static volatile LONG sNativeVendorCameraOwnerInstalled = 0;
struct HookManager {
	unsigned calls = 0;
	DWORD Hook(SIZE_T *, LPVOID *original, LPVOID target, LPVOID hook) {
		++calls;
		if (target == image + 0x42DE3C) *original = (LPVOID)hookDeactivate;
		else if (target == image + 0x42DDE0) *original = (LPVOID)hookActivate;
		else return 1;
		(void)hook;
		return 0;
	}
	static uintptr_t __fastcall hookActivate(void *) { return 17; }
	static uintptr_t __fastcall hookDeactivate(void *) { return 23; }
} cHookMgr;
#define GetModuleHandleA TestGetModuleHandleA
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVendorCameraOwner.inl"
#undef GetModuleHandleA

static bool mainMenu, pauseExpected, paused, mockGameplayActive = true;
static bool IsNativeMainMenuCached() { return mainMenu; }
static bool IsPauseMenuExpected() { return pauseExpected; }
static bool NativeSimulationPaused() { return paused; }
static bool IsGameplayModeActive() { return mockGameplayActive; }
#include "../ThirdParty/3Dmigoto/DirectX11/NativeMenuInput.inl"

static void CheckVendorButtons()
{
	for (int state = 0; state < 16; ++state) {
		mainMenu = (state & 1) != 0;
		pauseExpected = (state & 2) != 0;
		paused = (state & 4) != 0;
		mockGameplayActive = (state & 8) == 0;
		const bool trading = !mainMenu && !pauseExpected && !paused;
		for (int hand = 0; hand < 2; ++hand) {
			const bool left = hand != 0;
			const auto target = NativeButtonTarget(left);
			Check(target != NativeInputTarget::Gameplay);
			for (int trigger = 0; trigger < 2; ++trigger) {
				const auto buttons = NativePrimaryMapping(target, left, trigger != 0);
				const WORD x = left ? buttons.dominant : buttons.support;
				const WORD a = left ? buttons.support : buttons.dominant;
				if (trading) {
					Check(x == XINPUT_GAMEPAD_X);
					Check(a == XINPUT_GAMEPAD_A);
				} else {
					Check(x == (left ? XINPUT_GAMEPAD_A : XINPUT_GAMEPAD_X));
					Check(a == (left && trigger ? XINPUT_GAMEPAD_X : XINPUT_GAMEPAD_A));
				}
			}
		}
	}
	mainMenu = pauseExpected = paused = false;
	mockGameplayActive = true;
}

struct FakeVendorOwner { BYTE bytes[0x1590]; };
static void SetSelection(FakeVendorOwner *owner, LONG selected, WORD count)
{
	*(void **)owner->bytes = image + 0xB7A760;
	*(LONG *)(owner->bytes + 0x1534) = selected;
	*(WORD *)(owner->bytes + 0x322) = count;
}

static void SetEquippedWeaponTrack(FakeVendorOwner *owner, bool active)
{
	owner->bytes[0x1571] = active ? 1 : 0;
	*(void **)(owner->bytes + 0x1578) = active ? owner : NULL;
}

int main()
{
	// An early attempt before Metro exposes the class must remain retryable.
	InstallNativeVendorCameraOwner();
	Check(sNativeVendorCameraOwnerInstalled == 0); Check(cHookMgr.calls == 0);
	memcpy(image + 0x42DDE0, "\x40\x53\x48\x83\xEC\x20\x48\x8B\xD9", 9);
	memcpy(image + 0x42DE3C, "\x40\x53\x48\x83\xEC\x20\x80\x79\x60\x01", 10);
	*(void **)(image + 0xB7A8D8) = image + 0x42DDE0;
	*(void **)(image + 0xB7A8E0) = image + 0x42DE3C;
	InstallNativeVendorCameraOwner();
	Check(sNativeVendorCameraOwnerInstalled == 1); Check(cHookMgr.calls == 2);
	FakeVendorOwner a = {}, b = {};
	SetSelection(&a, 0, 1);
	SetSelection(&b, 1, 2);
	Check(VendorCameraOwnerAdapter::Activate(&a) == 17); Check(NativeVendorCameraOwnerActive());
	Check(NativeVendorCameraOwnerPointer() == &a);
	BYTE root[0x10] = {}, input[0x1E0] = {}, normal[0xC8] = {}, alternate[0xC0] = {};
	BYTE normalMethods[0x50] = {}, alternateMethods[0x50] = {};
	*(void **)(image + 0xD01E50) = root;
	*(void **)(root + 8) = input;
	*(void **)(input + 0x1C8) = normal;
	*(void **)(normal + 8) = normalMethods;
	*(void **)(normalMethods + 0x48) = image + 0x562740;
	*(void **)(input + 0x1D8) = alternate;
	*(void **)alternate = alternateMethods;
	*(void **)(alternateMethods + 0x48) = image + 0x56DD50;
	SetSelection(&a, -1, 1); Check(!NativeVendorCameraOwnerActive());
	Check(!NativeVendorMenuInputActive());
	normal[8 + 0xB4] = 1;
	*(void **)(normal + 8 + 0xB8) = b.bytes + 0x68;
	Check(!NativeVendorMenuInputActive());
	Check(NativeButtonTarget() == NativeInputTarget::Gameplay);
	*(void **)(normal + 8 + 0xB8) = a.bytes + 0x68;
	Check(NativeVendorMenuInputActive());
	CheckVendorButtons();
	a.bytes[0x1570] = 1;
	Check(!NativeVendorMenuInputActive());
	alternate[0xB4] = 1;
	*(void **)(alternate + 0xB8) = a.bytes + 0x68;
	Check(NativeVendorMenuInputActive());
	CheckVendorButtons();
	alternate[0xB4] = 0;
	Check(!NativeVendorMenuInputActive());
	Check(NativeButtonTarget() == NativeInputTarget::Gameplay);
	Check(NativePrimaryMapping(NativeButtonTarget(), true, false).dominant == XINPUT_GAMEPAD_A);
	mockGameplayActive = false;
	Check(NativeButtonTarget() == NativeInputTarget::Menu);
	Check(NativePrimaryMapping(NativeButtonTarget(), true, false).dominant == XINPUT_GAMEPAD_A);
	mockGameplayActive = true;
	a.bytes[0x1570] = 0;
	SetSelection(&a, 1, 1); Check(!NativeVendorCameraOwnerActive());
	SetEquippedWeaponTrack(&a, true); Check(NativeVendorCameraOwnerActive());
	SetEquippedWeaponTrack(&a, false); Check(!NativeVendorCameraOwnerActive());
	SetSelection(&a, 0, 1); Check(NativeVendorCameraOwnerActive());
	*(void **)a.bytes = NULL; Check(!NativeVendorCameraOwnerActive());
	*(void **)a.bytes = image + 0xB7A760; Check(NativeVendorCameraOwnerActive());
	Check(VendorCameraOwnerAdapter::Deactivate(&b) == 23); Check(NativeVendorCameraOwnerActive());
	Check(NativeVendorCameraOwnerPointer() == &a);
	Check(VendorCameraOwnerAdapter::Activate(&b) == 17); Check(NativeVendorCameraOwnerActive());
	Check(NativeVendorCameraOwnerPointer() == &b);
	Check(VendorCameraOwnerAdapter::Deactivate(&a) == 23); Check(NativeVendorCameraOwnerActive());
	Check(NativeVendorCameraOwnerPointer() == &b);
	Check(VendorCameraOwnerAdapter::Deactivate(&b) == 23); Check(!NativeVendorCameraOwnerActive());
	Check(NativeVendorCameraOwnerPointer() == NULL);
	printf("PASS: %u native vendor-owner adapter checks\n", checks);
}
