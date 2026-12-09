#requires -Version 5.1
[CmdletBinding()]
param()
$ErrorActionPreference = "Stop"
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = [Security.Principal.WindowsPrincipal]::new($identity)
if (!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Error "Run this uninstall script from an elevated PowerShell window (Run as administrator) so it can remove the machine-level test certificate."
    exit 1
}
$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if ($package) {
    Remove-AppxPackage -Package $package.PackageFullName
    Write-Host "LockHunter Win11 Menu package removed."
} else { Write-Host "LockHunter Win11 Menu package is not installed." }
$certificate = Join-Path $PSScriptRoot "LockHunterWin11Menu.cer"
if (Test-Path -LiteralPath $certificate -PathType Leaf) {
    $cert = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certificate)
    foreach ($store in @("Root", "TrustedPeople")) {
        $storePath = "Cert:\LocalMachine\$store\$($cert.Thumbprint)"
        if (Test-Path -LiteralPath $storePath) {
            Remove-Item -LiteralPath $storePath -Force
            Write-Host "Removed test certificate from LocalMachine\$store."
        }
    }
}
$configDir = Join-Path $env:LOCALAPPDATA "LockHunterWin11Menu"
if (Test-Path -LiteralPath $configDir) { Remove-Item -LiteralPath $configDir -Recurse -Force }
Write-Host "Saved path configuration removed. LockHunter itself was not removed."
Write-Host "Restart File Explorer if the menu remains visible."
