#requires -Version 5.1
[CmdletBinding()]
param()
$ErrorActionPreference = "Stop"

# Removing the package signer requires administrator access because the
# certificate was installed into LocalMachine\Root and LocalMachine\TrustedPeople.
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = [Security.Principal.WindowsPrincipal]::new($identity)
if (!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host "Administrator permission is required to remove the machine-level test certificate."
    Write-Host "Requesting permission through Windows User Account Control..."
    $arguments = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ('"' + $PSCommandPath + '"'))
    try {
        Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList ($arguments -join " ") -Wait
    } catch {
        Write-Error "Uninstallation was not started. Administrator permission was not granted or the elevated process could not be launched. $($_.Exception.Message)"
        exit 1
    }
    exit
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
} else {
    Write-Warning "The release certificate file was not found. The package was removed, but the test certificate could not be identified for cleanup."
}

$configDir = Join-Path $env:LOCALAPPDATA "LockHunterWin11Menu"
if (Test-Path -LiteralPath $configDir) { Remove-Item -LiteralPath $configDir -Recurse -Force }
Write-Host "Saved path configuration removed. LockHunter itself was not removed."
Write-Host "Restart File Explorer if the menu remains visible."
