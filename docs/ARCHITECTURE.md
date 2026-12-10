## Classic-menu suffix filters

The legacy inventory reads each Shell verb's AppliesTo value. The manager displays the detected file suffix list or the raw AQS condition, and allows editing only for recognized file-association Shell command verbs (not COM handlers, system-protected verbs, or quarantined records). Simple `.zip;.7z` input is converted to a `System.FileExtension` AQS condition; an empty value removes `AppliesTo`. WinContext-created legacy verbs use the same field. When a new verb has more than one target context, the filter is applied only to its file context; folder, background, and drive registrations remain unrestricted. This edits the Shell visibility condition, not the target executable's own file-format support.

## Reliability hardening (in progress)

Legacy-menu quarantine now persists a pending journal record before changing the live registry key. The next inventory pass promotes a pending operation only when the original key is absent and its backup is present. If the original key still exists, WinContext keeps the journal and snapshot for manual inspection rather than assuming the delete was complete; this is intentionally conservative because a recursive registry deletion can be interrupted partway through.

The release uninstaller removes only the certificate whose thumbprint matches the certificate bundled beside that release. If the certificate file is unavailable, it leaves trust stores unchanged.

# WinContext architecture and implementation plan

## Product scope

WinContext adds configurable commands for classic desktop applications to the modern Windows 11 File Explorer context menu. A single shared shell extension should dispatch to multiple user-defined tool profiles.

Examples include 7-Zip, 7-Zip ZS, LockHunter Portable, and arbitrary user-selected executables. These are profiles, not dependencies: WinContext must not bundle or modify their binaries.

## Profile model

The current implementation stores profiles in a per-user UTF-16 INI file:

    %LOCALAPPDATA%\WinContext\profiles.ini

The file contains a [Profiles] Count value and numbered [ProfileN] sections. Each profile stores:

- Id: stable profile identifier.
- ParentId: optional parent group profile ID. Empty means a top-level group or standalone command. Groups may contain groups up to eight logical levels.
- Action: optional built-in action identifier; `group` creates an executable-free container and `7z-*` values dispatch reviewed archive operations.
- Name: context-menu title shown to the user.
- Enabled: whether the profile is active.
- Executable: absolute path to the target executable for leaf profiles; empty for a group container.
- Icon: optional icon source path.
- Arguments: explicit argument template.
- ItemTypes: bitmask for file, directory, and drive support.
- PassSelectionAsList: explicit multi-selection mode; requires {selected_list}.

This is the current on-disk implementation. The earlier JSON schema was a design sketch and is not the format read by the current code.
 
## Argument-template safety

The current implementation supports this documented token set:

- {selected}: one selected item's absolute path.
- {selected_list}: all selected paths, each independently Windows-quoted.
- {directory}: parent directory for a single file selection.
- {filename}: selected item's filename.
- {extension}: selected item's extension.

Do not run the argument string through cmd.exe or PowerShell. Build a correctly quoted Windows command line and invoke the selected executable directly with ShellExecuteEx/CreateProcess. Never interpret profile content as a script.

Profiles must declare how multiple selected items are handled. Do not silently discard selections or guess a target application's command-line syntax. Presets should be version-aware and editable.

## Explorer integration

- Keep a single packaged IExplorerCommand COM provider.
- Use one-level IExplorerCommand flyouts only. Windows Explorer does not support a subcommand that itself has subcommands. 7-Zip, 7-Zip ZS, and each top-level user-created group are independent registered command roots. Logical nested groups are recursively traversed in the manager/configuration model, then their enabled leaf actions are flattened into the top-level flyout with a readable path prefix (for example, "Parent / Child / Action"). Sixteen fixed COM command slots support up to 16 top-level user-created groups. The general WinContext root exposes only standalone custom leaf profiles. LockHunter uses its own direct command root and is excluded from both WinContext and group enumeration.
- Keep GetTitle, GetState, and menu enumeration fast. Read and validate profile data outside latency-sensitive callbacks where possible; cache immutable snapshots and refresh them safely.
- Register only the shell item types needed by enabled profiles, within the constraints of the manifest schema.
- Ensure a missing executable disables or clearly reports only its own profile, not the whole Explorer extension.

## Cascading 7-Zip presets

The 7-Zip and 7-Zip ZS Quick Add presets create executable-free profile groups whose actions are exposed by separate registered one-level Explorer command flyouts. The group record stores only its ID, title, and `group` action; each child stores the actual executable path for the operation. This avoids the unsupported nested-subcommand shape (WinContext > 7-Zip > action). The child commands include the standard Add to Archive dialog, quick 7z/ZIP creation, the Extract Files dialog, extraction to the archive's parent folder, extraction to a folder named after the archive, archive testing, and opening the archive in the matching installation's file manager. They invoke the matching installation's 7zG.exe for archive operations and 7zFM.exe for opening. Extraction/open children are visible only for recognized archive extensions. These command-line presets are a practical built-in subset, not a byte-for-byte reproduction of every option in the upstream 7-Zip shell extension; the 1.1.1.0 package has been installed and the extraction flow manually verified on Windows 11 26H2; remaining actions and less common 7-Zip ZS switch combinations should continue to be tested.

## GUI manager

The native Win32 manager currently provides:

1. Profile list with enabled/disabled state.
2. Add/edit/remove profile.
3. Executable picker and optional icon picker.
4. Menu title field.
5. Argument-template editor with token help and a preview of the final command line.
6. Item-type checkboxes for files, folders, and drives.
7. Explicit multi-selection mode.
8. Group creation, rename, nesting, and an ownership selector to move leaf profiles or group containers between valid parent groups or back to the top level. The selector excludes the current group and its descendants to prevent cycles. Groups themselves have no executable path.
9. Import/export and reset-to-preset actions.
10. Install/update/uninstall controls for the shared extension.

## Group hierarchy invariants

- A non-empty ParentId must resolve to an existing profile whose action is `group`.
- A group cannot be its own parent and cannot be assigned beneath any of its descendants.
- The maximum logical group depth is eight. SaveProfiles validates the complete graph before persisting it; invalid or cyclic hierarchies are rejected.
- Explorer does not receive recursive COM subcommands. The COM provider walks the logical tree and emits only leaf actions in the top-level group's one supported flyout, preserving hierarchy in the display name.

## Signing and package identity

The self-signed certificate signs the WinContext MSIX package only. It does not sign target applications and is not a universal certificate for arbitrary EXEs. A project-controlled certificate can be reused for subsequent releases while its private key remains securely controlled. The distributed test certificate may be trusted by the installer to validate this package; it should not be used as a blanket trust mechanism for unrelated software.

Keep the current package identity during the first migration stage so existing v0.1.x installations are not silently orphaned. Plan explicit migration and cleanup before changing the MSIX identity, publisher, or certificate subject.

## Migration from the LockHunter prototype

- Detect the old Local.LockHunter.Win11ContextMenu package and its old configuration directory.
- Preserve the saved LockHunter executable path as a profile.
- Keep an explicit uninstall path for the old package and its certificate.
- Do not remove the old certificate until the old package is removed and no other installed package depends on it.
- Do not claim migration is complete until tested on a machine with v0.1.4 installed.

## Validation matrix

- Install, update, and uninstall without leaving stale package registrations.
- 7-Zip and 7-Zip ZS profiles can coexist.
- File, folder, drive, removable drive, and multi-selection behavior is correct.
- Paths with spaces, quotes, Unicode characters, and trailing backslashes are passed intact.
- Missing or moved executables do not crash Explorer.
- Disabled profiles do not appear.
- Invalid profile data is rejected safely.
- User-configured programs are not automatically elevated.
- Menu enumeration does not perform slow I/O or launch target applications.


## Context-menu inventory and management

WinContext includes a second product area, separate from the profile-driven command provider: inspect and manage known classic context-menu registrations already present on the machine. The dedicated page is part of the main manager UI and does not run inside Explorer.

### Inventory model

The inventory enumerates known classic registry registration families in HKCU/HKLM and 32/64-bit views. Each discovered entry retains its exact source and enough metadata to explain what it is:

- Display name and resolved indirect resource string when available.
- Target context: file, extension-specific file type, directory, directory background, drive, desktop, or another known shell surface.
- Registration kind: static shell verb, cascading verb, classic COM handler, packaged/modern shell extension, or unsupported/unknown.
- Registry hive and exact key/value path, CLSID or package identity where applicable.
- Resolved command, DLL/EXE path, icon source, publisher/product hints, and whether the referenced target exists.
- Current visibility/disabled state and the mechanism used to determine it.
- Confidence and capability flags: inspectable, safely disableable, restorable, editable, or read-only.

Do not collapse entries merely because they share a display name. Preserve distinct registrations and show grouping by likely owning application as a convenience, not as identity.

### Management safety levels

1. Reversible disable/enable is preferred. Use a documented, source-specific visibility mechanism and preserve the original registration exactly.
2. Remove WinContext-owned entries only when an ownership marker and backup prove that WinContext created them.
3. For supported classic shell verbs and context-specific COM handler registrations, copy the complete context registration subtree to a per-user backup key, then remove only that context-specific registration key. Restore by recreating the original key from the snapshot, and refuse to overwrite a newer registration. Never unregister the shared COM class, delete a shared DLL registration, package registration, or parent key. Unsupported registration types remain read-only.
4. A missing executable or DLL is a diagnostic hint, not proof that a registration is safe to delete. Offer backup and require explicit confirmation; prefer disabling only where a tested reversible mechanism exists.

A COM handler may be shared by multiple shell surfaces or applications. Do not unregister that COM server or delete its CLSID registration as a shortcut for hiding one menu item.

### Backup, journal, and restore

- Before each write, export the smallest affected registry subtree and save a structured snapshot under %LOCALAPPDATA%\\WinContext\\Backups\\.
- Record timestamp, operation, exact source path, original values, resulting values, and WinContext version in a change journal.
- Provide per-operation restore and full snapshot comparison.
- Restore must validate that the current registration still matches the state WinContext changed; do not blindly overwrite later changes made by Windows or another application.
- Support dry-run previews for bulk operations.
- Do not restart Explorer automatically for every change. Explain when refresh/restart is required and provide a deliberate user action.

### UI information architecture

The main manager currently has two separate page sets:

1. **新版菜单配置** — Quick Add and modern profile management, including executable, argument, scope, grouping, batch actions, install, and uninstall.
2. **旧版右键菜单** — classic registry inventory, filters by context/source/type/status, source/command details, reversible quarantine/restore where supported, and a form to create current-user classic Shell verbs.

### Detection and preset rules

- Detection is read-only and checks known install locations, uninstall metadata, and registered application paths. Do not assume one fixed installation directory.
- A preset is a reviewed profile template, not a downloaded executable or script.
- Before one-click apply, show the detected executable, menu title, argument behavior, applicable item types, and exact changes. Never silently install or bundle third-party software.
- 7-Zip and 7-Zip ZS are independent profiles and may coexist. Do not infer one application's switches from the other's version.
- If multiple installations are detected, ask the user to choose rather than selecting an arbitrary executable.
- Re-scan and validate the selected executable before applying and before launching.

### Phased implementation

1. Keep the current LockHunter prototype working; add regression coverage before changing its dispatch path.
2. Implement versioned profiles, safe argument expansion, and a single shared IExplorerCommand provider.
3. Add Quick Add detection and reviewed 7-Zip, 7-Zip ZS, and LockHunter presets.
4. Implement classic registry inventory with provenance and capability classification.
5. Add reversible quarantine/restore and user-scoped classic Shell verb creation, with backup and journal before registry writes.
6. Validate on supported Windows 11 builds, including clean install, upgrade from v0.1.x, uninstall, Explorer restart, and recovery from interrupted changes.

The inventory and management engine must never run inside Explorer's COM callback. Keep Explorer callbacks fast and isolated from registry scanning, file-system traversal, backup creation, and UI operations.

## Current implementation status

The current implementation uses a per-user UTF-16 INI profile store at %LOCALAPPDATA%\WinContext\profiles.ini; the earlier JSON schema above was a design sketch, not the current on-disk format.

Implemented in the feature branch:
- A shared IExplorerCommand provider exposes LockHunter directly, exposes standalone custom leaf profiles under WinContext, and exposes each 7-Zip / 7-Zip ZS / user-defined group as its own independent one-level flyout.
- The native manager supports add/edit/save/delete/enable/disable, executable and LockHunter-folder browsing, common Quick Add detection, executable-free group creation, and moving leaf profiles between groups.
- Quick Add checks common Program Files paths and registered uninstall locations for 7-Zip and 7-Zip ZS; LockHunter common paths are also checked. Custom installations remain manually selectable.
- Profile dispatch supports explicit item-type filtering, quoted arguments, per-item multi-selection, and selected-list mode.
- The legacy-menu page scans known HKCU/HKLM `Software\\Classes` registrations in both 32-bit and 64-bit views: common predefined Shell objects (including network, printers, optical media and library contexts), extension-specific verbs/handlers, resolved file-type ProgIDs, SystemFileAssociations, Applications, Network\\Type children, CLSID-based Shell objects, and classic context-menu-handler roots.
- Each menu record includes registry hive/view, parent path, name, context, registry type, command/COM identifiers, icon, ownership marker, and whether safe quarantine is supported.
- Supported registrations are backed up under HKCU\\Software\\WinContext\\RegistryBackups before only the context-specific key is removed. A per-user journal records the source view and supports restore without overwriting a newer key.
- The legacy page can create current-user classic Shell verbs for files, folders, folder background, and drives, using `{selected}` / `{selected_list}`. It writes the appropriate `MultiSelectModel` value, maps background `{selected}` to `%V`, marks background verbs with `ImpliedSelectionModel`, and notifies Explorer after successful changes.
- Native CI regression tests cover Windows argument quoting, executable-free group profile persistence, classic menu creation, selected-path macro expansion, quarantine, and restore.

Not yet implemented or not yet validated:
- Profile import/export, a dedicated icon picker, and a full profile preview editor.
- Complete discovery of packaged app extensions and every modern Windows 11 menu provider; the classic registry inventory is not a universal enumeration API.
- Editing foreign registrations in place, bulk legacy-menu operations, backup cleanup UI, and permanent deletion.
- Windows 11 manual validation of the new legacy page, custom classic verbs, all contexts, and third-party extension compatibility.

The current menu inventory is deliberately limited to known classic registration types it can identify and safely reverse. It must never present an incomplete scan as a complete list of every menu Windows can display.

