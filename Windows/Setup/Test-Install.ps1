# Run in a disposable Windows account without an existing Pointly installation.
# Usage: powershell -File .\Windows\Setup\Test-Install.ps1
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
if (![Environment]::Is64BitProcess) { throw "Use native 64-bit PowerShell." }
$arch = switch ($env:PROCESSOR_ARCHITECTURE) {
    "AMD64" { "x64" }
    "ARM64" { "ARM64" }
    default { throw "Use a native x64 or ARM64 session." }
}
$dist = Join-Path $PSScriptRoot '..\..\dist'
$setup = Join-Path $dist "Pointly-Setup-$arch.exe"
$payload = Join-Path $dist "Pointly-Windows-$arch.exe"
$program = Join-Path $env:LOCALAPPDATA 'Programs\Pointly'
$app = Join-Path $program 'Pointly.exe'
$uninstall = Join-Path $program 'Uninstall.exe'
$entry = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\Pointly'
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$startLink = Join-Path ([Environment]::GetFolderPath('Programs')) 'Pointly.lnk'
$desktopLink = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'Pointly.lnk'

foreach ($path in @($setup, $payload)) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing $path" }
}
foreach ($path in @($program, $entry, $startLink, $desktopLink, 'HKCU:\Software\Pointly')) {
    if (Test-Path -LiteralPath $path) { throw "Existing Pointly data at $path. Use a clean account." }
}
if (Get-ItemProperty -Path $run -Name Pointly -ErrorAction SilentlyContinue) {
    throw "An existing startup command was found. Use a clean account."
}
if (Get-Process -Name 'Pointly*' -ErrorAction SilentlyContinue) { throw "Quit any running copies of Pointly." }

function Invoke-PointlyCheck {
    param([string] $File, [string] $Argument)
    $process = Start-Process -FilePath $File -ArgumentList $Argument -PassThru -Wait
    if ($process.ExitCode -ne 0) { throw "$File returned $($process.ExitCode)." }
}

$sourceHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $payload).Hash
$version = (Get-Item -LiteralPath $payload).VersionInfo.ProductVersion
foreach ($phase in @('Install', 'Reinstall')) {
    Invoke-PointlyCheck $setup '/S'
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $app).Hash -ne $sourceHash) { throw 'Wrong installed executable.' }
    $properties = Get-ItemProperty -LiteralPath $entry
    if ($properties.DisplayName -ne 'Pointly' -or $properties.Publisher -ne 'A7MAD' -or
        $properties.DisplayVersion -ne $version -or $properties.InstallLocation -ne $program -or
        $properties.UninstallString -ne ('"' + $uninstall + '"')) {
        throw 'Installed Apps registration mismatch.'
    }
    if (!(Test-Path -LiteralPath $uninstall)) { throw 'No uninstaller.' }
    $shell = New-Object -ComObject WScript.Shell
    if ($shell.CreateShortcut($startLink).TargetPath -ne $app) { throw 'Wrong Start shortcut.' }
    if (Test-Path -LiteralPath $desktopLink) { throw 'Unexpected desktop shortcut.' }
    if (Get-ItemProperty -Path $run -Name Pointly -ErrorAction SilentlyContinue) { throw 'Unexpected startup command.' }
    Invoke-PointlyCheck $app '--self-test'
    Write-Output "$phase and rendering smoke test passed."
}

# Exercise cleanup without giving the uninstaller permission to remove unrelated files.
$sentinel = Join-Path $program 'keep-test.txt'
New-Item -ItemType File -Path $sentinel | Out-Null
Invoke-PointlyCheck $uninstall '/S'
$deadline = [DateTime]::UtcNow.AddSeconds(15)
while ((Test-Path -LiteralPath $entry) -and [DateTime]::UtcNow -lt $deadline) {
    Start-Sleep -Milliseconds 100
}
foreach ($path in @($entry, $app, $uninstall, $startLink)) {
    if (Test-Path -LiteralPath $path) { throw "Leftover $path" }
}
if (!(Test-Path -LiteralPath $sentinel)) { throw 'Uninstall removed unrelated files.' }
Remove-Item -LiteralPath $sentinel
[System.IO.Directory]::Delete($program, $false)
Write-Output 'Pointly setup, update and uninstall checks passed.'

