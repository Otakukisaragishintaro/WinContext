# WinContext architecture and implementation plan

## Product scope

WinContext adds configurable commands for classic desktop applications to the modern Windows 11 File Explorer context menu. A single shared shell extension should dispatch to multiple user-defined tool profiles.

Examples include 7-Zip, 7-Zip ZS, LockHunter Portable, and arbitrary user-selected executables. These are profiles, not dependencies: WinContext must not bundle or modify their binaries.

## Profile model

Use a versioned UTF-8 JSON document stored per user under:

    %LOCALAPPDATA%\WinContext\profiles.json

Conceptual schema:

    {
      "schemaVersion": 1,
      "profiles": [
        {
          "id": "7zip-default",
          "name": "Open with 7-Zip",
          "enabled": true,
          "executable": "C:\\Program Files\\7-Zip\\7zFM.exe",
          "icon": "",
          "arguments": "{selected}",
          "itemTypes": ["file", "directory"],
          "selectionMode": "each"
        }
      ]
    }

This is a design example, not a claim that the current v0.1.x executable already reads this schema.

### Required fields

- id: stable profile identifier.
- name: context-menu title shown to the user.
- enabled: whether the profile is active.
- executable: absolute path to the target executable.
- icon: optional icon source path and optional resource index.
- arguments: explicit argument template.
- itemTypes: supported shell item types such as file, directory, and drive.
- selectionMode: whether selected items are passed individually or as one multi-item argument sequence.

## Argument-template safety

The first implementation should support a small documented token set:

- {selected}: one selected item's absolute path.
- {selected_list}: all selected paths, each independently Windows-quoted.
- {directory}: parent directory for a single file selection.
- {filename}: selected item's filename.
- {extension}: selected item's extension.

Do not run the argument string through cmd.exe or PowerShell. Build a correctly quoted Windows command line and invoke the selected executable directly with ShellExecuteEx/CreateProcess. Never interpret profile content as a script.

Profiles must declare how multiple selected items are handled. Do not silently discard selections or guess a target application's command-line syntax. Presets should be version-aware and editable.

## Explorer integration

- Keep a single packaged IExplorerCommand COM provider.
- Use IExplorerCommand::EnumSubCommands to expose configured profiles under a WinContext submenu, or use another documented Windows 11 registration design if tests show a better native presentation.
- Keep GetTitle, GetState, and menu enumeration fast. Read and validate profile data outside latency-sensitive callbacks where possible; cache immutable snapshots and refresh them safely.
- Register only the shell item types needed by enabled profiles, within the constraints of the manifest schema.
- Ensure a missing executable disables or clearly reports only its own profile, not the whole Explorer extension.

## GUI manager

The target GUI should provide:

1. Profile list with enabled/disabled state.
2. Add/edit/remove profile.
3. Executable picker and optional icon picker.
4. Menu title field.
5. Argument-template editor with token help and a preview of the final command line.
6. Item-type checkboxes for files, folders, and drives.
7. Explicit multi-selection mode.
8. Import/export and reset-to-preset actions.
9. Install/update/uninstall controls for the shared extension.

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

WinContext also needs a second product area: inspect and manage context-menu registrations already present on the machine. This is separate from the profile-driven command provider.

### Inventory model

Build a read-only inventory first. Each discovered entry should retain its exact source and enough metadata to explain what it is:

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
3. External registration removal is not a default action. If a registration type has no reliable reversible disable mechanism, show it as read-only and explain why. Never delete an unknown COM class, shared DLL registration, package registration, or parent key merely because it appears in a scan.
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

The GUI should have four primary pages:

1. Quick Add — detected applications and curated presets, initially 7-Zip, 7-Zip ZS, and LockHunter. Offer one-click setup after validating the executable and show the exact menu actions being added.
2. My Menu Items — user-defined profiles with add/edit, executable and icon pickers, argument templates, supported item types, multi-selection behavior, and enable/disable.
3. System Menu Manager — searchable inventory, filters by context/source/application/status, details showing registration origin and resolved target, safe enable/disable where supported, and a read-only explanation for unsupported entries.
4. Backup & Restore — snapshots, diffs, per-operation rollback, and import/export.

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
4. Add a read-only registry/package inventory with provenance and capability classification.
5. Implement reversible actions only for registration types with verified Windows behavior; add backup, journal, and restore before enabling writes.
6. Validate on supported Windows 11 builds, including clean install, upgrade from v0.1.x, uninstall, Explorer restart, and recovery from interrupted changes.

The inventory and management engine must never run inside Explorer's COM callback. Keep Explorer callbacks fast and isolated from registry scanning, file-system traversal, backup creation, and UI operations.
