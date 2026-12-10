# WinContext

[简体中文说明](docs/README.zh-CN.md) · [Architecture](docs/ARCHITECTURE.md) · [Build guide](docs/BUILD.md) · [Contributing](CONTRIBUTING.md)

[![Windows 11](https://img.shields.io/badge/Windows-11-0078D4?logo=windows11&logoColor=white)](https://www.microsoft.com/windows)
[![Architecture](https://img.shields.io/badge/architecture-x64-informational)](#requirements)
[![Version](https://img.shields.io/badge/version-1.2.0.0-blue)](#current-release)
[![License: WNCAL](https://img.shields.io/badge/License-WNCAL%201.0-orange.svg)](LICENSE)

**WinContext is a Windows 11 context-menu extension manager for bringing classic desktop tools into the modern File Explorer menu.**

The project is source-available under a non-commercial attribution license; see [LICENSE](LICENSE). Any permitted reuse must credit Otakukisaragishintaro and link to this repository. Resale and commercial use are prohibited without prior written permission. The project began as a LockHunter-specific proof of concept and has evolved into a configurable platform for tools that lack a native Windows 11 first-layer context-menu entry. Examples include classic 7-Zip builds, 7-Zip ZS, LockHunter Portable, image utilities, developer tools, and user-defined executables.

## Project status

**The current 1.2.0.0 release adds a native About window with the project version, WNCAL 1.0 license, and a button linking to this GitHub repository. It also completes the project documentation and release bundle. The nested-group implementation from 1.1.8.0 has been manually tested and confirmed working: group containers can select parent groups, invalid cycles are rejected, and nested leaf actions are displayed with their full group path in the supported single-level Explorer flyout.** The tested release provides independent one-level 7-Zip and 7-Zip ZS Explorer flyouts, archive creation and extraction actions, archive testing/opening, the general WinContext profile menu, and the native profile manager. The new dedicated legacy-menu page scans known classic registry registrations, shows their source and command, supports reversible quarantine/restore, and creates new classic Shell verbs for files, folders, folder backgrounds, and drives. Manual testing has confirmed that the updated package installs and that the 7-Zip / 7-Zip ZS extraction flow works. Other actions and less common third-party shell configurations remain subject to environment-specific testing.

The package identity is intentionally retained to support upgrading the old LockHunter-only package. The new installer preserves the old LockHunter path and migrates it into a profile on first load. The new uninstaller preserves user profiles and registry quarantine records.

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
| 7-Zip | Cascading menu for Add to Archive / Extract Files dialogs, quick archive creation, extraction, testing, and opening |
| 7-Zip ZS | The same independent action menu using the ZS installation's own executable |
| LockHunter Portable | Open the selected file, folder, or drive in LockHunter |
| Custom executable | Pass selected paths to any compatible command-line or GUI tool |

The 7-Zip presets use each detected installation's own 7zG.exe and 7zFM.exe. When a user manually browses to a LockHunter executable or selects its containing folder, the manager recognizes `LockHunter.exe`, `LockHunter64.exe`, or `LockHunterPortable.exe` (including portable copies) and pre-fills the menu title, `{selected}` argument, and file/folder/drive scope. Other custom programs continue to use user-defined argument templates.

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

## Documentation

- [中文项目说明](docs/README.zh-CN.md)
- [Architecture and implementation](docs/ARCHITECTURE.md)
- [Build and validation](docs/BUILD.md)
- [Contribution guide](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)
- [WNCAL 1.0 license](LICENSE)

## Current release

**WinContext 1.2.0.0 — Windows x64（最新正式版）**

- [Download WinContext-Windows-x64.zip](https://github.com/Otakukisaragishintaro/WinContext/releases/download/v1.2.0/WinContext-Windows-x64.zip)
- [GitHub Releases](https://github.com/Otakukisaragishintaro/WinContext/releases)
- [Source code and issue tracker](https://github.com/Otakukisaragishintaro/WinContext)
- The manager's **关于** window shows version `1.2.0.0`, the WNCAL 1.0 license, the GitHub repository URL, and an **打开 GitHub 仓库** button.
- The 1.1.1.0 baseline fixes the unsupported nested Explorer submenu layout by registering 7-Zip and 7-Zip ZS as independent one-level flyouts.
- The 1.1.2.0 update adds direct folder selection and automatic profile defaults for LockHunter portable copies.
- The 1.1.7.0 update keeps LockHunter as a direct Explorer command, removes target EXE paths from group containers, and lets users create up to 16 user-created groups.
- The 1.1.8.0 update allows group containers to be nested. The manager displays each group's current parent, excludes itself and its descendants from valid parent choices, and supports up to eight logical group levels, displayed as path-prefixed leaf entries inside the top-level group's single Explorer flyout. Batch group assignment also supports group containers and skips cycle-forming moves.
- Version 1.1.5.0 fixed a configuration reload regression that reduced child action EXE paths to bare filenames; a regression test covers the 7zFM.exe case.
- Version 1.1.7.0 fixes the batch group selector layout and visibility. Version 1.1.6.0 adds multi-select profile management (Ctrl / Shift, select all, clear selection), batch group assignment, batch enable/disable and batch deletion. Saving a profile restores its group selector immediately.
- Download the complete installer ZIP from the Releases page. It includes the manager, MSIX, public test certificate, support scripts, WNCAL 1.0 license, English and Chinese README files, and changelog. Extract it to a permanent folder and keep the manager, MSIX, certificate, and support scripts together.
- This is a community test-signed MSIX package. Follow the installer prompts to trust the included project certificate.

The historical v0.1.4 release is a LockHunter-only prototype and is not the current installer. The current source is available under the WinContext Non-Commercial Attribution License (WNCAL) 1.0. Permitted reuse must credit Otakukisaragishintaro and link to this repository. Resale, paid redistribution, and commercial use are prohibited without prior written permission. This is source-available software, not an OSI-approved open-source license. See `LICENSE`.

## Development roadmap

- [x] Build a native Windows 11 IExplorerCommand proof of concept.
- [x] Package the COM extension using a sparse MSIX package.
- [x] Add UAC-aware installation and uninstallation scripts.
- [x] Add a native GUI installer prototype.
- [x] Replace the LockHunter-only command with a profile-driven command dispatcher.
- [x] Define a per-user profile format for executable, menu title, icon, argument template, and item-type filters.
- [x] Support multiple configured tools and explicit single-item / selected-list argument behavior.
- [x] Add GUI profile management (add/edit/enable/disable/remove).
- [x] Add safe argument expansion and Windows command-line quoting.
- [x] Add initial 7-Zip, 7-Zip ZS, and LockHunter presets without bundling their binaries.
- [x] Add automatic migration from the LockHunter-only prototype.
- [x] Auto-configure LockHunter profiles when the user manually selects a known LockHunter executable or its containing folder, including portable copies.
- [x] Add executable-free group containers and user-created group hierarchies (up to 16 groups), with Explorer-compatible flattened path display.
- [x] Allow assigning and moving profiles between groups or the standalone WinContext menu.
- [x] Support multi-select, select all / clear selection, batch group assignment, batch enable/disable, and batch deletion.
- [ ] Add profile import/export.
- [x] Add classic registry inventory and reversible quarantine/restore for supported shell verbs and context-specific COM handler registrations.
- [ ] Complete the dedicated legacy-menu GUI page and create-new-classic-verb workflow; validate it on Windows 11.
- [x] Manually verify package installation/update and the 7-Zip / 7-Zip ZS extraction flow on Windows 11 26H2.
- [ ] Expand manual validation to all actions, item types, and third-party shell-extension combinations.

### Legacy menu manager coverage

The feature branch adds a dedicated page inside the main manager. It scans known classic registration families under `HKCU\Software\Classes` and `HKLM\Software\Classes` in both 32-bit and 64-bit registry views:

- Common file, directory, directory-background, drive, folder, desktop, network, network-share, network-server, printer, optical-media, and library `shell` verbs.
- Extension-specific `.ext\shell` and `.ext\shellex\ContextMenuHandlers` registrations, plus the resolved file-type ProgID's corresponding registrations.
- `SystemFileAssociations`, `Applications\<name>\shell`, resolved file-type ProgIDs, `Network\Type`, CLSID-based Shell objects, and common context-specific COM handler roots.

The page supports search/filter, source/type/command inspection, reversible quarantine and restore, and a form for adding new classic Shell verbs to the current user's file, folder, folder-background, or drive context. New entries carry a WinContext ownership marker and can be found again in the inventory. The argument editor accepts `{selected}` and `{selected_list}`; it declares the corresponding legacy Shell selection model, maps folder-background `{selected}` to `%V`, and does not execute through cmd.exe or PowerShell.

Quarantine copies the complete context-specific registry subtree to `HKCU\Software\WinContext\RegistryBackups`, then removes only that menu registration key. It does not unregister the shared COM class or delete the target application. HKLM changes require launching the manager elevated; HKCU changes normally do not.

This is a broad inventory of known classic registry registration models, **not a guarantee that every menu visible in Windows can be enumerated**. Windows 11's modern first-layer menu, packaged application extensions, providers with private/nonstandard registration models, and built-in shell UI may not have a corresponding classic verb key. Unsupported or ambiguous records are read-only. Quarantine is reversible removal, not permanent deletion.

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
