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

> **Project status: experimental prototype.** The initial source is being published for review and development. It has not yet been built and tested on a real Windows 11 installation, and no ready-to-install release is available yet. Do not treat the current source as a production installer.

## Why this exists

The LockHunter portable edition does not install its Explorer integration. LockHunter's own manual documents command-line path arguments for files, folders, and drive roots (for example, K:), while the portable edition does not add the Explorer context-menu entry.

This project explores the supported Windows 11 packaged-desktop-app route: a native IExplorerCommand COM server registered through a sparse MSIX package.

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

The developer build scripts are available under [scripts/](scripts/). Once the first CI build succeeds, the Windows x64 test package will be attached to [GitHub Releases](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases). See [docs/BUILD.md](docs/BUILD.md) for installation and validation steps.

The current prototype uses a development certificate and a sparse package. This is suitable only for local development/testing. It is not a signed public release.

## Safety

- The context-menu command only opens LockHunter with the selected path.
- It does not append /unlock, /delete, /delperm, /kill, or /silent.
- Review LockHunter's findings before taking action.
- Unlocking files in use can disrupt applications. Do not force-close processes or remove files unless you understand the consequences.
- LockHunter may require elevation for some operations.

## Configuration

The first prototype targets the developer's portable executable path:

    D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe

Edit `src/Config.h` to point to your own LockHunter64.exe before building.

## Roadmap

- [x] Create repository and document project scope
- [x] Define the Windows 11 native context-menu architecture
- [x] Add a configurable LockHunter executable path in `src/Config.h`
- [x] Add initial manifest registrations for files, folders, and drives
- [ ] Validate manifest schema and package registration on Windows
- [ ] Build x64 COM DLL and sparse MSIX on Windows
- [ ] Test file, folder, fixed-drive, and removable-drive selections
- [ ] Add robust install/uninstall and upgrade handling
- [ ] Add CI build and publish a signed/reproducible release
- [ ] Test on Windows 11 26H2

## References

- [LockHunter user manual](https://lockhunter.com/manual.htm) — command-line syntax and portable-edition notes.
- [Microsoft: Add a File Explorer context menu command to a packaged desktop app](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/integrate-packaged-app-with-file-explorer)
- [Microsoft: desktop10:ItemType](https://learn.microsoft.com/en-us/uwp/schemas/appxpackage/uapmanifestschema/element-desktop10-itemtype)

## Third-party trademarks

LockHunter is a product of its respective owner. This is an unofficial community utility and is not affiliated with, endorsed by, or sponsored by the LockHunter developers. LockHunter binaries are not included.
