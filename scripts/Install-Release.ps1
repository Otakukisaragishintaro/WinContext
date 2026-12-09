#requires -Version 5.1
[CmdletBinding()]
param([string]$LockHunterPath)
$ErrorActionPreference = "Stop"

# AppX deployment validates package signing against machine-level trust stores.
# Elevate once so the test signer can be trusted in LocalMachine Root and TrustedPeople.
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = [Security.Principal.WindowsPrincipal]::new($identity)
if (!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    $arguments = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ('"' + $PSCommandPath + '"'))
    if (![string]::IsNullOrWhiteSpace($LockHunterPath)) {
        $arguments += @("-LockHunterPath", ('"' + $LockHunterPath + '"'))
    }
    Write-Host "Administrator permission is required to trust the MSIX signing certificate."
    Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList ($arguments -join " ")
    exit
}

$currentBuild = [Environment]::OSVersion.Version.Build
if ($currentBuild -lt 22621) { throw "Windows 11 22H2 (build 22621) or later is required. Detected build: $currentBuild" }
$root = $PSScriptRoot
$msix = Join-Path $root "LockHunterWin11Menu.msix"
$certificate = Join-Path $root "LockHunterWin11Menu.cer"
foreach ($file in @($msix, $certificate)) {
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

$certObject = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certificate)
Write-Host "Signing certificate thumbprint: $($certObject.Thumbprint)"
Write-Host "Trusting the package signer in the local computer certificate stores..."
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\LocalMachine\Root" | Out-Null
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\LocalMachine\TrustedPeople" | Out-Null

$configDir = Join-Path $env:LOCALAPPDATA "LockHunterWin11Menu"
New-Item -ItemType Directory -Force -Path $configDir | Out-Null
$configPath = Join-Path $configDir "config.ini"
@("[LockHunter]", "ExePath=$LockHunterPath") | Set-Content -LiteralPath $configPath -Encoding Unicode

Write-Host "Registering the Windows 11 packaged context-menu extension..."
Add-AppxPackage -Path $msix -ForceUpdateFromAnyVersion
$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if (!$package) { throw "Package registration could not be confirmed. Review the AppX deployment error above." }
Write-Host ""
Write-Host "Installation completed for the current Windows user."
Write-Host "LockHunter executable: $LockHunterPath"
Write-Host "Saved configuration: $configPath"
Write-Host "Run this installer again to change the executable path."
Write-Host "Restart File Explorer before testing."
