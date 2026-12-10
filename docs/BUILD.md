# Build and validation

> WinContext is source-available under WNCAL 1.0, a non-commercial attribution license. CI compiles the COM extension and GUI, runs native regression tests, validates the manifest, signs the MSIX with a per-build self-signed test certificate, and assembles the release ZIP. Explorer integration and registry behavior must still be validated on a real Windows 11 system.

## Toolchain

Use Windows 11 x64 with:

1. Visual Studio 2022 Build Tools (or newer) and the **Desktop development with C++** workload.
2. Windows 10/11 SDK with MakeAppx.exe and SignTool.exe.
3. PowerShell 5.1 or later.

## Build locally

Run PowerShell from the repository root:

    powershell -ExecutionPolicy Bypass -File .\scripts\Build-And-Install.ps1

The script compiles:

- `ContextMenu.dll` — profile-driven `IExplorerCommand` provider and submenu.
- `WinContextHost.exe` — sparse MSIX package host.
- `WinContextManager.exe` — native GUI for modern profiles, Quick Add, legacy context-menu inventory and creation, install and uninstall.
- `WinContextTests.exe` — native regression tests for command-line quoting, registry backup/remove/restore, classic verb creation, selection tokens, and background-menu registration.

The test executable runs before package installation. The script then assembles and signs `WinContext.msix`, and registers it for the current user. The manager and test executable are in the `Build` output folder.

Do not distribute the generated private PFX file. The local build script creates a self-signed test certificate for development.

## Install a release package

1. Download the current `WinContext-Windows-x64.zip` asset from [GitHub Releases](https://github.com/Otakukisaragishintaro/WinContext/releases).
2. Extract the entire ZIP to a permanent folder.
3. Double-click `WinContextManager.exe`.
4. Use **一键配置常用软件** to detect known 7-Zip, 7-Zip ZS, and LockHunter install locations, or add an executable manually.
5. Click **保存修改** for a new or edited profile.
6. Click **安装 / 更新扩展** and approve the Windows UAC prompt.
7. Restart File Explorer if the menu does not refresh.

Keep the manager, MSIX, certificate and PowerShell scripts together. The manager invokes the scripts directly and requests UAC when needed.

## Profile storage and arguments

Profiles are stored per user at:

    %LOCALAPPDATA%\WinContext\profiles.ini

The manager currently supports up to 64 profiles. Group containers can be nested to a maximum of eight logical levels. Parent selection excludes the group itself and its descendants, and persistence rejects invalid or cyclic parent relationships. Explorer flyouts remain one level: nested leaf actions are flattened with a `Parent / Child / Action` path prefix. Argument tokens:

- `{selected}` — one selected item's absolute path.
- `{selected_list}` — all selected paths, individually Windows-quoted.
- `{directory}` — parent directory of the first selected item.
- `{filename}` — filename of the first selected item.
- `{extension}` — extension of the first selected item.

Multiple selection is explicit. Without list mode, WinContext launches the target once per selected item. With list mode enabled, the argument template must contain `{selected_list}`. Mixed selections containing unsupported item types are rejected rather than silently dropping selected items.

The first profile load migrates the old LockHunter executable path from `%LOCALAPPDATA%\LockHunterWin11Menu\config.ini` into a normal WinContext profile if no new profile file exists.

## Legacy menu manager

The development branch adds an **旧版右键菜单** page alongside **新版菜单配置** in the same manager window. The inventory scans known classic registration families under HKCU/HKLM `Software\Classes` in both 32-bit and 64-bit registry views:

- Common file, folder, folder-background, drive, desktop, network, network-share, network-server, printer, audio-CD, DVD, and library Shell objects.
- Extension-specific `.ext\shell` and `.ext\shellex\ContextMenuHandlers` registrations, plus resolved file-type ProgID registrations.
- `SystemFileAssociations`, `Applications\<name>\shell`, `Network\Type\<type>`, CLSID-based Shell objects, and common context-specific COM handler roots.

The page shows the hive/view, source path, context, registration type, display name, command or COM identifier, icon, ownership marker, and whether safe quarantine is supported. Search and filters help narrow results.

For supported entries, **隔离所选项（可恢复）** first copies the complete context-specific registry subtree into a per-user backup key under `HKCU\Software\WinContext\RegistryBackups`, then removes only that menu registration key. It does not unregister the shared COM class or delete the target application. The journal is stored under `%LOCALAPPDATA%\WinContext\menu-journal.ini`. **恢复所选项** recreates the original key from the backup and refuses to overwrite a newer registration with the same name. Explorer is notified after successful registry changes.

The page can create classic Shell verbs under the current user's HKCU for files, folders, folder background, and drives. The command template supports `{selected}` (one selected item) and `{selected_list}` (the current selection list). It registers `MultiSelectModel=Document` for per-item launches and `Player` for list mode. Folder-background commands map `{selected}` to the current folder macro `%V` and reject list mode because the background menu has no selected-file list. The selected executable is invoked directly; WinContext does not route arguments through cmd.exe or PowerShell.

HKCU changes normally work without elevation. HKLM changes require reopening WinContext as administrator. If backup creation fails, the menu entry is not removed. If a registry operation fails, the snapshot is retained.

This is a broad inventory of known classic registry registration models, **not a guarantee that every menu visible in Windows can be enumerated**. Windows 11's modern first-layer menu, packaged application extensions, private/nonstandard COM providers, and built-in shell UI may not have classic verb keys. Unsupported or ambiguous entries remain read-only. Removal is reversible quarantine, not permanent deletion.

## Windows Shell references

- [Microsoft: Registering Shell Extension Handlers](https://learn.microsoft.com/en-us/windows/win32/shell/reg-shell-exts)
- [Microsoft: Verbs and File Associations](https://learn.microsoft.com/en-us/windows/win32/shell/fa-verbs)
- [Microsoft: How to Employ the Verb Selection Model](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-employ-the-verb-selection-model)

## Uninstall

Open `WinContextManager.exe` and click **卸载扩展**. The manager requests UAC and runs `Uninstall-Release.ps1`.

Uninstall removes the MSIX extension and its matching test certificate. It preserves:

- `%LOCALAPPDATA%\WinContext\profiles.ini`
- `%LOCALAPPDATA%\WinContext\menu-journal.ini`
- Registry backup snapshots under `HKCU\Software\WinContext\RegistryBackups`
- The legacy LockHunter configuration directory, if it still exists.

Third-party application files are never deleted.

## Required manual validation

Do not mark the project stable until these are tested on real Windows 11 systems, including Windows 11 26H2:

| Test | Expected result |
|---|---|
| Install clean package | Package and Explorer extension register successfully |
| Upgrade from v0.1.x | Existing LockHunter configuration migrates without losing the executable path |
| Add a custom EXE | Menu item appears and launches the chosen program |
| Quick Add 7-Zip / 7-Zip ZS | Correct installed executable is detected; profiles remain independent |
| Unicode and spaced paths | Arguments arrive intact |
| Multiple selected files | Explicit list mode or one launch per item; no silent dropping |
| Mixed unsupported selection | Command is hidden or invocation is rejected |
| Disable a profile | Only that WinContext submenu item disappears |
| Open the legacy menu page | Known classic menu registrations from both registry views are listed with their source and type |
| Add a classic verb | A current-user entry appears under each selected file/folder/background/drive context |
| Folder-background verb | Command receives the current folder path using `%V` |
| Multi-select legacy verb | `Document` opens per selected item; `Player` receives the complete selection list |
| Quarantine HKCU static verb | Backup is created and the active menu registration disappears |
| Quarantine HKCU COM handler | Only the context-specific handler registration is removed; CLSID remains registered |
| Restore quarantined entry | Original registration is restored without overwriting later changes |
| HKLM operation without elevation | Operation fails safely and tells user to elevate |
| Missing executable | Profile remains manageable; invocation fails clearly without crashing Explorer |
| Uninstall | Extension is removed while profiles and registry backups remain |

CI success proves compilation, package assembly and automated regression tests only. It does not prove Explorer runtime behavior on every Windows build or third-party shell extension.


## Project metadata and About dialog

The native manager's **关于** window displays the product name, application version, WNCAL 1.0 license, and canonical repository URL. The **打开 GitHub 仓库** button opens:

    https://github.com/Otakukisaragishintaro/WinContext

Keep the displayed version in `src/Manager.cpp` synchronized with `Package/AppxManifest.xml` and the release tag whenever a release is prepared.

## Release contents

The Windows x64 ZIP includes the manager, sparse MSIX, public test certificate, install/uninstall scripts, WNCAL 1.0 license, English README, Chinese README, and changelog. Never include a private PFX or third-party application binaries.


## Source license and attribution

The source and project materials use the WinContext Non-Commercial Attribution License (WNCAL) 1.0. Any permitted non-commercial reuse or redistribution must credit Otakukisaragishintaro and link to https://github.com/Otakukisaragishintaro/WinContext. Resale, paid redistribution, and commercial use require prior written permission. This is source-available software, not an OSI-approved open-source license. Include the complete LICENSE with any permitted redistribution.
