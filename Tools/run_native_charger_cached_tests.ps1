[CmdletBinding()]
param([switch]$Hardware)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$out=Join-Path $root 'Builds/charger-startup-resources-20260927/cold-tests'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$recipes=Join-Path $root 'Builds/charger-startup-resources-20260927/captured'
$partial=Join-Path $out 'incomplete-recipes'
New-Item -ItemType Directory -Force -Path $partial | Out-Null
if(Test-Path -LiteralPath (Join-Path $partial 'native_charger_pipeline_5.bin')){throw 'Invalid partial fixture'}
foreach($i in 0..4){Copy-Item -LiteralPath (Join-Path $recipes "native_charger_pipeline_$i.bin") -Destination $partial}
& 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/Tools/Launch-VsDevShell.ps1' -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
$exe=Join-Path $out 'test.exe'
& cl.exe /nologo /std:c++14 /EHsc /W4 /WX /O2 (Join-Path $PSScriptRoot 'test_native_charger_cached_asset.cpp') "/Fo$out/test.obj" "/Fe$exe" /link d3d11.lib
if($LASTEXITCODE -ne 0){throw 'Cold asset compilation failed'}
$argsList=@('H:/Games/Steam/steamapps/common/Metro 2033 Redux/VisualGestures/approved-native-charger',
    (Join-Path $root 'Builds/native-visual-shader-observation-20260926/captured'),$recipes,
    (Join-Path $root 'Builds/charger-startup-resources-20260927/materials/captured'),$partial,
    (Join-Path $root 'Builds/native-charger-animation-observation-v2-20260926/captured/body-transfer-fixtures.bin'))
& $exe warp @argsList
if($LASTEXITCODE -ne 0){throw 'WARP cold asset failed'}
if($Hardware){& $exe hardware @argsList;if($LASTEXITCODE -ne 0){throw 'Hardware cold asset failed'}}
