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

$testSignerSubject = "CN=LockHunterWin11Menu"
foreach ($store in @("Root", "TrustedPeople")) {
    Get-ChildItem -Path "Cert:\LocalMachine\$store" |
        Where-Object { $_.Subject -eq $testSignerSubject } |
        Remove-Item -Force
    Write-Host "Removed WinContext test certificates from LocalMachine\$store when present."
}

# Keep %LOCALAPPDATA%\WinContext and the legacy LockHunter config.
# Removing the extension must not erase user-created profiles or migration data.
Write-Host "User profiles and migration data were preserved."
Write-Host "Restart File Explorer if an old menu entry remains visible."
