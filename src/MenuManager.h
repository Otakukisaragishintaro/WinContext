// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#pragma once
// Classic context-menu inventory and reversible management API.
// Foreign registrations are only quarantined as complete, context-specific keys;
// shared COM classes and application binaries are never unregistered or deleted.
#include <windows.h>
#include <string>
#include <vector>

enum LegacyItemScope : DWORD {
    LegacyScopeFiles = 0x01,
    LegacyScopeFolders = 0x02,
    LegacyScopeDirectoryBackground = 0x04,
    LegacyScopeDrives = 0x08
};

struct MenuEntry {
    std::wstring hive;
    std::wstring parentPath;
    std::wstring keyName;
    std::wstring originalKeyName;
    std::wstring displayName;
    std::wstring context;
    std::wstring registryType;
    std::wstring command;
    std::wstring icon;
    std::wstring backupKey;
    // Raw Shell AppliesTo AQS condition and its friendly suffix-list form.
    std::wstring appliesTo;
    std::wstring fileExtensions;
    DWORD registryView = KEY_WOW64_64KEY;
    bool disabled = false;
    bool canDisable = true;
    bool canEditExtensionFilter = false;
    bool extensionFilterSimple = true;
    bool managedByWinContext = false;
};

struct MenuInventorySummary {
    size_t entryCount = 0;
    bool truncated = false;
};

struct LegacyMenuSpec {
    std::wstring name;
    std::wstring executable;
    // Supports {selected} and {selected_list}; no arbitrary cmd.exe expansion.
    std::wstring arguments = L"{selected}";
    // Optional file-only suffix list (.zip;.7z) or a raw AppliesTo AQS condition.
    std::wstring fileExtensions;
    DWORD itemScopes = LegacyScopeFiles | LegacyScopeFolders;
};

bool EnumerateMenuEntries(std::vector<MenuEntry>& entries,
    MenuInventorySummary* summary = nullptr);
bool SetMenuEntryDisabled(const MenuEntry& entry, bool disabled, std::wstring& error);
bool AddLegacyMenuEntry(const LegacyMenuSpec& spec,
    std::vector<MenuEntry>& createdEntries, std::wstring& error);
bool UpdateLegacyMenuEntryExtensionFilter(const MenuEntry& entry,
    const std::wstring& fileExtensionsOrAqs, std::wstring& error);
