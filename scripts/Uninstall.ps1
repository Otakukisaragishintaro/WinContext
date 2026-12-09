#requires -Version 5.1
$ErrorActionPreference = "Stop"
$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if ($package) {
    Remove-AppxPackage -Package $package.PackageFullName
    Write-Host "LockHunter Win11 Menu package removed for the current user."
} else {
    Write-Host "LockHunter Win11 Menu is not installed for the current user."
}
Write-Host "The LockHunter portable folder and development certificate were not removed."
