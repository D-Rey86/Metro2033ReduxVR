[CmdletBinding()]
param([switch]$Hardware, [string]$NativeDepthShader = '', [string]$ForegroundShader = '')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$outputDir = Join-Path $repoRoot 'Builds\native-visual-replay-tests'
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vsPath) { throw 'Visual Studio C++ tools not found.' }
& (Join-Path $vsPath 'Common7\Tools\Launch-VsDevShell.ps1') -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
$equipmentCameraSource = Join-Path $PSScriptRoot 'test_native_equipment_camera.cpp'
$equipmentCameraExe = Join-Path $outputDir 'test_native_equipment_camera.exe'
$equipmentCameraObj = Join-Path $outputDir 'test_native_equipment_camera.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $equipmentCameraSource "/Fo$equipmentCameraObj" "/Fe$equipmentCameraExe"
if ($LASTEXITCODE -ne 0) { throw 'Equipment camera test compilation failed.' }
& $equipmentCameraExe
if ($LASTEXITCODE -ne 0) { throw 'Equipment camera test failed.' }
$source = Join-Path $PSScriptRoot 'test_native_visual_replay_state.cpp'
$exe = Join-Path $outputDir 'test_native_visual_replay_state.exe'
$obj = Join-Path $outputDir 'test_native_visual_replay_state.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $source "/Fo$obj" "/Fe$exe" /link d3d11.lib
if ($LASTEXITCODE -ne 0) { throw 'Replay test compilation failed.' }
& $exe
if ($LASTEXITCODE -ne 0) { throw 'WARP replay test failed.' }
if ($Hardware) {
    & $exe --hardware
    if ($LASTEXITCODE -ne 0) { throw 'Hardware replay test failed.' }
}
$recipeSource = Join-Path $PSScriptRoot 'test_native_visual_pipeline_recipe.cpp'
$recipeExe = Join-Path $outputDir 'test_native_visual_pipeline_recipe.exe'
$recipeObj = Join-Path $outputDir 'test_native_visual_pipeline_recipe.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $recipeSource "/Fo$recipeObj" "/Fe$recipeExe" /link d3d11.lib
if ($LASTEXITCODE -ne 0) { throw 'Pipeline recipe test compilation failed.' }
& $recipeExe
if ($LASTEXITCODE -ne 0) { throw 'WARP pipeline recipe test failed.' }
if ($Hardware) {
    & $recipeExe --hardware
    if ($LASTEXITCODE -ne 0) { throw 'Hardware pipeline recipe test failed.' }
}
$pixelSource = Join-Path $PSScriptRoot 'test_native_visual_pass.cpp'
$pixelExe = Join-Path $outputDir 'test_native_visual_pass.exe'
$pixelObj = Join-Path $outputDir 'test_native_visual_pass.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $pixelSource "/Fo$pixelObj" "/Fe$pixelExe" /link d3d11.lib d3dcompiler.lib
if ($LASTEXITCODE -ne 0) { throw 'Pixel test compilation failed.' }
$pixelArgs = @()
if ($NativeDepthShader) {
    $resolvedShader = (Resolve-Path -LiteralPath $NativeDepthShader).Path
    $pixelArgs += @('--native-depth-shader', $resolvedShader)
}
if ($ForegroundShader) {
    if (!$NativeDepthShader) { throw 'ForegroundShader requires NativeDepthShader.' }
    $pixelArgs += @('--foreground-shader', (Resolve-Path -LiteralPath $ForegroundShader).Path)
}
& $pixelExe @pixelArgs
if ($LASTEXITCODE -ne 0) { throw 'WARP pixel test failed.' }
if ($Hardware) {
    & $pixelExe --hardware @pixelArgs
    if ($LASTEXITCODE -ne 0) { throw 'Hardware pixel test failed.' }
}
$routeSource = Join-Path $PSScriptRoot 'test_native_visual_routes.cpp'
$routeExe = Join-Path $outputDir 'test_native_visual_routes.exe'
$routeObj = Join-Path $outputDir 'test_native_visual_routes.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $routeSource "/Fo$routeObj" "/Fe$routeExe" /link d3d11.lib
if ($LASTEXITCODE -ne 0) { throw 'Route test compilation failed.' }
& $routeExe
if ($LASTEXITCODE -ne 0) { throw 'WARP route test failed.' }
if ($Hardware) {
    & $routeExe --hardware
    if ($LASTEXITCODE -ne 0) { throw 'Hardware route test failed.' }
}
$textureSource = Join-Path $PSScriptRoot 'test_native_visual_live_texture.cpp'
$textureExe = Join-Path $outputDir 'test_native_visual_live_texture.exe'
$textureObj = Join-Path $outputDir 'test_native_visual_live_texture.obj'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 $textureSource "/Fo$textureObj" "/Fe$textureExe" /link d3d11.lib
if ($LASTEXITCODE -ne 0) { throw 'Live texture test compilation failed.' }
& $textureExe
if ($LASTEXITCODE -ne 0) { throw 'WARP live texture test failed.' }
if ($Hardware) {
    & $textureExe --hardware
    if ($LASTEXITCODE -ne 0) { throw 'Hardware live texture test failed.' }
}
