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
        Write-Error "Uninstallation was cancelled or elevation failed. $($_.Exception.Message)"
        exit 1
    }
}

$package = Get-AppxPackage -Name "Local.LockHunter.Win11ContextMenu"
if ($package) {
    Remove-AppxPackage -Package $package.PackageFullName
    Write-Host "WinContext Explorer extension removed."
} else {
    Write-Host "WinContext Explorer extension is not installed."
}

$certificate = Join-Path $PSScriptRoot "LockHunterWin11Menu.cer"
if (Test-Path -LiteralPath $certificate -PathType Leaf) {
    $cert = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certificate)
    foreach ($store in @("Root", "TrustedPeople")) {
        $storePath = "Cert:\LocalMachine\$store\$($cert.Thumbprint)"
        if (Test-Path -LiteralPath $storePath) {
            Remove-Item -LiteralPath $storePath -Force
            Write-Host "Removed WinContext test certificate from LocalMachine\$store."
        }
    }
} else {
    Write-Warning "The certificate file was not found. The package was removed, but its test certificate could not be identified."
}

# Keep %LOCALAPPDATA%\WinContext and the legacy LockHunter config.
# Removing the extension must not erase user-created profiles or migration data.
Write-Host "User profiles and migration data were preserved."
Write-Host "Restart File Explorer if an old menu entry remains visible."
