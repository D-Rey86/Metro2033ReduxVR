#include "stdafx.h"
#include "VRMenu.h"
#include "VRTips.h"
#include "HeadBob.h"
#include "VestHaptics.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <wchar.h>
#include <atomic>
#include <cmath>
#include "log.h"
#include "VRPose.h"
#include "VRDiagnostics.h"
#include "PracticeRangeWeapons.h"
#include "PracticeRangeParts.h"

namespace VRMenu {

static void ResetCategory(int tab);

namespace {
	Settings sSettings;
	bool sInitialized = false;
	bool sOpen = false;
    std::atomic<int> sTipsSelection{-1};
    std::atomic<bool> sTipsRequested{false};
	std::atomic<bool> sPracticePanelOpen{false};
	std::atomic<int> sPracticePanelSelection{0};
	std::atomic<bool> sPracticePanelParts{false};
	bool sPracticePanelStickLatched = false;
	bool sChordLatched = false;
	bool sNativeOptionsAvailable = false;
	ULONGLONG sChordHeldSince = 0;
	bool sLeftGripLatched = false;
	bool sRightGripLatched = false;
	int sCurrentTab = 0;
	int sSelectedRow = 0;
	bool sLeftYLatched = false;
	bool sRightXLatched = false;
	ULONGLONG sRightXRepeatAt = 0;
	int sRightXDirection = 0;
	bool sConfirmLatched = false;
	std::atomic<bool> sConfirmOwned{false};
	bool sCancelLatched = false;
    std::atomic<bool> sNativeOptionsRequested{false};
    std::atomic<bool> sNativeOptionsCancelOwned{false};
    std::atomic<bool> sOpenedFromOptions{false};
    SRWLOCK sNativeOptionTextLock=SRWLOCK_INIT;
    std::atomic<bool> sNativeOptionTextDirty{true};
    constexpr int captureRow = 16, smoothTurnRow = 17, stickJumpRow = 18, autoHolsterRow = 19;
    constexpr int originalLeftHandGunsRow = 20, cosmeticGripRow = 21, headBobRow = 22, nativeRowCapacity = headBobRow + 1;
    constexpr int scriptedSceneViewRow = 10;
    constexpr int minSmoothTurnPercent = 10, maxSmoothTurnPercent = 200;
    // Controls IDs 3 and 4 are retired. Keep all other native command IDs stable.
    constexpr int controlOrder[] = {0, smoothTurnRow, 1, 2, stickJumpRow, autoHolsterRow, 5, 6, 7,
        originalLeftHandGunsRow, cosmeticGripRow, headBobRow, 8,
        9, 10, 11, 12, 13, 14, 15};
    wchar_t sNativeOptionText[6][nativeRowCapacity][48]{};
    enum class RestartNotice { None, Required, Pending };
    RestartNotice sNativeRestartNotice[6][nativeRowCapacity]{};
    enum class Calibration { None, UI, Weapon, Match, Body, GrabAreas };
    std::atomic<Calibration> sCalibration{Calibration::None};
    std::atomic<bool> sCalibrationReady{false};
    std::atomic<unsigned> sCalibrationRevision{0};
    std::atomic<int> sCalibrationRow{0};
    std::atomic<const char*> sCalibrationMessage{nullptr};
    enum class WeaponFitSave { Ready, Saved, Failed };
    std::atomic<WeaponFitSave> sWeaponFitSave{WeaponFitSave::Ready};
    // Unsaved edits made in the weapon calibration page. Leaving the page
    // ("B DONE") saves them, so what the player saw is what loads next run.
    std::atomic<bool> sWeaponFitDirty{false},sLeftHandFitDirty{false};
    // Fits edited from the pause-menu list never pass through the calibration
    // page. Save them once the edits settle, so a restart loads what was set.
    std::atomic<ULONGLONG> sFitEditedAt{0};
    std::atomic<ULONGLONG> sCalibrationStarted{0};
	unsigned sCurrentResolutionWidth = 0;
	unsigned sCurrentResolutionHeight = 0;
	unsigned sRequestedOutputResolutionWidth = 0;
	unsigned sRequestedOutputResolutionHeight = 0;
	unsigned sResolutionBaseWidth = 0;
	unsigned sResolutionBaseHeight = 0;
	bool sSceneResolutionDetected = false;
	bool sSceneResolutionChangedAtRuntime = false;
	unsigned sLastScaledWidth = 0;
	unsigned sLastScaledHeight = 0;
	// Captured exactly once when the settings file is loaded. The renderer uses
	// this value for the lifetime of the process; sSettings.resolutionScale is
	// the saved next-launch value and may continue changing in the menu.
	float sAppliedResolutionScale = 1.0f;
	// Metro's broad visibility fixes patch executable code and cannot safely be
	// removed while render/worker threads may be executing it. Capture the saved
	// choice once at startup, just like resolution scale. Menu edits select the
	// mode for the next process and never create a mixed visibility state.
	bool sAppliedExpandedVisibility = true;
	bool sAppliedManualReload = false;
	bool sAppliedSeatedMode = false;
	bool sAppliedLeftHandedMode = false;
	bool sAppliedOriginalLeftHandGuns = false;
	std::atomic<int> sHeadBobPercent{100};
	std::atomic<bool> sWorldCollisionActive{true};
	std::atomic<bool> sImmersivePickupsActive{false};
	std::atomic<PickupMode> sWeaponAmmoMode{PickupMode::Immersive};
	std::atomic<PickupMode> sWorldItemsMode{PickupMode::Immersive};
	// Metro's actual internal scene canvas.  The 2560x1421 value is a
	// viewport used by some passes; the render targets and final downsample
	// source are 3620x2009 at the native 1.00x setting.
	static const unsigned kNativeSceneWidth = 3620;
	static const unsigned kNativeSceneHeight = 2009;

#if defined(METRO_MANUAL_RELOAD)
	static const int kTabCount = 6;
#else
	static const int kTabCount = 5;
#endif
	int RowCount()
	{
		if (sSettings.gamepadMode && sCurrentTab == 1)
			return 4;
#if defined(METRO_MANUAL_RELOAD)
		if (sCurrentTab == 5 && VRPose::PracticeRangeAtBooth())
			return 8;
#endif
		// Picture, Controls, UI, Calibration, Body. Display-only headings and the current
		// resolution readout are deliberately absent so selection and highlight
		// geometry always describe the same rows.
#if defined(METRO_IK_ARMS)
		static const int rows[] = { 11, 13, 8, 16, 9, 3 };
#else
		static const int rows[] = { 11, 13, 8, 16, 6, 3 };
#endif
		return rows[sCurrentTab];
	}

	bool IsHeldAdjustment()
	{
		// These rows accept horizontal right-stick adjustment with a short
		// repeat delay. Resolution presets are a five-position stepped control,
		// so include that button row alongside the continuous sliders; this lets
		// the player reach Low through Max without using the confirm button.
		// Leave radio buttons and checkboxes confirm-only for now.
		if (sCurrentTab == 0)
			return sSelectedRow >= 1 && sSelectedRow <= 5;
		if (sCurrentTab == 1)
			return sSelectedRow == (sSettings.gamepadMode ? 3 : 10);
#if defined(METRO_MANUAL_RELOAD)
		if (sCurrentTab == 5)
			return VRPose::PracticeRangeAtBooth() && (sSelectedRow == 3 || sSelectedRow == 4);
#endif
		if (sCurrentTab == 2)
			return (sSelectedRow >= 1 && sSelectedRow <= 3) || sSelectedRow == 6;
		if (sCurrentTab == 4)
			return sSelectedRow == 4
#if defined(METRO_IK_ARMS)
				|| sSelectedRow == 6
#endif
				;
		if (sCurrentTab == 3)
			return (sSelectedRow >= 0 && sSelectedRow <= 5)
				|| (sSelectedRow >= 7 && sSelectedRow <= 12);
		return false;
	}

	void Adjust(int tab, int row, float direction, bool confirm = false, bool nativeOptions = false)
	{
		Settings &s = sSettings;
		switch (tab) {
		case 0:
			if (row == 0) {
				ToggleRenderMode();
				return;
			}
			else if (row == 1) s.stereoSeparationMm = max(40.0f, min(90.0f, s.stereoSeparationMm + direction * 0.5f));
			else if (row == 2) s.resolutionScale = max(0.5f, min(2.0f, s.resolutionScale + direction * 0.05f));
			else if (row == 3) {
				s.resolutionPreset = max(0, min(4, s.resolutionPreset + (direction > 0 ? 1 : -1)));
				static const float presetScale[5] = { 0.50f, 0.75f, 1.00f, 1.50f, 2.00f };
				s.resolutionScale = presetScale[s.resolutionPreset];
			}
			else if (row == 4) s.worldScale = max(0.5f, min(2.0f, s.worldScale + direction * 0.05f));
			else if (row == 5) s.brightness = max(0.0f, min(1.0f, s.brightness + direction * 0.05f));
			else if (row == 6) s.brightnessCorrection = !s.brightnessCorrection;
			else if (row == 7) s.expandedVisibility = !s.expandedVisibility;
			else if (row == 8) s.customAA = VRSceneAA::NextMenuMode(s.customAA, direction > 0);
			else if (row == (nativeOptions ? scriptedSceneViewRow : 9))
				s.scriptedSceneView = NextSceneView(s.scriptedSceneView, confirm || direction >= 0);
			else ResetCategory(tab);
			break;
		case 1:
			if (s.gamepadMode && !nativeOptions) {
				if (row == 0) s.gamepadModeNextLaunch = !s.gamepadModeNextLaunch;
				else if (row == 1) VRPose::RecenterAiming();
				else if (row == 2) s.vestHaptics = !s.vestHaptics;
				else if (row == 3) s.vestStrength = max(0, min(100, s.vestStrength + (direction > 0 ? 5 : -5)));
				break;
			}
			// The overlay uses contiguous display indices, unlike native commands.
			if (!nativeOptions && row >= 3) row += 2;
			if (row == 0) s.turning = s.turning == TurningMode::Smooth ? TurningMode::Snap : TurningMode::Smooth;
			else if (row == 1) { const int a[4] = {15,30,45,90}; int i=0; while (i<3 && a[i]!=s.snapAngle) ++i; s.snapAngle = a[(i + (direction > 0 ? 1 : 3)) % 4]; }
			else if (row == 2) s.swapAnalogSticks = !s.swapAnalogSticks;
			else if (row == 5) s.seatedMode = !s.seatedMode;
			else if (row == 6) s.worldCollision = !s.worldCollision;
			else if (row == 7) s.leftHandedMode = !s.leftHandedMode;
			else if (row == 8) s.immersivePickups = !s.immersivePickups;
			else if (row == 9 || row == 10) {
				auto& setting = row == 9 ? s.weaponAmmoMode : s.worldItemsMode;
				setting = setting == PickupMode::Immersive ? PickupMode::Grip : PickupMode::Immersive;
			}
			else if (row == 11) s.vestHaptics = !s.vestHaptics;
			else if (row == 12) s.vestStrength = max(0, min(100, s.vestStrength + (direction > 0 ? 5 : -5)));
			else if (row == 13) ResetCategory(tab);
			else if (row == 14) s.gamepadModeNextLaunch = !s.gamepadModeNextLaunch;
			else if (row == 15 && nativeOptions) VRPose::RecenterAiming();
			else if (row == smoothTurnRow) s.smoothTurnPercent = max(minSmoothTurnPercent, min(maxSmoothTurnPercent,
				s.smoothTurnPercent + (direction > 0 ? 10 : -10)));
			else if (row == stickJumpRow) s.stickJumpCrouch = !s.stickJumpCrouch;
			else if (row == autoHolsterRow) s.autoHolster = !s.autoHolster;
			else if (row == originalLeftHandGunsRow) s.originalLeftHandGuns = !s.originalLeftHandGuns;
			else if (row == cosmeticGripRow) s.cosmeticSupportGrip = !s.cosmeticSupportGrip;
			else if (row == headBobRow) s.headBobPercent = HeadBob::Next(s.headBobPercent, direction > 0);

			break;
		case 2:
			if (row == 0) s.reticleEnabled = !s.reticleEnabled;
			else if (row == 1) s.hudPosition[0] += direction * 0.01f;
			else if (row == 2) s.hudPosition[1] += direction * 0.01f;
			else if (row == 3) s.hudSize = max(0.25f, min(2.0f, s.hudSize + direction * 0.05f));
			else if (row == 4) s.ammoCounterEnabled = !s.ammoCounterEnabled;
			else if (row == 5)
				s.reticleStyle = s.reticleStyle == ReticleStyle::Classic ? ReticleStyle::Cross : ReticleStyle::Classic;
			else if (row == 6) s.reflexBrightness = max(0, min(200, s.reflexBrightness + (direction > 0 ? 10 : -10)));
			else if (row == 7) ResetCategory(tab);
			// These are angular sight-zero offsets, not unrestricted HUD
			// translation. Keep calibration fine-grained and bounded for now.
			s.hudPosition[0] = max(-1.0f, min(1.0f, s.hudPosition[0]));
			s.hudPosition[1] = max(-1.0f, min(1.0f, s.hudPosition[1]));
			// The reticle is an infinite-distance ray and has no meaningful Z
			// coordinate. Keep the legacy saved component neutral and hidden.
			s.hudPosition[2] = 0.0f;
			break;
		case 3:
			if (row >= 0 && row <= 2) {
				VRPose::AdjustCurrentWeaponMenuPosition(row, direction * 0.002f, nativeOptions);
				sWeaponFitSave.store(WeaponFitSave::Ready, std::memory_order_relaxed);
				sWeaponFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (row >= 3 && row <= 5) {
				VRPose::AdjustCurrentWeaponMenuRotation(row - 3, direction * 0.2f, nativeOptions);
				sWeaponFitSave.store(WeaponFitSave::Ready, std::memory_order_relaxed);
				sWeaponFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (row == 6) {
				const bool saved = VRPose::SaveCurrentWeaponMenuAdjust(nativeOptions);
				if (saved) sWeaponFitDirty.store(false, std::memory_order_relaxed);
				if (nativeOptions)
					sWeaponFitSave.store(saved ? WeaponFitSave::Saved : WeaponFitSave::Failed, std::memory_order_relaxed);
			}
			else if (row >= 7 && row <= 9) {
				VRPose::AdjustCurrentLeftHandMenuPosition(row - 7, direction * 0.002f);
				sLeftHandFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (row >= 10 && row <= 12) {
				VRPose::AdjustCurrentLeftHandMenuRotation(row - 10, direction * 0.2f);
				sLeftHandFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (row == 13) {
				if (VRPose::SaveCurrentLeftHandMenuAdjust())
					sLeftHandFitDirty.store(false, std::memory_order_relaxed);
			}
			else if (row == 14) {
				float position[3] = {}, rotation[3] = {};
				VRPose::GetCurrentWeaponMenuAdjust(position, rotation, nativeOptions);
				for (int axis = 0; axis < 3; ++axis) {
					VRPose::AdjustCurrentWeaponMenuPosition(axis, -position[axis], nativeOptions);
					VRPose::AdjustCurrentWeaponMenuRotation(axis, -rotation[axis], nativeOptions);
				}
				sWeaponFitSave.store(WeaponFitSave::Ready, std::memory_order_relaxed);
				sWeaponFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
				sLeftHandFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
				VRPose::GetCurrentLeftHandMenuAdjust(position, rotation);
				for (int axis = 0; axis < 3; ++axis) {
					VRPose::AdjustCurrentLeftHandMenuPosition(axis, -position[axis]);
					VRPose::AdjustCurrentLeftHandMenuRotation(axis, -rotation[axis]);
				}
			}
			else if (row == 15) ResetDefaults();
			break;
		case 4:
			if (row == 0) {
				if (!s.gamepadMode) VRPose::ToggleEquipmentCalibration();
			}
			else if (row == 1) VRPose::ResetEquipmentLayout();
			else if (row == 2) {
				if (!s.gamepadMode) VRPose::ToggleEquipmentGrabCalibration();
			}
			else if (row == 3) VRPose::ResetEquipmentGrabSizes();
			else if (row == 4) s.equipmentTurnDegrees = max(25.f, min(80.f, s.equipmentTurnDegrees + direction * 5.f));
#if defined(METRO_IK_ARMS)
			else if (row == 5) s.ikArms = !s.ikArms;
			else if (row == 6) s.ikShoulderHeightCm = max(-15.f, min(15.f, s.ikShoulderHeightCm + direction));
			else if (row == 7) {
#if defined(METRO_SHARED_BODY_GRAB)
                VRPose::CycleEquipmentPlacementDestination(direction);
#endif
            }
            else if (row == 8) s.showGrabAreas = !s.showGrabAreas;
            else if (row == 9) ResetCategory(tab);
#else
			else if (row == 5) ResetCategory(tab);
#endif
			break;
#if defined(METRO_MANUAL_RELOAD)
        case 5:
            if(row==0)s.manualReload=!s.manualReload;
            else if(row==1)s.reloadHelp=!s.reloadHelp;
            else if(row==2)ResetCategory(tab);
            else if(row>=3){
                if (!VRPose::PracticeRangeAtBooth()) return;
                if (!confirm) {
                    if (row == 3)
                        VRPose::CyclePracticeRangeWeapon(direction > 0 ? 1 : -1);
                    else if (row == 4)
                        VRPose::CyclePracticeRangeAttachment(direction > 0 ? 1 : -1);
                    return;
                }
                bool accepted = false;
                if (row == 7)
                    accepted = VRPose::ExitPracticeRange();
                else if (row == 3)
                    accepted = VRPose::QueuePracticeRangeWeapon();
                else if (row == 4) {
                    VRPose::QueuePracticeRangeAttachment();
                    return;
                }
                else
                    accepted = VRPose::QueuePracticeRangeAmmo(row == 6);
                if (accepted)
                    SetOpen(false);
                return;
            }
            break;
#endif
		}
		// Calibration offsets preview live and persist only through their explicit
		// Apply buttons. Other categories retain immediate persistence.
		if (tab != 3) {
			Save();
		}
	}

	void SetDefaults(Settings &s)
	{
		memset(&s, 0, sizeof(s));
		s.renderMode = RenderMode::TrueStereo;
		s.aerPhase = AERPhase::AutoCapSync;
		s.stereoSeparationMm = 63.5f;
		s.worldScale = 1.0f;
		s.resolutionScale = 1.0f;
		s.resolutionPreset = 2; // Default compatibility setting (1.0x)
		s.brightness = 0.5f;
		s.brightnessCorrection = true;
		s.expandedVisibility = true;
		s.worldCollision = true;
		s.immersivePickups = true;
		s.weaponAmmoMode = PickupMode::Immersive;
		s.worldItemsMode = PickupMode::Immersive;
		s.vestHaptics = false;
		s.vestStrength = 100;
        s.manualReload = true;
        s.reloadHelp = false;
        s.reloadPouch[0]=-.16f;s.reloadPouch[1]=-.55f;s.reloadPouch[2]=.17f;
		s.turning = TurningMode::Smooth;
		s.snapAngle = 30;
	s.smoothTurnPercent = 50;
	s.headBobPercent = 100;
		s.stickJumpCrouch = false;
		s.autoHolster = false;
		s.originalLeftHandGuns = false;
		s.cosmeticSupportGrip = false;
		s.equipmentTurnDegrees = 55.f;
#if defined(METRO_IK_ARMS)
        s.ikArms = true;
#else
        s.ikArms = false;
#endif
        s.showGrabAreas = false;
		s.ikShoulderHeightCm = -3.f;
		s.reticleEnabled = true;
		s.reticleStyle = ReticleStyle::Classic;
		s.ammoCounterEnabled = true;
		s.hudSize = 1.0f;
		s.reflexBrightness = 100;
		s.perGunSightZero = true;
	}

	const char *Path()
	{
		return "vr_menu_settings.txt";
	}

	constexpr char rangeTutorialPath[] = "vr_range_tutorial_seen";

	void ReadFloat(FILE *f, const char *key, float *out)
	{
		char line[256];
		char name[128];
		const long pos = ftell(f);
		if (pos < 0) return;
		fseek(f, 0, SEEK_SET);
		while (fgets(line, sizeof(line), f)) {
			float v = 0.0f;
			if (sscanf_s(line, "%127[^=]=%f", name, (unsigned)sizeof(name), &v) == 2
				&& _stricmp(name, key) == 0) { *out = v; break; }
		}
		fseek(f, pos, SEEK_SET);
	}

	void ReadInt(FILE *f, const char *key, int *out)
	{
		float v = static_cast<float>(*out);
		ReadFloat(f, key, &v);
		*out = (int)v;
	}

	void ReadBool(FILE *f, const char *key, bool *out)
	{
		int v = *out ? 1 : 0;
		ReadInt(f, key, &v);
		*out = v != 0;
	}

	void ReadVec3(FILE *f, const char *key, float out[3])
	{
		char line[256];
		char name[128];
		const long pos = ftell(f);
		if (pos < 0) return;
		fseek(f, 0, SEEK_SET);
		while (fgets(line, sizeof(line), f)) {
			float x = 0.0f, y = 0.0f, z = 0.0f;
			if (sscanf_s(line, "%127[^=]=%f,%f,%f", name, (unsigned)sizeof(name), &x, &y, &z) == 4
				&& _stricmp(name, key) == 0) {
				out[0] = x; out[1] = y; out[2] = z;
				break;
			}
		}
		fseek(f, pos, SEEK_SET);
	}
}

void Save()
{
	sNativeOptionTextDirty.store(true, std::memory_order_release);
	if (!sInitialized) return;
	sHeadBobPercent.store(sSettings.headBobPercent, std::memory_order_relaxed);
	sWorldCollisionActive.store(sSettings.worldCollision, std::memory_order_relaxed);
	sImmersivePickupsActive.store(sSettings.immersivePickups, std::memory_order_relaxed);
	sWeaponAmmoMode.store(sSettings.weaponAmmoMode, std::memory_order_relaxed);
	sWorldItemsMode.store(sSettings.worldItemsMode, std::memory_order_relaxed);
	VestHaptics::Configure(sSettings.vestHaptics, unsigned(sSettings.vestStrength));
	if (VRPose::PracticeRangeSessionActive())
		return;
	FILE *f = NULL;
	if (fopen_s(&f, Path(), "w") != 0 || !f) return;
	const Settings &s = sSettings;
	fprintf(f, "render_mode=%d\naer_phase=%d\nstereo_separation_mm=%.4f\nworld_scale=%.4f\n",
		(int)s.renderMode, (int)s.aerPhase, s.stereoSeparationMm, s.worldScale);
	fprintf(f, "resolution_scale=%.4f\nresolution_preset=%d\nbrightness=%.4f\nbrightness_correction=%d\nexpanded_visibility=%d\n",
		s.resolutionScale, s.resolutionPreset, s.brightness,
		s.brightnessCorrection ? 1 : 0, s.expandedVisibility ? 1 : 0);
	fprintf(f, "gamepad_head_aim=%d\nleft_dominant_controls=%d\nswap_analog_sticks=%d\n",
		s.gamepadModeNextLaunch ? 1 : 0,
		s.leftHandedMode ? 1 : 0,
		s.swapAnalogSticks ? 1 : 0);
	fprintf(f, "seated_mode=%d\nworld_collision=%d\n",
		s.seatedMode ? 1 : 0, s.worldCollision ? 1 : 0);
	fprintf(f, "immersive_pickups=%d\n", s.immersivePickups ? 1 : 0);
	fprintf(f, "weapon_ammo_mode=%d\n", static_cast<int>(s.weaponAmmoMode));
	fprintf(f, "world_items_mode=%d\n", static_cast<int>(s.worldItemsMode));
	fprintf(f, "vest_haptics=%d\nvest_strength=%d\n", s.vestHaptics ? 1 : 0, s.vestStrength);
	fprintf(f, "manual_reload=%d\n", s.manualReload ? 1 : 0);
	fprintf(f, "reload_help=%d\n", s.reloadHelp ? 1 : 0);
	fprintf(f, "seen_vr_tutorials=%d\n", s.seenTutorials);
    fprintf(f,"reload_pouch_x=%.4f\nreload_pouch_y=%.4f\nreload_pouch_z=%.4f\n",s.reloadPouch[0],s.reloadPouch[1],s.reloadPouch[2]);
	fprintf(f, "turning=%d\nsnap_angle=%d\nreticle_enabled=%d\nammo_counter_enabled=%d\nhud_size=%.4f\n",
		(int)s.turning, s.snapAngle, s.reticleEnabled ? 1 : 0,
		s.ammoCounterEnabled ? 1 : 0, s.hudSize);
	fprintf(f, "smooth_turn_percent=%d\nstick_jump_crouch=%d\n", s.smoothTurnPercent, s.stickJumpCrouch ? 1 : 0);
	fprintf(f, "auto_holster=%d\n", s.autoHolster ? 1 : 0);
	fprintf(f, "reflex_brightness=%d\n", s.reflexBrightness);
	fprintf(f, "per_gun_sight_zero=%d\n", s.perGunSightZero ? 1 : 0);
	fprintf(f, "original_left_hand_guns=%d\n", s.originalLeftHandGuns ? 1 : 0);
	fprintf(f, "head_bob_percent=%d\n", s.headBobPercent);
	fprintf(f, "cosmetic_support_grip=%d\n", s.cosmeticSupportGrip ? 1 : 0);
	fprintf(f, "reticle_style=%d\n", static_cast<int>(s.reticleStyle));
	fprintf(f, "custom_aa=%d\n", static_cast<int>(s.customAA));
	fprintf(f, "scripted_scene_view=%d\n", static_cast<int>(s.scriptedSceneView));
	fprintf(f, "equipment_turn_degrees=%.4f\n", s.equipmentTurnDegrees);
	fprintf(f, "ik_arms=%d\n", s.ikArms ? 1 : 0);
	fprintf(f, "show_grab_areas=%d\n", s.showGrabAreas ? 1 : 0);
	fprintf(f, "ik_shoulder_height_cm=%.2f\n", s.ikShoulderHeightCm);
	fprintf(f, "weapon_position=%.5f,%.5f,%.5f\nweapon_rotation=%.5f,%.5f,%.5f\n",
		s.weaponPosition[0], s.weaponPosition[1], s.weaponPosition[2],
		s.weaponRotation[0], s.weaponRotation[1], s.weaponRotation[2]);
	fprintf(f, "hud_position=%.5f,%.5f,%.5f\n",
		s.hudPosition[0], s.hudPosition[1], s.hudPosition[2]);
	fclose(f);
}

void MarkTutorialSeen(unsigned bit)
{
	if (sSettings.seenTutorials & bit) return;
	sSettings.seenTutorials |= bit;
	if (bit == VRTutorials::Bit(VRTutorials::Tip::FiringRange)) {
		// Practice settings remain temporary. Persist only the tutorial acknowledgement.
		FILE* marker = nullptr;
		if (fopen_s(&marker, rangeTutorialPath, "wb") == 0 && marker) {
			fputc('1', marker);
			fclose(marker);
		}
		return;
	}
	Save();
}

bool ClampOversizedOutputResolution(unsigned *width, unsigned *height)
{
	if (!width || !height || *width == 0 || *height == 0)
		return false;
	static const unsigned kNativeOutputWidth = 2560;
	static const unsigned kNativeOutputHeight = 1440;
	if (*width <= kNativeOutputWidth && *height <= kNativeOutputHeight)
		return false;

	const unsigned requestedWidth = *width;
	const unsigned requestedHeight = *height;
	*width = kNativeOutputWidth;
	*height = kNativeOutputHeight;
	LogInfo("VR resolution: clamped oversized output %ux%u -> %ux%u "
		"(DSR/DLDSR guard)\n", requestedWidth, requestedHeight,
		*width, *height);
	return true;
}

bool ForceVRPresentationResolution(unsigned *width, unsigned *height)
{
	if (!width || !height)
		return false;
	static const unsigned kVRPresentationWidth = 2560;
	static const unsigned kVRPresentationHeight = 1440;
	if (*width == kVRPresentationWidth &&
		*height == kVRPresentationHeight)
		return false;

	const unsigned requestedWidth = *width;
	const unsigned requestedHeight = *height;
	*width = kVRPresentationWidth;
	*height = kVRPresentationHeight;
	LogInfo("VR resolution: presentation backbuffer %ux%u -> %ux%u "
		"(physical display target unchanged)\n", requestedWidth,
		requestedHeight, *width, *height);
	return true;
}

void SetRequestedOutputResolution(unsigned width, unsigned height)
{
	if (width < 640 || height < 360)
		return;
	sRequestedOutputResolutionWidth = width;
	sRequestedOutputResolutionHeight = height;
}

unsigned RequestedOutputResolutionWidth()
{
	return sRequestedOutputResolutionWidth;
}

unsigned RequestedOutputResolutionHeight()
{
	return sRequestedOutputResolutionHeight;
}

void Initialize()
{
	if (sInitialized) return;
	SetDefaults(sSettings);
	FILE *f = NULL;
	if (fopen_s(&f, Path(), "r") == 0 && f) {
		ReadInt(f, "render_mode", (int *)&sSettings.renderMode);
		ReadInt(f, "aer_phase", (int *)&sSettings.aerPhase);
		ReadFloat(f, "stereo_separation_mm", &sSettings.stereoSeparationMm);
		ReadFloat(f, "world_scale", &sSettings.worldScale);
		ReadFloat(f, "resolution_scale", &sSettings.resolutionScale);
		ReadInt(f, "resolution_preset", &sSettings.resolutionPreset);
		int customAA = 0;
		ReadInt(f, "custom_aa", &customAA);
		sSettings.customAA = VRSceneAA::MenuMode(VRSceneAA::FromValue(customAA));
		int scriptedSceneView = 0;
		ReadInt(f, "scripted_scene_view", &scriptedSceneView);
		sSettings.scriptedSceneView = SavedSceneView(scriptedSceneView);
		ReadFloat(f, "brightness", &sSettings.brightness);
		ReadBool(f, "brightness_correction", &sSettings.brightnessCorrection);
		ReadBool(f, "expanded_visibility", &sSettings.expandedVisibility);
		ReadBool(f, "gamepad_head_aim", &sSettings.gamepadModeNextLaunch);
		ReadBool(f, "manual_reload", &sSettings.manualReload);
		ReadBool(f, "reload_help", &sSettings.reloadHelp);
		ReadInt(f, "seen_vr_tutorials", &sSettings.seenTutorials);
        ReadFloat(f,"reload_pouch_x",sSettings.reloadPouch);ReadFloat(f,"reload_pouch_y",sSettings.reloadPouch+1);ReadFloat(f,"reload_pouch_z",sSettings.reloadPouch+2);
        const float pouchDefaults[]={-.16f,-.55f,.17f};for(unsigned i=0;i<3;++i)
            if(!std::isfinite(sSettings.reloadPouch[i])||fabsf(sSettings.reloadPouch[i])>1.f)sSettings.reloadPouch[i]=pouchDefaults[i];
		ReadBool(f, "left_dominant_controls", &sSettings.leftHandedMode);
		ReadBool(f, "swap_analog_sticks", &sSettings.swapAnalogSticks);
		ReadBool(f, "seated_mode", &sSettings.seatedMode);
		ReadBool(f, "world_collision", &sSettings.worldCollision);
		ReadBool(f, "immersive_pickups", &sSettings.immersivePickups);
		const auto readPickupMode = [&](const char* key, PickupMode& setting) {
			int value = static_cast<int>(setting);
			ReadInt(f, key, &value);
			setting = ReadPickupModeValue(value, setting);
		};
		readPickupMode("weapon_ammo_mode", sSettings.weaponAmmoMode);
		readPickupMode("world_items_mode", sSettings.worldItemsMode);
		ReadBool(f, "vest_haptics", &sSettings.vestHaptics);
		ReadInt(f, "vest_strength", &sSettings.vestStrength);
		sSettings.vestStrength = max(0, min(100, sSettings.vestStrength));
		ReadInt(f, "turning", (int *)&sSettings.turning);
		ReadInt(f, "snap_angle", &sSettings.snapAngle);
		ReadInt(f, "smooth_turn_percent", &sSettings.smoothTurnPercent);
		ReadBool(f, "stick_jump_crouch", &sSettings.stickJumpCrouch);
		ReadBool(f, "auto_holster", &sSettings.autoHolster);
		ReadBool(f, "original_left_hand_guns", &sSettings.originalLeftHandGuns);
		ReadInt(f, "head_bob_percent", &sSettings.headBobPercent);
		ReadBool(f, "cosmetic_support_grip", &sSettings.cosmeticSupportGrip);
		ReadFloat(f, "equipment_turn_degrees", &sSettings.equipmentTurnDegrees);
		ReadBool(f, "ik_arms", &sSettings.ikArms);
		ReadBool(f, "show_grab_areas", &sSettings.showGrabAreas);
		ReadFloat(f, "ik_shoulder_height_cm", &sSettings.ikShoulderHeightCm);
		ReadBool(f, "reticle_enabled", &sSettings.reticleEnabled);
		float reticleStyle = 0.0f;
		ReadFloat(f, "reticle_style", &reticleStyle);
		if (reticleStyle == static_cast<float>(ReticleStyle::Cross))
			sSettings.reticleStyle = ReticleStyle::Cross;
		ReadBool(f, "ammo_counter_enabled", &sSettings.ammoCounterEnabled);
		ReadFloat(f, "hud_size", &sSettings.hudSize);
		ReadInt(f, "reflex_brightness", &sSettings.reflexBrightness);
		sSettings.reflexBrightness = max(0, min(200, sSettings.reflexBrightness));
		// Per-gun sight zero is always on (2026-12-11); an old saved
		// per_gun_sight_zero=0 no longer turns it off.
		ReadVec3(f, "weapon_position", sSettings.weaponPosition);
		ReadVec3(f, "weapon_rotation", sSettings.weaponRotation);
		ReadVec3(f, "hud_position", sSettings.hudPosition);
		fclose(f);
	}
	if (VRPose::PracticeRangeSessionActive()) {
		FILE* marker = nullptr;
		if (fopen_s(&marker, rangeTutorialPath, "rb") == 0 && marker) {
			if (fgetc(marker) == '1')
				sSettings.seenTutorials |= VRTutorials::Bit(VRTutorials::Tip::FiringRange);
			fclose(marker);
		}
		sSettings.manualReload = true;
		sSettings.reloadHelp = true;
		sSettings.gamepadModeNextLaunch = false;
	}
	sInitialized = true;
	if (!std::isfinite(sSettings.ikShoulderHeightCm)) sSettings.ikShoulderHeightCm = -3.f;
	sSettings.ikShoulderHeightCm = max(-15.f, min(15.f, sSettings.ikShoulderHeightCm));
	if (sSettings.renderMode != RenderMode::AlternateEye)
		sSettings.renderMode = RenderMode::TrueStereo;
	// The input owner and native viewmodel route are fixed for the process.
	// Only the explicit head-aim key can activate this profile.
	sSettings.gamepadMode = sSettings.gamepadModeNextLaunch;
	sSettings.resolutionScale = max(0.5f, min(2.0f, sSettings.resolutionScale));
	sSettings.resolutionPreset = max(0, min(4, sSettings.resolutionPreset));
	sSettings.headBobPercent = HeadBob::Validated(sSettings.headBobPercent);
	sSettings.smoothTurnPercent = max(minSmoothTurnPercent, min(maxSmoothTurnPercent, sSettings.smoothTurnPercent));
	sSettings.equipmentTurnDegrees = std::isfinite(sSettings.equipmentTurnDegrees)
		? max(25.f, min(80.f, sSettings.equipmentTurnDegrees)) : 55.f;
	sAppliedResolutionScale = sSettings.resolutionScale;
	LogInfo("VR resolution: startup scale latched=%.4f preset=%d\n",
		sAppliedResolutionScale, sSettings.resolutionPreset);
	sAppliedExpandedVisibility = sSettings.expandedVisibility;
	sAppliedManualReload = sSettings.manualReload;
	sAppliedSeatedMode = sSettings.seatedMode;
	sAppliedLeftHandedMode = sSettings.leftHandedMode;
	sAppliedOriginalLeftHandGuns = sSettings.originalLeftHandGuns;
	sHeadBobPercent.store(sSettings.headBobPercent, std::memory_order_relaxed);
	sWorldCollisionActive.store(sSettings.worldCollision, std::memory_order_relaxed);
	sImmersivePickupsActive.store(sSettings.immersivePickups, std::memory_order_relaxed);
	sWeaponAmmoMode.store(sSettings.weaponAmmoMode, std::memory_order_relaxed);
	sWorldItemsMode.store(sSettings.worldItemsMode, std::memory_order_relaxed);
	VestHaptics::Configure(sSettings.vestHaptics, unsigned(sSettings.vestStrength));
	LogInfo("VR visibility: startup expanded mode latched=%d\n",
		sAppliedExpandedVisibility ? 1 : 0);
	// Use Metro's native scene canvas for the target-resolution readout. The
	// submitted eye image is 2560x1440, but the game scene is 3620x2009.
	sResolutionBaseWidth = kNativeSceneWidth;
	sResolutionBaseHeight = kNativeSceneHeight;
}

const Settings &GetSettings() { Initialize(); return sSettings; }

void ToggleRenderMode()
{
	if (!VRPose::CanRenderAlternateEye())
		return;
	Initialize();
	sSettings.renderMode = sSettings.renderMode == RenderMode::TrueStereo
		? RenderMode::AlternateEye : RenderMode::TrueStereo;
	Save();
}
bool SeatedModeActive() { Initialize(); return sAppliedSeatedMode; }
bool LeftHandedActive() { Initialize(); return !sSettings.gamepadMode && sAppliedLeftHandedMode; }
bool LeftHandedChangePending() { return GetSettings().leftHandedMode != sAppliedLeftHandedMode; }
bool OriginalLeftHandGunsActive() { return LeftHandedActive() && sAppliedOriginalLeftHandGuns; }
bool SeatedModeChangePending() { return GetSettings().seatedMode != SeatedModeActive(); }
bool GamepadModeChangePending() { return GetSettings().gamepadModeNextLaunch != sSettings.gamepadMode; }
int TabCount() { return GetSettings().gamepadMode ? 3 : kTabCount; }
int HeadBobPercent() { return sHeadBobPercent.load(std::memory_order_relaxed); }
bool WorldCollisionActive() { Initialize(); return sWorldCollisionActive.load(std::memory_order_relaxed); }
bool ImmersivePickupsActive() { Initialize(); return sImmersivePickupsActive.load(std::memory_order_relaxed); }
Settings &MutableSettings() { Initialize(); return sSettings; }
float ResolutionScale() { Initialize(); return sAppliedResolutionScale; }
bool ExpandedVisibilityActive()
{
	Initialize();
	return sAppliedExpandedVisibility;
}

PickupMode ActiveWeaponAmmoMode()
{
	return sWeaponAmmoMode.load(std::memory_order_relaxed);
}

PickupMode ActiveWorldItemsMode()
{
	return sWorldItemsMode.load(std::memory_order_relaxed);
}
bool ManualReloadActive()
{
	Initialize();
#if defined(METRO_MANUAL_RELOAD)
	return !sSettings.gamepadMode && (sAppliedManualReload || VRPose::PracticeRangeSessionActive());
#else
	return false;
#endif
}
bool ManualReloadChangePending()
{
	Initialize();return sSettings.manualReload != sAppliedManualReload;
}
bool ExpandedVisibilityChangePending()
{
	Initialize();
	return sSettings.expandedVisibility != sAppliedExpandedVisibility;
}
float EffectiveSceneResolutionScale()
{
	Initialize();
	// Metro rebuilds its complete render-target graph when SSAA changes.  Do not
	// keep applying the old high-resolution graph assumptions during that live
	// transition: use a readable native fallback until the next process start,
	// where the newly selected SSAA canvas is detected cleanly from frame zero.
	return sSceneResolutionDetected && !sSceneResolutionChangedAtRuntime
		? sAppliedResolutionScale : 1.0f;
}
float CompositorResolutionScale()
{
	Initialize();
	// Keep the menu rasterized into at least the native per-eye submission.
	// At LOW/MED the scene may still be rendered at its selected scale, but the
	// overlay is no longer downsampled with it and remains readable in-headset.
	if (sOpen)
		return 1.0f;
	// Below 1x, retain the proven post-render downsample path. Above 1x,
	// submit the native-sized eye image and let Metro's r_supersample render
	// the extra scene pixels before its own resolve instead of upscaling an
	// already-rendered compositor texture.
	return min(1.0f, sAppliedResolutionScale);
}
bool ResolutionChangePending()
{
	Initialize();
	return fabsf(sSettings.resolutionScale - sAppliedResolutionScale) > 0.0001f;
}

void SetCurrentResolution(unsigned width, unsigned height)
{
	if (width < 640 || height < 360)
		return;
	sCurrentResolutionWidth = width;
	sCurrentResolutionHeight = height;
}

unsigned CurrentResolutionWidth() { return sCurrentResolutionWidth; }
unsigned CurrentResolutionHeight() { return sCurrentResolutionHeight; }

void SetDetectedSceneResolution(unsigned width, unsigned height)
{
	Initialize();
	if (width < 640 || height < 360)
		return;
	const bool changed = sSceneResolutionDetected &&
		(sResolutionBaseWidth != width || sResolutionBaseHeight != height);
	if (!sSceneResolutionDetected || sResolutionBaseWidth != width ||
		sResolutionBaseHeight != height) {
		LogInfo("VR resolution: detected Metro SSAA scene canvas %ux%u\n",
			width, height);
	}
	if (changed && !sSceneResolutionChangedAtRuntime) {
		sSceneResolutionChangedAtRuntime = true;
		LogInfo("VR resolution: Metro SSAA changed at runtime; using native "
			"fallback until restart\n");
	}
	sResolutionBaseWidth = width;
	sResolutionBaseHeight = height;
	sLastScaledWidth = sLastScaledHeight = 0;
	sSceneResolutionDetected = true;
}

bool HasDetectedSceneResolution()
{
	Initialize();
	return sSceneResolutionDetected;
}

unsigned DetectedSceneResolutionWidth()
{
	Initialize();
	return sSceneResolutionDetected ? sResolutionBaseWidth : 0;
}

unsigned DetectedSceneResolutionHeight()
{
	Initialize();
	return sSceneResolutionDetected ? sResolutionBaseHeight : 0;
}

float SceneCanvasScaleToReference()
{
	Initialize();
	if (!sSceneResolutionDetected || !sResolutionBaseWidth)
		return 1.0f;
	return (float)kNativeSceneWidth / (float)sResolutionBaseWidth;
}

float ReferenceSceneAspect()
{
	return static_cast<float>(kNativeSceneWidth) / static_cast<float>(kNativeSceneHeight);
}

bool IsBaseSceneResolution(unsigned width, unsigned height)
{
	Initialize();
	return sSceneResolutionDetected && width == sResolutionBaseWidth &&
		height == sResolutionBaseHeight;
}

bool IsSceneResolution(unsigned width, unsigned height)
{
	Initialize();
	if (!sSceneResolutionDetected)
		return false;
	if (width == sResolutionBaseWidth && height == sResolutionBaseHeight)
		return true;
	const float scale = EffectiveSceneResolutionScale();
	const unsigned scaledWidth = max(1u, (unsigned)floorf(
		sResolutionBaseWidth * scale + 0.5f));
	const unsigned scaledHeight = max(1u, (unsigned)floorf(
		sResolutionBaseHeight * scale + 0.5f));
	return width == scaledWidth && height == scaledHeight;
}

bool ScaleRenderResolution(unsigned baseWidth, unsigned baseHeight,
	unsigned *scaledWidth, unsigned *scaledHeight)
{
	Initialize();
	if (!scaledWidth || !scaledHeight || baseWidth < 640 || baseHeight < 360)
		return false;
	// ResizeBuffers may feed the dimensions returned by the previous creation
	// back to us. Preserve the original game request so scaling never compounds
	// across alt-tab, video playback, or a device recreation.
	if (sResolutionBaseWidth == 0 || sResolutionBaseHeight == 0
		|| (baseWidth != sResolutionBaseWidth && baseWidth != sLastScaledWidth)
		|| (baseHeight != sResolutionBaseHeight && baseHeight != sLastScaledHeight)) {
		sResolutionBaseWidth = baseWidth;
		sResolutionBaseHeight = baseHeight;
	}
	const float scale = CompositorResolutionScale();
	// Keep the exact scaled dimensions. Metro's native scene canvas has an odd
	// height (2009/1421), and changing it by one pixel breaks its resolve chain.
	unsigned width = max(640u, (unsigned)floorf(sResolutionBaseWidth * scale + 0.5f));
	unsigned height = max(360u, (unsigned)floorf(sResolutionBaseHeight * scale + 0.5f));
	*scaledWidth = width;
	*scaledHeight = height;
	sLastScaledWidth = width;
	sLastScaledHeight = height;
	return width != baseWidth || height != baseHeight;
}

bool CalculateResolutionForScale(float scale, unsigned *width, unsigned *height)
{
	if (!width || !height || sResolutionBaseWidth < 640 || sResolutionBaseHeight < 360)
		return false;
	scale = max(0.5f, min(2.0f, scale));
	unsigned w = max(640u, (unsigned)floorf(sResolutionBaseWidth * scale + 0.5f));
	unsigned h = max(360u, (unsigned)floorf(sResolutionBaseHeight * scale + 0.5f));
	*width = w;
	*height = h;
	return true;
}

void ResetDefaults()
{
	const bool appliedGamepadMode = sSettings.gamepadMode;
	const int seenTutorials = sSettings.seenTutorials;
	SetDefaults(sSettings);
	sSettings.gamepadMode = appliedGamepadMode;
	sSettings.seenTutorials = seenTutorials;
	Save();
}

static void ResetCategory(int tab)
{
	Initialize();
	Settings defaults;
	SetDefaults(defaults);
	switch (tab) {
	case 0:
		sSettings.renderMode = defaults.renderMode;
		sSettings.stereoSeparationMm = defaults.stereoSeparationMm;
		sSettings.resolutionScale = defaults.resolutionScale;
		sSettings.resolutionPreset = defaults.resolutionPreset;
		sSettings.worldScale = defaults.worldScale;
		sSettings.brightness = defaults.brightness;
		sSettings.brightnessCorrection = defaults.brightnessCorrection;
		sSettings.expandedVisibility = defaults.expandedVisibility;
		sSettings.customAA = defaults.customAA;
		sSettings.scriptedSceneView = defaults.scriptedSceneView;
		break;
	case 1:
		sSettings.gamepadModeNextLaunch = defaults.gamepadModeNextLaunch;
		sSettings.leftHandedMode = defaults.leftHandedMode;
		sSettings.swapAnalogSticks = defaults.swapAnalogSticks;
		sSettings.seatedMode = defaults.seatedMode;
		sSettings.worldCollision = defaults.worldCollision;
		sSettings.immersivePickups = defaults.immersivePickups;
			sSettings.weaponAmmoMode = defaults.weaponAmmoMode;
		sSettings.worldItemsMode = defaults.worldItemsMode;
		sSettings.vestHaptics = defaults.vestHaptics;
		sSettings.vestStrength = defaults.vestStrength;
		sSettings.turning = defaults.turning;
		sSettings.snapAngle = defaults.snapAngle;
		sSettings.smoothTurnPercent = defaults.smoothTurnPercent;
		sSettings.stickJumpCrouch = defaults.stickJumpCrouch;
		sSettings.autoHolster = defaults.autoHolster;
		sSettings.originalLeftHandGuns = defaults.originalLeftHandGuns;
		sSettings.cosmeticSupportGrip = defaults.cosmeticSupportGrip;
		sSettings.headBobPercent = defaults.headBobPercent;
		break;
	case 2:
		sSettings.reticleEnabled = defaults.reticleEnabled;
		sSettings.reticleStyle = defaults.reticleStyle;
		sSettings.ammoCounterEnabled = defaults.ammoCounterEnabled;
		memcpy(sSettings.hudPosition, defaults.hudPosition,
			sizeof(sSettings.hudPosition));
		sSettings.hudSize = defaults.hudSize;
		sSettings.reflexBrightness = defaults.reflexBrightness;
		sSettings.perGunSightZero = defaults.perGunSightZero;
		break;
	case 3:
		memcpy(sSettings.weaponPosition, defaults.weaponPosition,
			sizeof(sSettings.weaponPosition));
		memcpy(sSettings.weaponRotation, defaults.weaponRotation,
			sizeof(sSettings.weaponRotation));
		break;
	case 4:
		sSettings.equipmentTurnDegrees = defaults.equipmentTurnDegrees;
		sSettings.ikArms = defaults.ikArms;
		sSettings.showGrabAreas = defaults.showGrabAreas;
		sSettings.ikShoulderHeightCm = defaults.ikShoulderHeightCm;
		break;
#if defined(METRO_MANUAL_RELOAD)
    case 5:
        sSettings.manualReload=defaults.manualReload;
        sSettings.reloadHelp=defaults.reloadHelp;
        memcpy(sSettings.reloadPouch,defaults.reloadPouch,sizeof(sSettings.reloadPouch));
        break;
#endif
	}
	Save();
}

void ResetCurrentCategory() { ResetCategory(sCurrentTab); }

void UpdateToggleInput(bool leftStickClick, bool rightStickClick,
	bool leftGrip, bool rightGrip)
{
	Initialize();
	const bool chord = !sNativeOptionsAvailable && leftStickClick && rightStickClick;
	if (VRPose::PracticeLoadingViewActive()) {
		sChordHeldSince = 0;
		sChordLatched = chord;
		return;
	}
	if (chord) {
		const ULONGLONG now = GetTickCount64();
		if (!sChordHeldSince) {
			sChordHeldSince = now;
		}
		if (!sChordLatched && now - sChordHeldSince >= 1000) {
			sOpen = !sOpen;
			sOpenedFromOptions = false;
			sChordLatched = true;
			LogInfo("VRPose menu: %s (L3+R3 held 1 second)\n",
				sOpen ? "OPEN" : "CLOSED");
		}
	} else {
		sChordHeldSince = 0;
		sChordLatched = false;
	}
	if (sOpen) {
		if (leftGrip && !sLeftGripLatched) {
			sCurrentTab = (sCurrentTab + TabCount() - 1) % TabCount();
			sSelectedRow = 0;
			sRightXLatched = false;
		}
		if (rightGrip && !sRightGripLatched) {
			sCurrentTab = (sCurrentTab + 1) % TabCount();
			sSelectedRow = 0;
			sRightXLatched = false;
		}
	}
	sLeftGripLatched = leftGrip;
	sRightGripLatched = rightGrip;
}

void UpdateTabNavigation(bool previous, bool next)
{
	Initialize();
	if (!sOpen) return;
	static bool previousLatched = false;
	static bool nextLatched = false;
	if (previous && !previousLatched) {
		sCurrentTab = (sCurrentTab + TabCount() - 1) % TabCount();
		sSelectedRow = 0;
		sRightXLatched = false;
	}
	if (next && !nextLatched) {
		sCurrentTab = (sCurrentTab + 1) % TabCount();
		sSelectedRow = 0;
		sRightXLatched = false;
	}
	previousLatched = previous;
	nextLatched = next;
}

namespace {
constexpr int kPracticeFooter = 16;
constexpr int kPracticeCellCount = 20;
struct PracticeChoices {
    int part[12]{};
    int count = 0;
};

struct PracticeChoiceTable {
    PracticeChoices weapon[PracticeRange::WeaponCount]{};
    constexpr PracticeChoiceTable() {
        for (int slot = 0; slot <= static_cast<int>(PracticeRange::AttachmentSlot::Handle); ++slot) {
            for (int i = 0; i < PracticeRange::AttachmentCount; ++i) {
                const auto& part = PracticeRange::Attachments[i];
                if (static_cast<int>(part.slot) == slot) {
                    auto& list = weapon[part.weapon];
                    list.part[list.count++] = i;
                }
            }
        }
    }
};
constexpr PracticeChoiceTable kPracticeChoices{};

int PracticePanelPart(int cell) {
    const auto& choices = kPracticeChoices.weapon[VRPose::PracticeRangeEquippedWeapon()];
    return cell >= 0 && cell < choices.count ? choices.part[cell] : -1;
}

bool PracticePanelSelectable(int cell) {
    return cell >= kPracticeFooter || (sPracticePanelParts ?
        PracticePanelPart(cell) >= 0 : cell < PracticeRange::WeaponCount);
}

void MovePracticePanel(int dx, int dy) {
    const int cell = sPracticePanelSelection.load(std::memory_order_relaxed);
    int row = cell / 4, col = cell % 4;
    for (int i = 0; i < 5; ++i) {
        row = (row + dy + kPracticeCellCount / 4) % (kPracticeCellCount / 4);
        col = (col + dx + 4) % 4;
        const int next = row * 4 + col;
        if (PracticePanelSelectable(next)) {
            sPracticePanelSelection.store(next, std::memory_order_relaxed);
            return;
        }
    }
}
}

bool PracticePanelOpen() { return sPracticePanelOpen.load(std::memory_order_acquire); }
bool CalibrationPreviewReady() { return sCalibrationReady.load(std::memory_order_relaxed); }
bool UICalibrationPreviewActive() {
    return sCalibration.load(std::memory_order_acquire)==Calibration::UI&&CalibrationPreviewReady();
}
bool CalibrationTransitionActive() {
    return sCalibration.load(std::memory_order_acquire)!=Calibration::None&&!CalibrationPreviewReady();
}
unsigned CalibrationPreviewRevision() { return sCalibrationRevision.load(std::memory_order_acquire); }
int TipsSelection() { return sTipsSelection.load(std::memory_order_relaxed); }
bool IsOpen() {
    return sOpen||TipsSelection()>=0||PracticePanelOpen()||sCalibration.load(std::memory_order_acquire)!=Calibration::None;
}
void OpenPracticePanel() {
    if (IsOpen() || !VRPose::PracticeRangeAtBooth()) return;
    sPracticePanelParts = false;
    sPracticePanelSelection.store(VRPose::PracticeRangeEquippedWeapon(), std::memory_order_relaxed);
    sPracticePanelStickLatched = true;
    sPracticePanelOpen.store(true, std::memory_order_release);
}
int PracticePanelSelection() { return sPracticePanelSelection.load(std::memory_order_relaxed); }
bool PracticePanelShowsAttachments() { return sPracticePanelParts.load(std::memory_order_relaxed); }
PracticePanelCell PracticePanelEntry(int cell) {
    if (cell < 0 || cell >= kPracticeCellCount) return {};
    switch (cell) {
    case 16: return {sPracticePanelParts ? "WEAPONS" : "ATTACHMENTS", nullptr, false};
    case 17: return {"REFILL RESERVE", nullptr, false};
    case 18: return {"EMPTY WEAPON", nullptr, false};
    case 19: return {"CLOSE", nullptr, false};
    }
    if (!sPracticePanelParts) {
        if (cell >= PracticeRange::WeaponCount) return {};
        return {PracticeRange::Weapons[cell].label, nullptr, cell == VRPose::PracticeRangeEquippedWeapon()};
    }
    const int index = PracticePanelPart(cell);
    if (index < 0) return {};
    constexpr const char* slots[] = {"FEED", "RAIL", "SIGHT", "MUZZLE", "LASER", "STOCK",
        "RECEIVER", "BARREL", "PIVOT", "TANK", "BATTERY", "BELL", "HANDLE"};
    const auto& part = PracticeRange::Attachments[index];
    return {part.label, slots[static_cast<int>(part.slot)], VRPose::PracticeRangeAttachmentFitted(index)};
}

bool OwnsConfirm() { return sConfirmOwned.load(std::memory_order_relaxed); }
void SetOpen(bool open) {
    sTipsRequested.store(false,std::memory_order_relaxed);
    sTipsSelection.store(-1,std::memory_order_relaxed);
    sOpen = open;
    if (!open) {
        sOpenedFromOptions = false;
        sPracticePanelOpen.store(false, std::memory_order_release);
    }
}

void OpenFromNativeOptions() { sNativeOptionsRequested.store(true, std::memory_order_release); }

static constexpr int kNativeVisibleRows = 5;
static constexpr const char* kNativeTitles[6][nativeRowCapacity] = {
    {"RENDER MODE", "STEREO SEPARATION", "RESOLUTION SCALE", "RESOLUTION PRESET", "WORLD SCALE",
     "BRIGHTNESS", "ENHANCED BLACKS", "EXPANDED VISIBILITY", "ANTI-ALIASING", "RESTORE PICTURE DEFAULTS",
     "SCRIPTED SCENE VIEW"},
    {"TURNING", "SNAP ANGLE", "SWAP STICKS", "", "", "SEATED MODE",
     "WORLD COLLISION", "LEFT DOMINANT", "IMMERSIVE PICKUPS", "DROPPED WEAPON AMMO", "WORLD ITEMS",
     "BHAPTICS VEST", "VEST STRENGTH", "RESTORE CONTROL DEFAULTS", "GAMEPAD MODE", "RECENTER", "CAPTURE NOW",
     "SMOOTH TURN SENSITIVITY", "JUMP / CROUCH", "AUTO HOLSTER", "ORIGINAL LEFT-HAND GUN MODELS",
     "COSMETIC TWO-HAND GRIP", "HEAD BOB"},
    {"RETICLE", "RETICLE YAW", "RETICLE PITCH", "RETICLE SIZE", "AMMO COUNTER", "RETICLE STYLE", "REFLEX BRIGHTNESS",
     "RESTORE UI DEFAULTS", "PREVIEW UI IN GAME"},
    {"WEAPON POSITION X", "WEAPON POSITION Y", "WEAPON POSITION Z", "WEAPON PITCH", "WEAPON YAW", "WEAPON ROLL",
     "SAVE WEAPON FIT", "SUPPORT HAND POSITION X", "SUPPORT HAND POSITION Y", "SUPPORT HAND POSITION Z",
     "SUPPORT HAND PITCH", "SUPPORT HAND YAW", "SUPPORT HAND ROLL", "SAVE SUPPORT HAND FIT", "RESET WEAPON AND HAND FIT",
     "RESTORE ALL VR DEFAULTS", "ALIGN GUN TO CONTROLLER", "PREVIEW WEAPON FIT"},
    {"MOVE BODY ITEMS", "RESET BODY ITEM LOCATIONS", "RESIZE BODY GRAB AREAS", "RESET BODY GRAB AREAS", "BODY TURN ANGLE",
     "IK ARMS", "SHOULDER HEIGHT", "ITEM PLACEMENT", "SHOW GRAB AREAS", "RESTORE BODY DEFAULTS"},
    {"MANUAL RELOAD", "RELOAD HELP", "RESTORE RELOAD DEFAULTS", "RANGE WEAPON", "RANGE ATTACHMENT", "REFILL RESERVE",
     "EMPTY WEAPON", "FIRING RANGE"}
};
static constexpr int kNativeOptionCounts[] = {11, nativeRowCapacity, 9, 18, 10, 8};
static std::atomic<int> sNativeScrollStart[ARRAYSIZE(kNativeOptionCounts)]{};

static int NativeOptionCount(int tab) {
    if (tab == 1)
        return static_cast<int>(ARRAYSIZE(controlOrder)) +
            (VRPose::IsNativeMainMenuActive() ? -1 : VRDiagnostics::CaptureAvailable() ? 1 : 0);
    if (tab == 5 && !VRPose::PracticeRangeAtBooth())
        return 3;
    if(VRPose::IsNativeMainMenuActive()){
        if(tab==2)return 8;
    }
#if !defined(METRO_CONTROLLER_GRIP_HANDS)
    if(tab==3)return 17;
#endif
    return kNativeOptionCounts[tab];
}

static int NativeOptionRowAt(int tab,int index) {
    if (tab == 0 && index >= 9)
        return index == 9 ? scriptedSceneViewRow : 9;
    if (tab == 1) {
        if (!VRPose::IsNativeMainMenuActive() && VRDiagnostics::CaptureAvailable()) {
            if (!index) return captureRow;
            --index;
        }
        return controlOrder[index];
    }
    // Present the gameplay previews before the fine adjustments while
    // retaining the established IDs for the existing native controls.
    if(tab==2&&!VRPose::IsNativeMainMenuActive())return index==0?8:index-1;
    if(tab==2)return index;
    if(tab==3){
#if defined(METRO_CONTROLLER_GRIP_HANDS)
        return index<2?16+index:index-2;
#else
        return index==0?17:index-1;
#endif
    }
    return index;
}

static int NativeScrollStart(int tab,int count) {
    return min(sNativeScrollStart[tab].load(std::memory_order_relaxed), max(0,count-kNativeVisibleRows));
}

static bool ParseNativeOption(const char *id, int &tab, int &row) {
    if (id[0]<'0' || id[0]>'5' || id[1]<'0' || id[1]>'9' || id[2]<'0' || id[2]>'9' || id[3])
        return false;
    tab=id[0]-'0';
    row=(id[1]-'0')*10+id[2]-'0';
    return row<kNativeOptionCounts[tab];
}

static bool ParseDirectOption(const char *id, int &tab, int &row) {
    return ParseNativeOption(id,tab,row) && !(tab == 1 && (row == 3 || row == 4));
}

static bool ParseNativeScrollRow(const char* label,int& tab,int& row) {
    constexpr char prefix[] = "$metro_vr_scroll_";
    return label && !strncmp(label,prefix,sizeof(prefix)-1)
        && ParseNativeOption(label+sizeof(prefix)-1,tab,row) && row<kNativeVisibleRows;
}

bool ScrollNativeOption(const char* label,int direction) {
    int tab=0,row=0;
    if (!ParseNativeScrollRow(label,tab,row)) return false;
    const int count=NativeOptionCount(tab);
    const int start=NativeScrollStart(tab,count);
    if ((direction<0 && row==0 && start>0) ||
        (direction>0 && row==kNativeVisibleRows-1 && start+kNativeVisibleRows<count)) {
        sNativeScrollStart[tab].store(start+direction,std::memory_order_relaxed);
        return true;
    }
    return false;
}

const char* NativeScrollOptionTitle(const char* label) {
    int tab=0,row=0;
    if (!ParseNativeScrollRow(label,tab,row)) return nullptr;
    const int count = NativeOptionCount(tab);
    const int index = row + NativeScrollStart(tab, count);
    if (index >= count) return "";
    const int option = NativeOptionRowAt(tab, index);
    return tab == 1 && option == captureRow ? VRDiagnostics::CaptureAction() : kNativeTitles[tab][option];
}

static bool ParseNativeOptionLabel(const char *label,int &tab,int &row) {
    if (ParseNativeScrollRow(label,tab,row)) {
        const int count = NativeOptionCount(tab);
        const int index = row + NativeScrollStart(tab, count);
        if (index >= count)
            return false;
        row = NativeOptionRowAt(tab, index);
        return true;
    }
    constexpr char prefix[]="$metro_vr_label_";
    return label && !strncmp(label,prefix,sizeof(prefix)-1)
        && ParseDirectOption(label+sizeof(prefix)-1,tab,row);
}

bool AdjustNativeOption(const char *label,int direction) {
    int tab=0,row=0;
    if (!ParseNativeOptionLabel(label,tab,row)) return false;
    constexpr unsigned pictureRows = 0x1ff | (1u << scriptedSceneViewRow);
    constexpr unsigned adjustable[]={pictureRows,0x5fe7 | (1u << smoothTurnRow) | (1u << stickJumpRow)
        | (1u << autoHolsterRow) | (1u << originalLeftHandGunsRow) | (1u << cosmeticGripRow) | (1u << headBobRow),0x27f,0x1fbf,0xf0,0x1b};
    if (!(adjustable[tab]&(1u<<row))) return false;
    Initialize();
    Adjust(tab,row,direction,false,true);
    sNativeOptionTextDirty.store(true,std::memory_order_release);
    return true;
}

static bool StartCalibration(Calibration mode,int row) {
    if(sCalibration.load(std::memory_order_acquire)!=Calibration::None
        ||(mode!=Calibration::UI&&sSettings.gamepadMode)||!VRPose::IsGameplayModeActive()
        ||VRPose::IsNativeMainMenuActive()||!VRPose::IsVRCalibrationPaused())
        return false;
    sCalibrationReady.store(false,std::memory_order_relaxed);
    sCalibrationRow.store(row,std::memory_order_relaxed);
    sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
    sCalibrationStarted.store(GetTickCount64(),std::memory_order_relaxed);
    sConfirmLatched=true;
    sConfirmOwned.store(true,std::memory_order_relaxed);
    sCalibration.store(mode,std::memory_order_release);
    ++sCalibrationRevision;
    return true;
}

bool CalibrationBackInput(bool& down) {
    if(!CalibrationTransitionActive()||!VRPose::IsVRCalibrationPaused())return false;
    // The native Back path removes each notebook page and finally resumes
    // from Pause. A console unpause leaves those pages capturing input.
    const auto elapsed=GetTickCount64()-sCalibrationStarted.load(std::memory_order_relaxed);
    down=elapsed>=150&&(elapsed-150)%320<140;
    return true;
}

bool ActivateNativeOption(const char *command) {
    if (command && !strcmp(command,"metro_vr_tips")) {
        sTipsRequested.store(true,std::memory_order_release);
        return true;
    }
    int tab=0, row=0;
    constexpr char prefix[]="metro_vr_";
    constexpr char scroll[]="metro_vrs_";
    if (!command) return false;
    if (!strncmp(command,scroll,sizeof(scroll)-1)) {
        if (!ParseNativeOption(command+sizeof(scroll)-1,tab,row) || row>=kNativeVisibleRows) return false;
        const int count = NativeOptionCount(tab);
        const int index = row + NativeScrollStart(tab, count);
        if (index >= count)
            return true;
        row = NativeOptionRowAt(tab, index);
    } else if (strncmp(command,prefix,sizeof(prefix)-1) ||
        !ParseDirectOption(command+sizeof(prefix)-1,tab,row)) return false;
    Initialize();
    // The title book has a direct action. The pause book uses scrolling
    // rows and keeps the original booth exit in Adjust.
    if (tab==5 && row==7 && !VRPose::PracticeRangeAtBooth()) {
        if (!strcmp(command,"metro_vr_507")) VRPose::RequestPracticeRestart();
        return true;
    }
    if (tab==1&&row==captureRow) {
        VRDiagnostics::RequestCapture();
        return true;
    }
    if (tab==2&&row==8) { StartCalibration(Calibration::UI,1); return true; }
    if (tab==3&&row>=16) {
        StartCalibration(row==16?Calibration::Match:Calibration::Weapon,0);
        return true;
    }
    if (tab==4&&(row==0||row==2)) {
        StartCalibration(row==0?Calibration::Body:Calibration::GrabAreas,0);
        return true;
    }
    Adjust(tab,row,1.0f,true,true);
    sNativeOptionTextDirty.store(true,std::memory_order_release);
    return true;
}

static void RefreshNativeOptionText() {
    const auto &s=sSettings;
    const auto label=[](int tab,int row,const wchar_t *text) {
        wcscpy_s(sNativeOptionText[tab][row],text);
    };
    const auto format=[](int tab,int row,const wchar_t *fmt,auto value) {
        swprintf_s(sNativeOptionText[tab][row],fmt,value);
    };
    const auto toggle=[&](int tab,int row,bool enabled) { label(tab,row,enabled?L"ON":L"OFF"); };
    const auto restart=[](int tab,int row,bool changed) {
        sNativeRestartNotice[tab][row]=changed?RestartNotice::Pending:RestartNotice::Required;
    };
    label(0,0,s.renderMode==RenderMode::TrueStereo?L"TRUE STEREO":L"AER");
    format(0,1,L"%.1f MM",s.stereoSeparationMm);
    format(0,2,L"%.2f X",s.resolutionScale);
    constexpr const wchar_t *presets[]={L"LOW",L"MEDIUM",L"DEFAULT",L"QUALITY",L"MAX"};
    label(0,3,presets[max(0,min(4,s.resolutionPreset))]);
    const bool resolutionPending=ResolutionChangePending();
    restart(0,2,resolutionPending);
    restart(0,3,resolutionPending);
    format(0,4,L"%.2f X",s.worldScale);
    format(0,5,L"%.0f%%",s.brightness*100);
    toggle(0,6,s.brightnessCorrection);
    toggle(0,7,s.expandedVisibility);
    restart(0,7,ExpandedVisibilityChangePending());
    label(0,scriptedSceneViewRow,s.scriptedSceneView == ScriptedSceneView::FollowCam ? L"FOLLOW CAM" :
        s.scriptedSceneView == ScriptedSceneView::FreeLook ? L"FREE LOOK" : L"ORIGINAL");
    switch (s.customAA) {
        case VRSceneAA::Mode::FXAAQuality: label(0,8,L"FXAA QUALITY"); break;
        case VRSceneAA::Mode::Temporal: label(0,8,L"TEMPORAL AA"); break;
        default: label(0,8,L"OFF"); break;
    }
    label(1,0,s.turning==TurningMode::Smooth?L"SMOOTH":L"SNAP");
    format(1,1,L"%d DEG",s.snapAngle);
    toggle(1,2,s.swapAnalogSticks);
    toggle(1,5,s.seatedMode);
    restart(1,5,SeatedModeChangePending());
    toggle(1,6,s.worldCollision);
    toggle(1,7,s.leftHandedMode);
    restart(1,7,LeftHandedChangePending());
    toggle(1,8,s.immersivePickups);
    label(1,9,s.weaponAmmoMode==PickupMode::Immersive?L"IMMERSIVE":L"QUICK GRIP");
    label(1,10,s.worldItemsMode==PickupMode::Immersive?L"IMMERSIVE":L"QUICK GRIP");
    toggle(1,11,s.vestHaptics);
    format(1,12,L"%d%%",s.vestStrength);
    toggle(1,14,s.gamepadModeNextLaunch);
    restart(1,14,GamepadModeChangePending());
    format(1,smoothTurnRow,L"%d%%",s.smoothTurnPercent);
    label(1,stickJumpRow,!s.stickJumpCrouch ? L"FACE BUTTONS"
        : s.swapAnalogSticks ? L"LEFT STICK UP / DOWN" : L"RIGHT STICK UP / DOWN");
    toggle(1,autoHolsterRow,s.autoHolster);
    toggle(1,originalLeftHandGunsRow,s.originalLeftHandGuns);
    toggle(1,cosmeticGripRow,s.cosmeticSupportGrip);
    if (s.headBobPercent) format(1,headBobRow,L"%d%%",s.headBobPercent);
    else label(1,headBobRow,L"OFF");
    restart(1,originalLeftHandGunsRow,s.originalLeftHandGuns!=sAppliedOriginalLeftHandGuns);
    toggle(2,0,s.reticleEnabled);
    format(2,1,L"%.2f DEG",s.hudPosition[0]);
    format(2,2,L"%.2f DEG",s.hudPosition[1]);
    format(2,3,L"%.2f X",s.hudSize);
    toggle(2,4,s.ammoCounterEnabled);
    label(2,5,s.reticleStyle==ReticleStyle::Classic?L"CLASSIC":L"CROSS");
    if (s.reflexBrightness) format(2,6,L"%d%%",s.reflexBrightness);
    else label(2,6,L"OFF");
    float position[3]={},rotation[3]={};
    VRPose::GetCurrentWeaponMenuAdjust(position,rotation,true);
    for (int axis=0;axis<3;++axis) {
        format(3,axis,L"%.1f CM",position[axis]*100);
        format(3,axis+3,L"%.1f DEG",rotation[axis]);
    }
    VRPose::GetCurrentLeftHandMenuAdjust(position,rotation);
    for (int axis=0;axis<3;++axis) {
        format(3,axis+7,L"%.1f CM",position[axis]*100);
        format(3,axis+10,L"%.1f DEG",rotation[axis]);
    }
    format(4,4,L"%.0f DEG",s.equipmentTurnDegrees);
    toggle(4,5,s.ikArms);
    toggle(4,8,s.showGrabAreas);
    format(4,6,L"%.0f CM",s.ikShoulderHeightCm);
#if defined(METRO_SHARED_BODY_GRAB)
    static constexpr const wchar_t* destinations[]={L"KEEP CURRENT MOUNT",L"BODY",L"LEFT ARM",L"RIGHT ARM"};
    unsigned destination=VRPose::EquipmentPlacementDestination();
    if(destination>=2&&LeftHandedActive())destination^=1;
    label(4,7,destinations[min(destination,3u)]);
#endif
#if defined(METRO_MANUAL_RELOAD)
    toggle(5,0,s.manualReload);
    restart(5,0,ManualReloadChangePending());
    toggle(5,1,s.reloadHelp);
    if (VRPose::PracticeRangeAtBooth()) {
        format(5,3,L"%.40hs",VRPose::PracticeRangeWeaponLabel());
        format(5,4,L"%.40hs",VRPose::PracticeRangeAttachmentLabel());
        label(5,7,L"EXIT");
    } else {
        for (int row=3;row<=7;++row) label(5,row,L"");
    }
#endif
}

bool CopyNativeOptionValue(const char *label,char (&value)[64],const char **restartNotice) {
    if (restartNotice) *restartNotice=nullptr;
    int tab=0,row=0;
    if (!ParseNativeOptionLabel(label,tab,row)) return false;
    if (tab==5 && row==7 && !VRPose::PracticeRangeAtBooth()) {
        strcpy_s(value,VRPose::PracticeRestartLabel());
        return true;
    }
    if (tab==1&&row==captureRow) {
        strcpy_s(value,VRDiagnostics::CaptureStatus());
        return true;
    }
    if (tab==3&&row==6) {
        const auto status = sWeaponFitSave.load(std::memory_order_relaxed);
        strcpy_s(value, status == WeaponFitSave::Saved ? "SAVED" :
            status == WeaponFitSave::Failed ? "SAVE FAILED" : "PRESS A TO SAVE");
        return true;
    }
    if ((tab==2&&row==8)||(tab==3&&row>=16)) {
        strcpy_s(value,tab==3&&sSettings.gamepadMode?"MOTION CONTROLLERS ONLY":"OPEN");
        return true;
    }
    if (tab==4 && (row==0 || row==2)) {
        const bool active=VRPose::IsEquipmentCalibrationActive();
        const bool sizing=active && VRPose::IsEquipmentGrabCalibrationActive();
        strcpy_s(value,sSettings.gamepadMode?"MOTION CONTROLLERS ONLY"
            :(active && (row==2)==sizing)?"ON":"OFF");
        return true;
    }
    if (sNativeOptionTextDirty.load(std::memory_order_acquire)) {
        Initialize();
        AcquireSRWLockExclusive(&sNativeOptionTextLock);
        if (sNativeOptionTextDirty.exchange(false,std::memory_order_acq_rel)) RefreshNativeOptionText();
        ReleaseSRWLockExclusive(&sNativeOptionTextLock);
    }
    AcquireSRWLockShared(&sNativeOptionTextLock);
    const auto &text=sNativeOptionText[tab][row];
    const auto restart=sNativeRestartNotice[tab][row];
    if (restartNotice && restart!=RestartNotice::None)
        *restartNotice=restart==RestartNotice::Pending?"REQUIRES RESTART!":"REQUIRES RESTART";
    if (!text[0]) value[0]='\0';
    else if (tab==5 && row==7) sprintf_s(value,"%ls",text);
    else sprintf_s(value,"<  %ls  >",text);
    ReleaseSRWLockShared(&sNativeOptionTextLock);
    return true;
}

void CalibrationPreviewText(const char*& title,const char*& instruction,char (&value)[64]) {
    const auto mode=sCalibration.load(std::memory_order_acquire);
    const int row=sCalibrationRow.load(std::memory_order_relaxed);
    title=kNativeTitles[mode==Calibration::UI?2:3][mode==Calibration::Match?16:row];
    instruction=sCalibrationMessage.load(std::memory_order_relaxed);
    value[0]='\0';
    if(mode==Calibration::Match){
        if(!instruction)instruction=VRPose::CalibrationWeaponPoseLocked()
            ?"LINE UP YOUR CONTROLLER WITH THE GRIP. A SAVE   B CANCEL"
            :"AIM THE GUN WHERE YOU WANT IT. A FREEZE   B CANCEL";
        return;
    }
    if(!instruction) {
        if(mode==Calibration::Weapon && row<=6)
            instruction=row==6?"A SAVE   B DONE":"ADJUST WITH RIGHT STICK   SAVE WEAPON FIT   B DONE";
        else instruction="LEFT STICK SELECT   RIGHT STICK ADJUST   A APPLY   B DONE";
    }
    char label[32];
    sprintf_s(label,"$metro_vr_label_%d%02d",mode==Calibration::UI?2:3,row);
    CopyNativeOptionValue(label,value);
}

// Metro's Gamma slider (r_gamma, 0.5..1.5) does not reach the headset:
// the eyes are taken before Metro's gamma. Keep it and the mod's
// Brightness in step instead: r_gamma 1.0 is Brightness 50% (no change),
// 0.5 is 0% and 1.5 is 100%.
static float* FindGameGamma() {
    // Console-variable entry: name, type 0xb, value pointer (to the entry's own
    // value slot), min 0.5, max 1.5.
    auto* base=reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));
    __try {
        const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS*>(base+reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
        const auto* section=IMAGE_FIRST_SECTION(nt);
        const unsigned count=nt->FileHeader.NumberOfSections;
        const SIZE_T image=nt->OptionalHeader.SizeOfImage;
        static const char name[]="r_gamma";
        for(unsigned a=0;a<count;++a){
            if(section[a].Characteristics&IMAGE_SCN_MEM_EXECUTE)continue;
            const BYTE* text=base+section[a].VirtualAddress;
            const DWORD textSize=section[a].Misc.VirtualSize;
            for(DWORD i=0;i+sizeof(name)<=textSize;++i){
                if(text[i]!='r'||memcmp(text+i,name,sizeof(name))||(i&&text[i-1]))continue;
                const UINT_PTR target=reinterpret_cast<UINT_PTR>(text+i);
                for(unsigned b=0;b<count;++b){
                    if(!(section[b].Characteristics&IMAGE_SCN_MEM_WRITE))continue;
                    const BYTE* data=base+section[b].VirtualAddress;
                    const DWORD dataSize=section[b].Misc.VirtualSize;
                    for(DWORD k=0;k+40<=dataSize;k+=8){
                        if(*reinterpret_cast<const UINT_PTR*>(data+k)!=target)continue;
                        const BYTE* entry=data+k;
                        auto* value=*reinterpret_cast<float* const*>(entry+16);
                        const float* limits=reinterpret_cast<const float*>(entry+24);
                        if(*reinterpret_cast<const DWORD*>(entry+8)==0xb
                            &&reinterpret_cast<BYTE*>(value)>=base&&reinterpret_cast<BYTE*>(value)<base+image
                            &&limits[0]==.5f&&limits[1]==1.5f)
                            return value;
                    }
                }
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return nullptr;
}

static void SyncGameGamma() {
    static float* gamma=nullptr;
    static int attempts=0;
    static ULONGLONG nextSearch=0;
    static float gammaSeen=-1.f,brightnessSeen=-1.f;
    if(!sInitialized)return;
    if(!gamma){
        // The entry's type is filled in when Metro registers its console
        // variables; retry a few times, two seconds apart, then give up.
        if(attempts>=10)return;
        const ULONGLONG now=GetTickCount64();
        if(now<nextSearch)return;
        nextSearch=now+2000;
        gamma=FindGameGamma();
        if(!gamma&&++attempts<10)return;
        LogInfo("VRMenu: game gamma %s\n",gamma?"linked to Brightness":"not found; unlinked");
        if(gamma)LogInfo("VRMenu: game gamma at start %.3f, Brightness %.3f\n",*gamma,sSettings.brightness);
    }
    if(!gamma)return;
    const float current=*gamma;
    const float brightness=max(0.0f,min(1.0f,sSettings.brightness));
    if(gammaSeen>=0.f&&fabsf(current-gammaSeen)>.0001f&&std::isfinite(current)
        &&(VRPose::IsNativeMainMenuActive()||VRPose::IsPauseMenuActive())){
        // The Gamma page (title, first run or Options) moved the slider.
        sSettings.brightness=max(0.0f,min(1.0f,current-.5f));
        brightnessSeen=sSettings.brightness;
        gammaSeen=current;
        Save();
        return;
    }
    // Startup, the mod menu, or anything outside Metro's menus: the mod's
    // Brightness is the saved value, so Metro's gamma follows it.
    if(fabsf(brightness-brightnessSeen)>.0001f||fabsf(current-gammaSeen)>.0001f){
        *gamma=brightness+.5f;
        gammaSeen=*gamma;
        brightnessSeen=brightness;
    }
}

static void SaveSettledFits() {
    const ULONGLONG edited=sFitEditedAt.load(std::memory_order_relaxed);
    if(!edited||GetTickCount64()-edited<1000)return;
    sFitEditedAt.store(0,std::memory_order_relaxed);
    if(sWeaponFitDirty.exchange(false,std::memory_order_relaxed)){
        const bool saved=VRPose::SaveCurrentWeaponMenuAdjust(true);
        sWeaponFitSave.store(saved?WeaponFitSave::Saved:WeaponFitSave::Failed,std::memory_order_relaxed);
        sNativeOptionTextDirty.store(true,std::memory_order_release);
        LogInfo("VRMenu: weapon fit saved after edit (%s)\n",saved?"ok":"FAILED");
    }
    if(sLeftHandFitDirty.exchange(false,std::memory_order_relaxed)){
        const bool saved=VRPose::SaveCurrentLeftHandMenuAdjust();
        LogInfo("VRMenu: left hand fit saved after edit (%s)\n",saved?"ok":"FAILED");
    }
}

static void CloseCalibration() {
    // Beta 4 kept unsaved fits live until restart, then loaded the old file:
    // "B DONE" looked like it had applied the change. Save on leaving instead.
    if(sCalibration.load(std::memory_order_acquire)==Calibration::Weapon){
        if(sWeaponFitDirty.exchange(false,std::memory_order_relaxed)){
            const bool saved=VRPose::SaveCurrentWeaponMenuAdjust(true);
            sWeaponFitSave.store(saved?WeaponFitSave::Saved:WeaponFitSave::Failed,std::memory_order_relaxed);
            LogInfo("VRMenu: weapon fit saved on leaving calibration (%s)\n",saved?"ok":"FAILED");
        }
        if(sLeftHandFitDirty.exchange(false,std::memory_order_relaxed)){
            const bool saved=VRPose::SaveCurrentLeftHandMenuAdjust();
            LogInfo("VRMenu: left hand fit saved on leaving calibration (%s)\n",saved?"ok":"FAILED");
        }
    }
    VRPose::ClearCalibrationWeaponPose();
    sCalibration.store(Calibration::None,std::memory_order_release);
    sCalibrationReady.store(false,std::memory_order_relaxed);
    sNativeOptionsCancelOwned.store(true,std::memory_order_relaxed);
}

static bool UpdateCalibrationPreview(float leftY,float rightX,bool confirm,bool cancel) {
    const auto mode=sCalibration.load(std::memory_order_acquire);
    if(mode==Calibration::None)return false;
    if(cancel||!VRPose::IsGameplayModeActive()||VRPose::IsNativeMainMenuActive()){
        CloseCalibration();
        return true;
    }
    if(!CalibrationPreviewReady()){
        if(VRPose::IsVRCalibrationPaused()){
            if(GetTickCount64()-sCalibrationStarted.load(std::memory_order_relaxed)>=3000)CloseCalibration();
            return true;
        }
        if(mode==Calibration::Body||mode==Calibration::GrabAreas){
            const bool sizing=VRPose::IsEquipmentGrabCalibrationActive();
            if(mode==Calibration::Body){
                if(!VRPose::IsEquipmentCalibrationActive()||sizing)VRPose::ToggleEquipmentCalibration();
            }else if(!sizing)VRPose::ToggleEquipmentGrabCalibration();
            sCalibration.store(Calibration::None,std::memory_order_release);
            return true;
        }
        sCalibrationReady.store(true,std::memory_order_relaxed);
        sLeftYLatched=fabsf(leftY)>=.55f;
        sRightXLatched=fabsf(rightX)>=.55f;
        sRightXRepeatAt=GetTickCount64()+250;
        sRightXDirection=rightX>0?1:-1;
        ++sCalibrationRevision;
    }else if(VRPose::IsVRCalibrationPaused()){
        CloseCalibration();
        return true;
    }
    if(confirm)sConfirmOwned.store(true,std::memory_order_relaxed);
    const bool activated=confirm&&!sConfirmLatched;
    if(confirm)sConfirmLatched=true;
    if(mode==Calibration::Match){
        if(activated){
            if(VRPose::CalibrationWeaponPoseLocked()){
                if(VRPose::SaveMatchedWeaponPose()){
                    sWeaponFitSave.store(WeaponFitSave::Saved, std::memory_order_relaxed);
                    sNativeOptionTextDirty.store(true,std::memory_order_release);
                    CloseCalibration();
                    return true;
                }
                sWeaponFitSave.store(WeaponFitSave::Failed, std::memory_order_relaxed);
                sCalibrationMessage.store("COULD NOT SAVE. MATCH THE GRIP AND TRY AGAIN.",std::memory_order_relaxed);
            }else if(VRPose::LockCalibrationWeaponPose())
                sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
            else sCalibrationMessage.store("DRAW A GUN AND HOLD IT IN VIEW. A RETRY   B CANCEL",std::memory_order_relaxed);
            ++sCalibrationRevision;
        }
        return true;
    }
    const int tab=mode==Calibration::UI?2:3;
    int row=sCalibrationRow.load(std::memory_order_relaxed);
    if(fabsf(leftY)<.55f)sLeftYLatched=false;
    else if(!sLeftYLatched){
        const int count=tab==2?8:15;
        row=(row+(leftY>0?count-1:1))%count;
        sCalibrationRow.store(row,std::memory_order_relaxed);
        sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
        sLeftYLatched=true;
        ++sCalibrationRevision;
    }
    const bool horizontal=fabsf(rightX)>=.55f;
    const int direction=rightX>0?1:-1;
    const bool repeatable=tab==2?((row>=1&&row<=3)||row==6):(row<=5||(row>=7&&row<=12));
    const bool first=horizontal&&(!sRightXLatched||direction!=sRightXDirection);
    const auto now=horizontal?GetTickCount64():0;
    const bool adjust=first||(horizontal&&repeatable&&now>=sRightXRepeatAt);
    if(adjust){
        sRightXDirection=direction;
        sRightXRepeatAt=now+(first?250:55);
    }
    sRightXLatched=horizontal;
    constexpr unsigned adjustable[]={0x3f,0x1fbf};
    if(activated||(adjust&&(adjustable[tab-2]&(1u<<row)))){
        if(tab==3&&row<6&&!VRPose::CanCalibrateWeaponPose())
            sCalibrationMessage.store("DRAW A GUN TO PREVIEW WEAPON FIT. B DONE",std::memory_order_relaxed);
        else {
            Adjust(tab,row,activated||rightX>0?1.f:-1.f,activated,true);
            const char* message = nullptr;
            if (tab==3&&row==6) {
                message = sWeaponFitSave.load(std::memory_order_relaxed) == WeaponFitSave::Saved
                    ? "WEAPON FIT SAVED. B DONE" : "COULD NOT SAVE WEAPON FIT. A RETRY   B DONE";
            }
            sCalibrationMessage.store(message,std::memory_order_relaxed);
            sNativeOptionTextDirty.store(true,std::memory_order_release);
        }
        ++sCalibrationRevision;
    }
    return true;
}

void EnableNativeOptionsEntry() { sNativeOptionsAvailable = true; }
bool OpenedFromNativeOptions() { return TipsSelection()>=0 || sOpenedFromOptions.load(std::memory_order_relaxed); }
bool OwnsNativeOptionsCancel() { return sNativeOptionsCancelOwned.load(std::memory_order_relaxed); }
int CurrentTab() { return sCurrentTab; }
int SelectedRow() { return sSelectedRow; }

void UpdateNavigation(float leftX, float leftY, float rightX,
	bool confirm, bool cancel)
{
	Initialize();
	if (!confirm) {
		sConfirmLatched = false;
		sConfirmOwned.store(false, std::memory_order_relaxed);
	}
	if (!cancel) {
        sCancelLatched = false;
        sNativeOptionsCancelOwned.store(false, std::memory_order_relaxed);
    }
    SaveSettledFits();
    SyncGameGamma();
    // Consume once on the input thread. Keep the native category highlighted
    // underneath. No selection here runs Adjust(), writes settings or sets
    // a seen-tutorial bit. Require the entry stick to return to centre.
    static ULONGLONG repeatAt=0;
    if (sTipsRequested.load(std::memory_order_relaxed) && sTipsRequested.exchange(false,std::memory_order_acquire) && !IsOpen()) {
        repeatAt=0;
        sTipsSelection.store(0,std::memory_order_relaxed);
        sLeftYLatched=fabsf(leftY)>=.55f;
        sCancelLatched=cancel;
        sConfirmOwned.store(confirm,std::memory_order_relaxed);
        return;
    }
    const int tip=TipsSelection();
    if (tip>=0) {
        if (confirm) sConfirmOwned.store(true,std::memory_order_relaxed);
        if ((cancel&&!sCancelLatched) || (!VRPose::IsNativeMainMenuActive()&&!VRPose::IsPauseMenuActive())) {
            sCancelLatched=cancel;
            sNativeOptionsCancelOwned.store(cancel,std::memory_order_relaxed);
            sTipsSelection.store(-1,std::memory_order_relaxed);
        } else if (fabsf(leftY)<.40f) {
            sLeftYLatched=false;
            repeatAt=0;
        } else if (fabsf(leftY)>=.55f && (!sLeftYLatched || (repeatAt && GetTickCount64()>=repeatAt))) {
            repeatAt=GetTickCount64()+(sLeftYLatched?180:510);
            sLeftYLatched=true;
            sTipsSelection.store((tip+VRTips::Count+(leftY>0?-1:1))%VRTips::Count,std::memory_order_relaxed);
        }
        return;
    }
    if(UpdateCalibrationPreview(leftY,rightX,confirm,cancel))return;
    if(cancel&&!sCancelLatched&&VRPose::IsEquipmentCalibrationActive()&&!VRPose::IsPauseMenuActive()){
        sCancelLatched=true;
        sNativeOptionsCancelOwned.store(true,std::memory_order_relaxed);
        if(VRPose::IsEquipmentGrabCalibrationActive())VRPose::ToggleEquipmentGrabCalibration();
        else VRPose::ToggleEquipmentCalibration();
        return;
    }
    if (PracticePanelOpen()) {
        if (!VRPose::PracticeRangeAtBooth() || cancel) {
            sCancelLatched = cancel;
            sNativeOptionsCancelOwned.store(cancel, std::memory_order_relaxed);
            sPracticePanelOpen.store(false, std::memory_order_release);
            return;
        }
        if (fabsf(leftX) < .55f && fabsf(leftY) < .55f) sPracticePanelStickLatched = false;
        else if (!sPracticePanelStickLatched) {
            if (fabsf(leftX) > fabsf(leftY)) MovePracticePanel(leftX > 0.f ? 1 : -1, 0);
            else MovePracticePanel(0, leftY > 0.f ? -1 : 1);
            sPracticePanelStickLatched = true;
        }
        if (confirm) {
            sConfirmOwned.store(true, std::memory_order_relaxed);
            if (!sConfirmLatched) {
                sConfirmLatched = true;
                const int cell = PracticePanelSelection();
                if (cell == 16) {
                    sPracticePanelParts = !sPracticePanelParts;
                    sPracticePanelSelection.store(sPracticePanelParts ? (PracticePanelPart(0) >= 0 ? 0 : 16)
                        : VRPose::PracticeRangeEquippedWeapon(), std::memory_order_relaxed);
                } else if (cell == 17 || cell == 18) {
                    VRPose::QueuePracticeRangeAmmo(cell == 18);
                } else if (cell == 19) {
                    sPracticePanelOpen.store(false, std::memory_order_release);
                } else if (sPracticePanelParts) {
                    VRPose::QueuePracticeRangeAttachment(PracticePanelPart(cell));
                } else {
                    VRPose::QueuePracticeRangeWeapon(cell);
                }
            }
        }
        return;
    }
    if (sNativeOptionsRequested.exchange(false, std::memory_order_acquire)) {
        sOpenedFromOptions = true;
        sOpen = true;
        sConfirmLatched = confirm;
        sConfirmOwned.store(confirm, std::memory_order_relaxed);
        sLeftYLatched = fabsf(leftY) >= 0.55f;
        sRightXLatched = fabsf(rightX) >= 0.55f;
        return;
    }
	if (!sOpen) return;
	if (confirm)
		sConfirmOwned.store(true, std::memory_order_relaxed);
	if ((sSettings.gamepadMode || sOpenedFromOptions) && cancel && !sCancelLatched) {
        sNativeOptionsCancelOwned.store(OpenedFromNativeOptions(), std::memory_order_relaxed);
        sOpenedFromOptions = false;
		sCancelLatched = true;
		sOpen = false;
		return;
	}
	const float dead = 0.55f;
	if (fabsf(leftY) < dead) sLeftYLatched = false;
	else if (!sLeftYLatched) {
		sSelectedRow += leftY > 0 ? -1 : 1;
		if (sSelectedRow < 0) sSelectedRow = RowCount() - 1;
		if (sSelectedRow >= RowCount()) sSelectedRow = 0;
		sLeftYLatched = true;
		LogInfo("VRPose menu: selected tab=%d row=%d\n", sCurrentTab, sSelectedRow);
	}
	if (fabsf(rightX) < dead) {
		sRightXLatched = false;
		sRightXRepeatAt = 0;
		sRightXDirection = 0;
	} else {
		const int direction = rightX > 0 ? 1 : -1;
		const ULONGLONG now = GetTickCount64();
		const bool directionChanged = direction != sRightXDirection;
		const bool firstPress = !sRightXLatched;
		const bool repeat = IsHeldAdjustment() && sRightXLatched && !directionChanged
			&& now >= sRightXRepeatAt;
		if ((firstPress && IsHeldAdjustment()) ||
			(directionChanged && IsHeldAdjustment()) || repeat) {
			Adjust(sCurrentTab, sSelectedRow, (float)direction);
			sRightXLatched = true;
			sRightXDirection = direction;
			// One immediate step, then a short initial pause and smooth repeats.
			sRightXRepeatAt = now + (IsHeldAdjustment() ? (firstPress ? 250 : 55) : 0);
			LogInfo("VRPose menu: adjusted tab=%d row=%d\n", sCurrentTab, sSelectedRow);
		}
	}
	if (confirm && !sConfirmLatched) { Adjust(sCurrentTab, sSelectedRow, 1.0f, true); sConfirmLatched = true; LogInfo("VRPose menu: activated tab=%d row=%d\n", sCurrentTab, sSelectedRow); }
	if (!sSettings.gamepadMode && cancel && !sCancelLatched) { ResetDefaults(); sCancelLatched = true; }
	if (!cancel) sCancelLatched = false;
}

}
