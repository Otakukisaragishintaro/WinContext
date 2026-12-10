## 1.3.0.0 — Windows x64

- Add file suffix restriction visibility and editing to the legacy-menu manager through Shell `AppliesTo` / AQS conditions.
- Display supported simple suffix lists such as `.zip;.7z`, and expose advanced raw AQS conditions for inspection and editing.
- Allow suffix restrictions to be configured when creating WinContext-owned classic menu entries. When several target contexts are selected, the condition is written only to the file context.
- Keep COM handlers, cascades, protected verbs, quarantined entries, and other ambiguous registrations read-only for suffix editing.
- Make legacy-menu quarantine journal-first, with recovery of interrupted operations when the original key is absent and the registry backup is present. Retain unresolved snapshots rather than making destructive assumptions.
- Restrict uninstallation certificate cleanup to the exact thumbprint of the certificate bundled beside the release; stop removing certificates based only on a shared subject name.
- Add native regression coverage for suffix-filter creation, editing, invalid input rejection, clearing, and preservation across quarantine/restore.
- Update English and Chinese documentation and the release package instructions.

# Changelog

## 1.2.0.0 — Windows x64

- Add a separate **旧版右键菜单** page to the main manager window, distinct from modern WinContext profile configuration.
- Expand known classic registry inventory to HKCU/HKLM, 32-bit/64-bit views, common shell roots, extension-specific registrations, resolved file-type ProgIDs, SystemFileAssociations, Applications, and context-specific COM handler roots.
- Add search, type/status filters, registration source/command/icon details, and read-only treatment for ambiguous entries.
- Preserve reversible quarantine/restore by backing up the complete context-specific registration subtree; never unregister shared COM classes or delete target applications.
- Add current-user classic Shell verb creation for files, folders, folder background, and drives, with selected-path argument tokens and an ownership marker.
- Add native regression coverage for classic verb creation, selection token expansion, quarantine, and restore.
- The inventory covers known classic registry-backed menu registrations, not every modern packaged extension or private provider. Ambiguous registrations remain read-only; additional Windows 11 environment testing is recommended.


## 1.1.9.0 — Windows x64

- Adopt the WinContext Non-Commercial Attribution License (WNCAL) 1.0 instead of the previous permissive MIT terms: mandatory author/repository attribution for permitted reuse and prohibition of resale, paid redistribution, and commercial use without written permission. This release package includes the complete license text.

- Add a native **关于 WinContext** window to the manager, showing the product version, WNCAL 1.0 license, and canonical GitHub repository URL.
- Add an **打开 GitHub 仓库** button in the About window.
- Document the current nested-group model, eight-level validation limit, Explorer-compatible flattened menu display, and cycle prevention.
- Add source-level comments describing the responsibilities and safety invariants of the manager, profile store, Explorer COM provider, registry inventory, and package host.
- Refresh English and Chinese project documentation, architecture notes, build instructions, contribution guidance, and release notes.
- Include English README, Chinese README, changelog, and WNCAL 1.0 license in the Windows x64 release ZIP.
- Preserve the manually tested nested-group behavior from 1.1.8.0.
- Windows x64 CI and native regression tests must pass before publication.


## 1.1.8.0 — Windows x64

- Allow group containers to select a parent group and support nested group hierarchies.
- Display the current parent group when editing a group container.
- Exclude a group itself and all of its descendants from its parent-group choices.
- Display descendant leaf actions in the top-level group's single Explorer flyout, prefixing each item with its full nested group path; avoid unsupported nested IExplorerCommand submenus.
- Limit logical group hierarchy depth to eight while preserving the full parent path in manager selectors and menu labels.
- Reject missing parent groups, self-parenting, cyclic hierarchies, and unsupported nesting depth when saving profiles.
- Extend batch group assignment to group containers while skipping moves that would create cycles.
- Add native regression tests for nested group persistence and cycle rejection.
- Pass Windows x64 CI compilation, native regression tests, manifest validation, MSIX signing, and package assembly.


## 1.1.8.0 — Windows x64

- Add nested group containers with parent selection, descendant exclusion, and cycle rejection.
- Flatten nested leaf actions into the top-level Explorer flyout with their full group path.
- Extend batch group assignment to group containers and validate saved hierarchy depth.

## 1.1.7.0 — Windows x64

- Keep LockHunter as a direct first-level Explorer command.
- Add up to 16 user-created group containers without requiring executable paths on the containers.
- Preserve independent 7-Zip and 7-Zip ZS group actions.

## 1.1.6.0 — Windows x64

- Add Ctrl / Shift multi-selection, select all, and clear selection in the profile manager.
- Add batch group assignment, enable/disable, and deletion.
- Preserve children when deleting a group by moving surviving children to the standalone menu.

## 1.1.5.0 — Windows x64

- Fix profile reload so child action executable paths remain full paths instead of being reduced to basenames.
- Add regression coverage for the 7-Zip file-manager executable path.

## 1.1.2.0 — Windows x64

- Add LockHunter portable-folder selection and automatic executable discovery.
- Populate the detected LockHunter profile name, selected-path argument, and file/folder/drive scope.

## 1.1.1.0 — Windows x64

- Replace the unsupported nested Explorer submenu design with independent one-level 7-Zip and 7-Zip ZS command flyouts.
- Add Add to Archive, quick 7z/ZIP creation, Extract Files, extract-here, extract-to-archive-named-folder, archive testing, and open-in-file-manager actions.
- Detect archive extensions so extraction and open actions are shown only for archive selections.
- Resolve each preset action to the matching 7-Zip or 7-Zip ZS installation executables.
- Preserve user-created profiles while migrating the exact legacy Quick Add launcher profiles.
- Increment the MSIX package version to 1.1.1.0 so Windows can update an installed 1.1.0.0 package.
- Pass Windows x64 CI compilation, native regression tests, manifest validation, MSIX signing, and package assembly.
- Manually verify installation/update and the 7-Zip / 7-Zip ZS extraction flow on Windows 11 26H2. Other actions and third-party shell configurations may need additional testing.

## Historical implementation notes — cascading 7-Zip actions

- Replace the 7-Zip and 7-Zip ZS single-launch Quick Add entries with nested action menus.
- Add the standard Add to Archive dialog, quick 7z/ZIP creation, Extract Files dialog, extract-here, extract-to-folder, archive testing, and opening an archive in the file manager.
- Detect archive extensions so extraction/open actions are shown only for archive selections.
- Migrate the exact legacy Quick Add launcher profiles without deleting user-created profiles.
- Add regression coverage for common archive extension recognition. Windows Explorer runtime verification is still pending.

## Historical implementation notes — WinContext generalization

- Rename the product concept from a LockHunter-only Explorer menu helper to WinContext, a general Windows 11 context-menu extension manager.
- Define the target use case: add configurable menu entries for classic desktop programs that lack a modern Windows 11 first-layer context-menu integration, including 7-Zip, 7-Zip ZS, and LockHunter.
- Document the planned profile-driven architecture, argument templates, item-type filters, multi-tool support, and configuration migration.
- The v0.1.x package and COM invocation remain LockHunter-specific until the generic dispatcher and profile-management GUI are implemented.

## v0.1.4 (GUI installer test build)

- Add a lightweight native Windows GUI manager with installed-state detection; it is a standalone native x64 Win32 executable and needs no .NET runtime.
- Add a file picker for selecting the user's LockHunter64.exe.
- Add one-click install/update and uninstall actions.
- Request administrator approval through Windows UAC without requiring the user to open PowerShell.
- Bundle the manager and its support scripts in the release ZIP; document that all package files must stay together.
- Confirm uninstall removes the menu package, test certificate and saved path, but never removes LockHunter itself.
- Add the manager build to Windows CI and publish the GUI test release after a successful build.

## v0.1.3 (test build)

- Compile the native Explorer command with MSVC's /utf-8 option so Chinese menu text in UTF-8 source files is converted correctly to UTF-16.
- Make the uninstaller request administrator permission through UAC instead of immediately failing when launched from a normal PowerShell window.
- Wait for the elevated uninstall process and report if UAC elevation cannot be started or is declined.
- Update the Windows CI release workflow to publish v0.1.3.

## v0.1.2 (test build)

- Fix MSIX certificate trust by installing the package's self-signed signer into the machine-level Trusted Root and Trusted People stores.
- Installer requests administrator permission automatically for certificate installation.
- Verify the MSIX signature in CI after signing.
- Keep LockHunter64.exe path configurable per user.

## v0.1.1 (test build)

- Fix MSIX test-certificate trust by importing the package's self-signed signer into the current user's Trusted Root Certification Authorities store.
- Remove the developer-specific executable path; the installer now prompts for LockHunter64.exe and stores it per-user.
- Allow users to update the saved path by rerunning the installer.
- Update uninstall to remove the test certificate and saved configuration.
- Rebuild and package validation passed in GitHub Actions on Windows CI.

## v0.1.0 — Windows x64 test build

- Added a native IExplorerCommand COM extension for the modern Windows 11 File Explorer menu.
- Registered file, directory, and Drive shell item types.
- Normalized drive-root paths to the D: form expected by LockHunter.
- Added a self-contained MSIX package with per-user install and uninstall scripts.
- Added package logos, Windows x64 CI compilation, signed packaging, and an SHA-256 checksum.
- The release is experimental and requires testing on the target Windows 11 system.
- Corrected the sparse-package application declaration to satisfy MakeAppx manifest validation.

## Notes

- Third-party application binaries are not included.
- The v0.1.x entries above describe the historical LockHunter-only prototype; the current product is the profile-driven WinContext 1.1.x line.
- Windows 11 behavior varies with Explorer build and third-party shell extensions; see the current README for the latest manual validation status.
- Release MSIX packages use a self-signed project test certificate and are not production-signed by a commercial publisher.
