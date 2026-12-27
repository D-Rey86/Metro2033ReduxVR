[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

& (Join-Path $PSScriptRoot 'run_cpp_tests.ps1')

$python = Get-Command python -ErrorAction SilentlyContinue
if (-not $python) {
    throw 'Python 3 was not found on PATH.'
}

$pythonTests = @(
    'test_mounted_turret_pose.py',
    'test_decal_bounded_depth_offset.py',
    'test_metro_patch_culling.py',
    'test_embedded_weapon_calibrations.py',
    'test_embedded_body_defaults.py',
    'test_native_hand_rig.py',
    'test_charger_startup_assets.py',
    'test_held_charger.py',
    'test_late_visible_hand_remap.py',
    'test_monitor_independent_resolution.py',
    'test_openvr_frame_pacing.py',
    'test_openvr_resolution_contract.py',
    'test_vr_menu_compositor_overlay.py'
)
foreach ($test in $pythonTests) {
    & $python.Source (Join-Path $PSScriptRoot $test)
    if ($LASTEXITCODE -ne 0) { throw "Test failed: $test" }
}

& pwsh -NoProfile -File (Join-Path $PSScriptRoot 'test_store_discovery.ps1')
if ($LASTEXITCODE -ne 0) { throw 'Test failed: test_store_discovery.ps1' }

Write-Host 'All self-contained public-source tests passed.'

