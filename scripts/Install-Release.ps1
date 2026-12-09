#requires -Version 5.1
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$msix = Join-Path $root "LockHunterWin11Menu.msix"
$certFile = Join-Path $root "LockHunterWin11Menu.cer"
$lockHunter = "D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe"

if ([Environment]::OSVersion.Version.Build -lt 22621) {
    throw "Windows 11 22H2 (build 22621) or later is required."
}
if (!(Test-Path -LiteralPath $lockHunter)) {
    throw "LockHunter was not found at: $lockHunter. Edit src/Config.h and rebuild if your path differs."
}
if (!(Test-Path -LiteralPath $msix) -or !(Test-Path -LiteralPath $certFile)) {
    throw "The MSIX or signing certificate is missing. Extract the complete release ZIP before running this script."
}

$cert = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certFile)
Import-Certificate -FilePath $certFile -CertStoreLocation "Cert:\CurrentUser\Root" | Out-Null
Import-Certificate -FilePath $certFile -CertStoreLocation "Cert:\CurrentUser\TrustedPeople" | Out-Null

Add-AppxPackage -Path $msix -ExternalLocation $root -ForceUpdateFromAnyVersion

Write-Host ""
Write-Host "LockHunter Win11 Menu has been registered for this Windows user."
Write-Host "Restart File Explorer if the menu does not appear immediately."
Write-Host "Signing certificate thumbprint: $($cert.Thumbprint)"
Write-Host "To remove the package and its test certificate, run scripts\Uninstall-Release.ps1 from the extracted folder."
