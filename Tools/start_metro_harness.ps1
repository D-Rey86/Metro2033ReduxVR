[CmdletBinding()]
param(
    [string]$GameDirectory = 'H:\Games\Steam\steamapps\common\Metro 2033 Redux',
    [string]$SteamExecutable = 'C:\Program Files (x86)\Steam\steam.exe',
    [Parameter(Mandatory=$true)][string]$Receipt,
    [string]$SimulationProfile
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Receipt) { throw 'Receipt already exists; choose a fresh path.' }
if (Get-Process metro -ErrorAction SilentlyContinue) { throw 'Metro already running; do not replace an existing session.' }
$gameRoot = (Resolve-Path -LiteralPath $GameDirectory).Path
$exe = Join-Path $gameRoot 'metro.exe'
$dll = Join-Path $gameRoot 'd3d11.dll'
$marker = Join-Path $gameRoot 'VisualGestures\enable_metro_test_harness.txt'
foreach ($path in @($exe,$dll,$marker,$SteamExecutable)) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing prerequisite: $path" }
}
$dllBytes = [IO.File]::ReadAllBytes($dll)
if (![Text.Encoding]::ASCII.GetString($dllBytes).Contains('metro-harness-v1')) {
    throw 'Installed DLL is not a harness build. No automatic deployment performed.'
}
$manifestPath = Join-Path (Split-Path (Split-Path $gameRoot -Parent) -Parent) 'appmanifest_286690.acf'
$manifest = Get-Content -LiteralPath $manifestPath -Raw
if ($manifest -notmatch '"appid"\s+"286690"' -or $manifest -notmatch '"installdir"\s+"Metro 2033 Redux"') {
    throw 'Steam manifest identity mismatch.'
}
$record = [ordered]@{
    schema=1; launchedUtc=[DateTime]::UtcNow.ToString('o'); route='Steam -applaunch 286690'
    game=$gameRoot; installedDllSha256=(Get-FileHash -LiteralPath $dll).Hash
    processId=$null; windowTitle=$null; processObserved=$false; gameplayVerified=$false
    limitation='Process launch only. Observe the actual menu, select Continue, and require a fresh safe harness heartbeat.'
}
$simRegistry=$null
if ($SimulationProfile) {
    $simRoot=(Resolve-Path -LiteralPath $SimulationProfile).Path
    $simPreparation=Get-Content (Join-Path $simRoot 'preparation.json') -Raw | ConvertFrom-Json
    if (!$simPreparation.pathRegistryIsolationVerified -or !$simPreparation.controllerBuild) { throw 'Not a prepared controller profile.' }
    $server=@(Get-Process vrserver -ErrorAction SilentlyContinue)
    if ($server.Count -ne 1) { throw 'Exactly one prepared SteamVR server must already be running.' }
    $expectedDriver=Join-Path $simPreparation.controllerBuild.driver 'bin/win64/driver_metro_sim.dll'
    if (!($server[0].Modules | Where-Object { $_.FileName -eq $expectedDriver })) { throw 'Running server does not contain this profile controller driver.' }
    $simRegistry=Join-Path $simRoot 'openvrpaths.vrpath'
    $record.route='Direct executable with child-only SteamAppId and private OpenVR registry'
    $record.simulationRegistry=$simRegistry
}
try {
    if ($simRegistry) {
        # An already-running Steam client does not inherit an applauch helper's environment.
        $start=[Diagnostics.ProcessStartInfo]::new($exe)
        $start.WorkingDirectory=$gameRoot
        $start.UseShellExecute=$false
        $start.CreateNoWindow=$true
        $start.WindowStyle=[Diagnostics.ProcessWindowStyle]::Hidden
        $start.Environment['VR_PATHREG_OVERRIDE']=$simRegistry
        $start.Environment['SteamAppId']='286690'
        foreach ($key in @('VR_OVERRIDE','VR_CONFIG_PATH','VR_LOG_PATH')) { [void]$start.Environment.Remove($key) }
        [void][Diagnostics.Process]::Start($start)
    } else {
        Start-Process -FilePath $SteamExecutable -ArgumentList '-applaunch','286690' -WindowStyle Hidden
    }
    $deadline = [DateTime]::UtcNow.AddSeconds(60)
    do {
        $candidates = @(Get-Process metro -ErrorAction SilentlyContinue)
        if ($candidates.Count -gt 1) { throw 'Ambiguous Metro processes.' }
        if ($candidates.Count -eq 1) {
            $gameProcess = $candidates[0]
            if ($gameProcess.Path -ne $exe) { throw 'Steam launched a different install.' }
            $record.processId=$gameProcess.Id
            $record.windowTitle=$gameProcess.MainWindowTitle
            $record.processObserved=$true
            break
        }
        Start-Sleep -Milliseconds 500
    } while ([DateTime]::UtcNow -lt $deadline)
    if (!$record.processObserved) { throw 'No Metro process within 60 seconds.' }
} catch {
    $record.error=$_.Exception.Message
    throw
} finally {
    $receiptPath=[IO.Path]::GetFullPath($Receipt)
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($receiptPath)) | Out-Null
    $stream=[IO.File]::Open($receiptPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
    $writer=[IO.StreamWriter]::new($stream)
    try { $writer.Write(($record | ConvertTo-Json -Depth 4)) } finally { $writer.Dispose() }
}
$record | ConvertTo-Json -Depth 4
