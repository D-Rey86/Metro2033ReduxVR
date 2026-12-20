# Windows PowerShell. Only use a trusted, locally built package.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$ZipPath, [Parameter(Mandatory)][string]$Tag,
      [Parameter(Mandatory)][string]$MetroExe)
$ErrorActionPreference = 'Stop'
$originalProfile = $env:LOCALAPPDATA
$root = [IO.Path]::Combine([IO.Path]::GetTempPath(), 'MetroVR-test-' + [guid]::NewGuid().ToString('N'))
$null = [IO.Directory]::CreateDirectory($root)
$tester = "$PSScriptRoot\..\Packaging\Tester"
function Require($condition, $message) { if (!$condition) { throw $message } }
function Reject([scriptblock]$operation, [string]$reason) {
    try { & $operation | Out-Null }
    catch {
        if ($_.Exception.Message -notlike "*$reason*") { throw }
        return
    }
    throw "Expected rejection for $reason"
}
function TestRelease([string]$name) {
    $file = "Metro2033ReduxVR-$name.zip"
    @{ tag_name=$name; assets=@(@{ name=$file; state='uploaded'; size=1; digest='sha256:' + ('a' * 64)
        browser_download_url="https://github.com/D-Rey86/Metro2033ReduxVR/releases/download/$name/$file" }) }
}
function ZipInfo($path) {
    @{ tag=$Tag; size=(Get-Item -LiteralPath $path).Length; hash=(Get-FileHash -LiteralPath $path).Hash }
}
try {
    Copy-Item "$PSScriptRoot\VRLauncher\ModMaintenance.ps1","$tester\StoreDiscovery.ps1","$tester\Uninstall-Metro2033ReduxVR.ps1" $root
    . "$root\ModMaintenance.ps1"
    . "$root\StoreDiscovery.ps1"
    $nine = TestRelease 'v0.1.0-beta.9'
    $ten = TestRelease 'v0.1.0-beta.10'
    $final = TestRelease 'v0.1.0'
    $draft = TestRelease 'v0.2.0'
    $draft.draft = $true
    $wrong = TestRelease 'v0.3.0'
    $wrong.assets[0].browser_download_url = 'https://example.invalid/untrusted.zip'
    Require ((Select-Release @($nine,$ten,$draft,$wrong) '').tag -eq $ten.tag_name) 'Numeric beta ordering'
    Require ((Select-Release @($ten,$final) '').tag -eq $final.tag_name) 'Stable release ordering'
    Require ((Select-Release @($nine,$ten) $nine.tag_name).tag -eq $nine.tag_name) 'Reinstall tag'
    Reject { Select-Release @($wrong,$draft) '' } 'No verifiable'
    foreach ($name in '..\a','a\..\b','..\','X:\a','a:fork','a\COM1.txt','a\NUL','\\server\a','a.\file') {
        Reject { Assert-RelativeName $name } 'Unsafe'
    }
    $zip = (Get-Item -LiteralPath $ZipPath).FullName
    $info = ZipInfo $zip
    $bad = $info.Clone()
    $bad.hash = '0' * 64
    Reject { Expand-VerifiedPackage $zip $bad "$root\wrong-hash" } 'SHA-256'
    $package = "$root\extracted"
    $manifest = Expand-VerifiedPackage $zip $info $package
    foreach ($name in 'Install.cmd','Install-Metro2033ReduxVR.ps1','Uninstall.cmd','Uninstall-Metro2033ReduxVR.ps1','StoreDiscovery.ps1') {
        Require ((Get-FileHash "$package\$name").Hash -eq (Get-FileHash "$tester\$name").Hash) "Root script mismatch $name"
    }
    foreach ($missing in 'Uninstall.cmd','Uninstall-Metro2033ReduxVR.ps1','StoreDiscovery.ps1','duplicate','traversal') {
        $path = "$root\$missing.zip"
        $archive = [IO.Compression.ZipFile]::Open($path,'Create')
        try {
            foreach ($name in $packageFiles) {
                if ($name -eq $missing) { continue }
                $stream = $archive.CreateEntry($name).Open()
                $stream.WriteByte(1)
                $stream.Dispose()
            }
            $reason = "Missing $missing"
            if ($missing -eq 'duplicate') { $null = $archive.CreateEntry('UNINSTALL.CMD'); $reason = 'Duplicate' }
            if ($missing -eq 'traversal') { $null = $archive.CreateEntry('../outside'); $reason = 'Unsafe' }
        } finally { $archive.Dispose() }
        Reject { Expand-VerifiedPackage $path (ZipInfo $path) "$root\bad-$missing" } $reason
    }
    $env:LOCALAPPDATA = "$root\profile"
    $cfg = "$env:LOCALAPPDATA\4A Games\Metro 2033\user.cfg"
    $game = "$root\Metro test"
    $null = [IO.Directory]::CreateDirectory($game)
    $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($cfg))
    Copy-Item -LiteralPath $MetroExe -Destination "$game\metro.exe"
    Copy-Item -LiteralPath (Join-Path (Split-Path $MetroExe) 'content.vfx') -Destination $game
    [IO.File]::WriteAllText($cfg,"r_vsync on")
    [IO.File]::WriteAllText("$game\d3dx.ini",'original')
    [IO.File]::WriteAllText("$game\vr_hand_fit_v1.txt",'calibration')
    Invoke-InstallerScript "$package\Install-Metro2033ReduxVR.ps1" @{GamePath=$game; UserConfigPath=$cfg; NonInteractive=$true}
    # A storefront update can change the game digest while retaining the required layout.
    [IO.File]::AppendAllText("$game\metro.exe", 'test overlay')
    $installedRecord = Read-Installation $game -Full
    [IO.File]::AppendAllText("$game\$preferences",";custom")
    $initial = @{}
    foreach ($file in @($installedRecord.files.path) + @($recordName,'vr_hand_fit_v1.txt')) {
        $initial[$file] = (Get-FileHash -LiteralPath "$game\$file").Hash
    }
    $configHash = (Get-FileHash -LiteralPath $cfg).Hash
    $broken = "$root\broken"
    $null = [IO.Directory]::CreateDirectory($broken)
    $stub = @(
        'param($GamePath,$UserConfigPath,[switch]$NonInteractive)'
        '[IO.File]::WriteAllText("$GamePath\d3dx.ini","partial")'
        '[IO.File]::WriteAllText($UserConfigPath,"partial")'
        '[IO.File]::WriteAllText("$GamePath\reached","yes")'
        'exit 1'
    )
    [IO.File]::WriteAllLines("$broken\Install-Metro2033ReduxVR.ps1",$stub)
    Reject { Invoke-Transaction $game $Tag $broken $manifest } 'previous installation was restored'
    Require ([IO.File]::Exists("$game\reached")) 'Test did not reach replacement'
    foreach ($file in $initial.Keys) {
        Require ((Get-FileHash -LiteralPath "$game\$file").Hash -eq $initial[$file]) "Rollback mismatch $file"
    }
    Require ((Get-FileHash -LiteralPath $cfg).Hash -eq $configHash) 'Profile rollback'
    # Exercise the check with a simulated network outage. No GitHub calls in this suite.
    function Get-GitHubRelease { throw 'offline fixture' }
    $GamePath = $game
    $LauncherPid = $PID
    $Action = 'Check'
    Invoke-Maintenance
    Require ((Get-Content "$root\status.txt" -Raw) -eq "Installed|$Tag|Offline") 'Offline status'
    [IO.File]::AppendAllText("$game\d3d11.dll",'local build')
    Reject { Read-Installation $game } 'Local changes'
    Write-Output "Verified $($manifest.files.Count) files, version selection, malformed ZIP rejection, install, rollback and local protection."
} finally {
    $env:LOCALAPPDATA = $originalProfile
    if ([IO.Path]::GetDirectoryName($root) -eq [IO.Path]::GetTempPath().TrimEnd('\') -and
        [IO.Path]::GetFileName($root) -match '^MetroVR-test-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $root -Force -Recurse
    }
}
