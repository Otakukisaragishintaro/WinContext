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

> **Project status: experimental v0.1.4 GUI test release.** The x64 COM DLL and self-contained MSIX package are built and validated by Windows CI. The GUI installer is also compiled by CI. Runtime behavior still needs validation on a real Windows 11 26H2 machine.

## Why this exists

The LockHunter portable edition does not install its Explorer integration. LockHunter's own manual documents command-line path arguments for files, folders, and drive roots (for example, K:), while the portable edition does not add the Explorer context-menu entry.

This project explores the supported Windows 11 packaged-desktop-app route: a native IExplorerCommand COM server registered through a MSIX package.

## Requirements

- Windows 11 22H2 (build 22621) or later. Windows 11 26H2 is within the intended OS range, subject to validation.
- 64-bit Windows.
- A legitimate LockHunter 64-bit portable copy. The application is not bundled or redistributed here.

## Install and uninstall (GUI)

1. Download the [v0.1.4 Windows x64 package](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases/download/v0.1.4/LockHunterWin11Menu-Windows-x64.zip).
2. Extract the entire ZIP to a permanent folder.
3. Double-click `LockHunterMenuManager.exe`.
4. Browse to your `LockHunter64.exe` and click **安装 / 更新**. Approve the Windows UAC prompt.
5. To remove the context-menu extension, open the same manager and click **卸载**.

The manager detects whether the extension is installed, displays the saved executable path, and provides a file picker. It launches the bundled installation/uninstallation support scripts in the background and requests administrator permission through Windows UAC. Keep the manager, MSIX, certificate, and support scripts together in the extracted folder.

Uninstall removes the context-menu package, its test signing certificate, and the saved path. It does **not** delete or modify LockHunter itself.

## Intended behavior

| Explorer selection | Planned menu |
|---|---|
| File | Use LockHunter to inspect what is locking this item |
| Folder | Use LockHunter to inspect what is locking this item |
| Local/removable drive | Use LockHunter to inspect what is locking this item |

The menu should appear in the modern Windows 11 context menu, not only under **Show more options**, once the packaged extension is correctly built, registered, and validated.

## Safety

- The context-menu command only opens LockHunter with the selected path.
- It does not append /unlock, /delete, /delperm, /kill, or /silent.
- Review LockHunter's findings before taking action.
- Unlocking files in use can disrupt applications. Do not force-close processes or remove files unless you understand the consequences.
- LockHunter may require elevation for some operations.

## Roadmap

- [x] Create repository and document project scope
- [x] Define the Windows 11 native context-menu architecture
- [x] Read a per-user LockHunter executable path selected during installation
- [x] Add initial manifest registrations for files, folders, and drives
- [x] Validate manifest schema and package generation with MakeAppx on Windows CI
- [x] Build x64 COM DLL and self-contained MSIX on Windows CI
- [x] Add a simple native GUI for path selection, installation/update, and uninstall
- [ ] Validate package registration and COM activation on Windows 11 26H2
- [ ] Test file, folder, fixed-drive, and removable-drive selections
- [ ] Validate upgrade handling on a real Windows 11 installation
- [ ] Test the GUI installer and uninstaller on Windows 11 26H2

## References

- [LockHunter user manual](https://lockhunter.com/manual.htm) — command-line syntax and portable-edition notes.
- [Microsoft: Add a File Explorer context menu command to a packaged desktop app](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/integrate-packaged-app-with-file-explorer)
- [Microsoft: desktop10:ItemType](https://learn.microsoft.com/en-us/uwp/schemas/appxpackage/uapmanifestschema/element-desktop10-itemtype)

## Third-party trademarks

LockHunter is a product of its respective owner. This is an unofficial community utility and is not affiliated with, endorsed by, or sponsored by the LockHunter developers. LockHunter binaries are not included.
