# Changelog

## v0.1.0 — Windows x64 test build

- Added a native `IExplorerCommand` COM extension for the modern Windows 11 File Explorer menu.
- Registered file, directory, and Drive shell item types.
- Added a sparse MSIX package, per-user test certificate handling, and install/uninstall scripts.
- Added Windows x64 CI packaging and a SHA-256 checksum.
- The release is experimental and requires testing on the target Windows 11 system.

## Notes

- LockHunter binaries are not included.
- The test build expects `D:\\LockHunter v3.4.3.146 LITE\\LockHunter64.exe`.
- Windows 11 26H2 runtime behavior has not been independently verified.
- This is not a stable or production-signed release.
