#requires -Version 5.1
[CmdletBinding()]
param([string]$LockHunterPath)

$ErrorActionPreference = "Stop"
$currentBuild = [Environment]::OSVersion.Version.Build
if ($currentBuild -lt 22621) { throw "Windows 11 22H2 (build 22621) or later is required. Detected build: $currentBuild" }

$root = $PSScriptRoot
foreach ($name in @("LockHunterWin11Menu.msix", "LockHunterWin11Menu.cer")) {
    $file = Join-Path $root $name
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Required release file is missing: $file. Extract the complete ZIP first." }
}

if ([string]::IsNullOrWhiteSpace($LockHunterPath)) {
    Write-Host "Enter or drag the full path to your LockHunter64.exe."
    $LockHunterPath = Read-Host "LockHunter64.exe path"
}
$LockHunterPath = $LockHunterPath.Trim().Trim('"')
if (!(Test-Path -LiteralPath $LockHunterPath -PathType Leaf) -or [IO.Path]::GetFileName($LockHunterPath) -ine "LockHunter64.exe") {
    throw "The selected file is not a valid LockHunter64.exe: '$LockHunterPath'"
}
$LockHunterPath = (Resolve-Path -LiteralPath $LockHunterPath).Path

$configDir = Join-Path $env:LOCALAPPDATA "LockHunterWin11Menu"
New-Item -ItemType Directory -Force -Path $configDir | Out-Null
$configPath = Join-Path $configDir "config.ini"
@("[LockHunter]", "ExePath=$LockHunterPath") | Set-Content -LiteralPath $configPath -Encoding Unicode

$certificate = Join-Path $root "LockHunterWin11Menu.cer"
Write-Host "Trusting the self-signed test certificate for the current Windows user..."
# MSIX validates the signer chain against Trusted Root Certification Authorities.
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\CurrentUser\Root" | Out-Null

Write-Host "Registering the Windows 11 packaged context-menu extension..."
Add-AppxPackage -Path (Join-Path $root "LockHunterWin11Menu.msix") -ForceUpdateFromAnyVersion
$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if (!$package) { throw "Package registration could not be confirmed. Review the AppX deployment error above." }

Write-Host ""
Write-Host "Installation completed for the current Windows user."
Write-Host "LockHunter executable: $LockHunterPath"
Write-Host "Saved configuration: $configPath"
Write-Host "Run this installer again to change the executable path."
Write-Host "Restart File Explorer before testing."
