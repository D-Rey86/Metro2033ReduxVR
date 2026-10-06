[CmdletBinding()]
param([switch]$Hardware, [string]$AssetDirectory = 'Builds/native-charger-approved-runtime-20260926', [string]$MountFixtures = '', [string]$ProjectionFixtures = '')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$outputDir = Join-Path $repoRoot 'Builds/native-visual-replay-tests'
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vsPath) { throw 'Visual Studio C++ tools not found.' }
& (Join-Path $vsPath 'Common7/Tools/Launch-VsDevShell.ps1') -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
$source = Join-Path $PSScriptRoot 'test_native_charger_shader.cpp'
$exe = Join-Path $outputDir 'test_native_charger_shader.exe'
$obj = Join-Path $outputDir 'test_native_charger_shader.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $source "/Fo$obj" "/Fe$exe" /link d3d11.lib
if ($LASTEXITCODE -ne 0) { throw 'Native shader test compilation failed.' }
$warpArguments = @($AssetDirectory, '--warp')
if ($ProjectionFixtures -and !$MountFixtures) { throw 'Projection fixtures require the existing mount fixtures too.' }
if ($MountFixtures) { $warpArguments += $MountFixtures }
if ($ProjectionFixtures) { $warpArguments += $ProjectionFixtures }
& $exe @warpArguments
if ($LASTEXITCODE -ne 0) { throw 'Native shader WARP test failed.' }
if ($Hardware) {
    $hardwareArguments = @($AssetDirectory, '--hardware')
    if ($MountFixtures) { $hardwareArguments += $MountFixtures }
    if ($ProjectionFixtures) { $hardwareArguments += $ProjectionFixtures }
    & $exe @hardwareArguments
    if ($LASTEXITCODE -ne 0) { throw 'Native shader hardware test failed.' }
}
