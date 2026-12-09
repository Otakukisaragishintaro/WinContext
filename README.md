# WinContext

[![Windows 11](https://img.shields.io/badge/Windows-11-0078D4?logo=windows11&logoColor=white)](https://www.microsoft.com/windows)
[![Architecture](https://img.shields.io/badge/architecture-x64-informational)](#requirements)
[![Status](https://img.shields.io/badge/status-prototype-orange)](#project-status)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**WinContext is a Windows 11 context-menu extension manager for bringing classic desktop tools into the modern File Explorer menu.**

The project is evolving from a LockHunter-specific proof of concept into a configurable platform for tools that lack a native Windows 11 first-layer context-menu entry. Examples include classic 7-Zip builds, 7-Zip ZS, LockHunter Portable, image utilities, developer tools, and user-defined executables.

## Project status

**Generic-platform transition in progress.** The existing prototype proves the packaged IExplorerCommand + sparse MSIX + native GUI installation path. The currently published v0.1.x package still contains the original LockHunter-specific command and configuration. It is not yet the general-purpose multi-tool manager described by the target design.

Do not install a future generic build over an existing v0.1.x package until the migration/uninstall behavior is documented. The package identity is intentionally retained during the transition to avoid silently orphaning existing installations.

## Goals

- Add a configurable context-menu entry for a user-selected desktop program.
- Support classic applications that do not provide a modern Windows 11 context-menu integration.
- Let users configure the displayed menu name, executable path, icon, arguments, and applicable shell item types.
- Support files, folders, drives, and removable storage where the Windows shell registration model permits.
- Support multiple tool profiles without installing a separate COM extension or MSIX package for each program.
- Provide GUI-based add, edit, enable, disable, remove, import, and export operations.
- Preserve Unicode paths and correctly handle spaces, quotes, and multiple selected items.
- Never silently elevate user-configured applications or append destructive command-line options.

## Target examples

| Tool | Intended use |
|---|---|
| 7-Zip | Add a configurable archive/extract entry for selected files and folders |
| 7-Zip ZS | Add a separate profile for the Zstandard-enabled build |
| LockHunter Portable | Open the selected file, folder, or drive in LockHunter |
| Custom executable | Pass selected paths to any compatible command-line or GUI tool |

WinContext will not assume that different builds of a program use identical command-line switches. Users will be able to define the argument template explicitly.

## Target architecture

1. **Native GUI manager** — edit tool profiles and manage installation.
2. **Per-user profile store** — keep each menu's title, executable, icon, argument template, and supported item types.
3. **Shared Explorer command provider** — load profiles and dispatch the selected shell items to the configured executable.
4. **Sparse MSIX package** — provide the Windows 11 package identity and register the shared COM provider.
5. **Installer and trust manager** — install/update/remove the package and its own test-signing certificate.

A single project-owned package signing certificate can sign successive builds of this project. It is not a universal certificate for third-party applications, does not sign 7-Zip or other target programs, and should not be treated as a general Windows publisher identity. Each user's selected program remains an external executable.

## Requirements

- Windows 11 22H2 (build 22621) or later is the current target.
- 64-bit Windows.
- A compatible executable for each menu profile; third-party applications are not bundled.

## Current test build

The existing v0.1.4 release is still the LockHunter-specific GUI prototype:

- [Download v0.1.4 Windows x64 prototype](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases/download/v0.1.4/LockHunterWin11Menu-Windows-x64.zip)
- [View v0.1.4 release notes](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases/tag/v0.1.4)

It is not yet a general-purpose 7-Zip / 7-Zip ZS installer. The old release's GUI asks for LockHunter64.exe, and its shell command is hard-coded for LockHunter.

## Development roadmap

- [x] Build a native Windows 11 IExplorerCommand proof of concept.
- [x] Package the COM extension using a sparse MSIX package.
- [x] Add UAC-aware installation and uninstallation scripts.
- [x] Add a native GUI installer prototype.
- [ ] Replace the LockHunter-only command with a profile-driven command dispatcher.
- [ ] Define a versioned profile schema for executable, menu title, icon, argument template, and item-type filters.
- [ ] Support multiple configured tools and multiple selected shell items.
- [ ] Add GUI profile management (add/edit/enable/disable/remove).
- [ ] Add safe argument expansion and robust Windows command-line quoting.
- [ ] Add presets for 7-Zip, 7-Zip ZS, and LockHunter without bundling their binaries.
- [ ] Add configuration import/export and migration from the LockHunter-only prototype.
- [ ] Validate registration, COM activation, menu rendering, and invocation on Windows 11 26H2.

## Safety and compatibility

- User-configured programs are launched with normal user privileges by default.
- No destructive switches are injected automatically.
- Arguments are profile-defined and must be previewable before saving.
- Multi-selection behavior must be explicit per profile; do not silently drop selected items.
- The shell extension must remain fast. Avoid file scanning, network access, and slow configuration work in Explorer menu callbacks.
- The manager must not delete or modify third-party executables during uninstall.

## References

- [Microsoft: Add a File Explorer context menu command to a packaged desktop app](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/integrate-packaged-app-with-file-explorer)
- [Microsoft: desktop10:ItemType](https://learn.microsoft.com/en-us/uwp/schemas/appxpackage/uapmanifestschema/element-desktop10-itemtype)

## Trademarks

Windows is a Microsoft trademark. 7-Zip, 7-Zip ZS, and LockHunter are products of their respective owners. WinContext is an independent community project and is not affiliated with or endorsed by those projects.
