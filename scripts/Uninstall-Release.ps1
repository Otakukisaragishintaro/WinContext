#requires -Version 5.1
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if ($package) {
    Remove-AppxPackage -Package $package.PackageFullName
    Write-Host "LockHunter Win11 Menu package removed."
} else {
    Write-Host "LockHunter Win11 Menu package is not installed."
}

$certificate = Join-Path $PSScriptRoot "LockHunterWin11Menu.cer"
if (Test-Path -LiteralPath $certificate -PathType Leaf) {
    $cert = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certificate)
    $storePath = "Cert:\CurrentUser\TrustedPeople\$($cert.Thumbprint)"
    if (Test-Path -LiteralPath $storePath) {
        Remove-Item -LiteralPath $storePath -Force
        Write-Host "This release's test certificate was removed from the current user's Trusted People store."
    }
}

Write-Host "The LockHunter portable folder and executable were not removed."
Write-Host "Restart File Explorer if the menu remains visible."
