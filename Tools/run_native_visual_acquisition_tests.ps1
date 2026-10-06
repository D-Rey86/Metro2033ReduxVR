[CmdletBinding()]
param([switch]$Hardware)
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$outputDir = Join-Path $repoRoot 'Builds/native-private-acquisition-20260926'
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vsPath) { throw 'Visual Studio C++ tools not found' }
& (Join-Path $vsPath 'Common7/Tools/Launch-VsDevShell.ps1') -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
Push-Location $repoRoot
try {
    $exe = Join-Path $outputDir 'test.exe'
    & cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 Tools/test_native_visual_acquisition.cpp "/Fo$outputDir/test.obj" "/Fe$exe" /link d3d11.lib d3dcompiler.lib
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed' }
    & $exe
    if ($LASTEXITCODE -ne 0) { throw 'WARP acquisition test failed' }
    if ($Hardware) {
        & $exe --hardware
        if ($LASTEXITCODE -ne 0) { throw 'Hardware acquisition test failed' }
    }
    $report = Get-Content -Raw (Join-Path $outputDir 'test-acquisition.json') | ConvertFrom-Json
    if ($report.ready_mask -ne 63 -or $report.seen_mask -ne 63 -or !$report.acquisition_only -or
        @($report.results | Where-Object { $_ -ne '00000000' }).Count) { throw 'Report validation failed' }
} finally { Pop-Location }
