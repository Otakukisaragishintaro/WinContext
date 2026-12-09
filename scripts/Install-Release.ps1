#requires -Version 5.1
[CmdletBinding()]
param(
    [string]$LockHunterPath = "D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe"
)

$ErrorActionPreference = "Stop"
$minimumBuild = 22621
$currentBuild = [Environment]::OSVersion.Version.Build
if ($currentBuild -lt $minimumBuild) {
    throw "Windows 11 22H2 (build 22621) or later is required. Detected build: $currentBuild"
}

$root = $PSScriptRoot
$msix = Join-Path $root "LockHunterWin11Menu.msix"
$certificate = Join-Path $root "LockHunterWin11Menu.cer"
$dll = Join-Path $root "ContextMenu.dll"
$stub = Join-Path $root "LockHunterMenuStub.exe"

foreach ($required in @($msix, $certificate, $dll, $stub)) {
    if (!(Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Required release file is missing: $required"
    }
}
if (!(Test-Path -LiteralPath $LockHunterPath -PathType Leaf)) {
    throw "LockHunter64.exe was not found at '$LockHunterPath'. This test build was compiled for that path. Rebuild after changing src\Config.h if your path differs."
}

Write-Host "Installing the test signing certificate for the current Windows user..."
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\CurrentUser\TrustedPeople" | Out-Null

Write-Host "Registering the Windows 11 sparse package..."
Add-AppxPackage -Path $msix -ExternalLocation $root -ForceUpdateFromAnyVersion

$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if (!$package) {
    throw "Package registration did not complete. Check the PowerShell error above and Windows AppX deployment logs."
}

Write-Host ""
Write-Host "Installation completed for the current Windows user."
Write-Host "Restart File Explorer (or sign out and back in) before testing the menu."
Write-Host "The LockHunter application and its files were not modified."
