[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$OutputDirectory,
    [string]$Runtime = 'C:\Program Files (x86)\Steam\steamapps\common\SteamVR',
    [string]$ControllerBuildReceipt
)
# Preparation and read-only path-registry verification only. Never starts SteamVR.
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($OutputDirectory)
if (Test-Path -LiteralPath $root) { throw 'Use a new empty output path; existing profiles are preserved.' }
$runtimeRoot = (Resolve-Path -LiteralPath $Runtime).Path
$controller=$null
if ($ControllerBuildReceipt) {
    $controller=Get-Content -LiteralPath $ControllerBuildReceipt -Raw | ConvertFrom-Json
    if (!$controller.offlinePolicyPassed -or (Get-FileHash (Join-Path $controller.driver 'bin/win64/driver_metro_sim.dll')).Hash -ne $controller.dllSha256 -or
        (Get-Content (Join-Path $controller.driver 'driver.vrdrivermanifest') -Raw | ConvertFrom-Json).name -ne 'metro_sim') { throw 'Invalid controller build receipt.' }
}
$pathreg = Join-Path $runtimeRoot 'bin\win64\vrpathreg.exe'
$nullDefaults = Join-Path $runtimeRoot 'drivers\null\resources\settings\default.vrsettings'
foreach ($required in @($pathreg,$nullDefaults)) {
    if (!(Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing: $required" }
}
$globalRegistry = Join-Path $env:LOCALAPPDATA 'openvr\openvrpaths.vrpath'
$globalBefore = (Get-FileHash -LiteralPath $globalRegistry).Hash
$global = Get-Content -LiteralPath $globalRegistry -Raw | ConvertFrom-Json
$globalSettings = Join-Path $global.config[0] 'steamvr.vrsettings'
$settingsBefore = if (Test-Path -LiteralPath $globalSettings) { (Get-FileHash -LiteralPath $globalSettings).Hash } else { $null }
New-Item -ItemType Directory -Path $root | Out-Null
$config = New-Item -ItemType Directory -Path (Join-Path $root 'config')
$logs = New-Item -ItemType Directory -Path (Join-Path $root 'logs')
function Write-NewJson($Path,$Value) {
    $stream=[IO.File]::Open($Path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
    $writer=[IO.StreamWriter]::new($stream)
    try { $writer.Write(($Value | ConvertTo-Json -Depth 8)) } finally { $writer.Dispose() }
}
$registry = Join-Path $root 'openvrpaths.vrpath'
Write-NewJson $registry ([ordered]@{
    version=1; jsonid='vrpathreg'; runtime=@($runtimeRoot)
    config=@($config.FullName); log=@($logs.FullName); external_drivers=@(if ($controller) { $controller.driver })
})
# Preserve the installed null driver's documented display defaults; this is a
# synthetic test headset, not a claimed Galaxy XR optical/performance profile.
$nullDriverSettings = (Get-Content -LiteralPath $nullDefaults -Raw | ConvertFrom-Json).driver_null
$nullDriverSettings.enable=$true
$privateSettings=[ordered]@{
    steamvr=[ordered]@{forcedDriver='null'; activateMultipleDrivers=[bool]$controller; enableHomeApp=$false; startDashboardFromAppLaunch=$false}
    dashboard=[ordered]@{enableDashboard=$false}
    power=[ordered]@{pauseCompositorOnStandby=$false}
    driver_null=$nullDriverSettings
    driver_metro_sim=[ordered]@{enable=[bool]$controller}
}
# Multiple-driver mode also considers drivers installed inside the runtime tree.
# Explicitly disable those in THIS profile, including locally installed add-ons.
foreach ($installed in Get-ChildItem -LiteralPath (Join-Path $runtimeRoot 'drivers') -Directory) {
    $manifest=Join-Path $installed.FullName 'driver.vrdrivermanifest'
    if (!(Test-Path -LiteralPath $manifest)) { continue }
    $name=(Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).name
    if ($name -and $name -ne 'null') { $privateSettings["driver_$name"]=[ordered]@{enable=$false} }
}
Write-NewJson (Join-Path $config.FullName 'steamvr.vrsettings') $privateSettings
$start=[Diagnostics.ProcessStartInfo]::new($pathreg)
$start.UseShellExecute=$false
$start.CreateNoWindow=$true
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
$start.Environment['VR_PATHREG_OVERRIDE']=$registry
# Inherited overrides must not defeat this child-only registry check.
foreach ($key in @('VR_OVERRIDE','VR_CONFIG_PATH','VR_LOG_PATH')) { [void]$start.Environment.Remove($key) }
$probe=[Diagnostics.Process]::Start($start)
$stdout=$probe.StandardOutput.ReadToEnd()
$stderr=$probe.StandardError.ReadToEnd()
$probe.WaitForExit()
$globalAfter=(Get-FileHash -LiteralPath $globalRegistry).Hash
$settingsAfter=if (Test-Path -LiteralPath $globalSettings) { (Get-FileHash -LiteralPath $globalSettings).Hash } else { $null }
$isolated=$probe.ExitCode -eq 0 -and $stdout.Contains($config.FullName) -and $stdout.Contains($logs.FullName)
$unchanged=$globalBefore -eq $globalAfter -and $settingsBefore -eq $settingsAfter
$receipt=[ordered]@{
    schema=1; runtime=$runtimeRoot; registry=$registry; stdout=$stdout; stderr=$stderr
    pathRegistryIsolationVerified=$isolated; normalConfigurationUnchanged=$unchanged
    globalRegistrySha256=$globalAfter; globalSettingsSha256=$settingsAfter
    steamVrStarted=$false; simulatedControllersAvailable=$false; metroVerified=$false
    controllerBuild=$controller
    limitation='Path selection only; runtime may have other shared state. First startup must occur with existing VR apps and SteamVR closed. Null HMD alone does not supply controllers.'
}
Write-NewJson (Join-Path $root 'preparation.json') $receipt
if (!$isolated -or !$unchanged) { throw 'Isolation preflight failed; inspect preparation.json. Do not launch.' }
$receipt | ConvertTo-Json -Depth 5
