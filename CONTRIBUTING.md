# Contributing to WinContext

Thanks for helping make classic desktop tools easier to use from the Windows 11 File Explorer context menu.

## Current project direction

WinContext is transitioning from a LockHunter-specific proof of concept to a profile-driven context-menu manager for third-party desktop applications such as 7-Zip, 7-Zip ZS, and user-selected tools.

The v0.1.x prototype was LockHunter-specific. The current 1.1.x line is the profile-driven WinContext manager; use the current README and changelog as the source of truth for implemented behavior.

## Before opening an issue

Please include:

- Windows edition, version, and build number.
- The target application and version.
- Whether the selected item was a file, folder, fixed drive, removable drive, or multiple items.
- The configured executable path and argument template (remove private path details if needed).
- Relevant package-install, Explorer, or launch error messages.

Do not attach third-party application binaries, private signing certificates, or unrelated personal files.

## Development rules

- Keep Explorer shell callbacks fast and predictable.
- Preserve Unicode paths and correctly quote spaces, quotes, and trailing backslashes.
- Never silently elevate user-configured applications.
- Do not inject destructive command-line switches.
- Make multi-selection behavior explicit; do not silently discard selected items.
- Keep package identity, CLSID, and manifest registration synchronized.
- Keep `kWinContextVersion` in `src/Manager.cpp`, the MSIX manifest version, workflow release tag, generated install instructions, and documentation synchronized.
- Preserve the eight-level logical group limit and reject missing parents, self-parenting, and cycles. Do not create recursive `IExplorerCommand` subcommands; flatten nested leaf actions into the supported top-level flyout.
- Keep the About window's repository URL pointed at the canonical public repository: https://github.com/Otakukisaragishintaro/WinContext.
- Add or update native regression tests when changing profile persistence, argument handling, registry backup/restore, or group hierarchy behavior.
- Treat profile data as data, never as executable script.
- Do not commit generated PFX files, private keys, or third-party binaries.
- Preserve a migration path for users of the LockHunter-specific prototype.

## Pull requests

Describe the user-visible behavior, Windows versions tested, and exact validation performed. A successful C++ compile alone does not prove that the Windows 11 menu appears or that the configured program receives the intended selected paths.


## Documentation and release checklist

Before a release:

1. Update `CHANGELOG.md` with user-visible changes.
2. Update both `README.md` and `docs/README.zh-CN.md`, keeping feature descriptions and limitations consistent.
3. Review `docs/ARCHITECTURE.md` and `docs/BUILD.md` for implementation or packaging changes.
4. Run the Windows x64 CI workflow and native regression tests.
5. Manually test the changed Explorer behavior on Windows 11.
6. Confirm the About window shows the correct version and opens the canonical GitHub repository.
7. Confirm the ZIP contains no private signing key or third-party binaries.


## Source reuse and license

WinContext is distributed under the **WinContext Non-Commercial Attribution License (WNCAL) 1.0**, not an OSI-approved open-source license.

Permitted non-commercial reuse must retain the license and clearly credit **Otakukisaragishintaro** with a link to https://github.com/Otakukisaragishintaro/WinContext. Forks and modified distributions must identify their changes and must not imply endorsement by the original author.

**Resale, paid redistribution, charging for access or delivery, bundling into paid products, and other commercial use are prohibited without prior written permission.** See the complete [LICENSE](LICENSE). Third-party components remain under their own licenses.
