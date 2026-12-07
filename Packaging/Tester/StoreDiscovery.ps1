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
