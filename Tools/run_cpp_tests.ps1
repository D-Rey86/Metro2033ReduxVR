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
    @{ Source = 'test_native_mesh_fingerprint_cache.cpp'; Extra = @('/DMETRO_NEXTGEN_EXPERIMENTAL') },
    @{ Source = 'test_nextgen_free_hand_pose.cpp'; Extra = @(); Isolated = $true },
    @{ Source = 'test_nextgen_arm_palette.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_visual_routes.cpp'; Extra = @('d3d11.lib','d3dcompiler.lib') },
    @{ Source = 'test_nextgen_equipment_camera.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_visual_pass.cpp'; Extra = @('d3d11.lib','d3dcompiler.lib') },
    @{ Source = 'test_nextgen_weapon_aim.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_convex_contact.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_instance_format.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_instance_history.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_stored_instance_history.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_viewmodel_packet.cpp'; Extra = @() },
    @{ Source = 'test_dxbc_resource_slots.cpp'; Extra = @() },
    @{ Source = 'test_world_contact.cpp'; Extra = @() },
    @{ Source = 'test_world_static_contact.cpp'; Extra = @() },
    @{ Source = 'test_world_collision_query.cpp'; Extra = @() },
    @{ Source = 'test_weapon_collision_geometry.cpp'; Extra = @() },
    @{ Source = 'test_world_collision_rig.cpp'; Extra = @() },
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
    @{ Source = 'test_hand_arm_reach.cpp'; Extra = @() },
    @{ Source = 'test_weapon_holster.cpp'; Extra = @() },
    @{ Source = 'test_free_hand_placement.cpp'; Extra = @() },
    @{ Source = 'test_equipment_layout.cpp'; Extra = @('/wd4505'); Isolated = $true; Fixture = @('fixtures/approved_vr_equipment_layout_2026-10-21.txt','fixtures/approved_vr_equipment_layout.txt','fixtures/approved_vr_equipment_layout_2026-10-09.txt') },
    @{ Source = 'test_pneumatic_pump.cpp'; Extra = @() },
    @{ Source = 'test_helsing_pump.cpp'; Extra = @() },
    @{ Source = 'test_gas_mask_damage.cpp'; Extra = @() },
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
    @{ Source = 'test_native_visibility_adapter.cpp'; Extra = @('/wd4505') },
    @{ Source = 'test_native_camera_command_credits.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_camera_history.cpp'; Extra = @() },
    @{ Source = 'test_nextgen_uniform_bridge.cpp'; Extra = @(); Assembly = @('test_nextgen_uniform_bridge.asm', '../ThirdParty/3Dmigoto/DirectX11/NextGenUniformBridge.asm') },
    @{ Source = 'test_native_camera_credit_adapter.cpp'; Extra = @('/wd4505') },
    @{ Source = 'test_native_body_turn.cpp'; Extra = @() },
    @{ Source = 'test_native_vendor_camera_owner.cpp'; Extra = @('/wd4505') },
    @{ Source = 'test_monitor_independent_resolution.cpp'; Extra = @() },
    @{ Source = 'test_vr_compatibility.cpp'; Extra = @() }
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
    $assemblyObjects = @()
    foreach ($assembly in $test.Assembly) {
        $assemblyPath = Join-Path $PSScriptRoot $assembly
        $assemblyObject = Join-Path $testOutputRoot ([IO.Path]::GetFileNameWithoutExtension($assembly) + '-asm.obj')
        & ml64.exe /nologo /c "/Fo$assemblyObject" $assemblyPath
        if ($LASTEXITCODE -ne 0) { throw "Assembly failed: $assembly" }
        $assemblyObjects += $assemblyObject
    }
    $arguments = @('/nologo', '/O2', '/EHsc', '/W4', '/WX') + $test.Extra + @($sourcePath, "/Fo$objectPath", "/Fe$executablePath") + $assemblyObjects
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

