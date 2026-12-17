# Embedded with the launcher. Windows PowerShell 5.1, no external modules.
[CmdletBinding()]
param(
    [ValidateSet('Check','Update','Reinstall','Uninstall')][string]$Action,
    [string]$GamePath, [string]$Expected, [string]$Target, [int]$LauncherPid
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
# Use Windows PowerShell's built-ins even if started from a PowerShell 7 shell.
if ($MyInvocation.InvocationName -ne '.') { $env:PSModulePath = "$PSHOME\Modules" }
$repository = 'D-Rey86/Metro2033ReduxVR'
$recordName = 'Metro2033ReduxVR.install.json'
$launcherName = 'Metro 2033 Redux VR.exe'
$preferences = 'MetroOFXR\ofxr_bridge.ini'
$gameHashes = @('183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15',
                '1C67EA9FB9B13B5A17440535AC547C363EE9C9A3629BCC5870ACC3829D2B5A3F')
$packageFiles = @('Install.cmd','Uninstall.cmd','Install-Metro2033ReduxVR.ps1',
    'Uninstall-Metro2033ReduxVR.ps1','StoreDiscovery.ps1','payload-manifest.json',
    'README.md','THIRD-PARTY-NOTICES.md','Licenses\3Dmigoto-GPL-3.0.txt',
    'Licenses\OpenVR-LICENSE.txt','Licenses\Vulkan-Loader-LICENSE.txt',
    'Metro2033ReduxVR-source.zip','OpenComposite-source.zip','OFXR-Bridge-source.zip')
$coreFiles = @($launcherName,'d3d11.dll','d3dx.ini','openvr_api.dll','metrovr_openxr.dll',
    'metrovr_steamvr.dll','MetroVRPractice.exe','MetroVRPracticeProfile.dll',
    'D3DCompiler_47.dll','nvapi64.dll','vulkan-1.dll','weapon_collision_shapes.bin',
    'metrovr-firing-range.dds','content_vr_market_arsenal.vfx','content_vr_market_arsenal.vfs0',
    'range.vfx','optsvr.vfx','content_vr_options.vfs0','content_vr_range.vfs0',
    'MetroOFXR\ofxr.json','MetroOFXR\XR_APILAYER_XRFrameBridge_diagnostic.dll',$preferences)

function Get-ReleaseVersion([string]$tag) {
    # Numeric ordering also handles beta.10 after beta.9 and a final after all betas.
    if ($tag -cmatch '^v(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})(?:-beta\.([1-9]\d{0,5}))?\z') {
        $revision = if ($Matches[4]) { [int]$Matches[4] } else { [int]::MaxValue }
        return [version]::new([int]$Matches[1],[int]$Matches[2],[int]$Matches[3],$revision)
    }
}
function Get-GitHubRelease([string]$tag) {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $api = "https://api.github.com/repos/$repository/releases"
    if ($tag) {
        if (!(Get-ReleaseVersion $tag)) { throw 'Invalid release tag.' }
        $api += "/tags/$tag"
    } else { $api += '?per_page=100' }
    $response = Invoke-RestMethod -Uri $api -TimeoutSec 12 -MaximumRedirection 0 -UseBasicParsing -Headers @{
        'User-Agent'='Metro2033ReduxVR-Launcher'; Accept='application/vnd.github+json'
    }
    Select-Release $response $tag
}
function Select-Release($releases, [string]$tag) {
    $best = $null
    foreach ($item in $releases) {
        $name = [string]$item.tag_name
        $version = Get-ReleaseVersion $name
        if (!$version -or $item.draft -or ($tag -and $tag -cne $name) -or
            ($best -and $best.version -ge $version)) { continue }
        $zip = "Metro2033ReduxVR-$name.zip"
        $asset = @($item.assets | Where-Object { $_.name -ceq $zip -and $_.state -eq 'uploaded' })
        if ($asset.Count -ne 1) { continue }
        $url = "https://github.com/$repository/releases/download/$name/$zip"
        if ($asset[0].browser_download_url -cne $url -or $asset[0].digest -notmatch '^sha256:[a-f0-9]{64}\z' -or
            $asset[0].size -le 0 -or $asset[0].size -gt 1GB) { continue }
        $best = [pscustomobject]@{ tag=$name; version=$version; url=$url
            hash=$asset[0].digest.Substring(7); size=[long]$asset[0].size }
    }
    if (!$best) { throw 'No verifiable release ZIP is available on GitHub.' }
    return $best
}
function Get-ReleaseZip($release, [string]$path, $parent = $null) {
    # Stream the large asset. Do not buffer it in the launcher or in Invoke-WebRequest.
    Add-Type -AssemblyName System.Net.Http
    $client = [Net.Http.HttpClient]::new()
    $client.Timeout = [TimeSpan]::FromMinutes(10)
    $client.DefaultRequestHeaders.UserAgent.ParseAdd('Metro2033ReduxVR-Launcher')
    try {
        $response = $client.GetAsync($release.url,[Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
        $null = $response.EnsureSuccessStatusCode()
        if ($response.RequestMessage.RequestUri.Scheme -ne 'https') { throw 'Insecure download.' }
        $stream = $response.Content.ReadAsStreamAsync().GetAwaiter().GetResult()
        if ($stream.CanTimeout) { $stream.ReadTimeout = 30000 }
        $output = [IO.File]::Open($path,'CreateNew','Write','None')
        $buffer = [byte[]]::new(131072)
        while (($length = $stream.Read($buffer,0,$buffer.Length)) -gt 0) {
            if ($parent -and $parent.HasExited) { throw 'Download canceled.' }
            if ($length + $output.Length -gt $release.size) { throw 'ZIP larger than published size.' }
            $output.Write($buffer,0,$length)
        }
    } finally {
        if ($output) { $output.Dispose() }
        if ($response) { $response.Dispose() }
        $client.Dispose()
    }
}
function Assert-RelativeName([string]$name) {
    if (!$name -or $name.Length -gt 180 -or $name -match '[^a-zA-Z0-9_. \\-]' -or
        $name -match '(^|\\)(\\|$|\.| |(CON|AUX|PRN|NUL|COM\d|LPT\d)(\.|\\|$))|[. ](\\|$)') {
        throw "Unsafe archive or install path: $name"
    }
}
function Assert-NoLink([string]$path) {
    if ((Test-Path -LiteralPath $path) -and
        (([IO.File]::GetAttributes($path) -band [IO.FileAttributes]::ReparsePoint) -ne 0)) {
        throw "Linked files are not supported: $path"
    }
}
function Get-PayloadMap($manifest) {
    $map = @{}
    if ($manifest.product -cne 'Metro2033ReduxVR') { throw 'Unrecognized product.' }
    foreach ($entry in $manifest.files) {
        $key = ([string]$entry.path).Replace('/','\')
        Assert-RelativeName $key
        if ($map.ContainsKey($key) -or $entry.sha256 -notmatch '^[a-f0-9]{64}\z' -or
            $key -notmatch '^(?:(?:VisualGestures|ShaderFixes|MetroOFXR)\\.+|Metro 2033 Redux VR\.exe|MetroVRPractice\.exe|(?:d3d11|D3DCompiler_47|openvr_api|nvapi64|vulkan-1|MetroVRPracticeProfile|metrovr_(?:openxr|steamvr))\.dll|d3dx\.ini|(?:optsvr|range)\.vfx|content_vr_[a-z0-9_]+\.(?:vfx|vfs0)|metrovr-firing-range\.dds|weapon_collision_shapes\.bin)\z') {
            throw "Unexpected or duplicate payload: $key"
        }
        $map[$key] = $entry
    }
    foreach ($key in $coreFiles) {
        if (!$map.ContainsKey($key)) { throw "Missing required payload: $key" }
    }
    return $map
}
function Expand-VerifiedPackage([string]$zip, $release, [string]$destination) {
    if ((Get-Item -LiteralPath $zip).Length -ne $release.size -or
        (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $release.hash) {
        throw 'The ZIP does not match the published size and SHA-256.'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    if (Test-Path -LiteralPath $destination) { throw 'Extraction folder already exists.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $archive = [IO.Compression.ZipFile]::OpenRead($zip)
    try {
        $seen = @{}
        $bytes = 0L
        if ($archive.Entries.Count -gt 4096) { throw 'Too many ZIP entries.' }
        foreach ($entry in $archive.Entries) {
            $name = $entry.FullName.Replace('/','\')
            $directory = $name.EndsWith('\')
            if ($directory) { $name = $name.Substring(0,$name.Length-1) }
            Assert-RelativeName $name
            $bytes += $entry.Length
            if ($seen.ContainsKey($name) -or $bytes -gt 2GB -or
                (($entry.ExternalAttributes -shr 16) -band 0xf000) -eq 0xa000) {
                throw "Duplicate, linked or oversized ZIP entry: $name"
            }
            $seen[$name] = $true
            if ($directory) { continue }
            $file = [IO.Path]::Combine($destination,$name)
            $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$file,$false)
            if ((Get-Item -LiteralPath $file).Length -ne $entry.Length) { throw "Incomplete extraction: $name" }
        }
    } finally { $archive.Dispose() }
    foreach ($name in $packageFiles) {
        $file = [IO.Path]::Combine($destination,$name)
        if (![IO.File]::Exists($file) -or (Get-Item -LiteralPath $file).Length -eq 0) {
            throw "Incomplete ZIP. Missing $name in the extracted folder."
        }
    }
    $manifest = Get-Content -Raw -Encoding UTF8 -LiteralPath "$destination\payload-manifest.json" | ConvertFrom-Json
    if ($manifest.release -cne "Metro2033ReduxVR-$($release.tag)" -or
        $manifest.supportedGame.metroExeSha256 -ne $gameHashes[0] -or
        $manifest.supportedGame.gogMetroExeSha256 -ne $gameHashes[1]) { throw 'Wrong release or game version in ZIP.' }
    $map = Get-PayloadMap $manifest
    foreach ($name in $map.Keys) {
        $file = [IO.Path]::Combine($destination,'Payload',$name)
        if (![IO.File]::Exists($file) -or (Get-Item -LiteralPath $file).Length -ne $map[$name].bytes -or
            (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $map[$name].sha256) {
            throw "Incomplete or damaged extracted payload: $name"
        }
    }
    return $manifest
}

function Read-Installation([string]$folder, [switch]$Full) {
    $folder = [IO.Path]::GetFullPath($folder)
    $file = Join-Path $folder $recordName
    if (![IO.File]::Exists($file)) { throw 'No installer record. Use the manual installation guide.' }
    Assert-NoLink $file
    $record = Get-Content -LiteralPath $file -Raw -Encoding UTF8 | ConvertFrom-Json
    $tag = $record.release -creplace '^Metro2033ReduxVR-',''
    if ($record.release -cne "Metro2033ReduxVR-$tag" -or !(Get-ReleaseVersion $tag) -or
        $record.gamePath -ne $folder -or $record.gameExeSha256 -notin $gameHashes) {
        throw 'Local or unrecognized build. Automatic changes are disabled.'
    }
    $map = Get-PayloadMap $record
    $check = if ($Full) { $map.Keys } else { $launcherName; 'd3d11.dll' }
    foreach ($name in $check) {
        $path = [IO.Path]::Combine($folder,$name)
        Assert-NoLink $path
        if ($name -eq $preferences) { continue }
        if (![IO.File]::Exists($path)) {
            if ($name -eq $launcherName) { throw 'Missing launcher.' }
            continue # Permit repair of missing files.
        }
        if ((Get-FileHash -LiteralPath $path).Hash -ne $map[$name].sha256) {
            throw "Local changes detected in $name. Automatic changes are disabled."
        }
    }
    if ($Full) {
        if ((Get-FileHash -LiteralPath "$folder\metro.exe").Hash -ne $record.gameExeSha256) {
            throw 'The installed game version has changed.'
        }
        $backup = [IO.Path]::GetFullPath($record.backupDirectory)
        if ([IO.Path]::GetDirectoryName($backup) -ne "$folder\Metro2033ReduxVR_Backups" -or
            [IO.Path]::GetFileName($backup) -notmatch '^\d{8}-\d{6}(-\d+)?$') { throw 'Unexpected backup location.' }
        Assert-NoLink "$folder\Metro2033ReduxVR_Backups"
        Assert-NoLink $backup
        foreach ($name in $map.Keys) {
            if ($map[$name].existedBefore -and ![IO.File]::Exists("$backup\$name")) {
                throw "Missing original backup for $name."
            }
        }
        $cfg = [IO.Path]::GetFullPath($record.graphicsSettings.configPath)
        if ($record.graphicsSettings.configPath -ne $cfg) { throw 'Invalid profile path.' }
        $base = [IO.Path]::Combine($env:LOCALAPPDATA,'4A Games','Metro 2033')
        if (!$cfg.StartsWith("$base\",[StringComparison]::OrdinalIgnoreCase) -or
            $cfg.Substring($base.Length+1) -notmatch '^([a-z0-9_-]+\\)?user\.cfg\z') {
            throw 'The recorded graphics profile needs manual verification.'
        }
        Assert-NoLink $base
        Assert-NoLink ([IO.Path]::GetDirectoryName($cfg))
        Assert-NoLink $cfg
    }
    return $record
}
function Assert-PayloadTree([string]$folder, $names) {
    $folder = [IO.Path]::GetFullPath($folder)
    $checked = @{}
    foreach ($name in $names) {
        $item = [IO.Path]::Combine($folder,$name)
        while ($item -ne $folder -and !$checked.ContainsKey($item)) {
            Assert-NoLink $item
            $checked[$item] = $true
            $item = [IO.Path]::GetDirectoryName($item)
        }
    }
}
function Copy-Checked([string]$from, [string]$to) {
    $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($to))
    [IO.File]::Copy($from,$to,$true)
    if ((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash) {
        throw "Backup verification failed for $from"
    }
}
function Invoke-InstallerScript([string]$script, [hashtable]$arguments) {
    # Run in a separate PowerShell process so the existing scripts retain their
    # exit semantics. Both scripts receive the same explicit game folder.
    $options = foreach ($key in $arguments.Keys) {
        "-$key"
        if ($arguments[$key] -isnot [bool]) { $arguments[$key] }
    }
    $messages = & "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script @options
    if ($LASTEXITCODE) { throw (($messages | Select-Object -Last 4) -join ' ') }
}
function Invoke-Transaction([string]$folder, [string]$oldTag, [string]$package, $manifest) {
    if (Test-MetroProcessRunning) { throw 'Close Metro before changing the installation.' }
    $folder = [IO.Path]::GetFullPath($folder)
    $old = Read-Installation $folder -Full
    if ($old.release -cne "Metro2033ReduxVR-$oldTag") { throw 'Installation changed. Reopen the launcher.' }
    $previous = Get-PayloadMap $old
    $next = if ($manifest) { Get-PayloadMap $manifest } else { @{} }
    $names = @(@($previous.Keys) + @($next.Keys) | Sort-Object -Unique)
    Assert-PayloadTree $folder $names
    Assert-PayloadTree $old.backupDirectory $previous.Keys
    $cfg = [string]$old.graphicsSettings.configPath
    $backup = "$folder\Metro2033ReduxVR_Backups\before-$oldTag-$([guid]::NewGuid().ToString('N'))"
    $present = @{}
    # Reject links before taking a snapshot, including the old installer's backup paths.
    Assert-NoLink $folder
    $files = @($names) + @('user.cfg',$recordName)
    foreach ($name in $files) {
        $source = if ($name -eq 'user.cfg') { $cfg } else { "$folder\$name" }
        if ([IO.File]::Exists($source)) {
            Copy-Checked $source "$backup\$name"
            $present[$name] = $true
        }
    }
    $keepPreferences = $present[$preferences] -and
        (Get-FileHash -LiteralPath "$backup\$preferences").Hash -ne $previous[$preferences].sha256
    # A completed snapshot precedes any change, including the uninstall step.
    if (Test-MetroProcessRunning) { throw 'Metro started while backing up. No files changed.' }
    try {
        Invoke-InstallerScript "$PSScriptRoot\Uninstall-Metro2033ReduxVR.ps1" @{
            GamePath=$folder; NonInteractive=$true; KeepSettings=$true
        }
        if (Test-Path -LiteralPath "$folder\$recordName") { throw 'Uninstall did not finish.' }
        foreach ($name in $previous.Keys) {
            if ($name -eq $preferences -and $keepPreferences) { continue }
            if ($previous[$name].existedBefore) {
                if ((Get-FileHash -LiteralPath "$folder\$name").Hash -ne
                    (Get-FileHash -LiteralPath "$($old.backupDirectory)\$name").Hash) { throw "Restore failed for $name" }
            } elseif ([IO.File]::Exists("$folder\$name")) { throw "A file was retained: $name" }
        }
        if ($manifest) {
            Invoke-InstallerScript "$package\Install-Metro2033ReduxVR.ps1" @{
                GamePath=$folder; NonInteractive=$true; UserConfigPath=$cfg
            }
            $record = Read-Installation $folder -Full
            if ($record.release -cne $manifest.release -or $record.sourceCommit -cne $manifest.sourceCommit) {
                throw 'Installed release did not match the download.'
            }
            foreach ($name in $next.Keys) {
                if ((Get-FileHash -LiteralPath "$folder\$name").Hash -ne $next[$name].sha256) {
                    throw "Post-install verification failed for $name."
                }
            }
            if ($keepPreferences) { Copy-Checked "$backup\$preferences" "$folder\$preferences" }
            if ($present['user.cfg']) { Copy-Checked "$backup\user.cfg" $cfg }
        }
    } catch {
        $reason = $_.Exception.Message
        $failed = @()
        foreach ($name in $files) {
            $path = if ($name -eq 'user.cfg') { $cfg } else { "$folder\$name" }
            try {
                if ($present[$name]) { Copy-Checked "$backup\$name" $path }
                elseif ([IO.File]::Exists($path)) { [IO.File]::Delete($path) }
            } catch { $failed += $name }
        }
        if ($failed.Count) { throw "Recovery incomplete for $($failed -join ', '). Backup: $backup. $reason" }
        throw "The previous installation was restored. $reason"
    }
    return $backup
}

function Write-State([string]$text) {
    for ($attempt = 0; ; $attempt++) {
        try {
            [IO.File]::WriteAllText("$PSScriptRoot\status.txt",$text,[Text.Encoding]::Unicode)
            return
        } catch [IO.IOException] {
            if ($attempt -ge 4) { throw }
            Start-Sleep -Milliseconds 40
        }
    }
}
function Wait-ForLauncher($parent) {
    Write-State 'Ready'
    for ($i=0; $i -lt 150; $i++) {
        if ([IO.File]::Exists("$PSScriptRoot\approved")) {
            if (!$parent.WaitForExit(15000)) { throw 'The launcher is still running.' }
            return
        }
        if ($parent.HasExited -and ![IO.File]::Exists("$PSScriptRoot\approved")) {
            throw 'Operation canceled. No files changed.'
        }
        Start-Sleep -Milliseconds 200
    }
    throw 'No launcher confirmation. No files changed.'
}
function Invoke-Maintenance {
    $folder = [IO.Path]::GetFullPath($GamePath)
    $closed = $false
    $parent = $null
    try {
        $parent = Get-Process -Id $LauncherPid -ErrorAction SilentlyContinue
        if (!$parent) { return }
        $null = $parent.Handle
        $record = Read-Installation $folder
        $tag = $record.release.Substring('Metro2033ReduxVR-'.Length)
        if ($Action -eq 'Check') {
            try { $available = (Get-GitHubRelease '').tag }
            catch { $available = 'Offline' }
            if ($available -ne 'Offline' -and (Get-ReleaseVersion $available) -le (Get-ReleaseVersion $tag)) {
                $available = 'Current'
            }
            Write-State "Installed|$tag|$available"
            return
        }
        if ($tag -cne $Expected) { throw 'The installed version changed. Please check again.' }
        . "$PSScriptRoot\StoreDiscovery.ps1"
        if (Test-MetroProcessRunning) { throw 'Please close Metro first.' }
        $null = Read-Installation $folder -Full
        $manifest = $null
        $package = "$PSScriptRoot\package"
        if ($Action -ne 'Uninstall') {
            if ($Action -eq 'Reinstall') { $Target = $tag }
            elseif (!(Get-ReleaseVersion $Target) -or (Get-ReleaseVersion $Target) -le (Get-ReleaseVersion $tag)) {
                throw 'The update must be newer than the installed version.'
            }
            $release = Get-GitHubRelease $Target
            $zip = "$PSScriptRoot\download.zip"
            Write-State 'Downloading'
            Get-ReleaseZip $release $zip $parent
            Write-State 'Verifying'
            $manifest = Expand-VerifiedPackage $zip $release $package
        }
        $created = $false
        $gate = [Threading.Mutex]::new($false,'Local\Metro2033ReduxVR.Maintenance',[ref]$created)
        if (!$created) { throw 'Maintenance is already running.' }
        Wait-ForLauncher $parent
        $closed = $true
        $backup = Invoke-Transaction $folder $tag $package $manifest
        $result = if ($manifest) { "Installed $Target." } else { 'Uninstalled Metro 2033 Redux VR.' }
        $result += [Environment]::NewLine + "Settings and calibration kept. Backup: $backup"
    } catch {
        $result = $_.Exception.Message
        if (!$closed) { Write-State "Error|$result" }
    } finally {
        if ($gate) { $gate.Dispose() }
        if ($closed -or !$parent -or $parent.HasExited) {
            # Only the private, randomly named workspace created by this launcher.
            if ((Split-Path -Parent $PSScriptRoot) -eq [IO.Path]::GetTempPath().TrimEnd('\') -and
                (Split-Path -Leaf $PSScriptRoot) -match '^MetroVR-[0-9a-f-]{36}$') {
                Remove-Item -LiteralPath $PSScriptRoot -Recurse -Force -ErrorAction SilentlyContinue
            }
        }
    }
    if ($closed) {
        Add-Type -AssemblyName System.Windows.Forms
        [void][Windows.Forms.MessageBox]::Show($result,'Metro 2033 Redux VR')
    }
}
if ($MyInvocation.InvocationName -ne '.') { Invoke-Maintenance }
