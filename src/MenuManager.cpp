// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <algorithm>
#include <cwctype>
#include <vector>
#include "MenuManager.h"

// Discovery is limited to known classic Windows registry registration families.
// Each view and hive is enumerated independently. Mutations only touch a single
// context-specific registration key after a complete backup has been verified.

namespace {
constexpr wchar_t kJournalName[] = L"menu-journal.ini";
constexpr wchar_t kDisabledPrefix[] = L"__WinContextDisabled_";
constexpr wchar_t kManagedPrefix[] = L"WinContextLegacy.";
constexpr wchar_t kOwnerValue[] = L"WinContextOwner";
constexpr wchar_t kOwnerId[] = L"Otakukisaragishintaro/WinContext";
constexpr size_t kMaxEntries = 20000;
constexpr DWORD kDefaultRegistryView = KEY_WOW64_64KEY;

struct JournalRecord {
    std::wstring hive;
    std::wstring parent;
    std::wstring original;
    std::wstring disabled;
    std::wstring display;
    std::wstring context;
    std::wstring backup;
    DWORD registryView = kDefaultRegistryView;
    bool managedByWinContext = false;
    bool restored = false;
    // State 1 is a durable quarantine intent written before deleting the live key.
    bool pendingQuarantine = false;
};

HKEY GetHive(const std::wstring& hive) {
    return hive == L"HKLM" ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
}

REGSAM ViewFlag(DWORD view) {
    return static_cast<REGSAM>(view == KEY_WOW64_32KEY ? KEY_WOW64_32KEY : KEY_WOW64_64KEY);
}

std::wstring GetJournalPath() {
    wchar_t local[32768]{};
    const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, _countof(local));
    if (!n || n >= _countof(local)) return {};
    return std::wstring(local) + L"\\WinContext\\" + kJournalName;
}

std::wstring ReadIni(const wchar_t* section, const wchar_t* key,
    const wchar_t* fallback, const std::wstring& path) {
    wchar_t value[8192]{};
    GetPrivateProfileStringW(section, key, fallback, value, _countof(value), path.c_str());
    return value;
}

std::vector<JournalRecord> LoadJournal() {
    std::vector<JournalRecord> records;
    const auto path = GetJournalPath();
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return records;
    const int rawCount = static_cast<int>(GetPrivateProfileIntW(L"Journal", L"Count", 0, path.c_str()));
    const int count = (std::max)(0, (std::min)(rawCount, 512));
    for (int i = 0; i < count; ++i) {
        const std::wstring section = L"Entry" + std::to_wstring(i);
        JournalRecord r;
        r.hive = ReadIni(section.c_str(), L"Hive", L"", path);
        r.parent = ReadIni(section.c_str(), L"Parent", L"", path);
        r.original = ReadIni(section.c_str(), L"Original", L"", path);
        r.disabled = ReadIni(section.c_str(), L"Disabled", L"", path);
        r.display = ReadIni(section.c_str(), L"Display", L"", path);
        r.context = ReadIni(section.c_str(), L"Context", L"", path);
        r.backup = ReadIni(section.c_str(), L"Backup", L"", path);
        r.registryView = GetPrivateProfileIntW(section.c_str(), L"View", 64, path.c_str()) == 32
            ? KEY_WOW64_32KEY : KEY_WOW64_64KEY;
        r.managedByWinContext = GetPrivateProfileIntW(section.c_str(), L"Managed", 0, path.c_str()) != 0;
        r.restored = GetPrivateProfileIntW(section.c_str(), L"Restored", 0, path.c_str()) != 0;
        r.pendingQuarantine = GetPrivateProfileIntW(section.c_str(), L"PendingQuarantine", 0, path.c_str()) != 0;
        if (!r.hive.empty() && !r.parent.empty() && !r.original.empty() && !r.disabled.empty())
            records.push_back(std::move(r));
    }
    return records;
}

bool SaveJournal(const std::vector<JournalRecord>& records) {
    std::vector<JournalRecord> compact = records;
    while (compact.size() > 512) {
        const auto restored = std::find_if(compact.begin(), compact.end(),
            [](const JournalRecord& record) { return record.restored; });
        if (restored == compact.end()) return false;
        compact.erase(restored);
    }
    const auto path = GetJournalPath();
    if (path.empty()) return false;
    const auto directory = path.substr(0, path.find_last_of(L"\\/"));
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    const std::wstring temp = path + L".tmp";
    DeleteFileW(temp.c_str());
    bool ok = WritePrivateProfileStringW(L"Journal", L"Count",
        std::to_wstring(compact.size()).c_str(), temp.c_str()) != FALSE;
    for (size_t i = 0; i < compact.size(); ++i) {
        const std::wstring section = L"Entry" + std::to_wstring(i);
        const auto& r = compact[i];
        auto put = [&](const wchar_t* key, const std::wstring& value) {
            ok = (WritePrivateProfileStringW(section.c_str(), key, value.c_str(), temp.c_str()) != FALSE) && ok;
        };
        put(L"Hive", r.hive);
        put(L"Parent", r.parent);
        put(L"Original", r.original);
        put(L"Disabled", r.disabled);
        put(L"Display", r.display);
        put(L"Context", r.context);
        put(L"Backup", r.backup);
        put(L"View", r.registryView == KEY_WOW64_32KEY ? L"32" : L"64");
        put(L"Managed", r.managedByWinContext ? L"1" : L"0");
        put(L"Restored", r.restored ? L"1" : L"0");
        put(L"PendingQuarantine", r.pendingQuarantine ? L"1" : L"0");
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, temp.c_str());
    if (!ok) {
        DeleteFileW(temp.c_str());
        return false;
    }
    return MoveFileExW(temp.c_str(), path.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

bool EndsWithInsensitive(const std::wstring& value, const wchar_t* suffix) {
    const size_t n = wcslen(suffix);
    return value.size() >= n && _wcsicmp(value.c_str() + value.size() - n, suffix) == 0;
}

bool IsAllowedParent(const std::wstring& parent) {
    if (parent.rfind(L"Software\\Classes\\", 0) != 0 ||
        parent.find(L"..") != std::wstring::npos ||
        parent.find_first_of(L"/") != std::wstring::npos) return false;
    return EndsWithInsensitive(parent, L"\\shell") ||
        EndsWithInsensitive(parent, L"\\shellex\\ContextMenuHandlers");
}

bool RecoverPendingQuarantines() {
    auto records = LoadJournal();
    bool changed = false;
    for (auto it = records.begin(); it != records.end();) {
        if (!it->pendingQuarantine) { ++it; continue; }
        // Journal contents are user-writable; validate every locator before
        // using it for registry inspection during crash recovery.
        const bool safe = (it->hive == L"HKCU" || it->hive == L"HKLM") &&
            IsAllowedParent(it->parent) && !it->original.empty() &&
            it->original.find_first_of(L"\\/") == std::wstring::npos &&
            it->backup.rfind(L"Software\\WinContext\\RegistryBackups\\", 0) == 0 &&
            it->backup.find(L"..") == std::wstring::npos;
        if (!safe) { ++it; continue; }
        HKEY parent{}, original{}, backup{};
        const REGSAM view = ViewFlag(it->registryView);
        if (RegOpenKeyExW(GetHive(it->hive), it->parent.c_str(), 0,
                KEY_READ | view, &parent) != ERROR_SUCCESS) {
            ++it; continue;
        }
        const LONG originalStatus = RegOpenKeyExW(parent, it->original.c_str(), 0,
            KEY_READ | view, &original);
        if (original) RegCloseKey(original);
        const LONG backupStatus = RegOpenKeyExW(HKEY_CURRENT_USER, it->backup.c_str(), 0,
            KEY_READ | KEY_WOW64_64KEY, &backup);
        if (backup) RegCloseKey(backup);
        RegCloseKey(parent);
        if (originalStatus == ERROR_FILE_NOT_FOUND && backupStatus == ERROR_SUCCESS) {
            // The live key is gone and the complete snapshot remains: finish
            // the interrupted quarantine by promoting the intent to committed.
            it->pendingQuarantine = false;
            ++it;
            changed = true;
        } else {
            // If the live key still exists, recursive deletion may have been
            // interrupted partway through. Keep BOTH the snapshot and journal;
            // never discard the only complete copy based on root-key existence.
            ++it;
        }
    }
    return !changed || SaveJournal(records);
}

bool IsProtectedVerb(const std::wstring& name) {
    static const wchar_t* protectedNames[] = {
        L"open", L"opennew", L"explore", L"find", L"print", L"runas",
        L"edit", L"properties", L"preview", L"play", L"openas", L"openwith",
        L"paste", L"copy", L"cut", L"delete", L"rename", L"share",
        L"sendto", L"new", L"restore", L"pin", L"unpin"
    };
    for (const auto* value : protectedNames)
        if (_wcsicmp(name.c_str(), value) == 0) return true;
    return false;
}

std::wstring NewGuidToken() {
    GUID guid{};
    if (FAILED(CoCreateGuid(&guid))) return {};
    wchar_t value[64]{};
    if (!StringFromGUID2(guid, value, _countof(value))) return {};
    std::wstring result;
    for (const wchar_t ch : std::wstring(value)) {
        if (ch == L'{' || ch == L'}' || ch == L'-') continue;
        result += ch;
    }
    return result;
}

std::wstring NewDisabledName() {
    const auto token = NewGuidToken();
    return token.empty() ? std::wstring{} : std::wstring(kDisabledPrefix) + token;
}

std::wstring MakeBackupKey(const std::wstring& disabledName) {
    return L"Software\\WinContext\\RegistryBackups\\" +
        disabledName.substr(wcslen(kDisabledPrefix));
}

bool CreateRegistryBackup(HKEY hive, const std::wstring& parent,
    const std::wstring& keyName, const std::wstring& backupPath,
    DWORD registryView, DWORD* errorCode) {
    if (errorCode) *errorCode = ERROR_SUCCESS;
    HKEY source{}, software{}, app{}, backupRoot{}, destination{};
    LONG result = RegOpenKeyExW(hive, (parent + L"\\" + keyName).c_str(), 0,
        KEY_READ | ViewFlag(registryView), &source);
    if (result != ERROR_SUCCESS) {
        if (errorCode) *errorCode = result;
        return false;
    }

    result = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software", 0,
        KEY_READ | KEY_WRITE | KEY_WOW64_64KEY, &software);
    if (result == ERROR_SUCCESS)
        result = RegCreateKeyExW(software, L"WinContext", 0, nullptr,
            REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS | KEY_WOW64_64KEY,
            nullptr, &app, nullptr);
    if (result == ERROR_SUCCESS)
        result = RegCreateKeyExW(app, L"RegistryBackups", 0, nullptr,
            REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS | KEY_WOW64_64KEY,
            nullptr, &backupRoot, nullptr);
    if (result == ERROR_SUCCESS) {
        const size_t separator = backupPath.find_last_of(L"\\");
        const std::wstring backupName = separator == std::wstring::npos
            ? backupPath : backupPath.substr(separator + 1);
        result = RegCreateKeyExW(backupRoot, backupName.c_str(), 0, nullptr,
            REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS | KEY_WOW64_64KEY,
            nullptr, &destination, nullptr);
    }
    if (result == ERROR_SUCCESS) result = RegCopyTreeW(source, nullptr, destination);

    if (destination) RegCloseKey(destination);
    if (backupRoot) RegCloseKey(backupRoot);
    if (app) RegCloseKey(app);
    if (software) RegCloseKey(software);
    RegCloseKey(source);
    if (result != ERROR_SUCCESS) {
        if (errorCode) *errorCode = result;
        RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
        return false;
    }
    return true;
}

std::wstring ReadStringValue(HKEY key, const wchar_t* valueName) {
    DWORD type = 0, bytes = 0;
    if (RegQueryValueExW(key, valueName, nullptr, &type, nullptr, &bytes) != ERROR_SUCCESS ||
        bytes < sizeof(wchar_t) || bytes > 64 * 1024 ||
        (type != REG_SZ && type != REG_EXPAND_SZ)) return {};
    std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 1, L'\0');
    if (RegQueryValueExW(key, valueName, nullptr, &type,
        reinterpret_cast<BYTE*>(buffer.data()), &bytes) != ERROR_SUCCESS) return {};
    buffer.back() = L'\0';
    return buffer.data();
}

std::wstring TrimWide(const std::wstring& value) {
    size_t first = 0, last = value.size();
    while (first < last && iswspace(value[first])) ++first;
    while (last > first && iswspace(value[last - 1])) --last;
    return value.substr(first, last - first);
}

bool IsSimpleExtensionToken(const std::wstring& value) {
    if (value.size() < 2 || value[0] != L'.') return false;
    for (size_t i = 1; i < value.size(); ++i) {
        const wchar_t ch = value[i];
        if (!(iswalnum(ch) || ch == L'_' || ch == L'-' || ch == L'+')) return false;
    }
    return true;
}

bool BuildAppliesToCondition(const std::wstring& input, std::wstring& appliesTo,
    std::wstring& error) {
    appliesTo.clear();
    error.clear();
    const std::wstring trimmed = TrimWide(input);
    if (trimmed.empty()) return true;
    if (trimmed.back() == L';') {
        error = L"后缀列表不能以分号结尾。";
        return false;
    }
    if (trimmed.size() > 2048 || trimmed.find_first_of(L"\r\n") != std::wstring::npos) {
        error = L"后缀限制或 AQS 条件过长，或包含换行符。";
        return false;
    }

    // Allow an explicit raw AQS condition for advanced entries. It is stored
    // as REG_SZ and evaluated by Shell; it is never executed as a command.
    if (trimmed.find(L"System.") != std::wstring::npos && trimmed.find(L':') != std::wstring::npos) {
        appliesTo = trimmed;
        return true;
    }

    std::vector<std::wstring> extensions;
    size_t start = 0;
    while (start < trimmed.size()) {
        const size_t separator = trimmed.find(L';', start);
        std::wstring token = TrimWide(trimmed.substr(start,
            separator == std::wstring::npos ? std::wstring::npos : separator - start));
        if (token.rfind(L"*.", 0) == 0) token.erase(0, 1);
        if (!IsSimpleExtensionToken(token)) {
            error = L"扩展名格式无效。请使用 .zip;.7z 这样的后缀列表，或填写 System.FileExtension: 等 AQS 条件。";
            return false;
        }
        if (std::none_of(extensions.begin(), extensions.end(), [&](const std::wstring& existing) {
            return _wcsicmp(existing.c_str(), token.c_str()) == 0;
        })) extensions.push_back(std::move(token));
        if (extensions.size() > 32) {
            error = L"一次最多限制 32 种文件扩展名。";
            return false;
        }
        if (separator == std::wstring::npos) break;
        start = separator + 1;
    }
    for (const auto& extension : extensions) {
        if (!appliesTo.empty()) appliesTo += L" OR ";
        appliesTo += L"System.FileExtension:=\"" + extension + L"\"";
    }
    return true;
}

bool ParseAppliesToExtensionList(const std::wstring& appliesTo, std::wstring& extensions) {
    extensions.clear();
    if (appliesTo.empty()) return true;
    std::wstring expression;
    expression.reserve(appliesTo.size());
    for (wchar_t ch : appliesTo) if (ch != L'(' && ch != L')') expression += ch;
    size_t start = 0;
    while (start < expression.size()) {
        const size_t separator = expression.find(L" OR ", start);
        const std::wstring clause = TrimWide(expression.substr(start,
            separator == std::wstring::npos ? std::wstring::npos : separator - start));
        const wchar_t prefix[] = L"System.FileExtension:=";
        if (clause.size() <= _countof(prefix) - 1 ||
            _wcsnicmp(clause.c_str(), prefix, _countof(prefix) - 1) != 0) return false;
        std::wstring value = TrimWide(clause.substr(_countof(prefix) - 1));
        if (value.size() < 3 || value.front() != L'"' || value.back() != L'"') return false;
        value = value.substr(1, value.size() - 2);
        if (!IsSimpleExtensionToken(value)) return false;
        if (!extensions.empty()) extensions += L";";
        extensions += value;
        if (separator == std::wstring::npos) break;
        start = separator + 4;
    }
    return true;
}

void PopulateExtensionMetadata(MenuEntry& entry) {
    entry.extensionFilterSimple = ParseAppliesToExtensionList(entry.appliesTo, entry.fileExtensions);
    if (!entry.extensionFilterSimple) entry.fileExtensions.clear();
}

void WriteStringValue(HKEY key, const wchar_t* name, const std::wstring& value, LONG& result) {
    if (result != ERROR_SUCCESS) return;
    result = RegSetValueExW(key, name, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()),
        static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
}

void WriteDwordValue(HKEY key, const wchar_t* name, DWORD value, LONG& result) {
    if (result != ERROR_SUCCESS) return;
    result = RegSetValueExW(key, name, 0, REG_DWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(value));
}

void NotifyShellAssociationChanged() {
    // Ask Explorer to rebuild association-dependent menu state after a registry
    // verb is created, quarantined, or restored.
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
}

void AppendUnique(std::vector<MenuEntry>& entries, MenuEntry&& entry) {
    // Some Software\\Classes paths are shared by both WOW64 views. Do not
    // show the same registry node twice when all identifying values match;
    // keep the 64-bit locator because that view is scanned first.
    const auto duplicate = std::find_if(entries.begin(), entries.end(), [&](const MenuEntry& current) {
        return current.hive == entry.hive &&
            current.parentPath == entry.parentPath && current.keyName == entry.keyName &&
            current.displayName == entry.displayName && current.command == entry.command &&
            current.icon == entry.icon && current.registryType == entry.registryType &&
            current.appliesTo == entry.appliesTo;
    });
    if (duplicate == entries.end() && entries.size() < kMaxEntries)
        entries.push_back(std::move(entry));
}

void ScanKey(HKEY hive, const wchar_t* hiveName, const wchar_t* parentPath,
    const wchar_t* context, DWORD registryView, std::vector<MenuEntry>& entries,
    MenuInventorySummary* summary) {
    if (entries.size() >= kMaxEntries) {
        if (summary) summary->truncated = true;
        return;
    }
    HKEY parent{};
    if (RegOpenKeyExW(hive, parentPath, 0, KEY_READ | ViewFlag(registryView), &parent) != ERROR_SUCCESS) return;
    for (DWORD index = 0; entries.size() < kMaxEntries; ++index) {
        wchar_t keyName[512]{};
        DWORD length = _countof(keyName);
        const LONG result = RegEnumKeyExW(parent, index, keyName, &length,
            nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        if (wcsncmp(keyName, kDisabledPrefix, wcslen(kDisabledPrefix)) == 0) continue;

        HKEY child{};
        if (RegOpenKeyExW(parent, keyName, 0, KEY_READ | ViewFlag(registryView), &child) != ERROR_SUCCESS) continue;
        MenuEntry entry;
        entry.hive = hiveName;
        entry.parentPath = parentPath;
        entry.keyName = keyName;
        entry.originalKeyName = keyName;
        entry.displayName = ReadStringValue(child, nullptr);
        if (entry.displayName.empty()) entry.displayName = ReadStringValue(child, L"MUIVerb");
        if (entry.displayName.empty()) entry.displayName = keyName;
        entry.context = context;
        entry.registryView = registryView;
        entry.icon = ReadStringValue(child, L"Icon");
        entry.appliesTo = ReadStringValue(child, L"AppliesTo");
        PopulateExtensionMetadata(entry);
        entry.managedByWinContext = ReadStringValue(child, kOwnerValue) == kOwnerId;

        HKEY commandKey{};
        bool hasShellCommand = false;
        if (RegOpenKeyExW(child, L"command", 0, KEY_READ | ViewFlag(registryView), &commandKey) == ERROR_SUCCESS) {
            entry.command = ReadStringValue(commandKey, nullptr);
            hasShellCommand = !entry.command.empty();
            RegCloseKey(commandKey);
        }
        if (entry.command.empty()) entry.command = ReadStringValue(child, nullptr);

        const wchar_t* handlerValues[] = {
            L"ExplorerCommandHandler", L"DelegateExecute",
            L"ExtendedSubCommandsKey", L"CommandStateHandler"
        };
        bool hasExplorerHandler = false, hasCascade = false, hasStateHandler = false;
        for (const auto* valueName : handlerValues) {
            const auto value = ReadStringValue(child, valueName);
            if (value.empty()) continue;
            if (_wcsicmp(valueName, L"ExtendedSubCommandsKey") == 0) hasCascade = true;
            if (_wcsicmp(valueName, L"CommandStateHandler") == 0) hasStateHandler = true;
            if (_wcsicmp(valueName, L"ExplorerCommandHandler") == 0 ||
                _wcsicmp(valueName, L"DelegateExecute") == 0) hasExplorerHandler = true;
            if (!entry.command.empty()) entry.command += L" | ";
            entry.command += valueName;
            entry.command += L"=";
            entry.command += value;
        }

        const std::wstring parent(parentPath);
        if (parent.find(L"\\ContextMenuHandlers") != std::wstring::npos) {
            entry.registryType = L"经典 COM 右键处理器";
        } else if (hasCascade) {
            entry.registryType = L"传统级联菜单";
        } else if (hasExplorerHandler) {
            entry.registryType = L"Explorer 命令处理器";
        } else if (!entry.command.empty()) {
            entry.registryType = L"传统 Shell 命令";
        } else {
            entry.registryType = L"未知 Shell 注册项";
            entry.canDisable = false;
        }
        const bool fileAssociationContext =
            _wcsicmp(context, L"所有文件") == 0 ||
            _wcsicmp(context, L"文件扩展名") == 0 ||
            _wcsicmp(context, L"系统文件类型") == 0 ||
            _wcsicmp(context, L"应用程序关联菜单") == 0 ||
            wcsncmp(context, L"ProgID：", 7) == 0;
        entry.canEditExtensionFilter = EndsWithInsensitive(std::wstring(parentPath), L"\\shell") &&
            fileAssociationContext && hasShellCommand &&
            !hasExplorerHandler && !hasCascade && !hasStateHandler &&
            !IsProtectedVerb(entry.keyName);
        RegCloseKey(child);
        AppendUnique(entries, std::move(entry));
    }
    if (entries.size() >= kMaxEntries && summary) summary->truncated = true;
    RegCloseKey(parent);
}

void ScanExtensionKeys(HKEY hive, const wchar_t* hiveName, DWORD view,
    std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    HKEY classes{};
    if (RegOpenKeyExW(hive, L"Software\\Classes", 0, KEY_READ | ViewFlag(view), &classes) != ERROR_SUCCESS) return;
    for (DWORD i = 0; entries.size() < kMaxEntries; ++i) {
        wchar_t name[512]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(classes, i, name, &length,
            nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS || name[0] != L'.') continue;
        const std::wstring base = L"Software\\Classes\\" + std::wstring(name);
        const std::wstring shell = base + L"\\shell";
        const std::wstring handlers = base + L"\\shellex\\ContextMenuHandlers";
        ScanKey(hive, hiveName, shell.c_str(), L"文件扩展名", view, entries, summary);
        ScanKey(hive, hiveName, handlers.c_str(), L"扩展名 COM 处理器", view, entries, summary);

        // Most file associations place verbs on the resolved ProgID rather
        // than directly on the ".ext" key. Follow only a single safe ProgID
        // segment; never accept registry path separators or traversal text.
        HKEY extensionKey{};
        if (RegOpenKeyExW(hive, base.c_str(), 0, KEY_READ | ViewFlag(view), &extensionKey) == ERROR_SUCCESS) {
            const std::wstring progId = ReadStringValue(extensionKey, nullptr);
            RegCloseKey(extensionKey);
            if (!progId.empty() && progId.find_first_of(L"\\/") == std::wstring::npos &&
                progId.find(L"..") == std::wstring::npos) {
                const std::wstring progBase = L"Software\\Classes\\" + progId;
                const std::wstring progShell = progBase + L"\\shell";
                const std::wstring progHandlers = progBase + L"\\shellex\\ContextMenuHandlers";
                const std::wstring progContext = L"ProgID：" + progId;
                ScanKey(hive, hiveName, progShell.c_str(), progContext.c_str(), view, entries, summary);
                const std::wstring handlerContext = L"ProgID COM 处理器：" + progId;
                ScanKey(hive, hiveName, progHandlers.c_str(), handlerContext.c_str(), view, entries, summary);
            }
        }
    }
    if (entries.size() >= kMaxEntries && summary) summary->truncated = true;
    RegCloseKey(classes);
}

void ScanSystemFileAssociationMenus(HKEY hive, const wchar_t* hiveName, DWORD view,
    std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    HKEY root{};
    if (RegOpenKeyExW(hive, L"Software\\Classes\\SystemFileAssociations", 0,
        KEY_READ | ViewFlag(view), &root) != ERROR_SUCCESS) return;
    for (DWORD i = 0; entries.size() < kMaxEntries; ++i) {
        wchar_t name[512]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(root, i, name, &length,
            nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        const std::wstring base = L"Software\\Classes\\SystemFileAssociations\\" + std::wstring(name);
        const std::wstring shell = base + L"\\shell";
        const std::wstring handlers = base + L"\\shellex\\ContextMenuHandlers";
        ScanKey(hive, hiveName, shell.c_str(), L"系统文件类型", view, entries, summary);
        ScanKey(hive, hiveName, handlers.c_str(), L"系统文件类型 COM 处理器", view, entries, summary);
    }
    if (entries.size() >= kMaxEntries && summary) summary->truncated = true;
    RegCloseKey(root);
}

void ScanApplicationMenus(HKEY hive, const wchar_t* hiveName, DWORD view,
    std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    HKEY root{};
    if (RegOpenKeyExW(hive, L"Software\\Classes\\Applications", 0,
        KEY_READ | ViewFlag(view), &root) != ERROR_SUCCESS) return;
    for (DWORD i = 0; entries.size() < kMaxEntries; ++i) {
        wchar_t name[512]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(root, i, name, &length,
            nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        const std::wstring base = L"Software\\Classes\\Applications\\" + std::wstring(name);
        const std::wstring shell = base + L"\\shell";
        ScanKey(hive, hiveName, shell.c_str(), L"应用程序关联菜单", view, entries, summary);
    }
    if (entries.size() >= kMaxEntries && summary) summary->truncated = true;
    RegCloseKey(root);
}

void ScanDynamicChildMenus(HKEY hive, const wchar_t* hiveName, DWORD view,
    const wchar_t* rootPath, const wchar_t* context,
    std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    HKEY root{};
    if (RegOpenKeyExW(hive, rootPath, 0, KEY_READ | ViewFlag(view), &root) != ERROR_SUCCESS) return;
    for (DWORD i = 0; entries.size() < kMaxEntries; ++i) {
        wchar_t name[512]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(root, i, name, &length, nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS || wcschr(name, L'\\') || wcschr(name, L'/')) continue;
        const std::wstring base = std::wstring(rootPath) + L"\\" + name;
        const std::wstring shell = base + L"\\shell";
        const std::wstring handlers = base + L"\\shellex\\ContextMenuHandlers";
        const std::wstring description = std::wstring(context) + L"：" + name;
        ScanKey(hive, hiveName, shell.c_str(), description.c_str(), view, entries, summary);
        ScanKey(hive, hiveName, handlers.c_str(), (description + L" COM 处理器").c_str(), view, entries, summary);
    }
    RegCloseKey(root);
}

void ScanNetworkTypeMenus(HKEY hive, const wchar_t* hiveName, DWORD view,
    std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    ScanDynamicChildMenus(hive, hiveName, view,
        L"Software\\Classes\\Network\\Type", L"网络类型", entries, summary);
}

void ScanClsidObjectMenus(HKEY hive, const wchar_t* hiveName, DWORD view,
    std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    // Shell object verbs may be attached directly to CLSID-based namespace
    // objects instead of predefined Shell object names or file ProgIDs.
    ScanDynamicChildMenus(hive, hiveName, view,
        L"Software\\Classes\\CLSID", L"CLSID Shell 对象", entries, summary);
}

void AppendDisabled(std::vector<MenuEntry>& entries) {
    for (const auto& r : LoadJournal()) {
        if (r.restored) continue;
        MenuEntry e;
        e.hive = r.hive;
        e.parentPath = r.parent;
        e.keyName = r.disabled;
        e.originalKeyName = r.original;
        e.displayName = r.display;
        e.context = r.context;
        e.registryType = r.pendingQuarantine
            ? L"隔离事务待核验（完整备份保留）"
            : L"已隔离（备份可恢复）";
        e.backupKey = r.backup;
        e.registryView = r.registryView;
        HKEY backup{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, r.backup.c_str(), 0,
                KEY_READ | KEY_WOW64_64KEY, &backup) == ERROR_SUCCESS) {
            e.appliesTo = ReadStringValue(backup, L"AppliesTo");
            RegCloseKey(backup);
        }
        PopulateExtensionMetadata(e);
        e.managedByWinContext = r.managedByWinContext;
        e.disabled = true;
        e.canDisable = false;
        entries.push_back(std::move(e));
    }
}

std::wstring BuildLegacyCommand(const LegacyMenuSpec& spec, bool folderBackground, std::wstring& error) {
    if (spec.arguments.find(L'\r') != std::wstring::npos ||
        spec.arguments.find(L'\n') != std::wstring::npos ||
        spec.arguments.find(L'%') != std::wstring::npos) {
        error = L"旧版菜单参数不能包含换行符或原始 % 宏。请使用 {selected} 或 {selected_list}。";
        return {};
    }
    if (spec.arguments.find(L"{selected}") == std::wstring::npos &&
        spec.arguments.find(L"{selected_list}") == std::wstring::npos) {
        error = L"参数模板必须包含 {selected} 或 {selected_list}，否则无法把选中的文件传给程序。";
        return {};
    }
    if (folderBackground && spec.arguments.find(L"{selected_list}") != std::wstring::npos) {
        error = L"文件夹空白处没有文件多选列表；请为该适用范围使用 {selected}，它会被映射为当前目录。";
        return {};
    }
    std::wstring args = spec.arguments;
    size_t pos = 0;
    const wchar_t* selectedMacro = folderBackground ? L"\"%V\"" : L"\"%1\"";
    while ((pos = args.find(L"{selected}", pos)) != std::wstring::npos) {
        args.replace(pos, 10, selectedMacro);
        pos += wcslen(selectedMacro);
    }
    pos = 0;
    while ((pos = args.find(L"{selected_list}", pos)) != std::wstring::npos) {
        args.replace(pos, 15, L"%*");
        pos += 2;
    }
    if (args.find(L'{') != std::wstring::npos || args.find(L'}') != std::wstring::npos) {
        error = L"参数模板包含未知变量。仅支持 {selected} 和 {selected_list}。";
        return {};
    }
    return L"\"" + spec.executable + L"\"" + (args.empty() ? L"" : L" " + args);
}

bool CreateLegacyEntryAt(const std::wstring& parentPath, const std::wstring& keyName,
    const LegacyMenuSpec& spec, const std::wstring& command, bool folderBackground,
    const std::wstring& appliesTo, std::wstring& error) {
    const std::wstring fullPath = parentPath + L"\\" + keyName;
    HKEY entry{}, commandKey{};
    DWORD disposition = 0;
    LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, fullPath.c_str(), 0, nullptr,
        REG_OPTION_NON_VOLATILE, KEY_CREATE_SUB_KEY | KEY_SET_VALUE | KEY_WOW64_64KEY,
        nullptr, &entry, &disposition);
    if (result == ERROR_SUCCESS && disposition != REG_CREATED_NEW_KEY) {
        RegCloseKey(entry);
        error = L"生成的传统菜单注册标识已存在，已拒绝覆盖现有项目。";
        return false;
    }
    if (result == ERROR_SUCCESS) {
        WriteStringValue(entry, nullptr, spec.name, result);
        WriteStringValue(entry, L"MUIVerb", spec.name, result);
        WriteStringValue(entry, L"Icon", spec.executable, result);
        WriteStringValue(entry, kOwnerValue, kOwnerId, result);
        if (!appliesTo.empty()) WriteStringValue(entry, L"AppliesTo", appliesTo, result);
        const bool listMode = spec.arguments.find(L"{selected_list}") != std::wstring::npos;
        WriteStringValue(entry, L"MultiSelectModel",
            folderBackground ? L"Single" : (listMode ? L"Player" : L"Document"), result);
        if (folderBackground) {
            // Explorer passes the current directory as %V for a background
            // verb. Mark it as an implied selection and avoid inheriting a
            // working directory from an object that was not clicked.
            WriteStringValue(entry, L"NoWorkingDirectory", L"", result);
            WriteDwordValue(entry, L"ImpliedSelectionModel", 1, result);
        }
        if (result == ERROR_SUCCESS) {
            result = RegCreateKeyExW(entry, L"command", 0, nullptr, REG_OPTION_NON_VOLATILE,
                KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &commandKey, nullptr);
            if (result == ERROR_SUCCESS) WriteStringValue(commandKey, nullptr, command, result);
        }
    }
    if (commandKey) RegCloseKey(commandKey);
    if (entry) RegCloseKey(entry);
    if (result != ERROR_SUCCESS) {
        RegDeleteTreeW(HKEY_CURRENT_USER, fullPath.c_str());
        error = L"创建旧版右键菜单注册项失败，错误代码：" + std::to_wstring(result);
        return false;
    }
    return true;
}
}

bool EnumerateMenuEntries(std::vector<MenuEntry>& entries, MenuInventorySummary* summary) {
    entries.clear();
    if (summary) *summary = {};
    RecoverPendingQuarantines();
    const struct Root {
        const wchar_t* path;
        const wchar_t* context;
    } roots[] = {
        { L"Software\\Classes\\*\\shell", L"所有文件" },
        { L"Software\\Classes\\AllFilesystemObjects\\shell", L"文件/文件夹" },
        { L"Software\\Classes\\Directory\\shell", L"文件夹" },
        { L"Software\\Classes\\Directory\\Background\\shell", L"文件夹空白处" },
        { L"Software\\Classes\\Drive\\shell", L"磁盘" },
        { L"Software\\Classes\\Folder\\shell", L"文件夹对象" },
        { L"Software\\Classes\\DesktopBackground\\shell", L"桌面空白处" },
        { L"Software\\Classes\\Network\\shell", L"网络位置" },
        { L"Software\\Classes\\NetShare\\shell", L"网络共享" },
        { L"Software\\Classes\\NetServer\\shell", L"网络服务器" },
        { L"Software\\Classes\\Printers\\shell", L"打印机" },
        { L"Software\\Classes\\AudioCD\\shell", L"音频 CD" },
        { L"Software\\Classes\\DVD\\shell", L"DVD" },
        { L"Software\\Classes\\LibraryFolder\\shell", L"库文件夹" },
        { L"Software\\Classes\\LibraryFolder\\Background\\shell", L"库文件夹空白处" },
        { L"Software\\Classes\\*\\shellex\\ContextMenuHandlers", L"所有文件 COM 处理器" },
        { L"Software\\Classes\\AllFilesystemObjects\\shellex\\ContextMenuHandlers", L"文件/文件夹 COM 处理器" },
        { L"Software\\Classes\\Directory\\shellex\\ContextMenuHandlers", L"文件夹 COM 处理器" },
        { L"Software\\Classes\\Drive\\shellex\\ContextMenuHandlers", L"磁盘 COM 处理器" },
        { L"Software\\Classes\\Directory\\Background\\shellex\\ContextMenuHandlers", L"文件夹背景 COM 处理器" },
        { L"Software\\Classes\\Folder\\shellex\\ContextMenuHandlers", L"文件夹对象 COM 处理器" },
        { L"Software\\Classes\\DesktopBackground\\shellex\\ContextMenuHandlers", L"桌面 COM 处理器" },
        { L"Software\\Classes\\Network\\shellex\\ContextMenuHandlers", L"网络位置 COM 处理器" },
        { L"Software\\Classes\\NetShare\\shellex\\ContextMenuHandlers", L"网络共享 COM 处理器" },
        { L"Software\\Classes\\NetServer\\shellex\\ContextMenuHandlers", L"网络服务器 COM 处理器" },
        { L"Software\\Classes\\LibraryFolder\\shellex\\ContextMenuHandlers", L"库文件夹 COM 处理器" },
        { L"Software\\Classes\\LibraryFolder\\Background\\shellex\\ContextMenuHandlers", L"库文件夹背景 COM 处理器" },
        { L"Software\\Classes\\Printers\\shellex\\ContextMenuHandlers", L"打印机 COM 处理器" },
        { L"Software\\Classes\\DVD\\shellex\\ContextMenuHandlers", L"DVD COM 处理器" }
    };
    const struct Hive { HKEY handle; const wchar_t* name; } hives[] = {
        { HKEY_CURRENT_USER, L"HKCU" }, { HKEY_LOCAL_MACHINE, L"HKLM" }
    };
    const DWORD views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    for (const auto& view : views) {
        for (const auto& hive : hives) {
            for (const auto& root : roots) {
                ScanKey(hive.handle, hive.name, root.path, root.context, view, entries, summary);
                if (entries.size() >= kMaxEntries) break;
            }
            if (entries.size() < kMaxEntries) ScanExtensionKeys(hive.handle, hive.name, view, entries, summary);
            if (entries.size() < kMaxEntries) ScanSystemFileAssociationMenus(hive.handle, hive.name, view, entries, summary);
            if (entries.size() < kMaxEntries) ScanApplicationMenus(hive.handle, hive.name, view, entries, summary);
            if (entries.size() < kMaxEntries) ScanNetworkTypeMenus(hive.handle, hive.name, view, entries, summary);
            if (entries.size() < kMaxEntries) ScanClsidObjectMenus(hive.handle, hive.name, view, entries, summary);
        }
    }
    if (entries.size() >= kMaxEntries && summary) summary->truncated = true;
    AppendDisabled(entries);
    if (summary) summary->entryCount = entries.size();
    return true;
}

bool SetMenuEntryDisabled(const MenuEntry& entry, bool disabled, std::wstring& error) {
    error.clear();
    if (!IsAllowedParent(entry.parentPath) || entry.keyName.empty() ||
        entry.keyName.find_first_of(L"\\/") != std::wstring::npos) {
        error = L"该注册位置不在 WinContext 允许管理的范围内。";
        return false;
    }
    if (entry.hive != L"HKCU" && entry.hive != L"HKLM") {
        error = L"未知的注册表配置单元。";
        return false;
    }
    if (entry.disabled &&
        (entry.originalKeyName.empty() ||
         entry.originalKeyName.find_first_of(L"\\/") != std::wstring::npos ||
         entry.backupKey.rfind(L"Software\\WinContext\\RegistryBackups\\", 0) != 0 ||
         entry.backupKey.find(L"..") != std::wstring::npos)) {
        error = L"隔离记录或备份路径无效，已拒绝恢复。";
        return false;
    }

    HKEY hive = GetHive(entry.hive);
    const REGSAM view = ViewFlag(entry.registryView);
    HKEY parent{};
    if (RegOpenKeyExW(hive, entry.parentPath.c_str(), 0,
        KEY_READ | KEY_WRITE | DELETE | view, &parent) != ERROR_SUCCESS) {
        error = L"没有权限修改该注册表位置。HKLM 项目需要以管理员身份重新打开 WinContext。";
        return false;
    }

    if (!disabled) {
        if (!entry.disabled || entry.backupKey.empty()) {
            RegCloseKey(parent);
            error = L"所选项目不是 WinContext 备份隔离的项目。";
            return false;
        }
        HKEY existing{};
        if (RegOpenKeyExW(parent, entry.originalKeyName.c_str(), 0, KEY_READ | view, &existing) == ERROR_SUCCESS) {
            RegCloseKey(existing);
            RegCloseKey(parent);
            error = L"原始菜单项名称已被其他程序重新创建。为避免覆盖，WinContext 没有恢复。";
            return false;
        }

        HKEY backup{}, destination{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, entry.backupKey.c_str(), 0,
                KEY_READ | KEY_WOW64_64KEY, &backup) != ERROR_SUCCESS ||
            RegCreateKeyExW(parent, entry.originalKeyName.c_str(), 0, nullptr,
                REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS | view,
                nullptr, &destination, nullptr) != ERROR_SUCCESS) {
            if (backup) RegCloseKey(backup);
            RegCloseKey(parent);
            error = L"找不到备份快照，或无法创建原始菜单注册项。";
            return false;
        }
        const LONG copyResult = RegCopyTreeW(backup, nullptr, destination);
        RegCloseKey(destination);
        RegCloseKey(backup);
        if (copyResult != ERROR_SUCCESS) {
            RegDeleteTreeW(parent, entry.originalKeyName.c_str());
            RegCloseKey(parent);
            error = L"从备份恢复注册表子树失败；未覆盖现有项目。";
            return false;
        }

        auto records = LoadJournal();
        bool found = false;
        for (auto& r : records) {
            if (r.hive == entry.hive && r.parent == entry.parentPath &&
                r.disabled == entry.keyName && r.registryView == entry.registryView && !r.restored) {
                r.restored = true;
                found = true;
                break;
            }
        }
        if (!found || !SaveJournal(records)) {
            RegDeleteTreeW(parent, entry.originalKeyName.c_str());
            RegCloseKey(parent);
            error = L"恢复记录保存失败，已回滚本次恢复操作。";
            return false;
        }
        RegCloseKey(parent);
        NotifyShellAssociationChanged();
        return true;
    }

    if (!entry.canDisable || entry.disabled || IsProtectedVerb(entry.keyName)) {
        RegCloseKey(parent);
        error = L"该项目属于只读类型、已经禁用，或属于 Windows 常用默认动词；WinContext 不会修改它。";
        return false;
    }

    const std::wstring disabledName = NewDisabledName();
    if (disabledName.empty()) {
        RegCloseKey(parent);
        error = L"无法生成安全的隔离标识。";
        return false;
    }
    const std::wstring backupPath = MakeBackupKey(disabledName);
    DWORD backupError = ERROR_SUCCESS;
    if (!CreateRegistryBackup(hive, entry.parentPath, entry.keyName,
        backupPath, entry.registryView, &backupError)) {
        RegCloseKey(parent);
        error = L"无法创建注册表备份快照，操作已取消。错误代码：" + std::to_wstring(backupError);
        return false;
    }

    // Persist the recovery record BEFORE touching the live registration.
    auto records = LoadJournal();
    JournalRecord record;
    record.hive = entry.hive;
    record.parent = entry.parentPath;
    record.original = entry.keyName;
    record.disabled = disabledName;
    record.display = entry.displayName;
    record.context = entry.context;
    record.backup = backupPath;
    record.registryView = entry.registryView;
    record.managedByWinContext = entry.managedByWinContext;
    record.pendingQuarantine = true;
    records.push_back(record);
    if (!SaveJournal(records)) {
        RegDeleteTreeW(HKEY_CURRENT_USER, backupPath.c_str());
        RegCloseKey(parent);
        error = L"无法持久化隔离恢复记录，原始菜单项保持不变，操作已取消。";
        return false;
    }

    const LONG deleteResult = RegDeleteTreeW(parent, entry.keyName.c_str());
    if (deleteResult != ERROR_SUCCESS) {
        RegCloseKey(parent);
        error = deleteResult == ERROR_ACCESS_DENIED
            ? L"没有权限修改该项目。HKLM 项目需要以管理员身份重新打开 WinContext。"
            : L"移除操作未能完整确认。WinContext 保留了隔离日志和完整备份；请先检查该菜单项，不要手动删除备份。";
        return false;
    }

    HKEY verify{};
    const LONG verifyResult = RegOpenKeyExW(parent, entry.keyName.c_str(), 0,
        KEY_READ | view, &verify);
    if (verify) RegCloseKey(verify);
    if (verifyResult == ERROR_SUCCESS) {
        RegCloseKey(parent);
        error = L"注册表项仍然存在，未确认隔离成功；恢复记录和备份已保留。";
        return false;
    }
    if (verifyResult != ERROR_FILE_NOT_FOUND && verifyResult != ERROR_PATH_NOT_FOUND) {
        RegCloseKey(parent);
        error = L"无法确认注册表项是否已移除；隔离日志和完整备份均已保留，等待下次核验。";
        return false;
    }

    for (auto& saved : records) {
        if (saved.disabled == disabledName && saved.parent == entry.parentPath &&
            saved.hive == entry.hive && saved.registryView == entry.registryView) {
            saved.pendingQuarantine = false;
            break;
        }
    }
    // If this update fails, the pre-delete intent and backup remain durable;
    // the next inventory pass will promote it after confirming the key is gone.
    SaveJournal(records);
    RegCloseKey(parent);
    NotifyShellAssociationChanged();
    return true;
}

bool AddLegacyMenuEntry(const LegacyMenuSpec& spec,
    std::vector<MenuEntry>& createdEntries, std::wstring& error) {
    createdEntries.clear();
    error.clear();
    if (spec.name.empty() || spec.name.size() > 240 ||
        spec.executable.empty() || !PathFileExistsW(spec.executable.c_str()) ||
        (spec.itemScopes & 0x0F) == 0 || (spec.itemScopes & ~0x0F) != 0) {
        error = L"请填写菜单名称、有效的 EXE 路径，并至少选择一种适用范围。";
        return false;
    }
    std::wstring appliesTo;
    if (!BuildAppliesToCondition(spec.fileExtensions, appliesTo, error)) return false;
    if (!appliesTo.empty() && (spec.itemScopes & LegacyScopeFiles) == 0) {
        error = L"文件扩展名限制只能应用于“文件右键”范围；请同时选择文件右键，或清空限制。";
        return false;
    }
    const std::wstring keyName = std::wstring(kManagedPrefix) + NewGuidToken();
    if (keyName == kManagedPrefix) {
        error = L"无法生成唯一的菜单注册标识。";
        return false;
    }

    struct ScopePath {
        DWORD flag;
        const wchar_t* path;
        const wchar_t* title;
    } scopes[] = {
        { LegacyScopeFiles, L"Software\\Classes\\*\\shell", L"所有文件" },
        { LegacyScopeFolders, L"Software\\Classes\\Directory\\shell", L"文件夹" },
        { LegacyScopeDirectoryBackground, L"Software\\Classes\\Directory\\Background\\shell", L"文件夹空白处" },
        { LegacyScopeDrives, L"Software\\Classes\\Drive\\shell", L"磁盘" }
    };

    std::vector<MenuEntry> created;
    for (const auto& scope : scopes) {
        if ((spec.itemScopes & scope.flag) == 0) continue;
        const bool folderBackground = scope.flag == LegacyScopeDirectoryBackground;
        const std::wstring command = BuildLegacyCommand(spec, folderBackground, error);
        if (command.empty()) {
            for (const auto& item : created)
                RegDeleteTreeW(HKEY_CURRENT_USER, (item.parentPath + L"\\" + item.keyName).c_str());
            createdEntries.clear();
            return false;
        }
        const std::wstring scopeAppliesTo = scope.flag == LegacyScopeFiles ? appliesTo : L"";
        if (!CreateLegacyEntryAt(scope.path, keyName, spec, command, folderBackground, scopeAppliesTo, error)) {
            for (const auto& item : created)
                RegDeleteTreeW(HKEY_CURRENT_USER, (item.parentPath + L"\\" + item.keyName).c_str());
            createdEntries.clear();
            return false;
        }
        MenuEntry item;
        item.hive = L"HKCU";
        item.parentPath = scope.path;
        item.keyName = keyName;
        item.originalKeyName = keyName;
        item.displayName = spec.name;
        item.context = scope.title;
        item.registryType = L"WinContext 创建的传统 Shell 命令";
        item.command = command;
        item.icon = spec.executable;
        item.appliesTo = scopeAppliesTo;
        PopulateExtensionMetadata(item);
        item.registryView = KEY_WOW64_64KEY;
        item.canDisable = true;
        item.canEditExtensionFilter = !folderBackground && scope.flag == LegacyScopeFiles;
        item.managedByWinContext = true;
        created.push_back(std::move(item));
    }
    createdEntries = std::move(created);
    if (!createdEntries.empty()) NotifyShellAssociationChanged();
    return !createdEntries.empty();
}


bool UpdateLegacyMenuEntryExtensionFilter(const MenuEntry& entry,
    const std::wstring& fileExtensionsOrAqs, std::wstring& error) {
    error.clear();
    if (entry.disabled || !entry.canEditExtensionFilter || !IsAllowedParent(entry.parentPath) ||
        !EndsWithInsensitive(entry.parentPath, L"\\shell") ||
        entry.keyName.empty() || entry.keyName.find_first_of(L"\\/") != std::wstring::npos ||
        (entry.hive != L"HKCU" && entry.hive != L"HKLM") ||
        IsProtectedVerb(entry.keyName)) {
        error = L"所选项目不是可编辑的传统 Shell 菜单动词。COM 处理器、系统保护动词和已隔离项目不能在这里修改。";
        return false;
    }
    std::wstring appliesTo;
    if (!BuildAppliesToCondition(fileExtensionsOrAqs, appliesTo, error)) return false;

    HKEY key{};
    const std::wstring fullPath = entry.parentPath + L"\\" + entry.keyName;
    const LONG openResult = RegOpenKeyExW(GetHive(entry.hive), fullPath.c_str(), 0,
        KEY_QUERY_VALUE | KEY_SET_VALUE | ViewFlag(entry.registryView), &key);
    if (openResult != ERROR_SUCCESS) {
        error = openResult == ERROR_ACCESS_DENIED
            ? L"没有权限修改此注册项。HKLM 菜单需要以管理员身份重新打开 WinContext。"
            : L"菜单注册项已不存在或无法打开，请刷新扫描后重试。";
        return false;
    }

    // Revalidate the command after opening the key. A menu could have been
    // replaced by another installer after the inventory was scanned.
    HKEY commandKey{};
    std::wstring currentCommand;
    if (RegOpenKeyExW(key, L"command", 0, KEY_READ | ViewFlag(entry.registryView),
            &commandKey) == ERROR_SUCCESS) {
        currentCommand = ReadStringValue(commandKey, nullptr);
        RegCloseKey(commandKey);
    }
    if (currentCommand.empty()) currentCommand = ReadStringValue(key, nullptr);
    if (currentCommand.empty() || currentCommand != entry.command) {
        RegCloseKey(key);
        error = L"菜单命令已发生变化。为避免修改其他程序新注册的项目，请刷新扫描后再试。";
        return false;
    }

    LONG result = ERROR_SUCCESS;
    if (appliesTo.empty()) {
        result = RegDeleteValueW(key, L"AppliesTo");
        if (result == ERROR_FILE_NOT_FOUND) result = ERROR_SUCCESS;
    } else {
        result = RegSetValueExW(key, L"AppliesTo", 0, REG_SZ,
            reinterpret_cast<const BYTE*>(appliesTo.c_str()),
            static_cast<DWORD>((appliesTo.size() + 1) * sizeof(wchar_t)));
    }
    RegCloseKey(key);
    if (result != ERROR_SUCCESS) {
        error = L"写入 AppliesTo 条件失败，错误代码：" + std::to_wstring(result);
        return false;
    }
    NotifyShellAssociationChanged();
    return true;
}
