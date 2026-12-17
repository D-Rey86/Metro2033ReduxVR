[CmdletBinding()]
param(
    [string]$GamePath,
    [AllowNull()][string]$SteamRoot = (Get-ItemProperty -Path 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath,
    [AllowNull()][string]$EpicManifestRoot = $(if ($env:ProgramData) { Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests' }),
    [AllowNull()][string]$GogGamePath,
    [AllowNull()][string]$LocalAppDataRoot = $env:LOCALAPPDATA,
    [string]$UserConfigPath,
    [switch]$NonInteractive
)

$ErrorActionPreference = 'Stop'
$expectedExeSha256 = '183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15'
$gogExeSha256 = '1C67EA9FB9B13B5A17440535AC547C363EE9C9A3629BCC5870ACC3829D2B5A3F'
$backupRoot = $null
$installed = New-Object System.Collections.Generic.List[object]
$graphicsConfigChanged = $false
$graphicsConfigExisted = $false
$graphicsBackupPath = $null
$graphicsSettingsState = @()
$requiredGraphicsSettings = @(
    # Verified Legacy native token table: Low=0, Medium=1, High=2, Very High=3.
    [pscustomobject]@{ Key = 'r_quality_level'; Value = '1'; Name = 'Quality'; DisplayValue = 'Medium' },
    [pscustomobject]@{ Key = 'r_dx11_tess'; Value = '1'; Name = 'Tessellation'; DisplayValue = 'Very High' },
    [pscustomobject]@{ Key = 'r_vsync'; Value = 'off'; Name = 'VSync'; DisplayValue = 'Off' }
)

# Check the extracted root even on a first install. Do not leave the player
# with a package that cannot later remove the mod.
foreach ($required in 'Install.cmd','Uninstall.cmd','Uninstall-Metro2033ReduxVR.ps1','StoreDiscovery.ps1','payload-manifest.json') {
    $path = [IO.Path]::Combine($PSScriptRoot,$required)
    if (![IO.File]::Exists($path) -or (Get-Item -LiteralPath $path).Length -eq 0) {
        Write-Host "Missing $required. Use Extract All on the complete mod ZIP and try again." -ForegroundColor Red
        if (!$NonInteractive) { Read-Host 'Press Enter to close' | Out-Null }
        exit 1
    }
}
. (Join-Path $PSScriptRoot 'StoreDiscovery.ps1')
$discovery = @{ SteamRoot = $SteamRoot; EpicManifestRoot = $EpicManifestRoot }
if ($PSBoundParameters.ContainsKey('GogGamePath')) {
    $discovery['GogPaths'] = @($GogGamePath)
}

function Find-MetroInstallation {
    $candidates = @(Get-MetroGameCandidates @discovery)
    $available = New-Object System.Collections.Generic.List[object]
    $supported = @(foreach ($candidate in $candidates) {
        try {
            $hash = (Get-FileHash -LiteralPath ([IO.Path]::Combine($candidate.Path, 'metro.exe')) -Algorithm SHA256).Hash
        }
        catch { continue }
        $available.Add($candidate)
        if (($candidate.Store -eq 'Steam' -and $hash -eq $expectedExeSha256) -or
            ($candidate.Store -eq 'GOG' -and $hash -eq $gogExeSha256)) { $candidate }
    })
    if ($supported.Count -eq 1) { return $supported[0] }
    if ($supported.Count -gt 1) {
        if ($NonInteractive) { throw 'Multiple Legacy installations were found. Specify GamePath.' }
        Write-Host 'Select the Metro Legacy installation to mod.'
        for ($i = 0; $i -lt $supported.Count; ++$i) {
            Write-Host "[$($i + 1)] $($supported[$i].Store) - $($supported[$i].Path)"
        }
        $index = 0
        if (-not [int]::TryParse((Read-Host 'Enter the installation number'), [ref]$index) -or
            $index -lt 1 -or $index -gt $supported.Count) { throw 'A valid installation was not selected.' }
        return $supported[$index - 1]
    }
    if ($available.Count -gt 0) { return $available[0] }
    return $null
}

function Get-MostRecentSteamProfileId {
    $text = Read-SteamVdf $SteamRoot 'config\loginusers.vdf'
    if (-not $text) { return $null }
    $accounts = @([regex]::Matches(
        $text,
        '(?ms)^\s*"(?<id>[0-9]{17})"\s*\{(?<body>.*?)^\s*\}'))
    if ($accounts.Count -eq 0) { return $null }
    $selected = @($accounts | Where-Object {
        $_.Groups['body'].Value -match '(?m)^\s*"MostRecent"\s*"1"\s*$'
    })
    if ($selected.Count -eq 1) {
        $steamId = $selected[0].Groups['id'].Value
    }
    elseif ($accounts.Count -eq 1) {
        $steamId = $accounts[0].Groups['id'].Value
    }
    else {
        return $null
    }

    try { return ([Convert]::ToUInt64($steamId, 10)).ToString('x') }
    catch { return $null }
}

function Resolve-MetroUserConfig([string]$store) {
    if (-not $LocalAppDataRoot) {
        throw 'LOCALAPPDATA is unavailable, so Metro user.cfg cannot be located safely.'
    }
    $profileRoot = Join-Path $LocalAppDataRoot '4A Games\Metro 2033'

    if ($store -eq 'GOG') {
        # GOG Legacy opens the root config. The numbered folders belong to Steam.
        return Join-Path $profileRoot 'user.cfg'
    }
    if ($store -eq 'Steam') {
        $steamProfileId = Get-MostRecentSteamProfileId
        if ($steamProfileId) {
            return Join-Path (Join-Path $profileRoot $steamProfileId) 'user.cfg'
        }
    }

    $existing = @()
    if (Test-Path -LiteralPath $profileRoot -PathType Container) {
        $existing = @(Get-ChildItem -LiteralPath $profileRoot -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Join-Path $_.FullName 'user.cfg' } |
            Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
    }
    if ($existing.Count -eq 1) { return $existing[0] }
    if ($existing.Count -gt 1) {
        if ($NonInteractive) {
            throw 'Multiple Metro profiles contain user.cfg; specify UserConfigPath explicitly.'
        }
        Write-Host ''
        Write-Host 'Multiple Metro profiles were found:' -ForegroundColor Yellow
        for ($i = 0; $i -lt $existing.Count; ++$i) {
            Write-Host "[$($i + 1)] $($existing[$i])"
        }
        $selection = Read-Host 'Enter the number of the profile to configure'
        $index = 0
        if (-not [int]::TryParse($selection, [ref]$index) -or
            $index -lt 1 -or $index -gt $existing.Count) {
            throw 'A valid Metro profile was not selected.'
        }
        return $existing[$index - 1]
    }

    throw 'Metro has not created a user profile yet. Launch Metro once without the mod, close it, then run this installer again.'
}

function Stop-WithMessage([string]$message) {
    Write-Host ''
    Write-Host $message -ForegroundColor Red
    if (-not $NonInteractive) {
        Write-Host ''
        Read-Host 'Press Enter to close' | Out-Null
    }
    exit 1
}

function Read-TextFile([string]$path) {
    $reader = New-Object IO.StreamReader($path, [Text.Encoding]::Default, $true)
    try {
        $text = $reader.ReadToEnd()
        return [pscustomobject]@{ Text = $text; Encoding = $reader.CurrentEncoding }
    }
    finally {
        $reader.Dispose()
    }
}

function Set-MetroGraphicsSettings([string]$path, [object[]]$settings) {
    if (Test-Path -LiteralPath $path -PathType Leaf) {
        $document = Read-TextFile $path
        $text = $document.Text
        $encoding = $document.Encoding
    }
    else {
        $text = ''
        $encoding = New-Object Text.UTF8Encoding($false)
    }

    $newline = if ($text.Contains("`r`n")) { "`r`n" } else { "`n" }
    $records = New-Object System.Collections.Generic.List[object]
    foreach ($setting in $settings) {
        $key = [string]$setting.Key
        $value = [string]$setting.Value
        $linePattern = "(?m)^[ \t]*$([regex]::Escape($key))[ \t]+([^\s\r\n]+)[ \t]*(?=\r?$)"
        $settingMatches = [regex]::Matches($text, $linePattern)
        if ($settingMatches.Count -gt 1) {
            throw "user.cfg contains more than one $key entry; no graphics setting was changed."
        }

        $existed = $settingMatches.Count -eq 1
        $previous = if ($existed) { $settingMatches[0].Groups[1].Value } else { $null }
        $records.Add([pscustomobject]@{
            key = $key
            displayName = [string]$setting.Name
            settingExistedBefore = $existed
            previousValue = $previous
            installedValue = $value
        })

        if ($existed) {
            $text = [regex]::Replace($text, $linePattern, "$key $value")
        }
        else {
            $prefix = if ($text.Length -gt 0 -and -not $text.EndsWith("`n")) { $newline } else { '' }
            $text = $text + $prefix + "$key $value" + $newline
        }
    }

    [IO.File]::WriteAllText($path, $text, $encoding)
    return $records
}

try {
    if (Test-MetroProcessRunning) {
        Stop-WithMessage 'Metro 2033 Redux is running. Close the game, then run the installer again.'
    }

    $detectedStore = 'Unknown'
    if (-not $GamePath) {
        $installation = Find-MetroInstallation
        if ($installation) {
            $GamePath = $installation.Path
            $detectedStore = $installation.Store
        }
    }
    if (-not $GamePath -and -not $NonInteractive) {
        Write-Host 'In Steam, use Manage > Browse local files. In GOG GALAXY, use Manage installation > Show folder.'
        $GamePath = Read-Host 'Metro was not found automatically. Enter the folder containing metro.exe'
    }
    if (-not $GamePath) {
        Stop-WithMessage 'Metro 2033 Redux could not be found.'
    }

    $GamePath = [IO.Path]::GetFullPath($GamePath.Trim('"'))
    if ($detectedStore -eq 'Unknown') {
        foreach ($candidate in @(Get-MetroGameCandidates @discovery)) {
            if ([IO.Path]::GetFullPath($candidate.Path).Equals($GamePath, [StringComparison]::OrdinalIgnoreCase)) {
                $detectedStore = $candidate.Store
                break
            }
        }
    }
    if ($detectedStore -eq 'Unknown' -and (Test-GogMetroFolder $GamePath)) { $detectedStore = 'GOG' }
    if ($detectedStore -eq 'Epic Games Store') {
        Stop-WithMessage 'The Epic Games Store version is unsupported. Install Legacy Metro 2033 Redux from Steam or GOG.'
    }
    $metroExe = [IO.Path]::Combine($GamePath, 'metro.exe')
    if (-not [IO.File]::Exists($metroExe)) {
        Stop-WithMessage "metro.exe was not found in: $GamePath"
    }
    $existingRecord = Join-Path $GamePath 'Metro2033ReduxVR.install.json'
    if (Test-Path -LiteralPath $existingRecord -PathType Leaf) {
        Stop-WithMessage 'Metro2033ReduxVR is already recorded as installed. Run Uninstall.cmd before installing this build.'
    }

    $actualExeSha256 = (Get-FileHash -LiteralPath $metroExe -Algorithm SHA256).Hash.ToUpperInvariant()
    if ($detectedStore -eq 'GOG' -and $actualExeSha256 -ne $gogExeSha256) {
        Stop-WithMessage 'Only GOG Legacy Metro 2033 Redux 1.0.0.3 is supported. Open Metro in GOG GALAXY and choose Manage installation > Configure > Installation > Beta channels. Select metro_2033_redux_legacy and wait for the download to finish.'
    }
    if ($detectedStore -ne 'GOG' -and $actualExeSha256 -ne $expectedExeSha256) {
        Stop-WithMessage "Only Steam Legacy Metro 2033 Redux 1.0.0.3 is supported. In Steam, right-click Metro 2033 Redux and open Properties > Game Versions & Betas (or Betas). Select metro_2033_redux_legacy and wait for the download to finish.`nExpected: $expectedExeSha256`nFound:    $actualExeSha256"
    }

    $payloadRoot = Join-Path $PSScriptRoot 'Payload'
    $payloadManifestPath = Join-Path $PSScriptRoot 'payload-manifest.json'
    if (-not (Test-Path -LiteralPath $payloadManifestPath)) {
        Stop-WithMessage 'payload-manifest.json is missing. Re-extract the complete tester package.'
    }
    $payloadManifest = Get-Content -LiteralPath $payloadManifestPath -Raw | ConvertFrom-Json
    $menuIndexes = @('optsvr.vfx', 'range.vfx')
    $stockIndexTime = $null
    if (@($payloadManifest.files | Where-Object { $_.path -in $menuIndexes }).Count) {
        $stockIndex = Join-Path $GamePath 'content.vfx'
        $stockIndexHash = '5E8E8028EB2E5026F6659320E35093BD997A7DE37C29AFACA7DB200A86C9A991'
        if (-not [IO.File]::Exists($stockIndex) -or (Get-FileHash -LiteralPath $stockIndex).Hash -ne $stockIndexHash) {
            Stop-WithMessage 'Legacy content.vfx is missing or different. Verify the Legacy game files in Steam or GOG GALAXY and try again.'
        }
        $stockIndexTime = [IO.File]::GetLastWriteTimeUtc($stockIndex)
    }

    foreach ($file in $payloadManifest.files) {
        $source = Join-Path $payloadRoot $file.path
        if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
            Stop-WithMessage "Package payload is incomplete: $($file.path) is missing."
        }
        $actual = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToUpperInvariant()
        if ($actual -ne $file.sha256.ToUpperInvariant()) {
            Stop-WithMessage "Package integrity check failed for $($file.path). Re-download or re-copy the ZIP."
        }
    }

    if (-not $UserConfigPath) {
        $UserConfigPath = Resolve-MetroUserConfig -store $detectedStore
    }
    $graphicsConfigPath = [IO.Path]::GetFullPath($UserConfigPath.Trim('"'))
    $graphicsConfigDirectory = Split-Path -Parent $graphicsConfigPath
    if (-not (Test-Path -LiteralPath $graphicsConfigDirectory -PathType Container)) {
        New-Item -ItemType Directory -Path $graphicsConfigDirectory -Force | Out-Null
    }

    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $backupRoot = Join-Path $GamePath "Metro2033ReduxVR_Backups\$stamp"
    New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null

    $graphicsConfigExisted = Test-Path -LiteralPath $graphicsConfigPath -PathType Leaf
    if ($graphicsConfigExisted) {
        $graphicsBackupPath = Join-Path $backupRoot 'user.cfg.pre-install'
        Copy-Item -LiteralPath $graphicsConfigPath -Destination $graphicsBackupPath -Force
    }

    foreach ($file in $payloadManifest.files) {
        $relative = [string]$file.path
        $source = Join-Path $payloadRoot $relative
        $target = Join-Path $GamePath $relative
        $targetDirectory = Split-Path -Parent $target
        New-Item -ItemType Directory -Path $targetDirectory -Force | Out-Null

        $existed = Test-Path -LiteralPath $target -PathType Leaf
        if ($existed) {
            $backup = Join-Path $backupRoot $relative
            New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
            Copy-Item -LiteralPath $target -Destination $backup -Force
        }
        $installed.Add([pscustomobject]@{
            path = $relative
            sha256 = $file.sha256.ToUpperInvariant()
            existedBefore = $existed
        })
        Copy-Item -LiteralPath $source -Destination $target -Force
        if ($relative -in $menuIndexes) {
            [IO.File]::SetLastWriteTimeUtc($target, $stockIndexTime)
            if ([IO.File]::GetLastWriteTimeUtc($target) -ne $stockIndexTime) {
                throw "Could not match the Legacy index timestamp for $relative. Install Metro and the mod on an NTFS drive."
            }
        }
        $installedHash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToUpperInvariant()
        if ($installedHash -ne $file.sha256.ToUpperInvariant()) {
            throw "Installed-file verification failed for $relative"
        }
    }

    # Set only the renderer state the VR routes require. SSAA and texture
    # filtering stay the player's choice, so reinstalling or upgrading keeps them.
    $graphicsConfigChanged = $true
    $graphicsSettingsState = @(Set-MetroGraphicsSettings -path $graphicsConfigPath -settings $requiredGraphicsSettings)
    $installedConfigText = (Read-TextFile $graphicsConfigPath).Text
    foreach ($setting in $requiredGraphicsSettings) {
        $key = [string]$setting.Key
        $expectedValue = [string]$setting.Value
        $pattern = "(?m)^[ \t]*$([regex]::Escape($key))[ \t]+([^\s\r\n]+)[ \t]*(?=\r?$)"
        $installedMatches = [regex]::Matches($installedConfigText, $pattern)
        if ($installedMatches.Count -ne 1 -or
            -not $installedMatches[0].Groups[1].Value.Equals($expectedValue, [StringComparison]::OrdinalIgnoreCase)) {
            throw "$($setting.Name) verification failed after updating user.cfg."
        }
    }

    $installRecord = [ordered]@{
        product = 'Metro2033ReduxVR'
        release = $payloadManifest.release
        sourceCommit = $payloadManifest.sourceCommit
        installedAt = (Get-Date).ToString('o')
        gamePath = $GamePath
        gameExeSha256 = $actualExeSha256
        backupDirectory = $backupRoot
        graphicsSettings = [ordered]@{
            configPath = $graphicsConfigPath
            configExistedBefore = $graphicsConfigExisted
            settings = @($graphicsSettingsState)
        }
        files = $installed
    }
    $recordPath = Join-Path $GamePath 'Metro2033ReduxVR.install.json'
    $installRecord | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $recordPath -Encoding UTF8

    Write-Host ''
    Write-Host 'Metro2033ReduxVR installed successfully.' -ForegroundColor Green
    Write-Host "Game folder: $GamePath"
    Write-Host "Backup:     $backupRoot"
    Write-Host "Metro config: $graphicsConfigPath"
    Write-Host 'Metro graphics: Medium quality, Very High tessellation, VSync Off (SSAA and texture filtering unchanged)'
    Write-Host ''
    if ($payloadManifest.files.path -contains 'Metro 2033 Redux VR.exe') {
        Write-Host 'Open Metro 2033 Redux VR.exe in the game folder and choose SteamVR or OpenXR.'
    } else {
        Write-Host 'Start SteamVR first, then launch Metro 2033 Redux normally through your game launcher.'
    }
    if ($payloadManifest.files.path -contains 'optsvr.vfx') {
        Write-Host 'Open Options > VR Menu from the title screen or pause menu.'
    } else {
        Write-Host 'This package uses the legacy VR overlay. Hold both stick clicks for one second to open it.'
    }
    if (-not $NonInteractive) {
        Write-Host ''
        Read-Host 'Press Enter to close' | Out-Null
    }
}
catch {
    $failure = $_.Exception.Message
    if ($graphicsConfigChanged -and $GamePath) {
        if ($graphicsConfigExisted -and $graphicsBackupPath -and
            (Test-Path -LiteralPath $graphicsBackupPath -PathType Leaf)) {
            Copy-Item -LiteralPath $graphicsBackupPath -Destination $graphicsConfigPath -Force
        }
        elseif (-not $graphicsConfigExisted -and
            (Test-Path -LiteralPath $graphicsConfigPath -PathType Leaf)) {
            Remove-Item -LiteralPath $graphicsConfigPath -Force
        }
    }
    if ($backupRoot -and $GamePath -and $installed.Count -gt 0) {
        for ($i = $installed.Count - 1; $i -ge 0; --$i) {
            $file = $installed[$i]
            $target = Join-Path $GamePath ([string]$file.path)
            $backup = Join-Path $backupRoot ([string]$file.path)
            if ($file.existedBefore -and (Test-Path -LiteralPath $backup -PathType Leaf)) {
                Copy-Item -LiteralPath $backup -Destination $target -Force
            }
            elseif (Test-Path -LiteralPath $target -PathType Leaf) {
                Remove-Item -LiteralPath $target -Force
            }
        }
        Write-Host 'Partial installation was rolled back. Its recovery backup was retained.' -ForegroundColor Yellow
    }
    Stop-WithMessage "Installation failed: $failure"
}
