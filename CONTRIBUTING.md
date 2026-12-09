# Contributing

Thanks for your interest in LockHunter Win11 Menu.

## Before opening an issue

Please include:

- Windows edition, version, and build number.
- LockHunter version and whether it is the 32-bit or 64-bit portable build.
- Whether the selected item was a file, folder, fixed drive, or removable drive.
- Relevant package-install or Explorer error messages.
- Whether the problem is reproducible after restarting File Explorer.

Do not attach LockHunter binaries, private signing certificates, or unrelated personal files.

## Development rules

- Keep the Shell extension fast. Do not perform slow work in menu-construction callbacks.
- Do not automatically add destructive LockHunter switches such as /unlock, /delete, /delperm, or /kill.
- Preserve full Unicode paths and correctly quote paths containing spaces.
- Keep package identity, CLSID, and manifest registration synchronized.
- Add tests or validation steps when changing activation, packaging, or item-type registration.
- Do not commit generated PFX files, private keys, or compiled LockHunter binaries.

## Pull requests

Describe the user-visible behavior, Windows versions tested, and the exact validation performed. A successful C++ compile alone does not prove that the Windows 11 menu appears or that the selected path reaches LockHunter correctly.
