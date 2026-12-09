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

$certFile = Join-Path $PSScriptRoot "LockHunterWin11Menu.cer"
if (Test-Path -LiteralPath $certFile) {
    $cert = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certFile)
    foreach ($store in @("Root", "TrustedPeople")) {
        $path = "Cert:\CurrentUser\$store\$($cert.Thumbprint)"
        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Force
        }
    }
    Write-Host "The release test certificate was removed from the current user's trust stores."
}

Write-Host "Your LockHunter portable folder was not changed."
