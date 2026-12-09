# Contributing to WinContext

Thanks for helping make classic desktop tools easier to use from the Windows 11 File Explorer context menu.

## Current project direction

WinContext is transitioning from a LockHunter-specific proof of concept to a profile-driven context-menu manager for third-party desktop applications such as 7-Zip, 7-Zip ZS, and user-selected tools.

The published v0.1.x prototype is still LockHunter-specific. Do not describe it as a working general-purpose multi-tool manager until the profile-driven dispatcher and GUI have been implemented and tested.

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
- Treat profile data as data, never as executable script.
- Do not commit generated PFX files, private keys, or third-party binaries.
- Preserve a migration path for users of the LockHunter-specific prototype.

## Pull requests

Describe the user-visible behavior, Windows versions tested, and exact validation performed. A successful C++ compile alone does not prove that the Windows 11 menu appears or that the configured program receives the intended selected paths.
