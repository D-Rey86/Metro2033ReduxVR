param([switch]$LensOnly)
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$menuHeader = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\VRMenu.h'))
$menuSource = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\VRMenu.cpp'))
$drawSource = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\HackerContext.cpp'))
$poseHeader = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\VRPose.h'))
$poseSource = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\VRPose.cpp'))
$visibilitySource = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\NativeVisibilityCoverage.inl'))
$singlePassSource = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\StereoSinglePass.cpp'))

foreach ($retired in @('scopeQualityRow', 'SCOPE QUALITY', 'performance_scopes', 'performanceScopes', 'scope_forced_ads', 'scope_picture_in_picture', 'sharp_scope_view',
    'scope_sensitivity_meters', 'scopeForcedADS', 'scopePictureInPicture', 'sharpScopeView',
    'scopeSensitivityMeters', 'SetVisualScopeADS', 'sNativeADSProjectionScale',
    'FORCE SCOPE ADS', 'SCOPE FORCED ADS', 'SCOPE MODE', 'SCOPE SENSITIVITY', '"SHARP SCOPE VIEW"')) {
    foreach ($source in @($menuHeader, $menuSource, $drawSource, $poseSource)) {
        if ($source.Contains($retired)) { throw "Retired scope option remains: $retired" }
    }
}
foreach ($required in @('float projectionScale = 1.0f;', 'static constexpr bool sScopePassArmed = false;',
    'PipScope::Find(', 'PipScope::Guard pipScope(', 'ScopeNightVisionDepth lensDepth(')) {
    if (!$drawSource.Contains($required)) { throw "Missing lens rendering behavior: $required" }
}
foreach ($required in @('kAimToleranceMeters = 0.05f;', 'const float engageHeight = kAimToleranceMeters;',
    'kAimReleaseHysteresisMeters = 0.02f;', 'const bool wantScopeZoom = scopeScale != 1000;',
    'UpdateGameplayADSFlag(wantAim);')) {
    if (!$poseSource.Contains($required)) { throw "Missing gameplay pose behavior: $required" }
}
$lensSource = [IO.File]::ReadAllText((Join-Path $root 'ThirdParty\3Dmigoto\DirectX11\PipScope.h'))
foreach ($retired in @('sharpSource', 'sharpAxis', 'CaptureBeforeReticle', 'kSharpRow')) {
    if ($lensSource.Contains($retired)) { throw "Unexpected scope camera input: $retired" }
}
if (!$lensSource.Contains('d.ArraySize = 2;') -or !$lensSource.Contains('CatmullRom(sampleUV, slice,')) {
    throw 'Magnification must reuse the two existing eye images.'
}
if ($LensOnly) {
    Write-Host 'Lens-only zoom checks passed.'
    return
}

foreach ($required in @(
    'static const int kTabCount = 5;',
    'static const int rows[] = { 14, 13, 8, 16, 9, 3 };',
    'static const int rows[] = { 14, 13, 8, 16, 6, 3 };',
    'sTipsSelection.store((tip+VRTips::Count+(leftY>0?-1:1))%VRTips::Count',
    'static const int kTabCount = 6;',
    'sSettings.renderMode = RenderMode::TrueStereo;',
    'expanded_visibility=%d',
	'if (sCurrentTab == 3)',
	'ammo_counter_enabled=%d',
	's.hudPosition[2] = 0.0f;',
    'if (sOpen)',
    'return 1.0f;'
)) {
    if (!$menuSource.Contains($required)) { throw "Missing VR menu behavior: $required" }
}
foreach ($removed in @('"RENDER", "PICTURE", "MOTION", "OFFSETS", "UI"', 'choice("AER"', 'checkAt("GAMEPAD MODE"', 'checkAt("SEPARATE HANDS"', 'checkAt("LEFT HANDED MODE"', 'textureQuality', 'lightingDistanceScale', 'shadowQuality', 'SyncNativeQualitySettings')) {
    if ($drawSource.Contains($removed)) { throw "Retired VR menu UI remains: $removed" }
}

foreach ($required in @(
	'ReadBool(f, "gamepad_head_aim", &sSettings.gamepadModeNextLaunch);',
	'ReadBool(f, "left_dominant_controls", &sSettings.leftHandedMode);',
	'sSettings.gamepadMode = !practice && sSettings.gamepadModeNextLaunch;',
    'const bool practice = VRPose::PracticeRangeSessionActive();',
    'saved.gamepadModeNextLaunch = s.gamepadModeNextLaunch;',
    'saved.manualReload = s.manualReload;',
    'saved.resolutionScale = s.resolutionScale;',
    'saved.expandedVisibility = s.expandedVisibility;',
    'saved.seatedMode = s.seatedMode;',
    'saved.leftHandedMode = s.leftHandedMode;',
    'saved.originalLeftHandGuns = s.originalLeftHandGuns;',
    'ReadBool(f, "button_only_hinges", &sSettings.buttonOnlyHinges);',
    'toggle(1,buttonOnlyRow,s.buttonOnlyHinges);',
	'sAppliedLeftHandedMode = sSettings.leftHandedMode;',
	'return !sSettings.gamepadMode && sAppliedLeftHandedMode;',
	'return GetSettings().gamepadMode ? 3 : kTabCount;'
)) {
	if (!$menuSource.Contains($required)) {
		throw "Missing startup control layout guard: $required"
	}
}

foreach ($required in @(
    '"PICTURE", "CONTROLS", "UI", "CALIBRATION"',
	'METRO RENDER',
	'HEADSET OUTPUT',
	'1.5 RECOMMENDED FOR IMAGE QUALITY',
	'"LOW","MEDIUM","DEFAULT","QUALITY","MAX"',
	'DirectX::SpriteFont',
	'VRPose::PresentMenuOverlay(mVRMenuTexture)',
	'sliderAt("HORIZONTAL AIM"',
	'sliderAt("VERTICAL AIM"',
    'sliderAt("HAND AND GUN SIZE",-0.66f,ys[10]',
    'sliderAt("GUN SIZE",-0.66f,ys[11]',
    'sliderAt("HAND SIZE",-0.66f,ys[12]',
    'EXPANDED VISIBILITY',
    'FIXES EDGE POP IN  MAY LOWER FRAMERATE',
    'RESET ALL VALUES',
    'std::vector<RowBounds> rows'
)) {
    if (!$drawSource.Contains($required)) { throw "Missing VR menu presentation: $required" }
}
if ($drawSource.Contains('sliderAt("POSITION Z"')) {
	throw 'Inactive reticle Position Z row remains exposed.'
}

foreach ($required in @(
	'APPLY WEAPON',
	'OFFSETS ARE SAVED PER GUN',
	'APPLY LEFT HAND',
	'GetCurrentWeaponMenuAdjust(weaponPosition,weaponRotation)',
	'GetCurrentLeftHandMenuAdjust(leftPosition,leftRotation)',
	'weaponReady'
)) {
	if (!$drawSource.Contains($required)) {
		throw "Missing Advanced offset presentation: $required"
	}
}

foreach ($required in @(
	'const UINT watchStartInstance = 0;',
	'Archives exposed this on the',
	'Every private single-instance',
	'const bool archivesSpartanWatchDraw =',
	'memcpy(finalWatch, sFinalWatch6108Instance, sizeof(finalWatch));',
	'every child has exactly the same rigid parent'
)) {
	if (!$drawSource.Contains($required)) {
        throw "Missing watch attachment guard: $required"
	}
}
foreach ($required in @(
	'VRPose::AdjustCurrentWeaponMenuPosition',
	'VRPose::AdjustCurrentWeaponMenuRotation',
	'VRPose::SaveCurrentWeaponMenuAdjust',
	'VRPose::AdjustCurrentLeftHandMenuPosition',
	'VRPose::AdjustCurrentLeftHandMenuRotation',
	'VRPose::SaveCurrentLeftHandMenuAdjust'
)) {
	if (!$menuSource.Contains($required)) {
		throw "Missing Advanced offset navigation: $required"
	}
}
foreach ($required in @(
	'IsWeaponBodyRecentlySeen(2) && sActiveWeaponProfileKey >= 0',
	'SaveWeaponAdjustForMeshes(meshes, sActiveWeaponProfileKey)',
	'forcedWeaponKey >= 0 ? forcedWeaponKey : sCurrentWeaponKey',
	'return SaveLeftHandAdjust();'
)) {
	if (!$poseSource.Contains($required)) {
		throw "Missing safe Advanced offset persistence: $required"
	}
}
foreach ($required in @(
	'if (VRMenu::IsOpen()) {',
	'InterlockedExchange(&sPadButtons, 0);',
	'InterlockedExchange(&sWeaponInventoryHeld, 0);',
	'InterlockedExchange(&sPadFollowRX, 0);',
	'InterlockedExchange(&sPadFollowRY, 0);'
)) {
	if (!$poseSource.Contains($required)) {
		throw "Missing VR-menu held-input release: $required"
	}
}
foreach ($required in @(
	'bool SaveCurrentWeaponMenuAdjust(bool weaponFitOnly = false);',
	'bool SaveCurrentLeftHandMenuAdjust();'
)) {
	if (!$poseHeader.Contains($required)) {
		throw "Missing Advanced offset API: $required"
	}
}

foreach ($required in @(
	'bool PresentMenuOverlay(ID3D11Texture2D *texture, bool practiceLoading)',
	'"metro2033reduxvr.settings_menu"',
	'SetOverlayTransformTrackedDeviceRelative(sMenuOverlay',
	'SetOverlayTexture(sMenuOverlay',
	'HideMenuOverlay();'
)) {
	if (!$poseSource.Contains($required)) {
		throw "Missing compositor-owned VR menu overlay: $required"
	}
}

foreach ($required in @(
    'checkAt("AMMO COUNTER",-0.66f,ys[4],ms.ammoCounterEnabled,true)',
    'isAmmoDigitDraw && !VRMenu::GetSettings().ammoCounterEnabled',
    'sAmmoHUDLastConfirmedFrame = G->frame_no',
    'G->frame_no - sAmmoHUDLastConfirmedFrame <= 1',
    'VRMenu::GetSettings().ammoCounterEnabled || !vs || !ps || drawCount != 6',
    'sAmmoBlockArmed && vsHash == kUI2DSpriteVS && psHash == kReticlePS'
)) {
    if (!$drawSource.Contains($required)) { throw "Missing Ammo Counter behavior: $required" }
}
foreach ($forbidden in @(
    'static const bool kHideAmmoPanels = true',
    'static const bool kHideAmmoMagIcon = true',
    'static const bool kHideAmmoKnifeIcon = true'
)) {
    if ($drawSource.Contains($forbidden)) { throw "Unsafe shader-wide ammo suppression returned: $forbidden" }
}

$drawStart = $drawSource.IndexOf('void HackerContext::DrawVRMenu()')
$drawEnd = $drawSource.IndexOf('void HackerContext::DrawWatchDisplay()', $drawStart)
if ($drawStart -lt 0 -or $drawEnd -lt 0) { throw 'Could not isolate DrawVRMenu.' }
$drawBody = $drawSource.Substring($drawStart, $drawEnd - $drawStart)
if ($drawBody.Contains('VRPose::IsGameplayModeActive()')) {
    throw 'VR menu rendering still depends on the gameplay latch.'
}

if (!$menuHeader.Contains('bool expandedVisibility;')) {
    throw 'Expanded Visibility setting is missing.'
}
if (!$visibilitySource.Contains('VRMenu::ExpandedVisibilityActive()')) {
	throw 'Applied Expanded Visibility mode does not gate the v26 coverage envelope.'
}
foreach ($required in @(
	'sAppliedExpandedVisibility = sSettings.expandedVisibility;',
	'bool ExpandedVisibilityActive()',
	'bool ExpandedVisibilityChangePending()',
	'RESTART METRO TO APPLY'
)) {
	if (!$menuSource.Contains($required) -and !$drawSource.Contains($required)) {
		throw "Expanded Visibility launch-time state is incomplete: $required"
	}
}
$wideStart = $poseSource.IndexOf('void ForceWideCullingFov()')
$wideGate = $poseSource.IndexOf('if (!VRMenu::ExpandedVisibilityActive())', $wideStart)
$wideCpu = $poseSource.IndexOf('InstallCpuScreenOcclusionBypass();', $wideStart)
$wideObject = $poseSource.IndexOf('InstallObjectFrustumBypass();', $wideStart)
$wideCluster = $poseSource.IndexOf('InstallClusterFrustumBypass();', $wideStart)
if ($wideStart -lt 0 -or $wideGate -lt $wideStart -or
	$wideCpu -lt $wideGate -or $wideObject -lt $wideGate -or
	$wideCluster -lt $wideGate -or $wideCluster - $wideStart -gt 1200) {
	throw 'Expanded Visibility does not gate all broad culling bypasses.'
}
if (!$poseSource.Contains('wanted[kVisOcclusion] = StereoSinglePass::FlagFilePresent(L"vr_vis_occlusion_bypass_off.txt") ? 0 : 1;')) {
	throw 'CPU screen-occlusion bypass is not the default Expanded Visibility policy.'
}
if ($poseSource.Contains('wanted[kVisOcclusion] = StereoSinglePass::FlagFilePresent(L"vr_vis_occlusion_bypass_on.txt") ? 1 : 0;')) {
	throw 'CPU screen-occlusion bypass unexpectedly requires the rejected opt-in policy.'
}
foreach ($required in @(
	'const bool forcedOff = FoldFlagPresent(L"vr_fold_scene_off.txt");',
	'const bool experimentalOn = FoldFlagPresent(L"vr_fold_scene_on.txt");',
	'state = experimentalOn && !forcedOff ? 1 : 0;'
)) {
	if (!$singlePassSource.Contains($required)) {
		throw "Unsafe broad scene/depth folding is not opt-in: $required"
	}
}
if ($singlePassSource.Contains('state = FoldFlagPresent(L"vr_fold_scene_off.txt") ? 0 : 1;')) {
	throw 'Right-eye-unsafe scene/depth folding has returned as the release default.'
}
foreach ($removedDiagnostic in @(
	'CompatibilityLogVideoMemory',
	'CompatibilityLogStereoPolicy',
	'render_path_summary frame=',
	'openvr_frame_timing frame_index=',
	'd3d11 feature_level='
)) {
	if ($poseSource.Contains($removedDiagnostic)) {
		throw "Temporary PR2 compatibility diagnostic remains: $removedDiagnostic"
	}
}
foreach ($forbidden in @('InstallCpuScreenOcclusionBypass', 'sUpstreamCameraYieldingToScript =', 'NativeStateFollowSelected() =')) {
    if ($visibilitySource.Contains($forbidden)) {
        throw "Expanded Visibility crossed its documented boundary: $forbidden"
    }
}

# The command numbers are not display positions. A missing or duplicated ID
# can hide a setting or expose a reset where a slider was expected.
$ids = @{}
foreach ($match in [regex]::Matches($menuSource, '\b(\w+Row)\s*=\s*(\d+)\b')) {
    $ids[$match.Groups[1].Value] = [int]$match.Groups[2].Value
}
function Assert-MenuOrder([string]$name, [int[]]$expected, [int]$reset) {
    $body = [regex]::Match($menuSource, "(?s)constexpr int ${name}Order\[\]\s*=\s*\{([^}]+)\}").Groups[1].Value
    $order = @(foreach ($token in (($body -replace '//[^\r\n]*', '') -split ',')) {
        $key = $token.Trim()
        if ($ids.ContainsKey($key)) { $ids[$key] } else { [int]$key }
    })
    if ($order[-1] -ne $reset -or ($order | Sort-Object) -join ',' -ne ($expected -join ',')) {
        throw "Missing, repeated or misplaced menu command in $name"
    }
}
Assert-MenuOrder picture (0..13) 9
Assert-MenuOrder control ((0..2) + (5..15) + (17..26)) 13
Assert-MenuOrder ui (0..7) 7
Assert-MenuOrder body (0..9) 9
Assert-MenuOrder reload (0..8) 2
# Advance widths measured on Metro's 768-unit notebook with its option font.
# Each line uses the same left margin as the title. Leave room at the fold.
$glyphs = "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789.!?-/',%"
$advances = @(26,26,25,26,23,22,25,26,13,23,26,21,36,27,26,25,26,26,25,22,25,25,36,25,25,22,
              12,24,24,24,24,24,24,24,24,24,24,12,15,23,17,16,12,12,36)
function Assert-NotebookLine([string]$line) {
    $width = 0
    foreach ($c in $line.ToCharArray()) {
        $index = $glyphs.IndexOf($c)
        if ($index -lt 0) { throw "Unmeasured notebook character '$c' in $line" }
        $width += $advances[$index]
    }
    if (!$line.Trim() -or $line.Length -ge 64 -or $width * 15 / 28 -gt 520) {
        throw "Empty or oversized VR setting description: $line"
    }
}
$entries = [regex]::Match($menuSource, '(?s)kNativeOptions\[6\]\[nativeRowCapacity\]\s*=\s*\{(.*?)\n\};').Groups[1].Value
$helpPattern = '\{\s*"([^"]+)",\s*"([^"]+)",\s*(?:"([^"]+)"|nullptr)\s*\}'
$descriptions = [regex]::Matches($entries, $helpPattern)
# Includes direct and scrollable settings, diagnostic capture and practice rows.
if ($descriptions.Count -ne 84) { throw "Expected 84 native setting descriptions, found $($descriptions.Count)" }
$titles = @($descriptions | ForEach-Object { $_.Groups[1].Value })
foreach ($title in 'HAND AND GUN SIZE','GUN SIZE','HAND SIZE','TROLLEY BODY TURN','TROLLEY TURN SENSITIVITY','TROLLEY STICK SPEED','TRIGGER RELOAD GRABS') {
    if (@($titles -ceq $title).Count -ne 1) { throw "Missing or duplicate setting $title" }
}
foreach ($prefix in 'LEFT HAND','RIGHT HAND') {
    foreach ($axis in 'POSITION X','POSITION Y','POSITION Z','PITCH','YAW','ROLL') {
        if (@($titles -ceq "$prefix $axis").Count -ne 1) { throw "Missing or duplicate calibration row $prefix $axis" }
    }
}
foreach ($action in 'CALIBRATE LEFT HAND','CALIBRATE RIGHT HAND','PREVIEW HAND FIT','RESET HAND FIT') {
    if (@($titles -ceq $action).Count -ne 1) { throw "Missing or duplicate calibration action $action" }
}
if ($titles -cmatch '^(MATCH EMPTY HAND TO GUN|EMPTY (LEFT|RIGHT) HAND |WEAPON (POSITION|PITCH|YAW|ROLL))') { throw 'Obsolete calibration action' }
$exitHelp = [regex]::Match($menuSource, 'exitRange\s*=\s*' + $helpPattern)
if (!$exitHelp.Success) { throw 'Missing practice exit description' }
foreach ($entry in (@($descriptions) + @($exitHelp))) {
    Assert-NotebookLine $entry.Groups[2].Value
    if ($entry.Groups[3].Success) { Assert-NotebookLine $entry.Groups[3].Value }
}
Write-Host 'VR menu revamp verification passed.'
