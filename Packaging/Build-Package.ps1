[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$RuntimeDirectory,
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory,
    [string]$ReleaseName = 'Metro2033ReduxVR-Test',
    [string]$SourceCommit,
    [switch]$IncludeVRLauncher,
    [switch]$IncludeMetroOFXR
)

$ErrorActionPreference = 'Stop'
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$repositoryRoot = Split-Path -Parent $scriptRoot
$templateRoot = Join-Path $scriptRoot 'Tester'
$runtimeRoot = [IO.Path]::GetFullPath($RuntimeDirectory)
$outputRoot = [IO.Path]::GetFullPath($OutputDirectory)

if (-not (Test-Path -LiteralPath $runtimeRoot -PathType Container)) {
    throw "Runtime directory does not exist: $runtimeRoot"
}
if (Test-Path -LiteralPath $outputRoot) {
    throw "Output already exists; choose a new directory: $outputRoot"
}
if (-not (Test-Path -LiteralPath $templateRoot -PathType Container)) {
    throw "Installer template is missing: $templateRoot"
}

function Get-IniSettingValues([string]$text, [string]$section, [string]$key) {
    $currentSection = ''
    $values = New-Object System.Collections.Generic.List[string]
    $escapedKey = [regex]::Escape($key)
    foreach ($line in [regex]::Split($text, '\r?\n')) {
        if ($line -match '^\s*\[([^\]]+)\]\s*(?:;.*)?$') {
            $currentSection = $matches[1].Trim()
            continue
        }
        if ($currentSection -ieq $section -and
            $line -match "^\s*$escapedKey\s*=\s*([^;]*?)\s*(?:;.*)?$") {
            $values.Add($matches[1].Trim())
        }
    }
    return @($values)
}

function Assert-ReleaseConfiguration([string]$path) {
    $text = Get-Content -LiteralPath $path -Raw
    $requirements = @(
        @{ Section = 'Logging'; Key = 'calls'; Value = '0' },
        @{ Section = 'Logging'; Key = 'input'; Value = '0' },
        @{ Section = 'Logging'; Key = 'debug'; Value = '0' },
        @{ Section = 'Logging'; Key = 'unbuffered'; Value = '0' },
        @{ Section = 'Logging'; Key = 'convergence'; Value = '0' },
        @{ Section = 'Logging'; Key = 'separation'; Value = '0' },
        @{ Section = 'Hunting'; Key = 'hunting'; Value = '0' },
        @{ Section = 'Rendering'; Key = 'export_fixed'; Value = '0' },
        @{ Section = 'Rendering'; Key = 'export_shaders'; Value = '0' },
        @{ Section = 'Rendering'; Key = 'export_hlsl'; Value = '0' },
        @{ Section = 'Rendering'; Key = 'dump_usage'; Value = '0' }
    )
    foreach ($requirement in $requirements) {
        $values = @(Get-IniSettingValues -text $text -section $requirement.Section -key $requirement.Key)
        if ($values.Count -ne 1 -or $values[0] -ne $requirement.Value) {
            throw "Release package rejected: [$($requirement.Section)] $($requirement.Key) must appear exactly once with value $($requirement.Value) in d3dx.ini."
        }
    }
}

$requiredFiles = @(
    'd3d11.dll',
    'd3dx.ini',
    'openvr_api.dll',
    'nvapi64.dll',
    'D3DCompiler_47.dll',
    'ShaderFixes\2b8e982a84191f98-ps_replace.bin',
    'ShaderFixes\8bec50a445270a9d-ps_replace.bin',
    'ShaderFixes\cc6b75435b2c136e-ps_replace.bin',
    'ShaderFixes\f0485ad68b8f0ae3-ps_replace.bin',
    'ShaderFixes\f40a4f7a8d939cb8-ps_replace.bin',
    'ShaderFixes\fbb33c62c13b8556-ps_replace.bin',
    'ShaderFixes\255a848e4649b9db-vs_replace.bin',
    'ShaderFixes\ae8ee3fafc5a1c9e-vs_replace.bin',
    'ShaderFixes\61da6143d63dcad3-vs_replace.bin'
)

if ($IncludeVRLauncher) {
    $requiredFiles += @(
        'Metro 2033 Redux VR.exe',
        'metrovr_steamvr.dll',
        'metrovr_openxr.dll',
        'vulkan-1.dll',
        'MetroVRPracticeProfile.dll',
        'MetroVRPractice.exe',
        'optsvr.vfx',
        'content_vr_options.vfs0',
        'range.vfx',
        'content_vr_range.vfs0',
        'content_vr_market_arsenal.vfx',
        'content_vr_market_arsenal.vfs0',
        'metrovr-firing-range.dds'
    )
    $launcher = Join-Path $runtimeRoot 'Metro 2033 Redux VR.exe'
    if (Test-Path -LiteralPath $launcher -PathType Leaf) {
        $binary = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($launcher))
        if ($binary.Contains('Metro 2033 Redux VR Dev - Save Picker')) {
            throw 'Release package rejected: use the release launcher executable, not the dev save picker.'
        }
    }
    $bridgeSource = Join-Path $runtimeRoot 'OpenComposite-source.zip'
    if (-not (Test-Path -LiteralPath $bridgeSource -PathType Leaf)) {
        throw 'The VR launcher package requires OpenComposite-source.zip for its bundled bridge.'
    }
    $vulkanLicense = Join-Path $runtimeRoot 'Vulkan-Loader-LICENSE.txt'
    if (-not (Test-Path -LiteralPath $vulkanLicense -PathType Leaf)) {
        throw 'The VR launcher package requires the Vulkan loader license.'
    }
}

if ($IncludeMetroOFXR) {
    if (-not $IncludeVRLauncher) {
        throw 'Metro OFXR requires the OpenXR runtime launcher and dispatcher.'
    }
    $requiredFiles += @(
        'MetroOFXR\ofxr.json',
        'MetroOFXR\ofxr_bridge.ini',
        'MetroOFXR\XR_APILAYER_XRFrameBridge_diagnostic.dll'
    )
    $ofxrSource = Join-Path $runtimeRoot 'OFXR-Bridge-source.zip'
    if (-not (Test-Path -LiteralPath $ofxrSource -PathType Leaf)) {
        throw 'The Metro OFXR package requires OFXR-Bridge-source.zip for its bundled layer.'
    }
}

# The body renderer loads these immutable meshes/materials at initialization.
# Copy only the reviewed runtime list, never the development capture directory.
$equipmentFileList = Join-Path $scriptRoot 'visual-equipment-runtime-files.txt'
foreach ($line in Get-Content -LiteralPath $equipmentFileList) {
    $relativePath = $line.Trim()
    if (!$relativePath -or $relativePath.StartsWith('#')) { continue }
    if (($relativePath -ne 'weapon_collision_shapes.bin' -and
         $relativePath -notmatch '^VisualGestures/[A-Za-z0-9_./-]+$') -or
        $relativePath.Contains('..')) {
        throw "Invalid equipment runtime path: $relativePath"
    }
    $requiredFiles += $relativePath.Replace('/', '\')
}

$binaryAudit = Join-Path $repositoryRoot 'Tools\audit_equipment_release_binary.py'
$reloadManifest = Join-Path $scriptRoot 'manual-reload-assets.sha256'
& python $binaryAudit (Join-Path $runtimeRoot 'd3d11.dll') --reload-manifest $reloadManifest
if ($LASTEXITCODE -ne 0) { throw 'Equipment release binary audit failed.' }

foreach ($relativePath in $requiredFiles) {
    $sourcePath = Join-Path $runtimeRoot $relativePath
    if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) {
        throw "Required runtime file is missing: $relativePath"
    }
}

if ($IncludeVRLauncher) {
    $pins = Get-Content -LiteralPath (Join-Path $scriptRoot 'practice-assets.sha256')
    foreach ($pin in $pins) {
        if ($pin -notmatch '^([0-9a-f]{64}) ([0-9]+) ([a-z0-9_.]+)$') { throw "Invalid practice asset record: $pin" }
        $file = Get-Item -LiteralPath (Join-Path $runtimeRoot $Matches[3])
        if ($file.Length -ne [long]$Matches[2] -or (Get-FileHash -LiteralPath $file.FullName).Hash -ne $Matches[1]) {
            throw "Mismatched Firing Range asset: $($file.Name). Regenerate the combined index with --practice-index."
        }
    }
}

# A tester package must never inherit 3Dmigoto's development defaults. Besides
# drawing the legacy green stereo overlay, API logging and shader hunting select
# substantially heavier runtime paths. Reject the package before creating any
# output if the supplied runtime configuration is not release-safe.
Assert-ReleaseConfiguration -path (Join-Path $runtimeRoot 'd3dx.ini')

New-Item -ItemType Directory -Path $outputRoot | Out-Null
Copy-Item -Path (Join-Path $templateRoot '*') -Destination $outputRoot -Recurse
foreach ($name in 'Install.cmd','Uninstall.cmd','Install-Metro2033ReduxVR.ps1','Uninstall-Metro2033ReduxVR.ps1','StoreDiscovery.ps1') {
    $file = Join-Path $outputRoot $name
    if (![IO.File]::Exists($file) -or (Get-Item -LiteralPath $file).Length -eq 0 -or
        (Get-FileHash -LiteralPath $file).Hash -ne (Get-FileHash -LiteralPath (Join-Path $templateRoot $name)).Hash) {
        throw "Incomplete installer at package root: $name"
    }
}
$payloadRoot = Join-Path $outputRoot 'Payload'
New-Item -ItemType Directory -Path $payloadRoot | Out-Null

$manifestFiles = foreach ($relativePath in $requiredFiles) {
    $sourcePath = Join-Path $runtimeRoot $relativePath
    $destinationPath = Join-Path $payloadRoot $relativePath
    New-Item -ItemType Directory -Path (Split-Path -Parent $destinationPath) -Force | Out-Null
    Copy-Item -LiteralPath $sourcePath -Destination $destinationPath
    $item = Get-Item -LiteralPath $destinationPath
    [ordered]@{
        path = $relativePath
        bytes = $item.Length
        sha256 = (Get-FileHash -LiteralPath $destinationPath -Algorithm SHA256).Hash.ToUpperInvariant()
    }
}

if (-not $SourceCommit) {
    $SourceCommit = (& git -C $repositoryRoot rev-parse HEAD 2>$null)
    if ($LASTEXITCODE -ne 0) { $SourceCommit = 'uncommitted-source' }
}

$manifest = [ordered]@{
    product = 'Metro2033ReduxVR'
    release = $ReleaseName
    sourceCommit = $SourceCommit
    supportedGame = [ordered]@{
        edition = 'Metro 2033 Redux Windows x64'
        fileVersion = '1.0.0.3'
        metroExeSha256 = '183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15'
        gogMetroExeSha256 = '1C67EA9FB9B13B5A17440535AC547C363EE9C9A3629BCC5870ACC3829D2B5A3F'
    }
    files = @($manifestFiles)
}
$manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputRoot 'payload-manifest.json') -Encoding UTF8

$licenseRoot = Join-Path $outputRoot 'Licenses'
New-Item -ItemType Directory -Path $licenseRoot | Out-Null
Copy-Item -LiteralPath (Join-Path $repositoryRoot 'LICENSE') -Destination (Join-Path $licenseRoot '3Dmigoto-GPL-3.0.txt')
Copy-Item -LiteralPath (Join-Path $repositoryRoot 'ThirdParty\openvr\LICENSE') -Destination (Join-Path $licenseRoot 'OpenVR-LICENSE.txt')
if ($IncludeVRLauncher) {
    Copy-Item -LiteralPath $bridgeSource -Destination (Join-Path $outputRoot 'OpenComposite-source.zip')
    Copy-Item -LiteralPath $vulkanLicense -Destination $licenseRoot
}
if ($IncludeMetroOFXR) {
    Copy-Item -LiteralPath $ofxrSource -Destination (Join-Path $outputRoot 'OFXR-Bridge-source.zip')
}
$modSource = Join-Path $runtimeRoot 'Metro2033ReduxVR-source.zip'
if (Test-Path -LiteralPath $modSource -PathType Leaf) {
    Copy-Item -LiteralPath $modSource -Destination $outputRoot
}

Write-Host "Created verified package directory: $outputRoot"
Write-Host 'Inspect and test this directory before creating a public archive.'
