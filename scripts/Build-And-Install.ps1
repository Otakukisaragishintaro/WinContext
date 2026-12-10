#requires -Version 5.1
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$src = Join-Path $root "src"
$package = Join-Path $root "Package"
$out = Join-Path $root "Build"
$stage = Join-Path $root "PackageStage"
$msix = Join-Path $root "WinContext.msix"
$pf86 = [Environment]::GetFolderPath("ProgramFilesX86")

if ([Environment]::OSVersion.Version.Build -lt 22621) {
    throw "Windows 11 22H2 (build 22621) or later is required."
}
$vswhere = Join-Path $pf86 "Microsoft Visual Studio\Installer\vswhere.exe"
if (!(Test-Path -LiteralPath $vswhere)) { throw "Install Visual Studio 2022 Build Tools with Desktop development with C++." }
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vsPath) { throw "MSVC x64 tools were not found." }
$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
if (!(Test-Path -LiteralPath $vcvars)) { throw "vcvars64.bat was not found." }

$sdkRoot = Join-Path $pf86 "Windows Kits\10\bin"
$makeAppx = Get-ChildItem $sdkRoot -Filter MakeAppx.exe -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match '\\x64\\MakeAppx.exe$' } | Sort-Object FullName -Descending | Select-Object -First 1
$signTool = Get-ChildItem $sdkRoot -Filter SignTool.exe -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match '\\x64\\SignTool.exe$' } | Sort-Object FullName -Descending | Select-Object -First 1
if (!$makeAppx -or !$signTool) { throw "Windows SDK MakeAppx.exe or SignTool.exe was not found." }

New-Item -ItemType Directory -Force -Path $out | Out-Null
$compile = @"
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cl /nologo /LD /std:c++17 /EHsc /utf-8 /DUNICODE /D_UNICODE /I"$src" "$src\ContextMenu.cpp" "$src\Config.cpp" /link /OUT:"$out\ContextMenu.dll" ole32.lib shell32.lib shlwapi.lib user32.lib uuid.lib /DEF:"$src\ContextMenu.def"
if errorlevel 1 exit /b 1
cl /nologo /DUNICODE /D_UNICODE "$src\Stub.cpp" /link /SUBSYSTEM:WINDOWS /OUT:"$out\WinContextHost.exe"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /DUNICODE /D_UNICODE /I"$src" "$src\Manager.cpp" "$src\Config.cpp" "$src\MenuManager.cpp" /link /SUBSYSTEM:WINDOWS /OUT:"$out\WinContextManager.exe" ole32.lib shell32.lib shlwapi.lib comctl32.lib user32.lib gdi32.lib advapi32.lib uuid.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /DUNICODE /D_UNICODE /I"$src" "$root\tests\WinContextTests.cpp" "$src\Config.cpp" "$src\MenuManager.cpp" /link /SUBSYSTEM:CONSOLE /OUT:"$out\WinContextTests.exe" ole32.lib shell32.lib shlwapi.lib advapi32.lib user32.lib uuid.lib
if errorlevel 1 exit /b 1
"$out\WinContextTests.exe"
if errorlevel 1 exit /b 1
"@
$compileFile = Join-Path $out "compile.cmd"
Set-Content -LiteralPath $compileFile -Value $compile -Encoding ASCII
& $env:ComSpec /d /c ('"' + $compileFile + '"' )
if ($LASTEXITCODE -ne 0) { throw "MSVC compilation failed." }

Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path (Join-Path $stage "Assets") | Out-Null
Copy-Item (Join-Path $package "AppxManifest.xml") $stage
Copy-Item (Join-Path $out "ContextMenu.dll") $stage
Copy-Item (Join-Path $out "WinContextHost.exe") $stage
$logoBase64 = Get-Content -Raw -LiteralPath (Join-Path $package "Assets\StoreLogo.png.base64")
[IO.File]::WriteAllBytes((Join-Path $stage "Assets\StoreLogo.png"), [Convert]::FromBase64String($logoBase64.Trim()))
$smallLogoBase64 = Get-Content -Raw -LiteralPath (Join-Path $package "Assets\Square44.png.base64")
[IO.File]::WriteAllBytes((Join-Path $stage "Assets\Square44.png"), [Convert]::FromBase64String($smallLogoBase64.Trim()))
& $makeAppx.FullName pack /d $stage /p $msix /o
if ($LASTEXITCODE -ne 0) { throw "MSIX packaging failed." }

$cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject "CN=LockHunterWin11Menu" -KeyUsage DigitalSignature -FriendlyName "WinContext - local development" -CertStoreLocation "Cert:\CurrentUser\My" -KeyAlgorithm RSA -KeyLength 2048 -HashAlgorithm SHA256 -KeyExportPolicy Exportable
$certFile = Join-Path $out "LockHunterWin11Menu.cer"
$pfxFile = Join-Path $out "LockHunterWin11Menu.pfx"
$plainPassword = [Guid]::NewGuid().ToString("N")
$securePassword = ConvertTo-SecureString -String $plainPassword -Force -AsPlainText
Export-Certificate -Cert $cert -FilePath $certFile | Out-Null
Export-PfxCertificate -Cert $cert -FilePath $pfxFile -Password $securePassword | Out-Null
Import-Certificate -FilePath $certFile -CertStoreLocation "Cert:\CurrentUser\TrustedPeople" | Out-Null
& $signTool.FullName sign /fd SHA256 /f $pfxFile /p $plainPassword $msix
if ($LASTEXITCODE -ne 0) { throw "MSIX signing failed." }

Copy-Item $msix (Join-Path $out "WinContext.msix") -Force
Copy-Item (Join-Path $root "scripts\Install-Release.ps1") $out -Force
Copy-Item (Join-Path $root "scripts\Uninstall-Release.ps1") $out -Force
Copy-Item (Join-Path $root "LICENSE") $out -Force
Remove-Item -LiteralPath $pfxFile -Force

Add-AppxPackage -Path $msix -ForceUpdateFromAnyVersion
Write-Host "Development package installed. Run Build\\WinContextManager.exe to manage profiles."
Write-Host "The development manager executable is in the Build output folder."
Write-Host "Development package installed for the current user."
Write-Host "Restart File Explorer if the new menu command does not appear."
Write-Host "Keep the generated PFX private. Never commit or distribute it."
