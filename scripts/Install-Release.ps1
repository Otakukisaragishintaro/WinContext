#requires -Version 5.1
[CmdletBinding()]
param()
$ErrorActionPreference = "Stop"

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = [Security.Principal.WindowsPrincipal]::new($identity)
if (!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    try {
        $arguments = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ('"' + $PSCommandPath + '"'))
        $child = Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList $arguments -Wait -PassThru
        exit $child.ExitCode
    } catch {
        Write-Error "Installation was cancelled or elevation failed. $($_.Exception.Message)"
        exit 1
    }
}

$currentBuild = [Environment]::OSVersion.Version.Build
if ($currentBuild -lt 22621) {
    throw "Windows 11 22H2 (build 22621) or later is required. Detected build: $currentBuild"
}
$root = $PSScriptRoot
$msix = Join-Path $root "WinContext.msix"
$certificate = Join-Path $root "LockHunterWin11Menu.cer"
foreach ($file in @($msix, $certificate)) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Required release file is missing: $file. Extract the complete ZIP first."
    }
}

$certObject = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certificate)
Write-Host "WinContext package signer thumbprint: $($certObject.Thumbprint)"
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\LocalMachine\Root" | Out-Null
Import-Certificate -FilePath $certificate -CertStoreLocation "Cert:\LocalMachine\TrustedPeople" | Out-Null

Write-Host "Registering WinContext for the current Windows user..."
Add-AppxPackage -Path $msix -ForceUpdateFromAnyVersion
$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if (!$package) {
    throw "WinContext package registration could not be confirmed. Review the AppX deployment error above."
}

# Remove obsolete self-signed test certificates from earlier WinContext builds.
# The current package is already registered with the new signer at this point.
foreach ($store in @("Root", "TrustedPeople")) {
    Get-ChildItem -Path "Cert:\LocalMachine\$store" |
        Where-Object { $_.Subject -eq $certObject.Subject -and $_.Thumbprint -ne $certObject.Thumbprint } |
        Remove-Item -Force
}

Write-Host ""
Write-Host "WinContext extension installation completed."
Write-Host "Open WinContextManager.exe to add, edit, or manage tool profiles."
Write-Host "Existing LockHunter-only configuration is preserved and will be migrated on first profile load."
Write-Host "Restart File Explorer before testing if the menu does not appear."
