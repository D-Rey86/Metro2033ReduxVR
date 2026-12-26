#include "stdafx.h"
#include "VRMenu.h"
#include "CalibrationRows.h"
#include "VRTips.h"
#include "HeadBob.h"
#include "PlayerHeight.h"
#include "VestHaptics.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <wchar.h>
#include <atomic>
#include <cmath>
#include <string>
#include <mutex>
#include "log.h"
#include "VRPose.h"
#include "VRDiagnostics.h"
#include "PracticeRangeWeapons.h"
#include "PracticeRangeParts.h"

namespace VRMenu {

static void ResetCategory(int tab);
static void SaveMenuEdit(int tab, int row);

namespace {
	Settings sSettings;
	Settings sCampaignSettings;
	std::atomic<bool> sSaveFailed{false};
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
    constexpr int originalLeftHandGunsRow = 20, cosmeticGripRow = 21, headBobRow = 22, buttonOnlyRow = 23, trolleyTurnRow = 24;
    constexpr int trolleySensitivityRow = 25, trolleyStickRow = 26, recoilRow = 27;
    constexpr int minTrolleyPercent = 10, maxTrolleyPercent = 200;
    constexpr int heightRow = recoilRow + 1;
    constexpr int crouchHeightRow = heightRow + 1;
    constexpr int nativeRowCapacity = crouchHeightRow + 1;
    static_assert(nativeRowCapacity >= CalibrationRows::Capacity, "Native option storage must fit calibration");
    constexpr int scriptedSceneViewRow = 10, hideScriptedArmsRow = 14;
    constexpr int handGunScaleRow = 11, gunScaleRow = 12, handScaleRow = 13;
    static float SizeSetting(float value, float low, float high) {
        if (!std::isfinite(value)) return 1.f;
        if (fabsf(value - 1.f) < .000001f) return 1.f;
        return max(low, min(high, value));
    }
    constexpr int minSmoothTurnPercent = 10, maxSmoothTurnPercent = 200;
    // Presentation order only. Native labels, values and commands use stable IDs.
    constexpr int pictureOrder[] = {
        0, 1, 3, 2, 8, 7, // rendering, stereo, resolution, AA and visibility
        5, 6, 4, handGunScaleRow, gunScaleRow, handScaleRow, scriptedSceneViewRow, hideScriptedArmsRow, 9 // lighting, scale, camera, reset
    };
    constexpr int controlOrder[] = {
        7, originalLeftHandGunsRow, 2, stickJumpRow, // hands and sticks
        0, smoothTurnRow, 1, trolleyTurnRow, trolleySensitivityRow, trolleyStickRow, 5, heightRow, crouchHeightRow, 6, headBobRow, // turning and movement
        8, 9, 10, // pickup mode and its two categories
        autoHolsterRow, cosmeticGripRow, recoilRow, buttonOnlyRow, // weapon handling
        11, 12, 14, 15, 13 // vest, gamepad, gameplay-only recenter, reset
    };
    constexpr int uiOrder[] = {0, 5, 3, 1, 2, 6, 4, 7}; // reticle, reflex, ammo, reset
    constexpr int bodyOrder[] = {7, 0, 1, 8, 2, 3, 4, 5, 6, 9}; // placement, grab areas, body, reset
    constexpr int reloadOrder[] = {0, 1, 8, 3, 4, 5, 6, 7, 2}; // booth tools precede reset
    wchar_t sNativeOptionText[6][nativeRowCapacity][48]{};
    enum class RestartNotice { None, Required, Pending };
    RestartNotice sNativeRestartNotice[6][nativeRowCapacity]{};
    enum class Calibration { None, UI, HandFit, Match, Body, GrabAreas };
    std::atomic<Calibration> sCalibration{Calibration::None};
    std::atomic<bool> sCalibrationReady{false};
    std::atomic<unsigned> sCalibrationRevision{0};
    std::atomic<int> sCalibrationRow{0};
    std::atomic<const char*> sCalibrationMessage{nullptr};
#if !defined(METRO_CONTROLLER_GRIP_HANDS)
    std::atomic<bool> sWeaponSaveFailed{false};
    // Unsaved edits made in the weapon calibration page. Leaving the page
    // ("B DONE") saves them, so what the player saw is what loads next run.
    std::atomic<bool> sWeaponFitDirty{false},sLeftHandFitDirty{false};
#endif
    std::atomic<bool> sHandDirty[2]{},sHandSaveFailed[2]{};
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
	std::atomic<int> sHeightOffsetCm{0};
	std::atomic<int> sCrouchHeightOffsetCm{0};
	std::atomic<int> sHeadBobPercent{100};
	std::atomic<bool> sWorldCollisionActive{true};
	std::atomic<bool> sAimRecoil{false};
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
		static const int rows[] = { 15, 15, 8, 16, 9, 3 };
#else
		static const int rows[] = { 15, 15, 8, 16, 6, 3 };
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
			return (sSelectedRow >= 1 && sSelectedRow <= 5) || (sSelectedRow >= 10 && sSelectedRow <= 12);
		if (sCurrentTab == 1)
			return sSettings.gamepadMode ? sSelectedRow == 3 : (sSelectedRow == 10 || sSelectedRow == 13 || sSelectedRow == 14);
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
			else if (row == 4) s.worldScale = SizeSetting(s.worldScale + direction * .05f, .5f, 2.f);
            else if (row >= (nativeOptions ? handGunScaleRow : 10) && row <= (nativeOptions ? handScaleRow : 12)) {
                const int id = nativeOptions ? row : row + 1;
                float change = direction * .05f;
                if (id == handGunScaleRow) {
                    // Stop together at either limit so a reverse step preserves the fit.
                    const float low = min(s.handScale, s.gunScale);
                    const float high = max(s.handScale, s.gunScale);
                    change = max(.75f - low, min(1.25f - high, change));
                }
                if (id != gunScaleRow) s.handScale = SizeSetting(s.handScale + change, .75f, 1.25f);
                if (id != handScaleRow) s.gunScale = SizeSetting(s.gunScale + change, .75f, 1.25f);
                s.handGunScale = (s.handScale + s.gunScale) * .5f;
            }
			else if (row == 5) s.brightness = max(0.0f, min(1.0f, s.brightness + direction * 0.05f));
			else if (row == 6) s.brightnessCorrection = !s.brightnessCorrection;
			else if (row == 7) s.expandedVisibility = !s.expandedVisibility;
			else if (row == 8) s.customAA = VRSceneAA::NextMenuMode(s.customAA, direction > 0);
			else if (row == (nativeOptions ? scriptedSceneViewRow : 9))
				s.scriptedSceneView = NextSceneView(s.scriptedSceneView, confirm || direction >= 0);
			else if (row == (nativeOptions ? hideScriptedArmsRow : 13)) s.hideScriptedArms = !s.hideScriptedArms;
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
			if (!nativeOptions && row == 13) row = heightRow;
			else if (!nativeOptions && row == 14) row = crouchHeightRow;
			else if (!nativeOptions && row >= 3) row += 2;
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
			else if (row == trolleySensitivityRow || row == trolleyStickRow) {
                int& percent = row == trolleyStickRow ? s.trolleyStickPercent : s.trolleyTurnPercent;
                percent = max(minTrolleyPercent, min(row == trolleyStickRow ? maxTrolleyPercent : 100, percent + (direction > 0 ? 5 : -5)));
            }
            else if (row == trolleyTurnRow) s.trolleyBodyTurn = !s.trolleyBodyTurn;
			else if (row == heightRow) s.heightOffsetCm = PlayerHeight::Step(s.heightOffsetCm, direction);
			else if (row == crouchHeightRow) s.crouchHeightOffsetCm = PlayerHeight::CrouchFromFile(float(s.crouchHeightOffsetCm + (direction > 0 ? 1 : -1)));
			else if (row == recoilRow) s.aimRecoil = !s.aimRecoil;
			else if (row == buttonOnlyRow) s.buttonOnlyHinges = !s.buttonOnlyHinges;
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
#if defined(METRO_CONTROLLER_GRIP_HANDS)
            // The fallback overlay keeps its two six-axis columns and Apply
            // buttons. Both UIs edit the same physical hands.
            if(!nativeOptions && (row==6||row==13)){
                const int hand=row==13?0:1;
                sHandDirty[hand].store(false);
                sHandSaveFailed[hand].store(!VRPose::SaveHandFit(hand==0));
                break;
            }
            if(!nativeOptions && row>=0 && row<6)row+=18;
            if(row==14){
                for(int i=0;i<2;++i){
                    VRPose::AdjustHandFit(i==0,-1,0);
                    sHandSaveFailed[i].store(false);
                    sHandDirty[i].store(true);
                }
                sFitEditedAt.store(GetTickCount64());
            }else if(CalibrationRows::Axis(row)){
                const bool left=row<18;
                if(VRPose::AdjustHandFit(left,row-(left?7:18),direction)){
                    sHandSaveFailed[!left].store(false);
                    sHandDirty[!left].store(true);
                    sFitEditedAt.store(GetTickCount64());
                }
            }
#else
            if (row >= 0 && row <= 2) {
				VRPose::AdjustCurrentWeaponMenuPosition(row, direction * 0.002f, nativeOptions);
				sWeaponSaveFailed.store(false, std::memory_order_relaxed);
				sWeaponFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (row >= 3 && row <= 5) {
				VRPose::AdjustCurrentWeaponMenuRotation(row - 3, direction * 0.2f, nativeOptions);
				sWeaponSaveFailed.store(false, std::memory_order_relaxed);
				sWeaponFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			// The legacy overlay has separate Apply actions for raw grip poses.
			// These IDs are never exposed in the native menu or fit preview.
			else if (!nativeOptions && row == 6) {
				if (VRPose::SaveCurrentWeaponMenuAdjust(false))
					sWeaponFitDirty.store(false, std::memory_order_relaxed);
			}
			else if (row >= 7 && row <= 9) {
				VRPose::AdjustCurrentLeftHandMenuPosition(row - 7, direction * 0.002f);
				sLeftHandFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (row >= 10 && row <= 12) {
				VRPose::AdjustCurrentLeftHandMenuRotation(row - 10, direction * 0.2f);
				sLeftHandFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
			}
			else if (!nativeOptions && row == 13) {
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
				sWeaponSaveFailed.store(false, std::memory_order_relaxed);
				sWeaponFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
				sLeftHandFitDirty.store(true, std::memory_order_relaxed); sFitEditedAt.store(GetTickCount64(), std::memory_order_relaxed);
				VRPose::GetCurrentLeftHandMenuAdjust(position, rotation);
				for (int axis = 0; axis < 3; ++axis) {
					VRPose::AdjustCurrentLeftHandMenuPosition(axis, -position[axis]);
					VRPose::AdjustCurrentLeftHandMenuRotation(axis, -rotation[axis]);
				}
			}
#endif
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
            else if(row==8)s.reloadTriggerGrab=!s.reloadTriggerGrab;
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
		if (tab != 3)
			SaveMenuEdit(tab, row);
	}

	void SetDefaults(Settings &s)
	{
		memset(&s, 0, sizeof(s));
		s.renderMode = RenderMode::TrueStereo;
		s.scriptedSceneView = ScriptedSceneView::FollowCam;
		s.hideScriptedArms = false;
		s.aerPhase = AERPhase::AutoCapSync;
		s.stereoSeparationMm = 63.5f;
		s.worldScale = 1.0f;
		s.handGunScale = s.handScale = s.gunScale = 1.f;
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
        s.reloadTriggerGrab = false;
        s.reloadPouch[0]=-.16f;s.reloadPouch[1]=-.55f;s.reloadPouch[2]=.17f;
		s.turning = TurningMode::Smooth;
		s.snapAngle = 30;
	s.smoothTurnPercent = 50;
	s.headBobPercent = 100;
		s.stickJumpCrouch = false;
		s.autoHolster = false;
		s.originalLeftHandGuns = false;
		s.cosmeticSupportGrip = false;
		s.buttonOnlyHinges = false;
		s.aimRecoil = false;
		s.trolleyBodyTurn = true;
        s.trolleyTurnPercent = 100;
        s.trolleyStickPercent = 100;
		s.skipStartupVideo = false;
        s.runInBackground = true;
        s.disableDepthOfField = true;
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

	// Use the same file as the launcher, even after a working-directory change.
	const std::wstring &SettingsPath()
	{
		static const std::wstring path = [] {
			std::wstring exe(32768, L'\0');
			const DWORD count = GetModuleFileNameW(nullptr, &exe[0], static_cast<DWORD>(exe.size()));
			if (!count || count >= exe.size()) return std::wstring{};
			const auto slash = exe.find_last_of(L"\\/", count - 1);
			if (slash == std::wstring::npos) return std::wstring{};
			exe.resize(slash + 1);
			return exe + L"vr_menu_settings.txt";
		}();
		return path;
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

static void RefreshLiveSettings()
{
	sNativeOptionTextDirty.store(true, std::memory_order_release);
	if (!sInitialized) return;
	sHeightOffsetCm.store(sSettings.heightOffsetCm, std::memory_order_relaxed);
	sCrouchHeightOffsetCm.store(sSettings.crouchHeightOffsetCm, std::memory_order_relaxed);
	sHeadBobPercent.store(sSettings.headBobPercent, std::memory_order_relaxed);
	sWorldCollisionActive.store(sSettings.worldCollision, std::memory_order_relaxed);
	sAimRecoil.store(sSettings.aimRecoil, std::memory_order_relaxed);
	sImmersivePickupsActive.store(sSettings.immersivePickups, std::memory_order_relaxed);
	sWeaponAmmoMode.store(sSettings.weaponAmmoMode, std::memory_order_relaxed);
	sWorldItemsMode.store(sSettings.worldItemsMode, std::memory_order_relaxed);
	VestHaptics::Configure(sSettings.vestHaptics, unsigned(sSettings.vestStrength));
}

// Never truncate a working profile if opening, flushing or replacing fails.
static bool WriteSettings(const Settings &s)
{
	static std::mutex writer;
	const std::lock_guard<std::mutex> guard(writer);
	const auto &path = SettingsPath();
	if (path.empty()) return false;
	const auto temporary = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
	FILE *f = nullptr;
	if (_wfopen_s(&f, temporary.c_str(), L"w") || !f) return false;
	fprintf(f, "render_mode=%d\naer_phase=%d\nstereo_separation_mm=%.4f\nworld_scale=%.4f\n",
		(int)s.renderMode, (int)s.aerPhase, s.stereoSeparationMm, s.worldScale);
	fprintf(f, "hand_gun_scale=%.4f\n", s.handGunScale);
    fprintf(f, "gun_scale=%.4f\n", s.gunScale);
    fprintf(f, "hand_scale=%.4f\n", s.handScale);
	fprintf(f, "resolution_scale=%.4f\nresolution_preset=%d\nbrightness=%.4f\nbrightness_correction=%d\nexpanded_visibility=%d\n",
		s.resolutionScale, s.resolutionPreset, s.brightness,
		s.brightnessCorrection ? 1 : 0, s.expandedVisibility ? 1 : 0);
	fprintf(f, "gamepad_head_aim=%d\nleft_dominant_controls=%d\nswap_analog_sticks=%d\n",
		s.gamepadModeNextLaunch ? 1 : 0,
		s.leftHandedMode ? 1 : 0,
		s.swapAnalogSticks ? 1 : 0);
	fprintf(f, "height_offset_cm=%d\n", s.heightOffsetCm);
	fprintf(f, "crouch_height_offset_cm=%d\n", s.crouchHeightOffsetCm);
	fprintf(f, "seated_mode=%d\nworld_collision=%d\n",
		s.seatedMode ? 1 : 0, s.worldCollision ? 1 : 0);
	fprintf(f, "immersive_pickups=%d\n", s.immersivePickups ? 1 : 0);
	fprintf(f, "weapon_ammo_mode=%d\n", static_cast<int>(s.weaponAmmoMode));
	fprintf(f, "world_items_mode=%d\n", static_cast<int>(s.worldItemsMode));
	fprintf(f, "vest_haptics=%d\nvest_strength=%d\n", s.vestHaptics ? 1 : 0, s.vestStrength);
	fprintf(f, "manual_reload=%d\n", s.manualReload ? 1 : 0);
	fprintf(f, "reload_help=%d\n", s.reloadHelp ? 1 : 0);
	fprintf(f, "reload_trigger_grab=%d\n", s.reloadTriggerGrab ? 1 : 0);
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
	fprintf(f, "trolley_turn_percent=%d\n", s.trolleyTurnPercent);
	fprintf(f, "trolley_stick_percent=%d\n", s.trolleyStickPercent);
	fprintf(f, "trolley_body_turn=%d\nskip_startup_video=%d\n", s.trolleyBodyTurn ? 1 : 0, s.skipStartupVideo ? 1 : 0);
    fprintf(f, "run_in_background=%d\n", s.runInBackground ? 1 : 0);
    fprintf(f, "disable_depth_of_field=%d\n", s.disableDepthOfField ? 1 : 0);
    fprintf(f, "aim_recoil=%d\n", s.aimRecoil ? 1 : 0);
    fprintf(f, "button_only_hinges=%d\n", s.buttonOnlyHinges ? 1 : 0);
	fprintf(f, "cosmetic_support_grip=%d\n", s.cosmeticSupportGrip ? 1 : 0);
	fprintf(f, "reticle_style=%d\n", static_cast<int>(s.reticleStyle));
	fprintf(f, "custom_aa=%d\n", static_cast<int>(s.customAA));
	fprintf(f, "hide_scripted_arms=%d\n", s.hideScriptedArms ? 1 : 0);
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
	const bool written = !ferror(f);
	const bool closed = fclose(f) == 0;
	if (written && closed && MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
		return true;
	DeleteFileW(temporary.c_str());
	return false;
}

void Save()
{
	if (!sInitialized) return;
	RefreshLiveSettings();
	if (!VRPose::PracticeRangeSessionActive())
		sSaveFailed.store(!WriteSettings(sSettings), std::memory_order_relaxed);
}

// ManualReloadActive already forces manual interaction in practice. Keep
// the user's next-launch value independent of that runtime override.
void BeginPracticeSettings()
{
	sCampaignSettings = sSettings;
	sSettings.reloadHelp = true;
	sNativeOptionTextDirty.store(true, std::memory_order_release);
}

void RestoreCampaignSettings()
{
	sSettings = sCampaignSettings;
	RefreshLiveSettings();
}

static void SaveMenuEdit(int tab, int row)
{
	if (!VRPose::PracticeRangeSessionActive()) {
		Save();
		return;
	}
	RefreshLiveSettings();
	// Carry explicit restart preferences and the two live options across
	// both range entry routes. Never serialize practice-only overrides.
	auto &saved = sCampaignSettings;
	const auto &s = sSettings;
	if (tab == 1 && row == crouchHeightRow) {
		saved.crouchHeightOffsetCm = s.crouchHeightOffsetCm;
	} else if (tab == 1 && row == heightRow) {
		saved.heightOffsetCm = s.heightOffsetCm;
	} else if (tab == 0 && (row == 2 || row == 3 || row == 7 || row == 9)) {
		saved.resolutionScale = s.resolutionScale;
		saved.resolutionPreset = s.resolutionPreset;
		saved.expandedVisibility = s.expandedVisibility;
	} else if (tab == 1 && (row == 5 || row == 7 || row == 14 || row == originalLeftHandGunsRow
			|| row == buttonOnlyRow || row == recoilRow || row == trolleyTurnRow || row == trolleySensitivityRow || row == trolleyStickRow || row == 13)) {
		saved.seatedMode = s.seatedMode;
		if (row == 13) {
			saved.heightOffsetCm = s.heightOffsetCm;
			saved.crouchHeightOffsetCm = s.crouchHeightOffsetCm;
		}
		saved.leftHandedMode = s.leftHandedMode;
		saved.originalLeftHandGuns = s.originalLeftHandGuns;
		saved.gamepadModeNextLaunch = s.gamepadModeNextLaunch;
		saved.buttonOnlyHinges = s.buttonOnlyHinges;
		saved.aimRecoil = s.aimRecoil;
		saved.trolleyBodyTurn = s.trolleyBodyTurn;
        saved.trolleyTurnPercent = s.trolleyTurnPercent;
        saved.trolleyStickPercent = s.trolleyStickPercent;
	} else if (tab == 5 && (row == 0 || row == 2 || row == 8)) {
		saved.manualReload = s.manualReload;
		saved.reloadTriggerGrab = s.reloadTriggerGrab;
	} else return;
	sSaveFailed.store(!WriteSettings(saved), std::memory_order_relaxed);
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
	if (!SettingsPath().empty() && _wfopen_s(&f, SettingsPath().c_str(), L"r") == 0 && f) {
		ReadInt(f, "render_mode", (int *)&sSettings.renderMode);
		ReadInt(f, "aer_phase", (int *)&sSettings.aerPhase);
		ReadFloat(f, "stereo_separation_mm", &sSettings.stereoSeparationMm);
		ReadFloat(f, "world_scale", &sSettings.worldScale);
        ReadFloat(f, "hand_gun_scale", &sSettings.handGunScale);
        sSettings.worldScale = SizeSetting(sSettings.worldScale, .5f, 2.f);
        sSettings.handScale = sSettings.gunScale = SizeSetting(sSettings.handGunScale, .75f, 1.25f);
        ReadFloat(f, "gun_scale", &sSettings.gunScale);
        ReadFloat(f, "hand_scale", &sSettings.handScale);
        sSettings.gunScale = SizeSetting(sSettings.gunScale, .75f, 1.25f);
        sSettings.handScale = SizeSetting(sSettings.handScale, .75f, 1.25f);
        sSettings.handGunScale = (sSettings.handScale + sSettings.gunScale) * .5f;
		ReadFloat(f, "resolution_scale", &sSettings.resolutionScale);
		ReadInt(f, "resolution_preset", &sSettings.resolutionPreset);
		int customAA = 0;
		ReadInt(f, "custom_aa", &customAA);
		sSettings.customAA = VRSceneAA::MenuMode(VRSceneAA::FromValue(customAA));
		int scriptedSceneView = static_cast<int>(sSettings.scriptedSceneView);
		ReadBool(f, "hide_scripted_arms", &sSettings.hideScriptedArms);
		ReadInt(f, "scripted_scene_view", &scriptedSceneView);
		sSettings.scriptedSceneView = SavedSceneView(scriptedSceneView);
		ReadFloat(f, "brightness", &sSettings.brightness);
		ReadBool(f, "brightness_correction", &sSettings.brightnessCorrection);
		ReadBool(f, "expanded_visibility", &sSettings.expandedVisibility);
		ReadBool(f, "gamepad_head_aim", &sSettings.gamepadModeNextLaunch);
		ReadBool(f, "manual_reload", &sSettings.manualReload);
		ReadBool(f, "reload_help", &sSettings.reloadHelp);
		ReadBool(f, "reload_trigger_grab", &sSettings.reloadTriggerGrab);
		ReadInt(f, "seen_vr_tutorials", &sSettings.seenTutorials);
        ReadFloat(f,"reload_pouch_x",sSettings.reloadPouch);ReadFloat(f,"reload_pouch_y",sSettings.reloadPouch+1);ReadFloat(f,"reload_pouch_z",sSettings.reloadPouch+2);
        const float pouchDefaults[]={-.16f,-.55f,.17f};for(unsigned i=0;i<3;++i)
            if(!std::isfinite(sSettings.reloadPouch[i])||fabsf(sSettings.reloadPouch[i])>1.f)sSettings.reloadPouch[i]=pouchDefaults[i];
		ReadBool(f, "left_dominant_controls", &sSettings.leftHandedMode);
		ReadBool(f, "swap_analog_sticks", &sSettings.swapAnalogSticks);
		float heightCm = 0;
		ReadFloat(f, "height_offset_cm", &heightCm);
		sSettings.heightOffsetCm = PlayerHeight::FromFile(heightCm);
		float crouchCm = 0;
		ReadFloat(f, "crouch_height_offset_cm", &crouchCm);
		sSettings.crouchHeightOffsetCm = PlayerHeight::CrouchFromFile(crouchCm);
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
		ReadBool(f, "skip_startup_video", &sSettings.skipStartupVideo);
        ReadBool(f, "run_in_background", &sSettings.runInBackground);
        ReadBool(f, "disable_depth_of_field", &sSettings.disableDepthOfField);
        ReadInt(f, "trolley_turn_percent", &sSettings.trolleyTurnPercent);
        ReadInt(f, "trolley_stick_percent", &sSettings.trolleyStickPercent);
        ReadBool(f, "trolley_body_turn", &sSettings.trolleyBodyTurn);
        ReadBool(f, "aim_recoil", &sSettings.aimRecoil);
        ReadBool(f, "button_only_hinges", &sSettings.buttonOnlyHinges);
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
	const bool practice = VRPose::PracticeRangeSessionActive();
	sInitialized = true;
	if (!std::isfinite(sSettings.ikShoulderHeightCm)) sSettings.ikShoulderHeightCm = -3.f;
	sSettings.ikShoulderHeightCm = max(-15.f, min(15.f, sSettings.ikShoulderHeightCm));
	if (sSettings.renderMode != RenderMode::AlternateEye)
		sSettings.renderMode = RenderMode::TrueStereo;
	// The input owner and native viewmodel route are fixed for the process.
	// Only the explicit head-aim key can activate this profile.
	sSettings.gamepadMode = !practice && sSettings.gamepadModeNextLaunch;
	sSettings.resolutionScale = max(0.5f, min(2.0f, sSettings.resolutionScale));
	sSettings.resolutionPreset = max(0, min(4, sSettings.resolutionPreset));
	sSettings.headBobPercent = HeadBob::Validated(sSettings.headBobPercent);
	sSettings.trolleyTurnPercent = max(minTrolleyPercent, min(100, sSettings.trolleyTurnPercent));
	sSettings.trolleyStickPercent = max(minTrolleyPercent, min(maxTrolleyPercent, sSettings.trolleyStickPercent));
	sSettings.smoothTurnPercent = max(minSmoothTurnPercent, min(maxSmoothTurnPercent, sSettings.smoothTurnPercent));
	sSettings.equipmentTurnDegrees = std::isfinite(sSettings.equipmentTurnDegrees)
		? max(25.f, min(80.f, sSettings.equipmentTurnDegrees)) : 55.f;
	if (practice) {
		BeginPracticeSettings();
		FILE* marker = nullptr;
		if (fopen_s(&marker, rangeTutorialPath, "rb") == 0 && marker) {
			if (fgetc(marker) == '1')
				sSettings.seenTutorials |= VRTutorials::Bit(VRTutorials::Tip::FiringRange);
			fclose(marker);
		}
	}
	sAppliedResolutionScale = sSettings.resolutionScale;
	LogInfo("VR resolution: startup scale latched=%.4f preset=%d\n",
		sAppliedResolutionScale, sSettings.resolutionPreset);
	sAppliedExpandedVisibility = sSettings.expandedVisibility;
	sAppliedManualReload = sSettings.manualReload;
	sAppliedSeatedMode = sSettings.seatedMode;
	sAppliedLeftHandedMode = sSettings.leftHandedMode;
	sAppliedOriginalLeftHandGuns = sSettings.originalLeftHandGuns;
	sHeightOffsetCm.store(sSettings.heightOffsetCm, std::memory_order_relaxed);
	sCrouchHeightOffsetCm.store(sSettings.crouchHeightOffsetCm, std::memory_order_relaxed);
	sHeadBobPercent.store(sSettings.headBobPercent, std::memory_order_relaxed);
	sWorldCollisionActive.store(sSettings.worldCollision, std::memory_order_relaxed);
	sAimRecoil.store(sSettings.aimRecoil, std::memory_order_relaxed);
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
int HeightOffsetCm() { return sHeightOffsetCm.load(std::memory_order_relaxed); }
int CrouchHeightOffsetCm() { return sCrouchHeightOffsetCm.load(std::memory_order_relaxed); }
int HeadBobPercent() { return sHeadBobPercent.load(std::memory_order_relaxed); }
bool AimRecoilActive() { return sAimRecoil.load(std::memory_order_relaxed); }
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
		sSettings.handGunScale = defaults.handGunScale;
        sSettings.handScale = defaults.handScale;
        sSettings.gunScale = defaults.gunScale;
		sSettings.brightness = defaults.brightness;
		sSettings.brightnessCorrection = defaults.brightnessCorrection;
		sSettings.expandedVisibility = defaults.expandedVisibility;
		sSettings.customAA = defaults.customAA;
		sSettings.scriptedSceneView = defaults.scriptedSceneView;
		sSettings.hideScriptedArms = defaults.hideScriptedArms;
		break;
	case 1:
		sSettings.gamepadModeNextLaunch = defaults.gamepadModeNextLaunch;
		sSettings.leftHandedMode = defaults.leftHandedMode;
		sSettings.swapAnalogSticks = defaults.swapAnalogSticks;
		sSettings.seatedMode = defaults.seatedMode;
		sSettings.heightOffsetCm = defaults.heightOffsetCm;
		sSettings.crouchHeightOffsetCm = defaults.crouchHeightOffsetCm;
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
		sSettings.buttonOnlyHinges = defaults.buttonOnlyHinges;
		sSettings.aimRecoil = defaults.aimRecoil;
		sSettings.trolleyBodyTurn = defaults.trolleyBodyTurn;
        sSettings.trolleyTurnPercent = defaults.trolleyTurnPercent;
        sSettings.trolleyStickPercent = defaults.trolleyStickPercent;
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
        sSettings.reloadTriggerGrab=defaults.reloadTriggerGrab;
        memcpy(sSettings.reloadPouch,defaults.reloadPouch,sizeof(sSettings.reloadPouch));
        break;
#endif
	}
}

void ResetCurrentCategory()
{
	ResetCategory(sCurrentTab);
	Save();
}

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
int ControllerCalibrationRole() {
    if(sCalibration.load(std::memory_order_acquire)!=Calibration::Match || !CalibrationPreviewReady())return -1;
    const int target=sCalibrationRow.load(std::memory_order_relaxed);
    return (target==1)!=LeftHandedActive()?1:0;
}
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
// Descriptions follow the native command IDs, even when the visible rows scroll.
static constexpr NativeOptionText kNativeOptions[6][nativeRowCapacity] = {
    { // Picture
        {"RENDER MODE", "TRUE STEREO DRAWS BOTH EYES EACH FRAME.", "AER ALTERNATES EYES TO REDUCE GPU LOAD."},
        {"STEREO SEPARATION", "SET THE DISTANCE BETWEEN THE TWO VIEWS.", "USE YOUR EYE SPACING IN MILLIMETERS."},
        {"RESOLUTION SCALE", "FINE-TUNE THE RESOLUTION OF EACH EYE.", "HIGHER VALUES ADD DETAIL AND GPU LOAD."},
        {"RESOLUTION PRESET", "CHOOSE A RESOLUTION FOR BOTH EYES.", "LOWER PRESETS CAN IMPROVE FRAME RATE."},
        {"WORLD SCALE", "HIGHER VALUES MAKE THE WORLD LARGER.", "YOUR HANDS AND GUNS KEEP THEIR SIZE."},
        {"BRIGHTNESS", "LIGHTEN OR DARKEN THE SCENE.", "THIS ALSO CHANGES METRO'S GAMMA SLIDER."},
        {"ENHANCED BLACKS", "DEEPEN DARK AREAS FOR MORE CONTRAST", "IN THE HEADSET."},
        {"EXPANDED VISIBILITY", "KEEP MORE SCENERY VISIBLE AT THE EDGES.", "THIS CAN INCREASE GPU LOAD."},
        {"ANTI-ALIASING", "SMOOTH JAGGED EDGES. FXAA USES ONE FRAME.", "TEMPORAL AA BLENDS SEVERAL FRAMES."},
        {"RESTORE PICTURE DEFAULTS", "RESET THE SETTINGS ON THE PICTURE PAGE.", nullptr},
        {"SCRIPTED SCENE VIEW", "CHOOSE HOW THE CAMERA MOVES IN STORY", "SCENES. FREE LOOK KEEPS THE HORIZON LEVEL."},
        {"HAND AND GUN SIZE", "MOVE BOTH SIZES TOGETHER.", "THE VALUE SHOWS THEIR AVERAGE."},
        {"GUN SIZE", "RESIZE THE HELD GUN AROUND THE GRIP.", "YOUR HANDS STAY THE SAME SIZE."},
        {"HAND SIZE", "RESIZE BOTH HANDS AND ARMS.", "KEEP CLOSE TO GUN SIZE FOR A NATURAL GRIP."},
        {"HIDE SCRIPTED ARMS AND GUNS", "HIDE YOUR ARMS AND WEAPONS DURING", "STORY SCENES IN EITHER HAND MODE."},
    },
    { // Controls
        {"TURNING", "TURN CONTINUOUSLY WITH THE STICK OR", "ROTATE IN FIXED STEPS WITH SNAP."},
        {"SNAP ANGLE", "SET HOW FAR EACH SNAP TURN ROTATES YOU.", "ONLY APPLIES TO SNAP TURNING."},
        {"SWAP STICKS", "SWAP THE MOVEMENT AND TURNING STICKS.", "YOUR DOMINANT HAND STAYS THE SAME."},
        {}, // Retired command
        {}, // Retired command
        {"SEATED MODE", "PLAY SEATED WITHOUT PHYSICAL CROUCH.", "LEAVE OFF IF YOU PLAY STANDING UP."},
        {"WORLD COLLISION", "LET NEARBY WALLS AND OBJECTS STOP", "YOUR VIRTUAL HANDS AND HELD ITEMS."},
        {"LEFT DOMINANT", "USE THE LEFT HAND AS YOUR MAIN HAND.", "SWAP STICKS IS A SEPARATE SETTING."},
        {"IMMERSIVE PICKUPS", "USE YOUR HANDS TO PICK UP LOOSE ITEMS,", "SWAP EQUIPMENT AND MOVE BODIES."},
        {"DROPPED WEAPON AMMO", "CHOOSE WHETHER GRABBING A DROPPED GUN", "ALSO COLLECTS ITS SPARE AMMO."},
        {"WORLD ITEMS", "CARRY SUPPLIES TO YOUR CHEST OR USE", "QUICK GRIP TO COLLECT THEM WITH A TAP."},
        {"BHAPTICS VEST", "SEND VIBRATION EFFECTS TO A PAIRED", "VEST. KEEP BHAPTICS PLAYER RUNNING."},
        {"VEST STRENGTH", "SET THE STRENGTH OF VEST EFFECTS.", "CONTROLLER VIBRATION STAYS THE SAME."},
        {"RESTORE CONTROL DEFAULTS", "RESET THE SETTINGS ON THE CONTROLS PAGE.", nullptr},
        {"GAMEPAD MODE", "USE A GAMEPAD AND LOOK TO AIM INSTEAD", "OF USING TRACKED CONTROLLERS."},
        {"RECENTER", "FACE FORWARD AND SELECT THIS TO CENTER", "THE VIEW ON YOUR CURRENT POSITION."},
        {"CAPTURE NOW", "RECORD THE ISSUE USING THE DIAGNOSTIC", "MODE SELECTED IN THE VR LAUNCHER."},
        {"SMOOTH TURN SENSITIVITY", "SET HOW FAST THE STICK ROTATES YOU", "WHEN SMOOTH TURNING IS SELECTED."},
        {"JUMP / CROUCH", "USE FACE BUTTONS OR THE TURNING STICK.", "PUSH UP TO JUMP AND DOWN TO CROUCH."},
        {"AUTO HOLSTER", "STOW YOUR WEAPON WHEN YOU RELEASE", "GRIP ON YOUR MAIN CONTROLLER."},
        {"ORIGINAL LEFT-HAND GUN MODELS", "KEEP SUPPORTED MODELS IN THEIR ORIGINAL", "ORIENTATION DURING LEFT-HANDED PLAY."},
        {"COSMETIC TWO-HAND GRIP", "SHOW THE SUPPORT HAND ON THE MODEL", "WHILE ONLY THE MAIN HAND SETS DIRECTION."},
        {"HEAD BOB", "SET HOW MUCH THE VIEW MOVES WITH EACH", "FOOTSTEP. CHOOSE OFF FOR A STEADIER VIEW."},
        {"BUTTON-ONLY OPEN / CLOSE", "DISABLE OPEN AND CLOSE GESTURES FOR", "THE REVOLVER AND DUPLET. USE THE BUTTON."},
        {"TROLLEY BODY TURN", "TURN WITH BOTH HANDS TO STEER THE SEAT.", "YOU CAN STILL USE THE TURN STICK."},
        {"TROLLEY TURN SENSITIVITY", "100% FOLLOWS YOUR HANDS IMMEDIATELY.", "LOWER TO SMOOTH THE SAME TURN."},
        {"TROLLEY STICK SPEED", "ADJUST HOW FAST THE STICK TURNS THE SEAT.", "100% IS THE ORIGINAL SPEED."},
        {"RECOIL CONTROL", "TWO-HANDED HALVES KICK WITH A SUPPORT GRIP.", "AIM DOWN SIGHTS HALVES IT WHEN AIMING."},
        {"HEIGHT ADJUSTMENT", "RAISE OR LOWER YOUR VIEW WITH MOTION", "CONTROLS. 0 CM RESTORES NORMAL HEIGHT."},
        {"CROUCH HEIGHT", "EXTRA HEIGHT WHEN USING THE CROUCH", "BUTTON. LOWER TO REACH THE FLOOR."},
    },
    { // UI
        {"RETICLE", "SHOW OR HIDE THE ON-SCREEN AIMING MARK.", nullptr},
        {"RETICLE YAW", "MOVE THE AIMING MARK LEFT OR RIGHT.", nullptr},
        {"RETICLE PITCH", "MOVE THE AIMING MARK UP OR DOWN.", nullptr},
        {"RETICLE SIZE", "MAKE THE AIMING MARK LARGER OR SMALLER.", nullptr},
        {"AMMO COUNTER", "SHOW OR HIDE THE ON-SCREEN AMMO COUNT.", nullptr},
        {"RETICLE STYLE", "CHOOSE THE CLASSIC MARK OR A CROSS.", nullptr},
        {"REFLEX BRIGHTNESS", "ADJUST THE GLOW OF THE REFLEX SIGHT.", "SET IT TO OFF TO HIDE THE GLOW."},
        {"RESTORE UI DEFAULTS", "RESET THE SETTINGS ON THE UI PAGE.", nullptr},
        {"PREVIEW UI IN GAME", "ADJUST THE AIMING MARK WHILE LOOKING", "AT THE GAME. CHANGES APPEAR LIVE."},
    },
    { // Calibration
        {}, {}, {}, {}, {}, {}, {}, // Retired gun adjustment commands
        {"LEFT HAND POSITION X", "MOVE THE LEFT HAND LEFT OR RIGHT.", nullptr},
        {"LEFT HAND POSITION Y", "MOVE THE LEFT HAND UP OR DOWN.", nullptr},
        {"LEFT HAND POSITION Z", "MOVE THE LEFT HAND CLOSER TO YOU", "OR FARTHER AWAY."},
        {"LEFT HAND PITCH", "TILT THE LEFT HAND UP OR DOWN.", nullptr},
        {"LEFT HAND YAW", "TURN THE LEFT HAND LEFT OR RIGHT.", nullptr},
        {"LEFT HAND ROLL", "ROTATE THE LEFT HAND AT THE WRIST.", nullptr},
        {}, // Retired command
        {"RESET HAND FIT", "RESTORE THE DEFAULT FIT FOR BOTH", "HANDS, EMPTY AND ARMED."},
        {"RESTORE ALL VR DEFAULTS", "RESET SETTINGS ACROSS ALL VR PAGES.", "THIS AFFECTS MORE THAN CALIBRATION."},
        {"CALIBRATE LEFT HAND", "ALIGN THE LEFT HAND WITH YOUR", "CONTROLLER, EMPTY OR ARMED."},
        {"PREVIEW HAND FIT", "FINE-TUNE EACH HAND DURING PLAY.", "YOUR CHANGES SAVE AUTOMATICALLY."},
        {"RIGHT HAND POSITION X", "MOVE THE RIGHT HAND LEFT OR RIGHT.", nullptr},
        {"RIGHT HAND POSITION Y", "MOVE THE RIGHT HAND UP OR DOWN.", nullptr},
        {"RIGHT HAND POSITION Z", "MOVE THE RIGHT HAND CLOSER TO YOU", "OR FARTHER AWAY."},
        {"RIGHT HAND PITCH", "TILT THE RIGHT HAND UP OR DOWN.", nullptr},
        {"RIGHT HAND YAW", "TURN THE RIGHT HAND LEFT OR RIGHT.", nullptr},
        {"RIGHT HAND ROLL", "ROTATE THE RIGHT HAND AT THE WRIST.", nullptr},
        {}, // Retired one-time match
        {"CALIBRATE RIGHT HAND", "ALIGN THE RIGHT HAND WITH YOUR", "CONTROLLER, EMPTY OR ARMED."},
    },
    { // Body
        {"MOVE BODY ITEMS", "GRAB AN ITEM AND MOVE IT INTO PLACE.", "PRESS GRIP AGAIN TO SAVE ITS POSITION."},
        {"RESET BODY ITEM LOCATIONS", "RESTORE ORIGINAL ITEM POSITIONS.", "GRAB AREA SIZES STAY THE SAME."},
        {"RESIZE BODY GRAB AREAS", "CHANGE HOW CLOSE A HAND NEEDS TO BE", "TO GRAB EQUIPMENT ON YOUR BODY."},
        {"RESET BODY GRAB AREAS", "RESTORE THE ORIGINAL GRAB AREA SIZES.", "ITEM POSITIONS STAY THE SAME."},
        {"BODY TURN ANGLE", "SET HOW FAR YOU CAN TURN YOUR HEAD", "BEFORE YOUR GEAR FOLLOWS."},
        {"IK ARMS", "SHOW VIRTUAL ARMS THAT FOLLOW YOUR", "HANDS. REQUIRED FOR ARM MOUNTS."},
        {"SHOULDER HEIGHT", "RAISE OR LOWER THE POINT WHERE YOUR", "VIRTUAL ARMS MEET YOUR SHOULDERS."},
        {"ITEM PLACEMENT", "CHOOSE WHERE TO MOUNT THE NEXT ITEM", "YOU MOVE. ARM MOUNTS NEED IK ARMS."},
        {"SHOW GRAB AREAS", "SHOW THE AREAS WHERE YOUR HANDS CAN", "GRAB EQUIPMENT ON YOUR BODY."},
        {"RESTORE BODY DEFAULTS", "RESET ARM, TURNING AND DISPLAY OPTIONS.", "KEEP ITEM POSITIONS AND GRAB AREA SIZES."},
    },
    { // Reload
        {"MANUAL RELOAD", "USE HAND MOTIONS FOR RELOADING.", "TURN OFF FOR BUTTON-ONLY RELOADING."},
        {"RELOAD HELP", "SHOW THE NEXT STEP ON SCREEN DURING", "A MANUAL RELOAD."},
        {"RESTORE RELOAD DEFAULTS", "RESET RELOAD OPTIONS AND POUCH SETTINGS.", nullptr},
        {"RANGE WEAPON", "MOVE LEFT OR RIGHT TO BROWSE THE LIST.", "CONFIRM TO TRY YOUR SELECTION."},
        {"RANGE ATTACHMENT", "BROWSE AVAILABLE ATTACHMENTS WITH LEFT", "OR RIGHT AND CONFIRM YOUR CHOICE."},
        {"REFILL RESERVE", "TOP UP SPARE AMMO FOR RANGE PRACTICE.", nullptr},
        {"EMPTY WEAPON", "START WITH AN EMPTY WEAPON TO PRACTICE", "RELOADING AT THE RANGE."},
        {"FIRING RANGE", "RESTART METRO IN THE PRACTICE RANGE.", "YOUR CAMPAIGN SAVE STAYS SEPARATE."},
        {"TRIGGER RELOAD GRABS", "USE SUPPORT TRIGGER INSTEAD OF GRIP.", "HOLD GRIP FOR MILITARY AMMO."},
    },
};
static constexpr int kNativeOptionCounts[] = {ARRAYSIZE(pictureOrder), nativeRowCapacity, 9, CalibrationRows::Capacity, 10, 9};
static std::atomic<int> sNativeScrollStart[ARRAYSIZE(kNativeOptionCounts)]{};

static bool ShowCaptureRow() {
    return VRDiagnostics::CaptureAvailable() && (!VRPose::IsNativeMainMenuActive() ||
        VRDiagnostics::SessionMode() == VRDiagnostics::Mode::FramePacing);
}

static int NativeOptionCount(int tab) {
    if (tab == 1)
        return static_cast<int>(ARRAYSIZE(controlOrder)) +
            (ShowCaptureRow() ? 1 : 0) - (VRPose::IsNativeMainMenuActive() ? 1 : 0);
    if (tab == 5 && !VRPose::PracticeRangeAtBooth())
        return 4;
    if(VRPose::IsNativeMainMenuActive()){
        if(tab==2)return 8;
    }
    if(tab==3)return CalibrationRows::Count;
    return kNativeOptionCounts[tab];
}

static int NativeOptionRowAt(int tab,int index) {
    switch (tab) {
    case 0: return pictureOrder[index];
    case 1:
        if (ShowCaptureRow()) {
            if (!index) return captureRow;
            --index;
        }
        if (VRPose::IsNativeMainMenuActive()) {
            // Recenter only makes sense in gameplay. Keep Reset at the end.
            if (index == ARRAYSIZE(controlOrder) - 2) return 13;
        }
        return controlOrder[index];
    case 2:
        if (!VRPose::IsNativeMainMenuActive()) {
            if (!index) return 8; // Preview UI in Game
            --index;
        }
        return uiOrder[index];
    case 3: return CalibrationRows::Order[index];
    case 4: return bodyOrder[index];
    case 5: return index == 3 && !VRPose::PracticeRangeAtBooth() ? 2 : reloadOrder[index];
    default: return index;
    }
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
    return ParseNativeOption(id,tab,row) && !(tab == 1 && (row == 3 || row == 4))
        && !(tab == 3 && CalibrationRows::Retired(row));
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
    return tab == 1 && option == captureRow ? VRDiagnostics::CaptureAction() : kNativeOptions[tab][option].title;
}

bool NativeTitleAboveNotice(const char* title) {
    // This title and the restart notice together exceed the column width.
    return title == kNativeOptions[1][originalLeftHandGunsRow].title;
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

const NativeOptionText* NativeOptionDescription(const char* label) {
    int tab=0, row=0;
    if (!ParseNativeOptionLabel(label,tab,row)) return nullptr;
    if (tab==5 && row==7 && VRPose::PracticeRangeAtBooth()) {
        static constexpr NativeOptionText exitRange = {
            "FIRING RANGE", "LEAVE THE PRACTICE RANGE AND RETURN", "TO THE MAIN MENU."};
        return &exitRange;
    }
    return &kNativeOptions[tab][row];
}

// Test the resolved row after the edit. Stop at numeric limits instead
// of saving the same settings repeatedly. Switches and actions stay single-step.
static bool RepeatNativeAdjustment(int tab, int row, int direction) {
    const auto& s = sSettings;
    const auto room = [direction](float value, float low, float high) {
        return direction > 0 ? value < high : value > low;
    };
    switch (tab) {
    case 0:
        if (row == 1) return room(s.stereoSeparationMm, 40, 90);
        if (row == 2) return room(s.resolutionScale, .5f, 2);
        if (row == 3) return room(float(s.resolutionPreset), 0, 4);
        if (row == 4) return room(s.worldScale, .5f, 2);
        if (row == handGunScaleRow) return room(s.handScale, .75f, 1.25f) && room(s.gunScale, .75f, 1.25f);
        if (row == handScaleRow) return room(s.handScale, .75f, 1.25f);
        if (row == gunScaleRow) return room(s.gunScale, .75f, 1.25f);
        if (row == 5) return room(s.brightness, 0, 1);
        break;
    case 1:
        if (row == heightRow) return room(float(s.heightOffsetCm), -PlayerHeight::LimitCm, PlayerHeight::LimitCm);
        if (row == crouchHeightRow) return room(float(s.crouchHeightOffsetCm), PlayerHeight::CrouchMinCm, PlayerHeight::CrouchMaxCm);
        if (row == 12) return room(float(s.vestStrength), 0, 100);
        if (row == trolleySensitivityRow || row == trolleyStickRow)
            return room(float(row == trolleyStickRow ? s.trolleyStickPercent : s.trolleyTurnPercent), minTrolleyPercent, row == trolleyStickRow ? maxTrolleyPercent : 100);
        if (row == smoothTurnRow)
            return room(float(s.smoothTurnPercent), minSmoothTurnPercent, maxSmoothTurnPercent);
        break;
    case 2:
        if (row == 1 || row == 2) return room(s.hudPosition[row-1], -1, 1);
        if (row == 3) return room(s.hudSize, .25f, 2);
        if (row == 6) return room(float(s.reflexBrightness), 0, 200);
        break;
    case 3: return CalibrationRows::Axis(row);
    case 4:
        if (row == 4) return room(s.equipmentTurnDegrees, 25, 80);
#if defined(METRO_IK_ARMS)
        if (row == 6) return room(s.ikShoulderHeightCm, -15, 15);
#endif
        break;
    }
    return false;
}

bool AdjustNativeOption(const char *label,int direction,bool& repeatable) {
    repeatable = false;
    int tab=0,row=0;
    if (!ParseNativeOptionLabel(label,tab,row)) return false;
    constexpr unsigned pictureRows = 0x1ff | (1u << hideScriptedArmsRow) | (1u << scriptedSceneViewRow) | (1u << handGunScaleRow) | (1u << handScaleRow) | (1u << gunScaleRow);
    constexpr unsigned adjustable[]={pictureRows,0x5fe7 | (1u << smoothTurnRow) | (1u << stickJumpRow)
        | (1u << autoHolsterRow) | (1u << originalLeftHandGunsRow) | (1u << cosmeticGripRow) | (1u << headBobRow) | (1u << buttonOnlyRow) | (1u << trolleyTurnRow) | (1u << trolleySensitivityRow) | (1u << trolleyStickRow) | (1u << recoilRow) | (1u << heightRow) | (1u << crouchHeightRow),0x27f,CalibrationRows::AxisMask,0xf0,0x11b};
    if (!(adjustable[tab]&(1u<<row))) return false;
    Initialize();
    Adjust(tab,row,direction,false,true);
    repeatable = RepeatNativeAdjustment(tab,row,direction);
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

// A failed write is retried only on request or after a new edit. A held
// stick or the per-frame update must never spin on a read-only file.
static std::atomic<bool>& SaveFailure(int row) {
    return sHandSaveFailed[row>=18];
}
static void SaveFit(int row) {
    const bool saved=VRPose::SaveHandFit(row<18);
    SaveFailure(row).store(!saved,std::memory_order_relaxed);
    sNativeOptionTextDirty.store(true,std::memory_order_release);
    ++sCalibrationRevision;
    LogInfo("VRMenu: fit row %d save (%s)\n",row,saved?"ok":"FAILED");
}

static bool FitSaveFailed(int row) {
    return CalibrationRows::Axis(row)&&SaveFailure(row).load(std::memory_order_relaxed);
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
    if (tab==3&&FitSaveFailed(row)) {
        SaveFit(row);
        return true;
    }
    if (tab==3&&(row==CalibrationRows::CalibrateLeft||row==CalibrationRows::CalibrateRight)) {
        StartCalibration(Calibration::Match,row==CalibrationRows::CalibrateLeft?1:2);
        return true;
    }
    if (tab==3&&row==CalibrationRows::Preview) {
        StartCalibration(Calibration::HandFit,LeftHandedActive()?7:18);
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
    format(0,handGunScaleRow,L"%.3f X",s.handGunScale);
    format(0,gunScaleRow,L"%.2f X",s.gunScale);
    format(0,handScaleRow,L"%.2f X",s.handScale);
    format(0,5,L"%.0f%%",s.brightness*100);
    toggle(0,6,s.brightnessCorrection);
    toggle(0,7,s.expandedVisibility);
    restart(0,7,ExpandedVisibilityChangePending());
    toggle(0,hideScriptedArmsRow,s.hideScriptedArms);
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
    format(1,heightRow,s.heightOffsetCm > 0 ? L"+%d CM" : L"%d CM",s.heightOffsetCm);
    format(1,crouchHeightRow,s.crouchHeightOffsetCm > 0 ? L"+%d CM" : L"%d CM",s.crouchHeightOffsetCm);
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
    toggle(1,buttonOnlyRow,s.buttonOnlyHinges);
    label(1,recoilRow,s.aimRecoil ? L"AIM DOWN SIGHTS" : L"TWO-HANDED");
    toggle(1,trolleyTurnRow,s.trolleyBodyTurn);
    format(1,trolleySensitivityRow,L"%d%%",s.trolleyTurnPercent);
    format(1,trolleyStickRow,L"%d%%",s.trolleyStickPercent);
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
    for(int start:{7,18}) {
        VRPose::GetHandFit(start==7,position,rotation);
        for(int axis=0;axis<3;++axis){
            format(3,start+axis,L"%.1f CM",position[axis]*100);
            format(3,start+axis+3,L"%.1f DEG",rotation[axis]);
        }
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
    toggle(5,8,s.reloadTriggerGrab);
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
    if ((tab==2&&row==8)||(tab==3&&(row==CalibrationRows::CalibrateLeft
        ||row==CalibrationRows::CalibrateRight||row==CalibrationRows::Preview))) {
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
    if (restartNotice && tab==3 && FitSaveFailed(row))
        *restartNotice="SAVE FAILED - A RETRY";
    else if (restartNotice && restart!=RestartNotice::None)
        *restartNotice=sSaveFailed.load(std::memory_order_relaxed) ? "SAVE FAILED" :
            restart==RestartNotice::Pending?"REQUIRES RESTART!":"REQUIRES RESTART";
    if (!text[0]) value[0]='\0';
    else if (tab==5 && row==7) sprintf_s(value,"%ls",text);
    else sprintf_s(value,"<  %ls  >",text);
    ReleaseSRWLockShared(&sNativeOptionTextLock);
    return true;
}

void CalibrationPreviewText(const char*& title,const char*& instruction,char (&value)[64]) {
    const auto mode=sCalibration.load(std::memory_order_acquire);
    const int row=sCalibrationRow.load(std::memory_order_relaxed);
    title=kNativeOptions[mode==Calibration::UI?2:3][mode==Calibration::Match?16:row].title;
    instruction=sCalibrationMessage.load(std::memory_order_relaxed);
    value[0]='\0';
    if(mode==Calibration::Match){
        title=row==1?"ALIGN LEFT HAND":"ALIGN RIGHT HAND";
        if(!instruction)instruction=VRPose::CalibrationWeaponPoseLocked()
            ?"ALIGN WITH FROZEN GRIP OR PALM. RIGHT A SAVE   RIGHT B CANCEL"
            :"LEFT STICK SWITCH HAND   RIGHT A FREEZE   RIGHT B CANCEL";
        return;
    }
    if(mode==Calibration::HandFit && FitSaveFailed(row))
        instruction="SAVE FAILED   A RETRY   B DONE";
    if(!instruction) {
        if(mode==Calibration::HandFit && CalibrationRows::Axis(row))
            instruction="LEFT STICK SELECT   RIGHT STICK ADJUST   AUTO-SAVE   B DONE";
        else if(mode==Calibration::HandFit)
            instruction="LEFT STICK SELECT   A RESET   B DONE";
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

static void SavePendingFits() {
    sFitEditedAt.store(0,std::memory_order_relaxed);
#if !defined(METRO_CONTROLLER_GRIP_HANDS)
    if(sWeaponFitDirty.exchange(false,std::memory_order_relaxed))
        sWeaponSaveFailed.store(!VRPose::SaveCurrentWeaponMenuAdjust(true));
    if(sLeftHandFitDirty.exchange(false,std::memory_order_relaxed))VRPose::SaveCurrentLeftHandMenuAdjust();
#endif
    for(int i=0;i<2;++i)if(sHandDirty[i].exchange(false))SaveFit(i?18:7);
}

static void SaveSettledFits() {
    const ULONGLONG edited=sFitEditedAt.load(std::memory_order_relaxed);
    if(edited&&GetTickCount64()-edited>=1000)SavePendingFits();
}

static void CloseCalibration() {
    // B Done must also persist the last edit made inside the debounce interval.
    if(sCalibration.load(std::memory_order_acquire)==Calibration::HandFit)
        SavePendingFits();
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
        if(!VRPose::ResumeCalibrationIfReady()){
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
        const bool locked=VRPose::CalibrationWeaponPoseLocked();
        int selected=sCalibrationRow.load(std::memory_order_relaxed);
        if(fabsf(leftY)<.55f)sLeftYLatched=false;
        else if(!sLeftYLatched&&!locked){
            selected=selected==1?2:1;
            sCalibrationRow.store(selected,std::memory_order_relaxed);
            sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
            sLeftYLatched=true;
            ++sCalibrationRevision;
        }
        if(activated){
            const auto target=static_cast<VRPose::CalibrationTarget>(selected);
            if(locked){
                if(VRPose::SaveMatchedWeaponPose(target)){
                    sHandDirty[selected-1].store(false);
                    sHandSaveFailed[selected-1].store(false);
                    sNativeOptionTextDirty.store(true,std::memory_order_release);
                    CloseCalibration();
                    return true;
                }
                sCalibrationMessage.store("COULD NOT SAVE. CHECK THE FIT AND TRY AGAIN.",std::memory_order_relaxed);
            }else if(VRPose::LockCalibrationWeaponPose(target))
                sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
            else sCalibrationMessage.store("FREE THIS HAND OR HOLD ONE-HANDED. A RETRY   B CANCEL",std::memory_order_relaxed);
            ++sCalibrationRevision;
        }
        return true;
    }
    const int tab=mode==Calibration::UI?2:3;
    int row=sCalibrationRow.load(std::memory_order_relaxed);
    if(fabsf(leftY)<.55f)sLeftYLatched=false;
    else if(!sLeftYLatched){
        if (tab == 2) {
            // Traverse UI preview settings in the same order as the list.
            constexpr int count = ARRAYSIZE(uiOrder);
            for (int i = 0; i < count; ++i) {
                if (uiOrder[i] != row) continue;
                row = uiOrder[(i + (leftY > 0 ? count - 1 : 1)) % count];
                break;
            }
        } else row = CalibrationRows::NextPreview(row,leftY>0?-1:1);
        sCalibrationRow.store(row,std::memory_order_relaxed);
        sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
        sLeftYLatched=true;
        ++sCalibrationRevision;
    }
    const bool horizontal=fabsf(rightX)>=.55f;
    const int direction=rightX>0?1:-1;
    const bool repeatable=tab==2?((row>=1&&row<=3)||row==6):CalibrationRows::Axis(row);
    const bool first=horizontal&&(!sRightXLatched||direction!=sRightXDirection);
    const auto now=horizontal?GetTickCount64():0;
    const bool adjust=first||(horizontal&&repeatable&&now>=sRightXRepeatAt);
    if(adjust){
        sRightXDirection=direction;
        sRightXRepeatAt=now+(first?250:55);
    }
    sRightXLatched=horizontal;
    constexpr unsigned adjustable[]={0x3f,CalibrationRows::AxisMask};
    if(activated||(adjust&&(adjustable[tab-2]&(1u<<row)))){
        if(tab==3&&activated&&FitSaveFailed(row)){
            sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
            SaveFit(row);
        }else {
            Adjust(tab,row,activated||rightX>0?1.f:-1.f,activated,true);
            sCalibrationMessage.store(nullptr,std::memory_order_relaxed);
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
