#pragma once
#include <string>
#include <vector>

struct MenuEntry {
    std::wstring hive;
    std::wstring parentPath;
    std::wstring keyName;
    std::wstring originalKeyName;
    std::wstring displayName;
    std::wstring context;
    std::wstring command;
    std::wstring backupKey;
    bool disabled = false;
};

bool EnumerateMenuEntries(std::vector<MenuEntry>& entries);
bool SetMenuEntryDisabled(const MenuEntry& entry, bool disabled, std::wstring& error);
