// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>
#include <iostream>
#include "Config.h"
#include "MenuManager.h"

// Native regression coverage for profile persistence, nested-group safety,
// argument quoting, archive path handling, and reversible registry operations.

namespace {
bool Check(bool condition, const wchar_t* message) {
    if (!condition) std::wcerr << L"FAIL: " << message << L"\n";
    return condition;
}

bool SetDefaultString(HKEY key, const wchar_t* value) {
    return RegSetValueExW(key, nullptr, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value),
        static_cast<DWORD>((wcslen(value) + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}
}

int wmain() {
    bool ok = true;
    const std::wstring sevenZipAnchor = L"C:\\Program Files\\7-Zip-ZS\\7zG.exe";
    ok &= Check(GetSevenZipActionExecutable(sevenZipAnchor, L"7z-add-dialog") == sevenZipAnchor,
        L"add dialog uses 7zG.exe");
    ok &= Check(GetSevenZipActionExecutable(sevenZipAnchor, L"7z-extract-dialog") == sevenZipAnchor,
        L"extract dialog uses 7zG.exe");
    ok &= Check(GetSevenZipActionExecutable(sevenZipAnchor, L"7z-add-7z") ==
        L"C:\\Program Files\\7-Zip-ZS\\7z.exe", L"quick archive uses 7z.exe");
    ok &= Check(GetSevenZipActionExecutable(sevenZipAnchor, L"7z-extract-here") ==
        L"C:\\Program Files\\7-Zip-ZS\\7z.exe", L"quick extraction uses 7z.exe");
    ok &= Check(GetSevenZipActionExecutable(sevenZipAnchor, L"7z-test") ==
        L"C:\\Program Files\\7-Zip-ZS\\7z.exe", L"archive test uses 7z.exe");
    ok &= Check(GetSevenZipActionExecutable(sevenZipAnchor, L"7z-open") ==
        L"C:\\Program Files\\7-Zip-ZS\\7zFM.exe", L"archive open uses 7zFM.exe");
    ok &= Check(QuoteWindowsArgument(L"") == L"\"\"", L"empty argument quoting");
    ok &= Check(QuoteWindowsArgument(L"plain") == L"\"plain\"", L"plain argument quoting");
    ok &= Check(QuoteWindowsArgument(L"C:\\Program Files\\Tool\\tool.exe") ==
        L"\"C:\\Program Files\\Tool\\tool.exe\"", L"spaces in argument quoting");
    ok &= Check(QuoteWindowsArgument(L"tail\\") == L"\"tail\\\\\"", L"trailing backslash quoting");
    ok &= Check(QuoteWindowsArgument(L"a\"b") == L"\"a\\\"b\"", L"embedded quote escaping");
    ok &= Check(QuoteWindowsArgument(L"C:\\测试\\文件.txt") == L"\"C:\\测试\\文件.txt\"", L"Unicode path quoting");
    wchar_t tempDirectory[MAX_PATH]{};
    GetTempPathW(_countof(tempDirectory), tempDirectory);
    wchar_t tempFile[MAX_PATH]{};
    GetTempFileNameW(tempDirectory, L"WCT", 0, tempFile);
    const std::wstring testFile = std::wstring(tempFile) + L".tar.gz";
    MoveFileW(tempFile, testFile.c_str());
    ok &= Check(IsArchivePath(testFile), L"compound archive extension detection");
    std::wstring uppercaseArchive = testFile.substr(0, testFile.size() - 7) + L".ZIP";
    MoveFileW(testFile.c_str(), uppercaseArchive.c_str());
    ok &= Check(IsArchivePath(uppercaseArchive), L"case-insensitive zip detection");
    MoveFileW(uppercaseArchive.c_str(), testFile.c_str());
    ok &= Check(!IsArchivePath(std::wstring(testFile).substr(0, testFile.size() - 7) + L".txt"), L"ordinary file is not an archive");
    const std::wstring archiveNamedFolder = testFile + L".zip";
    CreateDirectoryW(archiveNamedFolder.c_str(), nullptr);
    ok &= Check(!IsArchivePath(archiveNamedFolder), L"directory named with archive suffix is not an archive");
    RemoveDirectoryW(archiveNamedFolder.c_str());
    ToolProfile extensionProfile;
    extensionProfile.itemTypes = ProfileFiles;
    extensionProfile.fileExtensions = L".zip;.7z;.tar.gz";
    ok &= Check(IsProfileFileExtensionAllowed(extensionProfile, testFile), L"custom compound suffix is accepted");
    extensionProfile.fileExtensions = L".zip;.7z";
    ok &= Check(!IsProfileFileExtensionAllowed(extensionProfile, testFile), L"unlisted suffix is rejected");
    extensionProfile.fileExtensions = L".tar.gz";
    ok &= Check(IsProfilePathSupported(extensionProfile, testFile), L"custom compound suffix passes profile scope");
    extensionProfile.fileExtensions.clear();
    ok &= Check(IsProfileFileExtensionAllowed(extensionProfile, testFile), L"empty suffix filter accepts any regular file");
    extensionProfile.action = L"7z-extract-here";
    ok &= Check(IsProfilePathSupported(extensionProfile, testFile), L"archive action accepts a recognized archive with default suffix rules");
    const std::wstring textFile = testFile.substr(0, testFile.size() - 7) + L".txt";
    ok &= Check(MoveFileW(testFile.c_str(), textFile.c_str()) != FALSE, L"rename test file to ordinary text suffix");
    ok &= Check(!IsProfilePathSupported(extensionProfile, textFile), L"archive action rejects ordinary TXT files with default suffix rules");
    ok &= Check(MoveFileW(textFile.c_str(), testFile.c_str()) != FALSE, L"restore archive test file name");
    DeleteFileW(testFile.c_str());

    // Group containers are persisted without executable paths; their leaf
    // profiles retain their own launch targets and parent relationship.
    wchar_t originalLocalAppData[32768]{};
    const DWORD originalLength = GetEnvironmentVariableW(L"LOCALAPPDATA",
        originalLocalAppData, _countof(originalLocalAppData));
    ok &= Check(SetEnvironmentVariableW(L"LOCALAPPDATA", tempDirectory) != FALSE,
        L"redirect profile storage to temporary directory");
    ToolProfile groupProfile;
    groupProfile.id = L"user-group-slot-0";
    groupProfile.action = L"group";
    groupProfile.name = L"Test Group";
    groupProfile.executable.clear();
    ToolProfile childProfile;
    childProfile.id = L"test-child";
    childProfile.parentId = groupProfile.id;
    childProfile.name = L"Test Child";
    childProfile.executable = L"C:\\Tools\\tool.exe";
    childProfile.arguments = L"{selected}";
    childProfile.itemTypes = ProfileFiles;
    ToolProfile sevenZipOpen;
    sevenZipOpen.id = L"test-7zip-open";
    sevenZipOpen.parentId = groupProfile.id;
    sevenZipOpen.name = L"Open archive";
    sevenZipOpen.action = L"7z-open";
    sevenZipOpen.executable = L"C:\\Program Files\\7-Zip-ZS\\7zFM.exe";
    sevenZipOpen.itemTypes = ProfileFiles;
    ToolProfile nestedGroup;
    nestedGroup.id = L"test-nested-group";
    nestedGroup.parentId = groupProfile.id;
    nestedGroup.action = L"group";
    nestedGroup.name = L"Nested Group";
    ToolProfile nestedLeaf = childProfile;
    nestedLeaf.id = L"test-nested-leaf";
    nestedLeaf.parentId = nestedGroup.id;
    nestedLeaf.name = L"Nested Leaf";
    std::vector<ToolProfile> groupProfiles{
        groupProfile, nestedGroup, childProfile, sevenZipOpen, nestedLeaf
    };
    ok &= Check(SaveProfiles(groupProfiles), L"save nested group hierarchy");
    std::vector<ToolProfile> loadedProfiles;
    ok &= Check(LoadProfiles(loadedProfiles) && loadedProfiles.size() == 5,
        L"load nested group hierarchy");
    if (loadedProfiles.size() == 5) {
        ok &= Check(loadedProfiles[0].action == L"group" && loadedProfiles[0].executable.empty(),
            L"root group container remains executable-free");
        ok &= Check(loadedProfiles[1].action == L"group" &&
            loadedProfiles[1].parentId == groupProfile.id,
            L"nested group keeps its parent relationship");
        ok &= Check(loadedProfiles[4].parentId == nestedGroup.id,
            L"leaf profile can be nested below a nested group");
        ok &= Check(loadedProfiles[3].executable == sevenZipOpen.executable,
            L"7-Zip child keeps its full executable path");
    }
    auto cyclicProfiles = groupProfiles;
    cyclicProfiles[0].parentId = nestedGroup.id;
    ok &= Check(!SaveProfiles(cyclicProfiles), L"reject cyclic group hierarchy");
    cyclicProfiles = groupProfiles;
    cyclicProfiles[0].parentId = groupProfile.id;
    ok &= Check(!SaveProfiles(cyclicProfiles), L"reject group assigned to itself");
    const std::wstring profilePath = GetProfileStorePath();
    DeleteFileW(profilePath.c_str());
    const std::wstring profileDirectory = std::wstring(tempDirectory) + L"\\WinContext";
    RemoveDirectoryW(profileDirectory.c_str());
    if (originalLength && originalLength < _countof(originalLocalAppData))
        SetEnvironmentVariableW(L"LOCALAPPDATA", originalLocalAppData);
    else
        SetEnvironmentVariableW(L"LOCALAPPDATA", nullptr);
    if (!ok) return 1;

    const std::wstring root = L"Software\\Classes\\WinContext.Test";
    const std::wstring parentPath = root + L"\\shell";
    const std::wstring keyName = L"WinContextTestVerb";
    RegDeleteTreeW(HKEY_CURRENT_USER, root.c_str());

    HKEY verb{}, command{};
    const std::wstring verbPath = parentPath + L"\\" + keyName;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, verbPath.c_str(), 0, nullptr, 0,
        KEY_WRITE | KEY_WOW64_64KEY, nullptr, &verb, nullptr) != ERROR_SUCCESS) return 2;
    ok &= Check(SetDefaultString(verb, L"WinContext Registry Test"), L"write test menu label");
    if (RegCreateKeyExW(verb, L"command", 0, nullptr, 0, KEY_WRITE | KEY_WOW64_64KEY,
        nullptr, &command, nullptr) != ERROR_SUCCESS) {
        RegCloseKey(verb);
        RegDeleteTreeW(HKEY_CURRENT_USER, root.c_str());
        return 3;
    }
    ok &= Check(SetDefaultString(command, L"test.exe \"%1\""), L"write test command");
    RegCloseKey(command);
    RegCloseKey(verb);
    if (!ok) {
        RegDeleteTreeW(HKEY_CURRENT_USER, root.c_str());
        return 4;
    }

    MenuEntry active;
    active.hive = L"HKCU";
    active.parentPath = parentPath;
    active.keyName = keyName;
    active.originalKeyName = keyName;
    active.displayName = L"WinContext Registry Test";
    active.context = L"Automated test";

    std::wstring error;
    if (!SetMenuEntryDisabled(active, true, error)) {
        std::cerr << "Quarantine failed [length=" << error.size() << "] [";
        for (wchar_t ch : error) std::cerr << (ch < 128 ? static_cast<char>(ch) : '?');
        std::cerr << "]\n";
        RegDeleteTreeW(HKEY_CURRENT_USER, root.c_str());
        return 5;
    }

    HKEY check{};
    const LONG missing = RegOpenKeyExW(HKEY_CURRENT_USER, verbPath.c_str(), 0,
        KEY_READ | KEY_WOW64_64KEY, &check);
    if (missing == ERROR_SUCCESS) RegCloseKey(check);
    ok &= Check(missing == ERROR_FILE_NOT_FOUND, L"active registration removed after backup");

    std::vector<MenuEntry> entries;
    EnumerateMenuEntries(entries);
    MenuEntry disabled;
    bool found = false;
    for (const auto& item : entries) {
        if (item.disabled && item.hive == L"HKCU" && item.parentPath == parentPath &&
            item.originalKeyName == keyName) {
            disabled = item;
            found = true;
            break;
        }
    }
    ok &= Check(found, L"disabled item is present in the restore journal");

    // Simulate a crash after the live key was removed but before the final
    // committed flag reached the journal. Inventory must finish the transaction.
    if (found) {
        wchar_t localAppData[32768]{};
        const DWORD localLength = GetEnvironmentVariableW(L"LOCALAPPDATA",
            localAppData, _countof(localAppData));
        const std::wstring journalPath = localLength && localLength < _countof(localAppData)
            ? std::wstring(localAppData) + L"\\WinContext\\menu-journal.ini" : L"";
        bool journalEntryLocated = false;
        if (!journalPath.empty()) {
            const DWORD count = GetPrivateProfileIntW(L"Journal", L"Count", 0, journalPath.c_str());
            for (DWORD i = 0; i < count && i < 512; ++i) {
                const std::wstring section = L"Entry" + std::to_wstring(i);
                wchar_t disabledName[512]{};
                GetPrivateProfileStringW(section.c_str(), L"Disabled", L"",
                    disabledName, _countof(disabledName), journalPath.c_str());
                if (disabled.keyName == disabledName) {
                    journalEntryLocated = WritePrivateProfileStringW(section.c_str(),
                        L"PendingQuarantine", L"1", journalPath.c_str()) != FALSE;
                    break;
                }
            }
            WritePrivateProfileStringW(nullptr, nullptr, nullptr, journalPath.c_str());
        }
        ok &= Check(journalEntryLocated, L"locate and mark the quarantine journal as interrupted");
        std::vector<MenuEntry> recoveredEntries;
        EnumerateMenuEntries(recoveredEntries);
        const auto recovered = std::find_if(recoveredEntries.begin(), recoveredEntries.end(),
            [&](const MenuEntry& item) {
                return item.disabled && item.keyName == disabled.keyName &&
                    item.originalKeyName == keyName;
            });
        ok &= Check(recovered != recoveredEntries.end(),
            L"inventory recovers a pending quarantine when the original key is absent");
        if (journalEntryLocated) {
            const DWORD count = GetPrivateProfileIntW(L"Journal", L"Count", 0, journalPath.c_str());
            bool committed = false;
            for (DWORD i = 0; i < count && i < 512; ++i) {
                const std::wstring section = L"Entry" + std::to_wstring(i);
                wchar_t disabledName[512]{};
                GetPrivateProfileStringW(section.c_str(), L"Disabled", L"",
                    disabledName, _countof(disabledName), journalPath.c_str());
                if (disabled.keyName == disabledName) {
                    committed = GetPrivateProfileIntW(section.c_str(),
                        L"PendingQuarantine", 1, journalPath.c_str()) == 0;
                    break;
                }
            }
            ok &= Check(committed, L"recovery commits the pending journal state");
        }
    }

    if (found) {
        HKEY conflict{};
        if (RegCreateKeyExW(HKEY_CURRENT_USER, verbPath.c_str(), 0, nullptr, 0,
            KEY_WRITE | KEY_WOW64_64KEY, nullptr, &conflict, nullptr) == ERROR_SUCCESS) {
            SetDefaultString(conflict, L"Do not overwrite this later registration");
            RegCloseKey(conflict);
        } else {
            ok &= Check(false, L"create conflicting registration for restore safety test");
        }
        const bool refusedOverwrite = !SetMenuEntryDisabled(disabled, false, error);
        ok &= Check(refusedOverwrite, L"restore refuses to overwrite a newer registration");
        RegDeleteTreeW(HKEY_CURRENT_USER, verbPath.c_str());
        if (!SetMenuEntryDisabled(disabled, false, error)) {
            std::wcerr << L"Restore failed: " << error << L"\n";
            ok = false;
        }
    }
    if (found) {
        if (RegOpenKeyExW(HKEY_CURRENT_USER, verbPath.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &check) == ERROR_SUCCESS) {
            HKEY restoredCommand{};
            wchar_t value[256]{};
            DWORD bytes = sizeof(value);
            DWORD type = 0;
            const bool commandRestored =
                RegOpenKeyExW(check, L"command", 0, KEY_READ | KEY_WOW64_64KEY, &restoredCommand) == ERROR_SUCCESS &&
                RegQueryValueExW(restoredCommand, nullptr, nullptr, &type,
                    reinterpret_cast<BYTE*>(value), &bytes) == ERROR_SUCCESS &&
                std::wstring(value) == L"test.exe \"%1\"";
            if (restoredCommand) RegCloseKey(restoredCommand);
            RegCloseKey(check);
            ok &= Check(commandRestored, L"restored command value matches original");
        } else {
            ok &= Check(false, L"restored registry key exists");
        }
        if (!disabled.backupKey.empty())
            RegDeleteTreeW(HKEY_CURRENT_USER, disabled.backupKey.c_str());
    }

    RegDeleteTreeW(HKEY_CURRENT_USER, root.c_str());

    // Exercise the new classic-menu creation path using the test executable as
    // the temporary target. The test verifies shell macro expansion, inventory
    // discovery, and the same backup/restore flow used by foreign registrations.
    wchar_t selfPath[32768]{};
    const DWORD selfLength = GetModuleFileNameW(nullptr, selfPath, _countof(selfPath));
    LegacyMenuSpec legacySpec;
    legacySpec.name = L"WinContext Classic Add Test";
    legacySpec.executable = selfLength && selfLength < _countof(selfPath) ? selfPath : L"";
    legacySpec.arguments = L"--open {selected}";
    legacySpec.fileExtensions = L".zip;.7z";
    legacySpec.itemScopes = LegacyScopeFiles | LegacyScopeFolders | LegacyScopeDirectoryBackground;
    std::vector<MenuEntry> createdLegacy;
    ok &= Check(AddLegacyMenuEntry(legacySpec, createdLegacy, error) && createdLegacy.size() == 3,
        L"create a classic shell menu item in multiple contexts");
    bool legacyVisible = false;
    MenuEntry legacyActive;
    if (!createdLegacy.empty()) {
        std::vector<MenuEntry> inventory;
        EnumerateMenuEntries(inventory);
        for (const auto& item : inventory) {
            if (item.managedByWinContext && item.displayName == legacySpec.name &&
                item.parentPath == createdLegacy.front().parentPath &&
                item.keyName == createdLegacy.front().keyName && !item.disabled) {
                legacyVisible = true;
                legacyActive = item;
                break;
            }
        }
    }
    ok &= Check(legacyVisible, L"new classic shell menu appears in the legacy inventory");
    if (legacyVisible) {
        ok &= Check(legacyActive.extensionFilterSimple &&
            legacyActive.fileExtensions == L".zip;.7z" &&
            legacyActive.appliesTo == L"System.FileExtension:=\".zip\" OR System.FileExtension:=\".7z\""
            && legacyActive.canEditExtensionFilter,
            L"new file verb stores and exposes its AppliesTo suffix condition");
        const auto folderCreated = std::find_if(createdLegacy.begin(), createdLegacy.end(),
            [](const MenuEntry& item) { return item.parentPath == L"Software\\Classes\\Directory\\shell"; });
        const auto backgroundCreated = std::find_if(createdLegacy.begin(), createdLegacy.end(),
            [](const MenuEntry& item) { return item.parentPath == L"Software\\Classes\\Directory\\Background\\shell"; });
        ok &= Check(folderCreated != createdLegacy.end() && folderCreated->appliesTo.empty() &&
            backgroundCreated != createdLegacy.end() && backgroundCreated->appliesTo.empty(),
            L"file extension conditions are not copied to folder/background contexts");
        std::wstring extensionError;
        ok &= Check(UpdateLegacyMenuEntryExtensionFilter(legacyActive, L".rar;.7z", extensionError),
            L"edit the created file menu's extension filter");
        std::vector<MenuEntry> updatedExtensionInventory;
        EnumerateMenuEntries(updatedExtensionInventory);
        const auto updatedExtension = std::find_if(updatedExtensionInventory.begin(), updatedExtensionInventory.end(),
            [&](const MenuEntry& item) {
                return !item.disabled && item.hive == legacyActive.hive &&
                    item.parentPath == legacyActive.parentPath && item.keyName == legacyActive.keyName;
            });
        ok &= Check(updatedExtension != updatedExtensionInventory.end() &&
            updatedExtension->fileExtensions == L".rar;.7z",
            L"edited suffix restriction is read back from the registry");
        if (updatedExtension != updatedExtensionInventory.end()) legacyActive = *updatedExtension;
        ok &= Check(!UpdateLegacyMenuEntryExtensionFilter(legacyActive, L"zip;*.invalid?", extensionError),
            L"reject malformed file suffix restrictions");
        std::vector<MenuEntry> afterInvalidExtension;
        EnumerateMenuEntries(afterInvalidExtension);
        const auto unchangedExtension = std::find_if(afterInvalidExtension.begin(), afterInvalidExtension.end(),
            [&](const MenuEntry& item) {
                return !item.disabled && item.parentPath == legacyActive.parentPath &&
                    item.keyName == legacyActive.keyName;
            });
        ok &= Check(unchangedExtension != afterInvalidExtension.end() &&
            unchangedExtension->fileExtensions == L".rar;.7z",
            L"invalid suffix input leaves the existing registry condition unchanged");
        ok &= Check(UpdateLegacyMenuEntryExtensionFilter(legacyActive, L"", extensionError),
            L"clear the suffix restriction from a legacy verb");
        std::vector<MenuEntry> clearedExtensionInventory;
        EnumerateMenuEntries(clearedExtensionInventory);
        const auto clearedExtension = std::find_if(clearedExtensionInventory.begin(), clearedExtensionInventory.end(),
            [&](const MenuEntry& item) {
                return !item.disabled && item.parentPath == legacyActive.parentPath &&
                    item.keyName == legacyActive.keyName;
            });
        ok &= Check(clearedExtension != clearedExtensionInventory.end() &&
            clearedExtension->appliesTo.empty(),
            L"clearing suffix restrictions removes the AppliesTo value");
        ok &= Check(UpdateLegacyMenuEntryExtensionFilter(legacyActive, L".rar;.7z", extensionError),
            L"restore suffix restriction after clear test");
        HKEY commandKey{};
        wchar_t commandValue[4096]{};
        DWORD commandBytes = sizeof(commandValue), commandType = 0;
        const std::wstring commandPath = legacyActive.parentPath + L"\\" + legacyActive.keyName + L"\\command";
        const bool canReadCommand =
            RegOpenKeyExW(HKEY_CURRENT_USER, commandPath.c_str(), 0,
                KEY_READ | KEY_WOW64_64KEY, &commandKey) == ERROR_SUCCESS &&
            RegQueryValueExW(commandKey, nullptr, nullptr, &commandType,
                reinterpret_cast<BYTE*>(commandValue), &commandBytes) == ERROR_SUCCESS;
        if (commandKey) RegCloseKey(commandKey);
        ok &= Check(canReadCommand && std::wstring(commandValue).find(L"\"%1\"") != std::wstring::npos,
            L"classic command substitutes the selected item safely");

        HKEY fileVerb{};
        std::wstring activeVerbPath = legacyActive.parentPath + L"\\" + legacyActive.keyName;
        wchar_t selectionModel[64]{};
        DWORD selectionBytes = sizeof(selectionModel), selectionType = 0;
        const bool fileModelOk =
            RegOpenKeyExW(HKEY_CURRENT_USER, activeVerbPath.c_str(), 0,
                KEY_READ | KEY_WOW64_64KEY, &fileVerb) == ERROR_SUCCESS &&
            RegQueryValueExW(fileVerb, L"MultiSelectModel", nullptr, &selectionType,
                reinterpret_cast<BYTE*>(selectionModel), &selectionBytes) == ERROR_SUCCESS;
        if (fileVerb) RegCloseKey(fileVerb);
        ok &= Check(fileModelOk && std::wstring(selectionModel) == L"Document",
            L"single-item argument mode declares the Document selection model");

        auto backgroundEntry = std::find_if(createdLegacy.begin(), createdLegacy.end(),
            [](const MenuEntry& item) {
                return item.parentPath == L"Software\\Classes\\Directory\\Background\\shell";
            });
        ok &= Check(backgroundEntry != createdLegacy.end(),
            L"classic folder-background entry is created in its own shell context");
        if (backgroundEntry != createdLegacy.end()) {
            HKEY backgroundVerb{}, backgroundCommand{};
            wchar_t backgroundCommandValue[4096]{}, backgroundModel[64]{};
            DWORD valueBytes = sizeof(backgroundCommandValue), valueType = 0;
            DWORD modelBytes = sizeof(backgroundModel), modelType = 0;
            DWORD implied = 0, impliedBytes = sizeof(implied), impliedType = 0;
            wchar_t noWorkingDirectory[8]{};
            DWORD noWorkingBytes = sizeof(noWorkingDirectory), noWorkingType = 0;
            const std::wstring backgroundPath = backgroundEntry->parentPath + L"\\" + backgroundEntry->keyName;
            bool backgroundOk =
                RegOpenKeyExW(HKEY_CURRENT_USER, backgroundPath.c_str(), 0,
                    KEY_READ | KEY_WOW64_64KEY, &backgroundVerb) == ERROR_SUCCESS;
            if (backgroundOk) {
                backgroundOk =
                    RegQueryValueExW(backgroundVerb, L"MultiSelectModel", nullptr, &modelType,
                        reinterpret_cast<BYTE*>(backgroundModel), &modelBytes) == ERROR_SUCCESS &&
                    RegQueryValueExW(backgroundVerb, L"ImpliedSelectionModel", nullptr, &impliedType,
                        reinterpret_cast<BYTE*>(&implied), &impliedBytes) == ERROR_SUCCESS &&
                    RegQueryValueExW(backgroundVerb, L"NoWorkingDirectory", nullptr, &noWorkingType,
                        reinterpret_cast<BYTE*>(noWorkingDirectory), &noWorkingBytes) == ERROR_SUCCESS &&
                    RegOpenKeyExW(backgroundVerb, L"command", 0,
                        KEY_READ | KEY_WOW64_64KEY, &backgroundCommand) == ERROR_SUCCESS &&
                    RegQueryValueExW(backgroundCommand, nullptr, nullptr, &valueType,
                        reinterpret_cast<BYTE*>(backgroundCommandValue), &valueBytes) == ERROR_SUCCESS;
            }
            if (backgroundCommand) RegCloseKey(backgroundCommand);
            if (backgroundVerb) RegCloseKey(backgroundVerb);
            ok &= Check(backgroundOk && std::wstring(backgroundModel) == L"Single" &&
                impliedType == REG_DWORD && implied == 1 && noWorkingType == REG_SZ &&
                std::wstring(backgroundCommandValue).find(L"\"%V\"") != std::wstring::npos,
                L"folder-background verbs use the current-folder macro and implied selection model");
        }

        LegacyMenuSpec listSpec = legacySpec;
        listSpec.name = L"WinContext Classic MultiSelect Test";
        listSpec.arguments = L"--files {selected_list}";
        listSpec.itemScopes = LegacyScopeFiles;
        std::vector<MenuEntry> listEntries;
        ok &= Check(AddLegacyMenuEntry(listSpec, listEntries, error) && listEntries.size() == 1,
            L"create a classic menu using the selected-item list");
        if (!listEntries.empty()) {
            HKEY listVerb{}, listCommand{};
            wchar_t listModel[64]{}, listCommandValue[4096]{};
            DWORD listModelBytes = sizeof(listModel), listModelType = 0;
            DWORD listCommandBytes = sizeof(listCommandValue), listCommandType = 0;
            const std::wstring listPath = listEntries.front().parentPath + L"\\" + listEntries.front().keyName;
            bool listOk = RegOpenKeyExW(HKEY_CURRENT_USER, listPath.c_str(), 0,
                KEY_READ | KEY_WOW64_64KEY, &listVerb) == ERROR_SUCCESS;
            if (listOk) {
                listOk =
                    RegQueryValueExW(listVerb, L"MultiSelectModel", nullptr, &listModelType,
                        reinterpret_cast<BYTE*>(listModel), &listModelBytes) == ERROR_SUCCESS &&
                    RegOpenKeyExW(listVerb, L"command", 0,
                        KEY_READ | KEY_WOW64_64KEY, &listCommand) == ERROR_SUCCESS &&
                    RegQueryValueExW(listCommand, nullptr, nullptr, &listCommandType,
                        reinterpret_cast<BYTE*>(listCommandValue), &listCommandBytes) == ERROR_SUCCESS;
            }
            if (listCommand) RegCloseKey(listCommand);
            if (listVerb) RegCloseKey(listVerb);
            ok &= Check(listOk && std::wstring(listModel) == L"Player" &&
                std::wstring(listCommandValue).find(L"%*") != std::wstring::npos,
                L"selected-list mode declares Player and expands the full item list");
            RegDeleteTreeW(HKEY_CURRENT_USER, (listEntries.front().parentPath + L"\\" + listEntries.front().keyName).c_str());
        }

        LegacyMenuSpec invalidBackgroundList = legacySpec;
        invalidBackgroundList.arguments = L"--files {selected_list}";
        invalidBackgroundList.itemScopes = LegacyScopeDirectoryBackground;
        std::vector<MenuEntry> invalidBackgroundEntries;
        ok &= Check(!AddLegacyMenuEntry(invalidBackgroundList, invalidBackgroundEntries, error) &&
            invalidBackgroundEntries.empty(),
            L"reject selected-item lists for folder-background verbs");

        ok &= Check(SetMenuEntryDisabled(legacyActive, true, error),
            L"quarantine the newly created classic menu");
        std::vector<MenuEntry> afterDisable;
        EnumerateMenuEntries(afterDisable);
        auto disabledLegacy = std::find_if(afterDisable.begin(), afterDisable.end(),
            [&](const MenuEntry& item) {
                return item.disabled && item.hive == legacyActive.hive &&
                    item.parentPath == legacyActive.parentPath &&
                    item.originalKeyName == legacyActive.keyName;
            });
        ok &= Check(disabledLegacy != afterDisable.end(),
            L"new classic menu quarantine is recorded for restoration");
        if (disabledLegacy != afterDisable.end())
            ok &= Check(disabledLegacy->fileExtensions == L".rar;.7z",
                L"quarantine backup retains the edited AppliesTo suffix condition");
        if (disabledLegacy != afterDisable.end())
            ok &= Check(disabledLegacy->managedByWinContext,
                L"quarantined WinContext menu retains its ownership marker in the journal");
        if (disabledLegacy != afterDisable.end()) {
            ok &= Check(SetMenuEntryDisabled(*disabledLegacy, false, error),
                L"restore a quarantined newly created classic menu");
            std::vector<MenuEntry> restoredExtensionInventory;
            EnumerateMenuEntries(restoredExtensionInventory);
            const auto restoredExtension = std::find_if(restoredExtensionInventory.begin(), restoredExtensionInventory.end(),
                [&](const MenuEntry& item) {
                    return !item.disabled && item.hive == legacyActive.hive &&
                        item.parentPath == legacyActive.parentPath && item.keyName == legacyActive.keyName;
                });
            ok &= Check(restoredExtension != restoredExtensionInventory.end() &&
                restoredExtension->fileExtensions == L".rar;.7z",
                L"restore preserves the edited AppliesTo suffix condition");
        }
        for (const auto& item : createdLegacy)
            RegDeleteTreeW(HKEY_CURRENT_USER, (item.parentPath + L"\\" + item.keyName).c_str());
        if (disabledLegacy != afterDisable.end() && !disabledLegacy->backupKey.empty())
            RegDeleteTreeW(HKEY_CURRENT_USER, disabledLegacy->backupKey.c_str());
    }
    for (const auto& item : createdLegacy)
        RegDeleteTreeW(HKEY_CURRENT_USER, (item.parentPath + L"\\" + item.keyName).c_str());

    if (!ok) return 6;
    std::wcout << L"WinContext tests passed.\n";
    return 0;
}
