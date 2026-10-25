[CmdletBinding()]
param(
    [string]$SdkDirectory='C:/Projects/Tools/openvr-metro-simulator',
    [Parameter(Mandatory=$true)][string]$OutputDirectory,
    [switch]$AnalogGrip,
    [switch]$HeadsetFixture,
    [ValidateSet('generic','touch','index','vive')][string]$RenderModelProfile='generic'
)
$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $OutputDirectory) { throw 'Use a fresh build directory; preserve prior candidates.' }
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$sdk=(Resolve-Path -LiteralPath $SdkDirectory).Path
& 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/Tools/Launch-VsDevShell.ps1' -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
$out=(New-Item -ItemType Directory -Path $OutputDirectory).FullName
$driver=Join-Path $out 'metro_sim'
$bin=New-Item -ItemType Directory -Path (Join-Path $driver 'bin/win64')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'metro_sim_driver/driver.vrdrivermanifest') -Destination $driver
if($HeadsetFixture){
    $fixtureManifest=Join-Path $driver 'driver.vrdrivermanifest'
    $manifest=Get-Content -LiteralPath $fixtureManifest -Raw | ConvertFrom-Json
    $manifest | Add-Member -NotePropertyName hmd_presence -NotePropertyValue @('*.*')
    $manifest | ConvertTo-Json | Set-Content -LiteralPath $fixtureManifest -Encoding utf8
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'metro_sim_driver/resources') -Destination $driver -Recurse
$defines=@(if($AnalogGrip){'/DMETRO_SIM_ANALOG_GRIP=1'})
if($HeadsetFixture){$defines+='/DMETRO_SIM_HEADSET_FIXTURE=1'}
if($RenderModelProfile -ne 'generic'){$defines+="/DMETRO_SIM_RENDERMODEL_$($RenderModelProfile.ToUpperInvariant())=1"}
& cl.exe /nologo /std:c++17 /EHsc /W4 /WX /MT /LD @defines (Join-Path $PSScriptRoot 'metro_sim_driver/driver.cpp') "/I$sdk/headers" "/Fo$out/driver.obj" "/Fe$bin/driver_metro_sim.dll" /link "/IMPLIB:$out/driver_metro_sim.lib"
if ($LASTEXITCODE -ne 0) { throw 'Driver compile failed.' }
& cl.exe /nologo /std:c++17 /EHsc /W4 /WX /MT (Join-Path $PSScriptRoot 'test_metro_sim_control.cpp') "/Fo$out/control-test.obj" "/Fe$out/control-test.exe"
if ($LASTEXITCODE -ne 0) { throw 'Policy test compile failed.' }
& (Join-Path $out 'control-test.exe')
if ($LASTEXITCODE -ne 0) { throw 'Policy tests failed.' }
& cl.exe /nologo /std:c++17 /EHsc /W4 /WX /MT (Join-Path $PSScriptRoot 'metro_sim_client.cpp') (Join-Path $root 'ThirdParty/openvr/lib/win64/openvr_api.lib') d3d11.lib dxgi.lib "/Fo$out/client.obj" "/Fe$out/metro_sim_client.exe"
if ($LASTEXITCODE -ne 0) { throw 'Client compile failed.' }
Copy-Item -LiteralPath (Join-Path $root 'ThirdParty/openvr/bin/win64/openvr_api.dll') -Destination $out
[ordered]@{sdkCommit=(& git -C $sdk rev-parse HEAD); driver=$driver; dllSha256=(Get-FileHash (Join-Path $bin 'driver_metro_sim.dll')).Hash; analogGrip=[bool]$AnalogGrip; headsetFixture=[bool]$HeadsetFixture; offlinePolicyPassed=$true; runtimePassed=$false} |
    ForEach-Object { $_.renderModelProfile=$RenderModelProfile; $_ } |
    ConvertTo-Json | Set-Content -LiteralPath (Join-Path $out 'build.json') -Encoding utf8
