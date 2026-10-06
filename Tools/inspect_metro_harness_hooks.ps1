[CmdletBinding()]
param(
    [int]$ProcessId,
    [Parameter(Mandatory=$true)][string]$Receipt,
    [string]$GameDirectory = 'H:\Games\Steam\steamapps\common\Metro 2033 Redux'
)
# Read-only external probe: no debugger attachment, injection, remote calls or writes.
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Receipt) { throw 'Receipt already exists.' }
$expectedExe = Join-Path (Resolve-Path -LiteralPath $GameDirectory).Path 'metro.exe'
$candidates = @(Get-Process metro -ErrorAction SilentlyContinue)
if ($ProcessId) { $candidates = @($candidates | Where-Object Id -eq $ProcessId) }
if ($candidates.Count -ne 1) { throw 'Expected exactly one Metro process.' }
$target = $candidates[0]
if ($target.Path -ne $expectedExe) { throw 'Unexpected executable path.' }
if (![Environment]::Is64BitProcess) { throw 'Use 64-bit PowerShell.' }
if (-not ('MetroHarnessReadOnly' -as [type])) {
    Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class MetroHarnessReadOnly {
    [DllImport("kernel32", SetLastError=true)] public static extern IntPtr OpenProcess(uint access, bool inherit, int pid);
    [DllImport("kernel32", SetLastError=true)] public static extern bool ReadProcessMemory(IntPtr process, IntPtr address, byte[] bytes, UIntPtr size, out UIntPtr read);
    [DllImport("kernel32")] public static extern bool CloseHandle(IntPtr handle);
    [DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] public static extern IntPtr LoadLibraryEx(string path, IntPtr file, uint flags);
    [DllImport("kernel32", CharSet=CharSet.Ansi, ExactSpelling=true)] public static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("kernel32")] public static extern bool FreeLibrary(IntPtr module);
}
'@
}
$handle = [MetroHarnessReadOnly]::OpenProcess(0x1010, $false, $target.Id)
if ($handle -eq [IntPtr]::Zero) { throw 'Read-only OpenProcess failed.' }
function Read-Code([long]$Address) {
    $bytes = [byte[]]::new(32)
    $count = [UIntPtr]::Zero
    if (![MetroHarnessReadOnly]::ReadProcessMemory($handle, [IntPtr]$Address, $bytes, [UIntPtr]32, [ref]$count) -or $count.ToUInt64() -ne 32) {
        throw 'Incomplete code read.'
    }
    return [BitConverter]::ToString($bytes)
}
try {
    $modules = @($target.Modules)
    $exe = @($modules | Where-Object ModuleName -eq 'metro.exe')
    if ($exe.Count -ne 1) { throw 'Missing unique executable module.' }
    $record = [ordered]@{
        schema=1; observedUtc=[DateTime]::UtcNow.ToString('o'); processId=$target.Id
        executable=$target.Path; readOnly=$true
        nativeActionQueueEntry=(Read-Code ($exe[0].BaseAddress.ToInt64()+0x3E8340))
        xinput=@(); limitation='Entry bytes prove patch presence/absence, not callback execution or gameplay readiness.'
    }
    $mod = @($modules | Where-Object FileName -eq (Join-Path $GameDirectory 'd3d11.dll'))
    if ($mod.Count -eq 1) {
        $hash = (Get-FileHash -LiteralPath $mod[0].FileName).Hash
        $record.modSha256 = $hash
        # Exact B9B candidate only. RIP-relative references in Poll at RVA197A26,
        # 197A4C and197A5E identify lock/owner/checked at RVA87C560/56C/568.
        # This is a read-only symbol substitute, never an address for a write.
        if ($hash -eq 'B9B02942840BD203E6791717DC03445E68D64F348777453B16B091A99B6C54D6') {
            $hex = Read-Code ($mod[0].BaseAddress.ToInt64()+0x87C560)
            $stateBytes = [byte[]]@($hex.Split('-') | ForEach-Object { [Convert]::ToByte($_,16) })
            $record.server = [ordered]@{
                rva='0x87C560'; raw=$hex
                checked=($stateBytes[8] -ne 0); enabled=($stateBytes[9] -ne 0)
                ownerThread=[BitConverter]::ToUInt32($stateBytes,12)
                session=[BitConverter]::ToUInt64($stateBytes,16)
                nextPoll=[BitConverter]::ToUInt64($stateBytes,24)
            }
        }
    }
    foreach ($module in @($modules | Where-Object ModuleName -eq 'XINPUT1_3.dll')) {
        # DONT_RESOLVE_DLL_REFERENCES maps the same installed DLL locally without DllMain.
        $local = [MetroHarnessReadOnly]::LoadLibraryEx($module.FileName, [IntPtr]::Zero, 1)
        if ($local -eq [IntPtr]::Zero) { throw 'Cannot map XInput for export lookup.' }
        try {
            $export = [MetroHarnessReadOnly]::GetProcAddress($local, 'XInputGetState')
            if ($export -eq [IntPtr]::Zero) { throw 'Missing XInputGetState export.' }
            $rva = $export.ToInt64()-$local.ToInt64()
            if ($rva -lt 0 -or $rva -gt $module.ModuleMemorySize-32) { throw 'Export outside module.' }
            $original = [byte[]]::new(32)
            [Runtime.InteropServices.Marshal]::Copy($export, $original, 0, 32)
            $live = Read-Code ($module.BaseAddress.ToInt64()+$rva)
            $clean = [BitConverter]::ToString($original)
            $record.xinput += [ordered]@{
                path=$module.FileName; sha256=(Get-FileHash -LiteralPath $module.FileName).Hash
                exportRva=$rva; liveEntry=$live; cleanEntry=$clean; matchesClean=($live -eq $clean)
            }
        } finally { [void][MetroHarnessReadOnly]::FreeLibrary($local) }
    }
    $json = $record | ConvertTo-Json -Depth 6
    $stream=[IO.File]::Open([IO.Path]::GetFullPath($Receipt),[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
    $writer=[IO.StreamWriter]::new($stream)
    try { $writer.Write($json) } finally { $writer.Dispose() }
    $json
} finally { [void][MetroHarnessReadOnly]::CloseHandle($handle) }
