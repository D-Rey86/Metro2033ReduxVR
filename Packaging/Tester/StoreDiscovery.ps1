function Get-DefaultSteamRoot {
    return (Get-ItemProperty -Path 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
}

function Get-DefaultEpicManifestRoot {
    if (-not $env:ProgramData) { return $null }
    return Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests'
}

function Get-GogMetroPaths {
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1436434037',
                     'HKLM:\SOFTWARE\GOG.com\Games\1436434037',
                     'HKCU:\SOFTWARE\GOG.com\Games\1436434037') {
        (Get-ItemProperty -LiteralPath $key -Name path -ErrorAction SilentlyContinue).path
    }
}

function Read-SteamVdf([string]$steamRoot, [string]$relativePath) {
    if (-not $steamRoot) { return $null }
    try { return [IO.File]::ReadAllText([IO.Path]::Combine($steamRoot, $relativePath)) }
    catch { return $null }
}

function Test-GogMetroFolder([string]$path) {
    try { return [IO.File]::Exists([IO.Path]::Combine($path, 'goggame-1436434037.info')) }
    catch { return $false }
}

function Test-MetroProcessRunning {
    $processes = @(Get-Process -Name metro -ErrorAction SilentlyContinue)
    if (-not $processes.Count) { return $false }

    try {
        # Windows PowerShell can list an exited process without reading HasExited.
        # Use the launcher's SYNCHRONIZE-only probe for the real process state.
        if (-not ('MetroInstallerProcessState' -as [type])) {
            Add-Type -ErrorAction Stop -TypeDefinition @'
using System;
using System.Runtime.InteropServices;

public static class MetroInstallerProcessState
{
    private const uint Synchronize = 0x00100000;
    private const uint ProcessExited = 0;
    private const int InvalidProcessId = 87;

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern IntPtr OpenProcess(uint access, bool inheritHandle, uint processId);

    [DllImport("kernel32.dll")]
    private static extern uint WaitForSingleObject(IntPtr handle, uint milliseconds);

    [DllImport("kernel32.dll")]
    private static extern bool CloseHandle(IntPtr handle);

    public static bool MayBeRunning(uint processId)
    {
        IntPtr handle = OpenProcess(Synchronize, false, processId);
        if (handle == IntPtr.Zero)
            return Marshal.GetLastWin32Error() != InvalidProcessId;

        try { return WaitForSingleObject(handle, 0) != ProcessExited; }
        finally { CloseHandle(handle); }
    }
}
'@
        }
        foreach ($process in $processes) {
            if ([MetroInstallerProcessState]::MayBeRunning($process.Id)) { return $true }
        }
    }
    catch { return $true }
    return $false
}

function Get-MetroGameCandidates {
    [CmdletBinding()]
    param(
        [AllowNull()][string]$SteamRoot = (Get-DefaultSteamRoot),
        [AllowNull()][string]$EpicManifestRoot = (Get-DefaultEpicManifestRoot),
        [AllowEmptyCollection()][string[]]$GogPaths = @(Get-GogMetroPaths)
    )

    $results = New-Object System.Collections.Generic.List[object]
    $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)

    function Add-Candidate([string]$path, [string]$store, [string]$relativePath = '') {
        if (-not $path) { return }
        # Store metadata can refer to disconnected drives. Join-Path resolves
        # PowerShell drives and can throw before we get to the existence check.
        try { $fullPath = [IO.Path]::GetFullPath([IO.Path]::Combine($path.Trim('"'), $relativePath)) }
        catch { return }
        if (-not [IO.File]::Exists([IO.Path]::Combine($fullPath, 'metro.exe'))) { return }
        if ($seen.Add($fullPath)) {
            $results.Add([pscustomobject]@{ Path = $fullPath; Store = $store })
        }
    }

    if ($SteamRoot) {
        $steamGameFolder = 'steamapps\common\Metro 2033 Redux'
        Add-Candidate $SteamRoot 'Steam' $steamGameFolder
        $libraries = Read-SteamVdf $SteamRoot 'steamapps\libraryfolders.vdf'
        foreach ($line in ($libraries -split '\r?\n')) {
            if ($line -match '^\s*"path"\s+"([^"]+)"') {
                $library = $Matches[1] -replace '\\\\', '\'
                Add-Candidate $library 'Steam' $steamGameFolder
            }
        }
    }

    foreach ($path in $GogPaths) {
        if ($path -and (Test-GogMetroFolder $path)) { Add-Candidate $path 'GOG' }
    }

    if ([IO.Directory]::Exists($EpicManifestRoot)) {
        foreach ($manifestPath in Get-ChildItem -LiteralPath $EpicManifestRoot -Filter '*.item' -File -ErrorAction SilentlyContinue) {
            try { $manifest = Get-Content -LiteralPath $manifestPath.FullName -Raw | ConvertFrom-Json }
            catch { continue }
            $displayName = [string]$manifest.DisplayName
            $launchExecutable = [string]$manifest.LaunchExecutable
            $isMetroName = $displayName -match '^Metro\s+2033\s+Redux$'
            $isMetroExecutable = $launchExecutable -and
                [IO.Path]::GetFileName(($launchExecutable -replace '/', '\')) -ieq 'metro.exe'
            if ($isMetroName -and $isMetroExecutable) {
                Add-Candidate ([string]$manifest.InstallLocation) 'Epic Games Store'
            }
        }
    }

    return $results.ToArray()
}

# Keep this check paired with HasLegacyGraphicsLayout in LegacyLaunch.h.
# Read only the native quality command and its name from the on-disk PE.
function Test-MetroLegacyLayout([string]$Path) {
    $file = $null
    try {
        $file = [IO.File]::OpenRead($Path)
        $reader = [IO.BinaryReader]::new($file)
        if ($reader.ReadUInt16() -ne 0x5a4d) { return $false }
        $file.Position = 60
        $nt = [long]$reader.ReadInt32()
        if ($nt -lt 64) { return $false }
        $file.Position = $nt
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) { return $false }
        $count = $reader.ReadUInt16()
        $file.Position = $nt + 20
        $size = $reader.ReadUInt16()
        if ($count -lt 1 -or $count -gt 96 -or $size -lt 240 -or
            ($reader.ReadUInt16() -band 0x2000) -or $reader.ReadUInt16() -ne 0x20b) { return $false }
        $file.Position = $nt + 48
        $base = $reader.ReadUInt64()
        $sections = $nt + 24 + $size
        if ($sections + 40 * $count -gt $file.Length) { return $false }
        $rva = 0xcf4188
        foreach ($part in 'command','name') {
            $found = $false
            for ($i = 0; $i -lt $count; $i++) {
                $file.Position = $sections + $i * 40 + 12
                $delta = [long]$rva - $reader.ReadUInt32()
                if ($delta -lt 0 -or $delta + 16 -gt $reader.ReadUInt32()) { continue }
                $file.Position = $delta + $reader.ReadUInt32()
                $found = $true
                break
            }
            if (!$found) { return $false }
            if ($part -eq 'command') {
                if ($reader.ReadUInt64() -ne $base + 0xc0b470) { return $false }
                $rva = $reader.ReadUInt64() - $base
            } else {
                return [Text.Encoding]::ASCII.GetString($reader.ReadBytes(16)) -ceq "r_quality_level`0"
            }
        }
    } catch { return $false }
    finally { if ($file) { $file.Dispose() } }
}
