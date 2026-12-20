[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$PackageRoot,
    [Parameter(Mandatory = $true)]
    [string]$MetroExe,
    [string]$GogMetroExe
)

$ErrorActionPreference = 'Stop'

function Assert-True([bool]$condition, [string]$message) {
    if (-not $condition) { throw $message }
}

function Read-All([string]$path) {
    return [IO.File]::ReadAllText($path)
}

function Assert-Setting([string]$text, [string]$key, [string]$value, [string]$message) {
    $pattern = "(?m)^[ \t]*$([regex]::Escape($key))[ \t]+$([regex]::Escape($value))[ \t]*(?=\r?$)"
    Assert-True ([regex]::Matches($text, $pattern).Count -eq 1) $message
}

$PackageRoot = [IO.Path]::GetFullPath($PackageRoot)
$MetroExe = [IO.Path]::GetFullPath($MetroExe)
Assert-True (Test-Path -LiteralPath (Join-Path $PackageRoot 'payload-manifest.json') -PathType Leaf) 'Package manifest is missing.'
Assert-True (Test-Path -LiteralPath $MetroExe -PathType Leaf) 'Metro executable is missing.'
$payloadManifest = Get-Content -LiteralPath (Join-Path $PackageRoot 'payload-manifest.json') -Raw | ConvertFrom-Json
$withMenuAssets = $payloadManifest.files.path -contains 'optsvr.vfx'
$stockIndex = Join-Path (Split-Path -Parent $MetroExe) 'content.vfx'

function Add-StockIndex([string]$game) {
    if ($withMenuAssets) { Copy-Item -LiteralPath $stockIndex -Destination $game }
}

function Assert-MenuIndexes([string]$game) {
    if (-not $withMenuAssets) { return }
    $expected = [IO.File]::GetLastWriteTimeUtc((Join-Path $game 'content.vfx'))
    foreach ($name in 'optsvr.vfx','range.vfx') {
        $index = Join-Path $game $name
        Assert-True ([IO.File]::Exists($index) -and [IO.File]::GetLastWriteTimeUtc($index) -eq $expected) "$name must match the stock index timestamp."
    }
}

$testRoot = Join-Path ([IO.Path]::GetTempPath()) ("Metro2033ReduxVR-installer-test-" + [guid]::NewGuid().ToString('N'))
$resolvedTemp = [IO.Path]::GetFullPath($testRoot)
Assert-True ($resolvedTemp.StartsWith([IO.Path]::GetFullPath([IO.Path]::GetTempPath()), [StringComparison]::OrdinalIgnoreCase)) 'Unsafe temporary test path.'

try {
    New-Item -ItemType Directory -Path $testRoot -Force | Out-Null

    $missingDrive = [char[]]'ZYXWVUTSRQPONMLKJIHGFED' | Where-Object {
        -not (Get-PSDrive -Name ([string]$_) -ErrorAction SilentlyContinue)
    } | Select-Object -First 1
    Assert-True ([bool]$missingDrive) 'The test requires an unused drive letter.'
    $removedSteamLibrary = "${missingDrive}:\Removed Steam Library"
    $removedGogGame = "${missingDrive}:\Removed GOG Library\Metro 2033 Redux"

    # Existing config: installation must set exactly the required renderer
    # settings and leave SSAA and texture filtering as the player set them. Uninstall restores each unchanged value independently while
    # preserving a later user change and unrelated content.
    $game1 = Join-Path $testRoot 'existing-config'
    $config1 = Join-Path $testRoot 'profiles\existing\user.cfg'
    New-Item -ItemType Directory -Path $game1,(Split-Path -Parent $config1) -Force | Out-Null
    Copy-Item -LiteralPath $MetroExe -Destination (Join-Path $game1 'metro.exe')
    Add-StockIndex $game1
    $before1 = @(
        # Reproduce the formerly shipped Very High value; installation must
        # repair it to the native Medium enum rather than relabeling it.
        'r_quality_level 3'
        'r_dx11_tess 0'
        'r_vsync on'
        'r_supersample 2'
        'r_af_level 0'
        'custom_test_value 10'
        ''
    ) -join "`r`n"
    [IO.File]::WriteAllText($config1, $before1, (New-Object Text.UTF8Encoding($false)))
    & (Join-Path $PackageRoot 'Install-Metro2033ReduxVR.ps1') -GamePath $game1 -UserConfigPath $config1 -NonInteractive
    Assert-MenuIndexes $game1
    $installed1 = Read-All $config1
    Assert-Setting $installed1 'r_quality_level' '1' 'Installer did not force Medium quality.'
    Assert-Setting $installed1 'r_dx11_tess' '1' 'Installer did not force Very High tessellation.'
    Assert-Setting $installed1 'r_vsync' 'off' 'Installer did not disable VSync.'
    Assert-Setting $installed1 'r_supersample' '2' 'Installer changed the player''s SSAA choice.'
    Assert-Setting $installed1 'r_af_level' '0' 'Installer changed the player''s texture filtering choice.'
    Assert-True ($installed1 -match '(?m)^custom_test_value 10\r?$') 'Installer changed an unrelated config value.'
    $record1 = Get-Content -LiteralPath (Join-Path $game1 'Metro2033ReduxVR.install.json') -Raw | ConvertFrom-Json
    Assert-True (@($record1.graphicsSettings.settings).Count -eq 3) 'Install record did not capture exactly the three required graphics settings.'

    $changed1 = $installed1 -replace '(?m)^r_vsync off\r?$', 'r_vsync on'
    $changed1 = $changed1 -replace 'custom_test_value 10', 'custom_test_value 11'
    [IO.File]::WriteAllText($config1, $changed1, (New-Object Text.UTF8Encoding($false)))
    & (Join-Path $PackageRoot 'Uninstall-Metro2033ReduxVR.ps1') -GamePath $game1 -NonInteractive
    $uninstalled1 = Read-All $config1
    Assert-Setting $uninstalled1 'r_quality_level' '3' 'Uninstaller did not restore the previous quality.'
    Assert-Setting $uninstalled1 'r_dx11_tess' '0' 'Uninstaller did not restore the previous tessellation.'
    Assert-Setting $uninstalled1 'r_vsync' 'on' 'Uninstaller overwrote a post-install VSync choice.'
    Assert-Setting $uninstalled1 'r_supersample' '2' 'Uninstaller changed the player''s SSAA choice.'
    Assert-Setting $uninstalled1 'r_af_level' '0' 'Uninstaller changed the player''s texture filtering choice.'
    Assert-True ($uninstalled1 -match '(?m)^custom_test_value 11\r?$') 'Uninstaller overwrote an unrelated post-install change.'

    # Missing config: remove only installer-owned lines and preserve content
    # created after installation.
    $game2 = Join-Path $testRoot 'missing-config'
    $config2 = Join-Path $testRoot 'profiles\missing\user.cfg'
    New-Item -ItemType Directory -Path $game2 -Force | Out-Null
    Copy-Item -LiteralPath $MetroExe -Destination (Join-Path $game2 'metro.exe')
    Add-StockIndex $game2
    & (Join-Path $PackageRoot 'Install-Metro2033ReduxVR.ps1') -GamePath $game2 -UserConfigPath $config2 -NonInteractive
    [IO.File]::AppendAllText($config2, "custom_test_value 7`n", (New-Object Text.UTF8Encoding($false)))
    & (Join-Path $PackageRoot 'Uninstall-Metro2033ReduxVR.ps1') -GamePath $game2 -NonInteractive
    $uninstalled2 = Read-All $config2
    foreach ($key in @('r_quality_level', 'r_dx11_tess', 'r_vsync', 'r_supersample', 'r_af_level')) {
        # SSAA and texture filtering are never written, so none may appear either.
        Assert-True ($uninstalled2 -notmatch "(?m)^$([regex]::Escape($key)) ") "Uninstaller retained installer-owned setting $key."
    }
    Assert-True ($uninstalled2 -match '(?m)^custom_test_value 7\r?$') 'Uninstaller removed later unrelated config content.'

    # Mod settings, calibration and logs: -NonInteractive keeps them; -RemoveSettings
    # moves exactly the mod-owned names into the retained backup and nothing else.
    foreach ($mode in @('keep', 'remove')) {
        $gameS = Join-Path $testRoot "settings-$mode"
        $configS = Join-Path $testRoot "profiles\settings-$mode\user.cfg"
        New-Item -ItemType Directory -Path $gameS -Force | Out-Null
        Copy-Item -LiteralPath $MetroExe -Destination (Join-Path $gameS 'metro.exe')
        Add-StockIndex $gameS
        & (Join-Path $PackageRoot 'Install-Metro2033ReduxVR.ps1') -GamePath $gameS -UserConfigPath $configS -NonInteractive
        $owned = @('vr_menu_settings.txt', 'metro2033vr-runtime.ini', 'vr_compatibility_log.txt', 'vr_equipment_layout.bak', 'vr_range_tutorial_seen')
        foreach ($name in $owned) { [IO.File]::WriteAllText((Join-Path $gameS $name), 'x') }
        New-Item -ItemType Directory -Path (Join-Path $gameS 'vr_diagnostics') -Force | Out-Null
        [IO.File]::WriteAllText((Join-Path $gameS 'vr_diagnostics\input-tracking.csv'), 'x')
        [IO.File]::WriteAllText((Join-Path $gameS 'not_mod_owned.txt'), 'x')
        $record = Get-Content -LiteralPath (Join-Path $gameS 'Metro2033ReduxVR.install.json') -Raw | ConvertFrom-Json
        if ($mode -eq 'keep') {
            & (Join-Path $PackageRoot 'Uninstall-Metro2033ReduxVR.ps1') -GamePath $gameS -NonInteractive
            foreach ($name in $owned + 'vr_diagnostics') { Assert-True (Test-Path -LiteralPath (Join-Path $gameS $name)) "Non-interactive uninstall removed $name." }
        } else {
            & (Join-Path $PackageRoot 'Uninstall-Metro2033ReduxVR.ps1') -GamePath $gameS -NonInteractive -RemoveSettings
            $moved = Get-ChildItem -LiteralPath ([string]$record.backupDirectory) -Directory -Filter 'removed-settings-*' | Select-Object -First 1
            Assert-True ($null -ne $moved) 'Removed settings were not kept in the backup.'
            foreach ($name in $owned + 'vr_diagnostics') {
                Assert-True (-not (Test-Path -LiteralPath (Join-Path $gameS $name))) "-RemoveSettings left $name in the game folder."
                Assert-True (Test-Path -LiteralPath (Join-Path $moved.FullName $name)) "-RemoveSettings lost $name."
            }
        }
        Assert-True (Test-Path -LiteralPath (Join-Path $gameS 'not_mod_owned.txt')) 'Uninstaller removed a file the mod does not own.'
        Assert-True (Test-Path -LiteralPath (Join-Path $gameS 'metro.exe')) 'Uninstaller removed metro.exe.'
    }
    Write-Host 'Mod settings keep/remove cases passed.'

    # Automatic Epic discovery must identify and reject the incompatible build
    # without changing the game or profile.
    $game3 = Join-Path $testRoot 'epic-auto-discovery'
    $epicManifests = Join-Path $testRoot 'epic-manifests'
    $disabledSteam = Join-Path $testRoot 'no-steam-here'
    $localAppData3 = Join-Path $testRoot 'epic-local-app-data'
    $config3 = Join-Path $localAppData3 '4A Games\Metro 2033\epic-profile\user.cfg'
    New-Item -ItemType Directory -Path $game3,$epicManifests,(Split-Path -Parent $config3) -Force | Out-Null
    Copy-Item -LiteralPath $MetroExe -Destination (Join-Path $game3 'metro.exe')
    [IO.File]::WriteAllText($config3, "r_quality_level 2`r`n", (New-Object Text.UTF8Encoding($false)))
    [ordered]@{
        DisplayName = 'Metro 2033 Redux'
        AppName = 'Metro2033Redux'
        InstallLocation = $game3
        LaunchExecutable = 'metro.exe'
    } | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $epicManifests 'metro.item') -Encoding UTF8
    $pwshPath = (Get-Process -Id $PID).Path
    & $pwshPath -NoProfile -File (Join-Path $PackageRoot 'Install-Metro2033ReduxVR.ps1') -SteamRoot $disabledSteam -EpicManifestRoot $epicManifests -GogGamePath $disabledSteam -LocalAppDataRoot $localAppData3 -NonInteractive
    Assert-True ($LASTEXITCODE -eq 1) 'Installer did not reject the discovered Epic installation.'
    $global:LASTEXITCODE = 0
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $game3 'Metro2033ReduxVR.install.json'))) 'Epic rejection created an install record.'
    Assert-Setting (Read-All $config3) 'r_quality_level' '2' 'Epic rejection changed the Metro profile config.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $game3 'd3d11.dll'))) 'Epic rejection changed the game folder.'

    if ($GogMetroExe) {
        $gog = Join-Path $testRoot 'gog-auto-discovery'
        $localAppDataGog = Join-Path $testRoot 'gog-local-app-data'
        $profileGog = Join-Path $localAppDataGog '4A Games\Metro 2033'
        $gogCfg = Join-Path $profileGog 'user.cfg'
        $steamCfg = Join-Path $profileGog '110000100000001\user.cfg'
        New-Item -ItemType Directory -Path $gog,(Split-Path -Parent $steamCfg) -Force | Out-Null
        [IO.File]::WriteAllText((Join-Path $gog 'goggame-1436434037.info'), '{"gameId":"1436434037"}')
        [IO.File]::WriteAllText($steamCfg, "r_quality_level 3`r`n")
        # A GOG marker cannot make a malformed executable usable.
        [IO.File]::WriteAllText((Join-Path $gog 'metro.exe'), 'invalid PE')
        $install = Join-Path $PackageRoot 'Install-Metro2033ReduxVR.ps1'
        $rejection = & $pwshPath -NoProfile -File $install -GamePath $gog -LocalAppDataRoot $localAppDataGog -NonInteractive
        Assert-True ($LASTEXITCODE -eq 1 -and ($rejection -join ' ') -match 'Legacy graphics layout.*metro_2033_redux_legacy.*GOG GALAXY') 'GOG must reject a missing native layout with recovery instructions.'
        Assert-True (-not (Test-Path -LiteralPath $gogCfg)) 'Rejected GOG install created a config.'
        $global:LASTEXITCODE = 0
        Copy-Item -LiteralPath $GogMetroExe -Destination (Join-Path $gog 'metro.exe') -Force
        # A changed file digest alone must not prevent a compatible installation.
        [IO.File]::AppendAllText((Join-Path $gog 'metro.exe'), 'test overlay')
        Add-StockIndex $gog
        & $install -SteamRoot $removedSteamLibrary -EpicManifestRoot $epicManifests -GogGamePath $gog -LocalAppDataRoot $localAppDataGog -NonInteractive
        Assert-MenuIndexes $gog
        Assert-Setting (Read-All $gogCfg) 'r_quality_level' '1' 'GOG install did not prepare its root config.'
        Assert-Setting (Read-All $steamCfg) 'r_quality_level' '3' 'GOG install modified the Steam profile.'
        & (Join-Path $PackageRoot 'Uninstall-Metro2033ReduxVR.ps1') -SteamRoot $removedSteamLibrary -EpicManifestRoot $epicManifests -GogGamePath $gog -NonInteractive
        Assert-True (-not (Test-Path -LiteralPath $gogCfg)) 'GOG uninstall retained an installer-created config.'
        Assert-True (-not (Test-Path -LiteralPath (Join-Path $gog 'Metro2033ReduxVR.install.json'))) 'GOG uninstall retained the install record.'
    }

    # A clean Steam profile can be located before user.cfg exists by converting
    # Steam's most-recent 64-bit account ID to Metro's hexadecimal profile ID.
    $steamRoot4 = Join-Path $testRoot 'steam-root'
    $steamLibrary4 = Join-Path $testRoot 'moved-steam-library'
    $game4 = Join-Path $steamLibrary4 'steamapps\common\Metro 2033 Redux'
    $localAppData4 = Join-Path $testRoot 'steam-local-app-data'
    $steamId4 = '76561197991565051'
    $profileId4 = ([Convert]::ToUInt64($steamId4, 10)).ToString('x')
    $config4 = Join-Path $localAppData4 "4A Games\Metro 2033\$profileId4\user.cfg"
    New-Item -ItemType Directory -Path $game4,(Join-Path $steamRoot4 'config'),(Join-Path $steamRoot4 'steamapps') -Force | Out-Null
    Copy-Item -LiteralPath $MetroExe -Destination (Join-Path $game4 'metro.exe')
    Add-StockIndex $game4
    $libraryFile = Join-Path $steamRoot4 'steamapps\libraryfolders.vdf'
    $libraryContents = @($removedSteamLibrary, $steamLibrary4) | ForEach-Object {
        '    "path" "{0}"' -f $_.Replace('\', '\\')
    }
    [IO.File]::WriteAllLines($libraryFile, [string[]]$libraryContents)
    $originalLibraryHash = (Get-FileHash -LiteralPath $libraryFile).Hash
    $loginUsers = @"
"users"
{
    "$steamId4"
    {
        "AccountName" "tester"
        "MostRecent" "1"
    }
}
"@
    [IO.File]::WriteAllText((Join-Path $steamRoot4 'config\loginusers.vdf'), $loginUsers, (New-Object Text.UTF8Encoding($false)))
    & (Join-Path $PackageRoot 'Install-Metro2033ReduxVR.ps1') -SteamRoot $steamRoot4 -EpicManifestRoot $null -GogGamePath $removedGogGame -LocalAppDataRoot $localAppData4 -NonInteractive
    Assert-MenuIndexes $game4
    Assert-True (Test-Path -LiteralPath $config4 -PathType Leaf) 'Installer did not derive the clean Steam Metro profile path.'
    Assert-Setting (Read-All $config4) 'r_quality_level' '1' 'Installer did not configure the derived Steam profile.'
    Assert-True (Test-Path -LiteralPath (Join-Path $game4 'Metro2033ReduxVR.install.json')) 'Installer did not use the moved Steam library.'
    & (Join-Path $PackageRoot 'Uninstall-Metro2033ReduxVR.ps1') -SteamRoot $steamRoot4 -EpicManifestRoot $null -GogGamePath $removedGogGame -NonInteractive
    Assert-True (-not (Test-Path -LiteralPath $config4)) 'Uninstaller did not remove the installer-created Steam profile config.'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $game4 'Metro2033ReduxVR.install.json'))) 'Steam uninstall retained the install record.'
    Assert-True ((Get-FileHash -LiteralPath $libraryFile).Hash -eq $originalLibraryHash) 'Install or uninstall changed Steam library metadata.'

    Write-Output 'Tester installer graphics enforcement, stale-library discovery, profile restoration, and Epic rejection tests passed.'
}
finally {
    if (Test-Path -LiteralPath $resolvedTemp) {
        Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
    }
}
