#requires -Version 5.1
[CmdletBinding()]
param(
    [string]$LockHunterPath = "D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe"
)

$ErrorActionPreference = "Stop"
$currentBuild = [Environment]::OSVersion.Version.Build
if ($currentBuild -lt 22621) {
    throw "Windows 11 22H2 (build 22621) or later is required. Detected build: $currentBuild"
}

$root = $PSScriptRoot
$requiredFiles = @(
    (Join-Path $root "LockHunterWin11Menu.msix"),
    (Join-Path $root "LockHunterWin11Menu.cer"),
    (Join-Path $root "ContextMenu.dll"),
    (Join-Path $root "LockHunterMenuStub.exe")
)
foreach ($file in $requiredFiles) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Required release file is missing: $file. Extract the complete ZIP before installing."
    }
}
if (!(Test-Path -LiteralPath $LockHunterPath -PathType Leaf)) {
    throw "LockHunter64.exe was not found at '$LockHunterPath'. This build uses the path in src\Config.h; rebuild if your path differs."
}

$certificate = Join-Path $root "LockHunterWin11Menu.cer"
Write-Host "Trusting this test package certificate for the current Windows user..."
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\CurrentUser\TrustedPeople" | Out-Null

Write-Host "Registering the Windows 11 sparse package..."
Add-AppxPackage -Path (Join-Path $root "LockHunterWin11Menu.msix") -ExternalLocation $root -ForceUpdateFromAnyVersion

$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if (!$package) {
    throw "Package registration could not be confirmed. Review the AppX deployment error above."
}

Write-Host ""
Write-Host "Installation completed for the current Windows user."
Write-Host "Restart File Explorer (or sign out and back in) before testing."
Write-Host "The LockHunter portable executable and its settings were not modified."
