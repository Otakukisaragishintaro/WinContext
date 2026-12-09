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
