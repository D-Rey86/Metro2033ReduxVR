// Included inside VRPose. Read ownership once per button publication.
enum class NativeInputTarget { Gameplay, Menu, Vendor };

static NativeInputTarget NativeButtonTarget(bool distinguishVendor = true)
{
	// Pause and the front end take priority over an underlying trade session.
	if (IsNativeMainMenuCached())
		return NativeInputTarget::Menu;
	const bool gameplay = IsGameplayModeActive();
	if ((!gameplay && !distinguishVendor) || IsPauseMenuExpected() || NativeSimulationPaused())
		return NativeInputTarget::Menu;
	// A vendor can take input before its camera starts, including the first list.
	if (NativeVendorMenuInputActive())
		return NativeInputTarget::Vendor;
	return gameplay ? NativeInputTarget::Gameplay : NativeInputTarget::Menu;
}

struct NativePrimaryButtons {
	WORD support;
	WORD dominant;
};

static NativePrimaryButtons NativePrimaryMapping(NativeInputTarget target, bool leftDominant, bool modifier)
{
	// Metro distinguishes A (buy) and X (sell). Keep their physical locations
	// even if the trigger changes state while a face button is held.
	if (target == NativeInputTarget::Vendor && leftDominant)
		return { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_X };
	if (target == NativeInputTarget::Menu && leftDominant && !modifier)
		return { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_A };
	return { XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_A };
}
