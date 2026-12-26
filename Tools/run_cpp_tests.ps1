[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$repositoryRoot = Split-Path -Parent $PSScriptRoot
$outputRoot = Join-Path $repositoryRoot 'Builds\cpp-tests'
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) {
    throw 'Visual Studio Installer vswhere.exe was not found.'
}
$installationPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $installationPath) {
    throw 'A Visual Studio installation with the x64 C++ tools was not found.'
}
$developerShell = Join-Path $installationPath 'Common7\Tools\Launch-VsDevShell.ps1'
& $developerShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null

$tests = @(
    @{ Source = 'test_player_height.cpp'; Extra = @() },
    @{ Source = 'test_vr_menu_repeat.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_muzzle_particle_profile.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_native_arm_mesh.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_exact_twin_upload.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_backpack_ammo.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_head_bob.cpp'; Extra = @() },
    @{ Source = 'test_scope_view.cpp'; Extra = @() },
    @{ Source = 'test_legacy_launch.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_legacy_graphics_compatibility.cpp'; Extra = @() },
    @{ Source = 'test_native_movement_axes.cpp'; Extra = @() },
    @{ Source = 'test_frame_report.cpp'; Extra = @('/std:c++17'); Isolated = $true }
    @{ Source = 'test_vr_tips.cpp'; Extra = @() },
    @{ Source = 'test_gamepad_vr_input.cpp'; Extra = @() },
    @{ Source = 'test_vr_gameplay_prompt.cpp'; Extra = @() },
    @{ Source = 'test_gameplay_haptics.cpp'; Extra = @() },
    @{ Source = 'test_vest_haptics.cpp'; Extra = @() },
    @{ Source = 'test_wrist_calibration.cpp'; Extra = @() }
    @{ Source = 'test_grip_interact.cpp'; Extra = @() },
    @{ Source = 'test_world_pickup_aim.cpp'; Extra = @() },
    @{ Source = 'test_sky_dome_projection.cpp'; Extra = @() },
    @{ Source = 'test_mounted_turret.cpp'; Extra = @() },
    @{ Source = 'test_mounted_turret_runtime.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_bullpup.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_abzats.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_tikhar.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_helsing.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_hellbreath.cpp'; Extra = @() },
    @{ Source = 'test_hellbreath_charge.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_flame.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_extended.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_aksu.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_vsv.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_shambler.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_bigun.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_slots.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_break_action.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_duplet_quad.cpp'; Extra = @(); Fixture = @('fixtures/duplet_quad_native_attachment_20261104.bin') },
    @{ Source = 'test_manual_reload_visual.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_guide.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_collision.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_handling.cpp'; Extra = @() },
    @{ Source = 'test_manual_reload_help.cpp'; Extra = @() },
    @{ Source = 'test_controller_calibration.cpp'; Extra = @() },
    @{ Source = 'test_reload_magazine_drop.cpp'; Extra = @() },
    @{ Source = 'test_world_contact.cpp'; Extra = @() },
    @{ Source = 'test_world_static_contact.cpp'; Extra = @() },
    @{ Source = 'test_world_static_resource_access.cpp'; Extra = @() },
    @{ Source = 'test_world_collision_query.cpp'; Extra = @() },
    @{ Source = 'test_weapon_collision_geometry.cpp'; Extra = @() },
    @{ Source = 'test_world_collision_rig.cpp'; Extra = @() },
    @{ Source = 'test_tracked_recoil.cpp'; Extra = @() }
    @{ Source = 'test_controller_weapon_mount.cpp'; Extra = @(); Fixture = @('fixtures/weapon_native_palms_20261015.bin','fixtures/runtime_attachment_components_20261012.bin','fixtures/approved_vr_weapon_aim_2026-10-21.txt') },
    @{ Source = 'test_hand_arm_fit.cpp'; Extra = @() },
    @{ Source = 'test_lighter_fuse_ignition.cpp'; Extra = @() },
    @{ Source = 'test_melee_knife.cpp'; Extra = @() },
    @{ Source = 'test_arm_equipment_mount.cpp'; Extra = @() },
    @{ Source = 'test_equipment_attachment.cpp'; Extra = @() },
    @{ Source = 'test_physical_throwable_space.cpp'; Extra = @() },
    @{ Source = 'test_physical_throwables.cpp'; Extra = @() },
    @{ Source = 'test_body_throwable_display.cpp'; Extra = @() },
    @{ Source = 'test_shared_body_input.cpp'; Extra = @() },
    @{ Source = 'test_shared_body_grab.cpp'; Extra = @() },
    @{ Source = 'test_native_scripted_assembly.cpp'; Extra = @() },
    @{ Source = 'test_hand_finger_pose.cpp'; Extra = @() },
    @{ Source = 'test_hand_articulation_runtime.cpp'; Extra = @(); Isolated = $true },
    @{ Source = 'test_hand_arm_ik.cpp'; Extra = @() },
    @{ Source = 'test_hand_arm_skinning.cpp'; Extra = @() },
    @{ Source = 'test_hand_arm_retarget.cpp'; Extra = @() },
    @{ Source = 'test_hand_arm_body_frame.cpp'; Extra = @() },
    @{ Source = 'test_right_menu_gesture.cpp'; Extra = @() },
    @{ Source = 'test_hand_arm_reach.cpp'; Extra = @() },
    @{ Source = 'test_weapon_holster.cpp'; Extra = @() },
    @{ Source = 'test_free_hand_placement.cpp'; Extra = @() },
    @{ Source = 'test_equipment_layout.cpp'; Extra = @('/wd4505'); Isolated = $true; Fixture = @('fixtures/approved_vr_equipment_layout_2026-12-05.txt','fixtures/approved_vr_equipment_layout.txt','fixtures/approved_vr_equipment_layout_2026-10-09.txt') },
    @{ Source = 'test_pneumatic_pump.cpp'; Extra = @() },
    @{ Source = 'test_flame_pump.cpp'; Extra = @() },
    @{ Source = 'test_helsing_pump.cpp'; Extra = @() },
    @{ Source = 'test_gas_mask_damage.cpp'; Extra = @() },
    @{ Source = 'test_gas_mask_wipe_gesture.cpp'; Extra = @() },
    @{ Source = 'test_gas_mask_removal_mount.cpp'; Extra = @() },
    @{ Source = 'test_lighter_body_input.cpp'; Extra = @() },
    @{ Source = 'test_temple_tap.cpp'; Extra = @() },
    @{ Source = 'test_equipment_grab_sizes.cpp'; Extra = @() },
    @{ Source = 'test_equipment_grab_renderer.cpp'; Extra = @('d3d11.lib','d3dcompiler.lib') },
    @{ Source = 'test_filter_time.cpp'; Extra = @() },
    @{ Source = 'test_filter_visual_input.cpp'; Extra = @() },
    @{ Source = 'test_healing_injection.cpp'; Extra = @() },
    @{ Source = 'test_healing_visual_input.cpp'; Extra = @() },
    @{ Source = 'test_shared_healing_input.cpp'; Extra = @() },
    @{ Source = 'test_native_charger_lifecycle.cpp'; Extra = @() },
    @{ Source = 'test_charger_contact_trace.cpp'; Extra = @() },
    @{ Source = 'test_charger_handle_grab.cpp'; Extra = @() },
    @{ Source = 'test_native_visual_scene_lifecycle.cpp'; Extra = @() },
    @{ Source = 'test_equipment_body_frame.cpp'; Extra = @() },
    @{ Source = 'test_native_visual_mount.cpp'; Extra = @() },
    @{ Source = 'test_metro_harness_server.cpp'; Extra = @(); Isolated = $true },
    @{ Source = 'test_metro_harness_policy.cpp'; Extra = @() },
    @{ Source = 'test_native_visual_boundary.cpp'; Extra = @() },
    @{ Source = 'test_native_charger_boundary_gpu.cpp'; Extra = @('d3d11.lib') },
    @{ Source = 'test_native_charger_phase_observation.cpp'; Extra = @() },
    @{ Source = 'test_native_charger_body_transfer.cpp'; Extra = @() },
    @{ Source = 'test_native_visual_gauge.cpp'; Extra = @() },
    @{ Source = 'test_native_charger_input.cpp'; Extra = @() },
    @{ Source = 'test_laser_attachment_space.cpp'; Extra = @() },
    @{ Source = 'test_native_visibility_coverage.cpp'; Extra = @() },
    @{ Source = 'test_visibility_sides.cpp'; Extra = @() },
    @{ Source = 'test_native_visibility_adapter.cpp'; Extra = @('/wd4505') },
    @{ Source = 'test_native_camera_command_credits.cpp'; Extra = @() },
    @{ Source = 'test_native_camera_credit_adapter.cpp'; Extra = @('/wd4505') },
    @{ Source = 'test_alternate_eye_actor_pose.cpp'; Extra = @('d3d11.lib') },
    @{ Source = 'test_native_body_turn.cpp'; Extra = @() },
    @{ Source = 'test_native_vendor_camera_owner.cpp'; Extra = @('/wd4505') },
    @{ Source = 'test_monitor_independent_resolution.cpp'; Extra = @() },
    @{ Source = 'test_vr_crash_report.cpp'; Extra = @('/std:c++17') },
    @{ Source = 'test_vr_compatibility.cpp'; Extra = @() },
    @{ Source = 'test_vr_scene_antialiasing.cpp'; Extra = @('d3d11.lib','d3dcompiler.lib') }
)

foreach ($test in $tests) {
    $sourcePath = Join-Path $PSScriptRoot $test.Source
    $baseName = [IO.Path]::GetFileNameWithoutExtension($test.Source)
    $testOutputRoot = $outputRoot
    if ($test.Isolated) {
        $testOutputRoot = Join-Path $outputRoot ($baseName + '-' + [guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $testOutputRoot | Out-Null
    }
    $objectPath = Join-Path $testOutputRoot "$baseName.obj"
    $executablePath = Join-Path $testOutputRoot "$baseName.exe"
    $arguments = @('/nologo', '/O2', '/EHsc', '/W4', '/WX') + $test.Extra + @($sourcePath, "/Fo$objectPath", "/Fe$executablePath")
    & cl.exe @arguments
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $($test.Source)" }
    $testArguments = @()
    if ($test.Fixture) { $testArguments = @($test.Fixture | ForEach-Object { Join-Path $PSScriptRoot $_ }) }
    Push-Location $testOutputRoot
    try {
        & $executablePath @testArguments
        if ($LASTEXITCODE -ne 0) { throw "Test failed: $($test.Source)" }
    } finally {
        Pop-Location
    }
}

Write-Host "All $($tests.Count) C++ tests passed."

