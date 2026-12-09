# LockHunter Win11 Menu

[![Windows 11](https://img.shields.io/badge/Windows-11-0078D4?logo=windows11&logoColor=white)](https://www.microsoft.com/windows)
[![Architecture](https://img.shields.io/badge/architecture-x64-informational)](#requirements)
[![Status](https://img.shields.io/badge/status-experimental-orange)](#project-status)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**A native Windows 11 File Explorer context-menu extension for LockHunter Portable.**

LockHunter Win11 Menu is an independent community project intended to bring a first-layer Windows 11 context-menu command to a portable LockHunter installation. The planned targets are:

- Files
- Folders
- Local and removable drives (including USB drives)

The extension passes the selected item's full path to LockHunter and opens its graphical interface. It does **not** automatically request unlock, delete, permanent-delete, or process-termination operations.

> **Project status: experimental v0.1.3 test release available.** The x64 COM DLL and self-contained MSIX package passed the Windows CI build and MakeAppx manifest/package validation. It has not yet been installed and runtime-tested on a real Windows 11 26H2 machine. Treat it as a test build, not a production installer.

## Why this exists

The LockHunter portable edition does not install its Explorer integration. LockHunter's own manual documents command-line path arguments for files, folders, and drive roots (for example, K:), while the portable edition does not add the Explorer context-menu entry.

This project explores the supported Windows 11 packaged-desktop-app route: a native IExplorerCommand COM server registered through a MSIX package.

## Requirements

- Windows 11 22H2 (build 22621) or later. Windows 11 26H2 is within the intended OS range, subject to validation.
- 64-bit Windows.
- A legitimate LockHunter 64-bit portable copy. The application is not bundled or redistributed here.
- Visual Studio 2022 Build Tools with **Desktop development with C++**.
- A Windows 10/11 SDK containing MakeAppx and SignTool.

## Intended behavior

| Explorer selection | Planned menu |
|---|---|
| File | Use LockHunter to inspect what is locking this item |
| Folder | Use LockHunter to inspect what is locking this item |
| Local/removable drive | Use LockHunter to inspect what is locking this item |

The menu should appear in the modern Windows 11 context menu, not only under **Show more options**, once the packaged extension is correctly built, registered, and validated.

## Build and install

Download the [v0.1.3 Windows x64 test package](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases/download/v0.1.3/LockHunterWin11Menu-Windows-x64.zip). Extract the ZIP and run `Install-Release.ps1` from PowerShell; the installer prompts for the full path to your `LockHunter64.exe` and saves it per-user. See [docs/BUILD.md](docs/BUILD.md) for installation, uninstall, and validation steps.

The test build uses a per-build self-signed certificate and a self-contained MSIX package. The native menu title is compiled as UTF-8 source, and the uninstaller requests administrator permission through UAC when needed. It is intended for local testing only, not production deployment.

## Safety

- The context-menu command only opens LockHunter with the selected path.
- It does not append /unlock, /delete, /delperm, /kill, or /silent.
- Review LockHunter's findings before taking action.
- Unlocking files in use can disrupt applications. Do not force-close processes or remove files unless you understand the consequences.
- LockHunter may require elevation for some operations.

## Configuration

The installer prompts for your own `LockHunter64.exe` location. The path is stored in `%LOCALAPPDATA%\LockHunterWin11Menu\config.ini`. Run `Install-Release.ps1` again to change it; no rebuild is needed.

## Roadmap

- [x] Create repository and document project scope
- [x] Define the Windows 11 native context-menu architecture
- [x] Read a per-user LockHunter executable path selected during installation
- [x] Add initial manifest registrations for files, folders, and drives
- [x] Validate manifest schema and package generation with MakeAppx on Windows CI
- [ ] Validate package registration and COM activation on Windows 11 26H2
- [x] Build x64 COM DLL and self-contained MSIX on Windows CI
- [ ] Test file, folder, fixed-drive, and removable-drive selections
- [x] Add per-user install and uninstall scripts
- [ ] Validate upgrade handling on a real Windows 11 installation
- [x] Add CI build and publish a self-signed test release
- [ ] Test on Windows 11 26H2

## References

- [LockHunter user manual](https://lockhunter.com/manual.htm) — command-line syntax and portable-edition notes.
- [Microsoft: Add a File Explorer context menu command to a packaged desktop app](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/integrate-packaged-app-with-file-explorer)
- [Microsoft: desktop10:ItemType](https://learn.microsoft.com/en-us/uwp/schemas/appxpackage/uapmanifestschema/element-desktop10-itemtype)

## Third-party trademarks

LockHunter is a product of its respective owner. This is an unofficial community utility and is not affiliated with, endorsed by, or sponsored by the LockHunter developers. LockHunter binaries are not included.
