#pragma once
#include "VRSceneAntialiasing.h"

// Persistent state and input ownership for the in-game VR menu.  Rendering
// deliberately lives in HackerContext so it can share the already-proven
// stereo overlay path; this module owns settings and controller semantics.

namespace VRMenu {

enum class RenderMode {
	TrueStereo = 0,
	AlternateEye = 1,
	Monoscopic = 2,
};

enum class AERPhase {
	LeftFirst = 0,
	RightFirst = 1,
	AutoCapSync = 2,
};

// Values 1 and 2 belong to the suspended Head Look and 2D Screen trials.
enum class ScriptedSceneView { Current = 0, HeadLook = 1, Screen = 2, FreeLook = 3, FollowCam = 4 };

inline ScriptedSceneView SavedSceneView(int value)
{
	return value == int(ScriptedSceneView::FreeLook) || value == int(ScriptedSceneView::FollowCam)
        ? ScriptedSceneView(value) : ScriptedSceneView::Current;
}

inline bool TracksSceneView(ScriptedSceneView view)
{
    return view == ScriptedSceneView::FreeLook || view == ScriptedSceneView::FollowCam;
}

inline ScriptedSceneView NextSceneView(ScriptedSceneView view, bool forward)
{
    if (view == ScriptedSceneView::FreeLook) return forward ? ScriptedSceneView::FollowCam : ScriptedSceneView::Current;
    if (view == ScriptedSceneView::FollowCam) return forward ? ScriptedSceneView::Current : ScriptedSceneView::FreeLook;
    return forward ? ScriptedSceneView::FreeLook : ScriptedSceneView::FollowCam;
}

enum class TurningMode {
	Smooth = 0,
	Snap = 1,
};

enum class ReticleStyle {
	Classic = 0,
	Cross = 1,
};

enum class PickupMode {
	Immersive = 0,
	Grip = 1,
};

constexpr PickupMode ReadPickupModeValue(int value, PickupMode fallback)
{
	switch (value) {
	case 0:
	case 2: // Older settings used 2 for Both.
		return PickupMode::Immersive;
	case 1:
		return PickupMode::Grip;
	default:
		return fallback;
	}
}

struct Settings {
	RenderMode renderMode;
	ScriptedSceneView scriptedSceneView;
	bool hideScriptedArms;
	AERPhase aerPhase;
	float stereoSeparationMm;
	float worldScale;
	float resolutionScale;
	int resolutionPreset;
	float brightness;
	bool brightnessCorrection;
	bool expandedVisibility;
	bool gamepadMode;
	bool gamepadModeNextLaunch;
	bool manualReload;
	bool reloadHelp;
    float reloadPouch[3];
	bool leftHandedMode;
	bool swapAnalogSticks;
	TurningMode turning;
	int snapAngle;
	int smoothTurnPercent;
	bool stickJumpCrouch;
	bool autoHolster;
	bool originalLeftHandGuns;
	bool cosmeticSupportGrip;
	float equipmentTurnDegrees;
	bool ikArms;
	// Draw the tested grab volumes of body and backpack items during play.
	bool showGrabAreas;
	float ikShoulderHeightCm;
	float weaponPosition[3];
	float weaponRotation[3];
	bool reticleEnabled;
	bool ammoCounterEnabled;
	float hudPosition[3];
	float hudSize;
	// Self-lit reflex/holographic reticle brightness, percent. 0 = the game's
	// own (scene-lit) reticle; 100 = default self-lit dot.
	int reflexBrightness;
	// TEMPORARY A/B switch for the per-gun iron-sight zero (2026-12-10).
	// Off restores the single global barrel trim. Remove after headset sign-off.
	bool perGunSightZero;
	bool seatedMode;
	bool worldCollision;
	bool immersivePickups;
	PickupMode weaponAmmoMode;
	PickupMode worldItemsMode;
	bool vestHaptics;
	int vestStrength;
	ReticleStyle reticleStyle;
	VRSceneAA::Mode customAA;
	int seenTutorials;
	int headBobPercent;
	bool buttonOnlyHinges;
	float handGunScale; // Midpoint for the linked slider and older settings files.
    float handScale;
    float gunScale;
    bool trolleyBodyTurn;
    bool skipStartupVideo;
    bool runInBackground;
    bool disableDepthOfField;
    int trolleyTurnPercent;
    bool reloadTriggerGrab;
    int trolleyStickPercent;
    bool aimRecoil;
    int heightOffsetCm;
    int crouchHeightOffsetCm;
};

void Initialize();
void BeginPracticeSettings();
void RestoreCampaignSettings();
const Settings &GetSettings();
Settings &MutableSettings();
inline ScriptedSceneView ActiveScriptedSceneView()
{
	return SavedSceneView(int(GetSettings().scriptedSceneView));
}
void ToggleRenderMode();
// ResolutionScale is the scale latched from disk during Initialize(). Menu
// edits update Settings::resolutionScale for the next launch, but never change
// this applied value in the running process.
float ResolutionScale();
// Expanded visibility installs several executable culling bypasses. The saved
// choice is therefore latched at startup and menu changes apply next launch.
bool ExpandedVisibilityActive();
bool ExpandedVisibilityChangePending();
bool ManualReloadActive();
bool ManualReloadChangePending();
bool SeatedModeActive();
bool SeatedModeChangePending();
bool GamepadModeChangePending();
bool LeftHandedActive();
bool LeftHandedChangePending();
bool OriginalLeftHandGunsActive();
bool WorldCollisionActive();
bool AimRecoilActive();
int HeadBobPercent();
int HeightOffsetCm();
int CrouchHeightOffsetCm();
bool ImmersivePickupsActive();
PickupMode ActiveWeaponAmmoMode();
PickupMode ActiveWorldItemsMode();
// The scene scale is only safe to use after Metro's active SSAA canvas has
// been identified. Before that point this returns 1.0 so an unfamiliar SSAA
// mode falls back to a readable native image instead of applying mismatched
// viewport/UI compensation.
float EffectiveSceneResolutionScale();
float CompositorResolutionScale();
bool ResolutionChangePending();
void ResetDefaults();
void ResetCurrentCategory();
void Save();
void MarkTutorialSeen(unsigned bit);

// Metro may select an NVIDIA DSR/DLDSR fullscreen mode when its Video menu is
// opened even if the user changes nothing. Keep the VR presentation surface at
// the known physical output size; this does not touch internal scene targets.
bool ClampOversizedOutputResolution(unsigned *width, unsigned *height);
// Metro's VR presentation backbuffer is fixed to the fully validated
// 2560x1440 surface. The physical window/display target remains independent,
// so lower-resolution monitors receive only a scaled companion mirror.
bool ForceVRPresentationResolution(unsigned *width, unsigned *height);
void SetRequestedOutputResolution(unsigned width, unsigned height);
unsigned RequestedOutputResolutionWidth();
unsigned RequestedOutputResolutionHeight();

// Updated from the live swap-chain path so the Picture tab reports the
// resolution the game is actually presenting, rather than a hard-coded value.
void SetCurrentResolution(unsigned width, unsigned height);
unsigned CurrentResolutionWidth();
unsigned CurrentResolutionHeight();

// Metro changes its internal scene canvas with the SSAA option. The renderer
// reports the active base here at startup and whenever the Video menu rebuilds
// it, replacing the historical X2-only 3620x2009 assumption.
void SetDetectedSceneResolution(unsigned width, unsigned height);
bool HasDetectedSceneResolution();
unsigned DetectedSceneResolutionWidth();
unsigned DetectedSceneResolutionHeight();
// Ratio from the detected Metro canvas to the X2 canvas on which the VR UI
// placement was authored. This is 1.0 at X2 and about sqrt(2) at SSAA Off.
float SceneCanvasScaleToReference();
bool IsBaseSceneResolution(unsigned width, unsigned height);
bool IsSceneResolution(unsigned width, unsigned height);

// Converts Metro's requested swap-chain dimensions into the headset render
// dimensions selected in the Picture tab. Applied when the swap chain is
// created/recreated, so changing the slider takes effect on the next launch.
bool ScaleRenderResolution(unsigned baseWidth, unsigned baseHeight,
	unsigned *scaledWidth, unsigned *scaledHeight);
bool CalculateResolutionForScale(float scale, unsigned *width, unsigned *height);
float ReferenceSceneAspect();

// Installs without the native Options row retain the one-second stick chord.
void UpdateToggleInput(bool leftStickClick, bool rightStickClick,
	bool leftGrip, bool rightGrip);
void UpdateTabNavigation(bool previous, bool next);
bool IsOpen();
// -1 when closed. The guide has its own cursor, independent of settings.
int TipsSelection();
bool PracticePanelOpen();
void OpenPracticePanel();
struct PracticePanelCell {
    const char* label;
    const char* category;
    bool fitted;
};
int PracticePanelSelection();
bool PracticePanelShowsAttachments();
PracticePanelCell PracticePanelEntry(int cell);
bool OwnsConfirm();
void OpenFromNativeOptions();
bool ActivateNativeOption(const char *command);
bool AdjustNativeOption(const char *label, int direction, bool& repeatable);
bool CopyNativeOptionValue(const char *label, char (&value)[64], const char **restartNotice = nullptr);
bool ScrollNativeOption(const char* label,int direction);
const char* NativeScrollOptionTitle(const char* label);
bool NativeTitleAboveNotice(const char* title);
struct NativeOptionText {
    const char* title;
    const char* first;
    const char* second;
};
const NativeOptionText* NativeOptionDescription(const char* label);
void EnableNativeOptionsEntry();
bool OpenedFromNativeOptions();
bool OwnsNativeOptionsCancel();
bool CalibrationPreviewReady();
int ControllerCalibrationRole();
bool UICalibrationPreviewActive();
bool CalibrationTransitionActive();
bool CalibrationBackInput(bool& down);
unsigned CalibrationPreviewRevision();
void CalibrationPreviewText(const char*& title, const char*& instruction, char (&value)[64]);
void SetOpen(bool open);
int CurrentTab();
int TabCount();
int SelectedRow();
void UpdateNavigation(float leftX, float leftY, float rightX,
	bool confirm, bool cancel);

}
