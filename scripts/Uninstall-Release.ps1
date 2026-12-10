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

# Remove only the exact signer shipped beside this release. If the certificate
# file is absent, leave the trust stores untouched rather than guessing by subject.
$certificate = Join-Path $PSScriptRoot "LockHunterWin11Menu.cer"
if (Test-Path -LiteralPath $certificate -PathType Leaf) {
    $signer = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($certificate)
    $thumbprint = $signer.Thumbprint
    foreach ($store in @("Root", "TrustedPeople")) {
        $matches = Get-ChildItem -Path "Cert:\LocalMachine\$store" |
            Where-Object { $_.Thumbprint -eq $thumbprint }
        foreach ($match in $matches) {
            Remove-Item -LiteralPath $match.PSPath -Force
        }
        Write-Host "Removed exact WinContext signer $thumbprint from LocalMachine\$store when present."
    }
} else {
    Write-Warning "The release certificate file is missing; no certificates were removed."
}

# Keep %LOCALAPPDATA%\WinContext and the legacy LockHunter config.
# Removing the extension must not erase user-created profiles or migration data.
Write-Host "User profiles and migration data were preserved."
Write-Host "Restart File Explorer if an old menu entry remains visible."
