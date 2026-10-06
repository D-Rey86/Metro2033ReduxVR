[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$ProfileDirectory)
$ErrorActionPreference='Stop'
$profileRoot=(Resolve-Path -LiteralPath $ProfileDirectory).Path
$receipt=Get-Content -LiteralPath (Join-Path $profileRoot 'preparation.json') -Raw | ConvertFrom-Json
if (!$receipt.pathRegistryIsolationVerified -or !$receipt.normalConfigurationUnchanged) { throw 'Profile preparation did not pass.' }
if (Get-Process metro,vrserver,vrcompositor,vrmonitor -ErrorAction SilentlyContinue) { throw 'Close existing Metro/SteamVR session first. No processes were changed.' }
$registry=Join-Path $profileRoot 'openvrpaths.vrpath'
$paths=Get-Content -LiteralPath $registry -Raw | ConvertFrom-Json
if ($paths.config.Count -ne 1 -or [IO.Path]::GetFullPath($paths.config[0]) -ne (Join-Path $profileRoot 'config') -or
    $paths.log.Count -ne 1 -or [IO.Path]::GetFullPath($paths.log[0]) -ne (Join-Path $profileRoot 'logs') -or
    $paths.runtime.Count -ne 1 -or $paths.runtime[0] -ne $receipt.runtime) { throw 'Unexpected profile paths.' }
if ($receipt.controllerBuild) {
    if ($paths.external_drivers.Count -ne 1 -or $paths.external_drivers[0] -ne $receipt.controllerBuild.driver -or
        (Get-FileHash (Join-Path $receipt.controllerBuild.driver 'bin/win64/driver_metro_sim.dll')).Hash -ne $receipt.controllerBuild.dllSha256) { throw 'Controller driver does not match the prepared build.' }
} elseif ($paths.external_drivers.Count -ne 0) { throw 'Unexpected external drivers.' }
$settings=Get-Content -LiteralPath (Join-Path $paths.config[0] 'steamvr.vrsettings') -Raw | ConvertFrom-Json
if ($settings.steamvr.forcedDriver -ne 'null' -or !$settings.driver_null.enable) { throw 'Not a null-headset test profile.' }
if ($receipt.controllerBuild -and (!$settings.steamvr.activateMultipleDrivers -or !$settings.driver_metro_sim.enable)) { throw 'Controller profile is not enabled.' }
if ($receipt.controllerBuild) {
    foreach ($installed in Get-ChildItem -LiteralPath (Join-Path $receipt.runtime 'drivers') -Directory) {
        $manifest=Join-Path $installed.FullName 'driver.vrdrivermanifest'
        if (!(Test-Path -LiteralPath $manifest)) { continue }
        $name=(Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).name
        if ($name -and $name -ne 'null' -and $settings."driver_$name".enable -ne $false) { throw "Unisolated built-in driver: $name" }
    }
}
$start=[Diagnostics.ProcessStartInfo]::new((Join-Path $receipt.runtime 'bin\win64\vrstartup.exe'))
$start.UseShellExecute=$false
$start.CreateNoWindow=$true
$start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
$start.Environment['VR_PATHREG_OVERRIDE']=$registry
foreach ($key in @('VR_OVERRIDE','VR_CONFIG_PATH','VR_LOG_PATH')) { [void]$start.Environment.Remove($key) }
$child=[Diagnostics.Process]::Start($start)
[ordered]@{launcherPid=$child.Id; registry=$registry; runtimeVerified=$false; instruction='Inspect private vrserver log and live OpenVR device before launching Metro.'} | ConvertTo-Json
