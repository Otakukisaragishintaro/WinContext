# Build and validation

> Experimental test release. CI compilation and MSIX package validation passed; installation, COM activation, and menu behavior still require testing on a real Windows 11 26H2 system.

## Toolchain

Use a Windows 11 x64 development machine with:

1. Visual Studio 2022 Build Tools.
2. The **Desktop development with C++** workload.
3. A Windows 10/11 SDK that provides MakeAppx.exe and SignTool.exe.
4. PowerShell 5.1 or later.

The package manifest targets Windows 11 22H2 (build 22621) or later because the `desktop10:ItemType` element adds the `Drive` shell context.

## Current prototype

The current prototype contains:

- `src/ContextMenu.cpp`: an in-process COM class implementing `IExplorerCommand`.
- `src/Stub.cpp`: a minimal full-trust application host for the MSIX package.
- `src/ContextMenu.def`: explicit COM DLL exports.
- `Package/AppxManifest.xml`: COM and File Explorer context-menu registrations.
- `scripts/Build-And-Install.ps1`: local compile, package, sign, and per-user install flow.
- `scripts/Install-Release.ps1`: install a prebuilt test package.
- `scripts/Uninstall-Release.ps1`: remove the test package and its test certificate.

The LockHunter executable path is configured in `src/Config.h`. Edit that file before building if your portable copy is stored elsewhere.

## Build steps

1. Place a 64-bit LockHunter portable copy at:

       D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe

2. Open a normal PowerShell session. Package registration is per-user; do not run the build elevated unless your local setup requires it.
3. Run `scripts/Build-And-Install.ps1`.
4. If the package installs, close and reopen File Explorer. If the menu does not refresh, restart File Explorer or sign out and back in.

The script creates a local development signing certificate and imports it into the current user's Trusted People store. Review the script before running it. Do not distribute the generated private PFX file.

## Install a prebuilt test release

1. Download the Windows x64 ZIP from the repository's GitHub Releases page.
2. Extract the entire ZIP to a permanent folder. Do not move individual files out of it.
3. Confirm that `D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe` exists.
4. Open PowerShell in the extracted folder and run:

       powershell -ExecutionPolicy Bypass -File .\Install-Release.ps1

5. Restart File Explorer, then test files, folders, a fixed drive, and a removable USB drive.

The release package is signed with a per-build self-signed test certificate. The installer trusts that certificate only for the current Windows user. This is a test build, not a production-signed installer.

To remove the package and the matching test certificate, run:

       powershell -ExecutionPolicy Bypass -File .\Uninstall-Release.ps1

## Required validation matrix

Do not mark this project stable until all of these are tested on clean Windows 11 systems:

| Test | Expected result |
|---|---|
| Right-click a normal file | Command appears in the first-layer Windows 11 menu |
| Right-click a folder | Command appears in the first-layer Windows 11 menu |
| Right-click a fixed local drive | Command appears and passes the drive root |
| Right-click a removable USB drive | Command appears and passes the drive root |
| Path contains spaces or non-ASCII characters | LockHunter receives the complete path |
| Multiple files selected | Behavior is documented and safe |
| LockHunter executable missing | Clear failure; no Explorer crash |
| Uninstall | Menu registration disappears without deleting LockHunter |

## Important implementation notes

- The Shell extension must remain fast in menu-construction callbacks.
- The menu action must only launch LockHunter with the selected path. Never add destructive command-line switches by default.
- The LockHunter manual documents a path argument for files, folders, and drive roots, including examples such as `K:`.
- The manifest uses the documented Windows 11 packaged context-menu registration model. The COM DLL and helper executable are included in the MSIX; the LockHunter portable executable remains external at the configured path. Package activation and menu behavior still need real-device validation.

## Troubleshooting

- If the menu is absent, inspect Appx package registration and the Windows Event Viewer before changing registry state.
- If the package fails validation, verify manifest namespaces and SDK versions.
- If the command appears only in the legacy menu, verify that the package manifest registered `windows.fileExplorerContextMenus` and that the COM class is activated.
- If LockHunter opens without the expected target, verify the command-line path handling against the installed LockHunter build.

## Uninstall

Run `scripts/Uninstall.ps1` for a locally built package, or `Uninstall-Release.ps1` from the extracted release ZIP. This removes the current user's MSIX package registration. It does not delete the LockHunter portable folder. The development certificate can be removed separately from the current user's certificate store after confirming it is not used by another local test package.
