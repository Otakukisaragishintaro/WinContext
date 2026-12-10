// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlwapi.h>
#include <objbase.h>
#include <algorithm>
#include <vector>
#include "MenuManager.h"

// Read-only discovery and reversible quarantine for supported classic shell
// registrations. Removal always snapshots the complete key before changing it;
// unsupported registration models are intentionally left untouched.

namespace {
constexpr wchar_t kJournalName[] = L"menu-journal.ini";
constexpr wchar_t kDisabledPrefix[] = L"__WinContextDisabled_";
constexpr size_t kMaxEntries = 500;

struct JournalRecord {
    std::wstring hive;
    std::wstring parent;
    std::wstring original;
    std::wstring disabled;
    std::wstring display;
    std::wstring context;
    std::wstring backup;
    bool restored = false;
};

HKEY GetHive(const std::wstring& hive) {
    return hive == L"HKLM" ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
}

std::wstring GetJournalPath() {
    wchar_t local[32768]{};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", local, _countof(local));
    if (!n || n >= _countof(local)) return {};
    return std::wstring(local) + L"\\WinContext\\" + kJournalName;
}

std::wstring ReadIni(const wchar_t* section, const wchar_t* key, const wchar_t* fallback,
    const std::wstring& path) {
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
        r.restored = GetPrivateProfileIntW(section.c_str(), L"Restored", 0, path.c_str()) != 0;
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
    bool ok = WritePrivateProfileStringW(L"Journal", L"Count", std::to_wstring(compact.size()).c_str(), temp.c_str()) != FALSE;
    for (size_t i = 0; i < compact.size(); ++i) {
        const std::wstring section = L"Entry" + std::to_wstring(i);
        const auto& r = compact[i];
        ok = (WritePrivateProfileStringW(section.c_str(), L"Hive", r.hive.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Parent", r.parent.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Original", r.original.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Disabled", r.disabled.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Display", r.display.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Context", r.context.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Backup", r.backup.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Restored", r.restored ? L"1" : L"0", temp.c_str()) != FALSE) && ok;
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, temp.c_str());
    if (!ok) {
        DeleteFileW(temp.c_str());
        return false;
    }
    return MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

bool IsAllowedParent(const std::wstring& parent) {
    return parent.rfind(L"Software\\Classes\\", 0) == 0 &&
        parent.find(L"..") == std::wstring::npos;
}

bool IsProtectedVerb(const std::wstring& name) {
    static const wchar_t* protectedNames[] = {
        L"open", L"opennew", L"explore", L"find", L"print", L"runas",
        L"edit", L"properties", L"preview", L"play", L"openas", L"openwith", L"paste",
        L"copy", L"cut", L"delete", L"rename", L"share", L"sendto", L"new", L"restore",
        L"pin", L"unpin"
    };
    for (const auto* value : protectedNames)
        if (_wcsicmp(name.c_str(), value) == 0) return true;
    return false;
}

std::wstring NewGuidName() {
    GUID guid{};
    if (FAILED(CoCreateGuid(&guid))) return {};
    wchar_t value[64]{};
    if (!StringFromGUID2(guid, value, _countof(value))) return {};
    std::wstring result;
    for (const wchar_t ch : std::wstring(value)) {
        if (ch == L'{' || ch == L'}' || ch == L'-') continue;
        result += ch;
    }
    return std::wstring(kDisabledPrefix) + result;
}

std::wstring MakeBackupKey(const std::wstring& disabledName) {
    return L"Software\\WinContext\\RegistryBackups\\" + disabledName.substr(wcslen(kDisabledPrefix));
}

bool CreateRegistryBackup(HKEY hive, const std::wstring& parent, const std::wstring& keyName,
    const std::wstring& backupPath, DWORD* errorCode) {
    if (errorCode) *errorCode = ERROR_SUCCESS;
    HKEY source{}, software{}, app{}, backupRoot{}, destination{};
    LONG result = RegOpenKeyExW(hive, (parent + L"\\" + keyName).c_str(), 0,
        KEY_READ | KEY_WOW64_64KEY, &source);
    if (result != ERROR_SUCCESS) { if (errorCode) *errorCode = result; return false; }

    result = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software", 0,
        KEY_READ | KEY_WRITE | KEY_WOW64_64KEY, &software);
    if (result == ERROR_SUCCESS)
        result = RegCreateKeyExW(software, L"WinContext", 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_ALL_ACCESS | KEY_WOW64_64KEY, nullptr, &app, nullptr);
    if (result == ERROR_SUCCESS)
        result = RegCreateKeyExW(app, L"RegistryBackups", 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_ALL_ACCESS | KEY_WOW64_64KEY, nullptr, &backupRoot, nullptr);
    if (result == ERROR_SUCCESS) {
        const size_t separator = backupPath.find_last_of(L"\\");
        const std::wstring backupName = separator == std::wstring::npos ? backupPath : backupPath.substr(separator + 1);
        result = RegCreateKeyExW(backupRoot, backupName.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_ALL_ACCESS | KEY_WOW64_64KEY, nullptr, &destination, nullptr);
    }

    if (result == ERROR_SUCCESS)
        result = RegCopyTreeW(source, nullptr, destination);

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

void ReadStringValue(HKEY key, const wchar_t* valueName, wchar_t* buffer, DWORD chars) {
    DWORD bytes = chars * sizeof(wchar_t);
    DWORD type = 0;
    RegQueryValueExW(key, valueName, nullptr, &type, reinterpret_cast<BYTE*>(buffer), &bytes);
    buffer[chars - 1] = L'\0';
}

void ScanKey(HKEY hive, const wchar_t* hiveName, const wchar_t* parentPath,
    const wchar_t* context, std::vector<MenuEntry>& entries) {
    if (entries.size() >= kMaxEntries) return;
    HKEY parent{};
    if (RegOpenKeyExW(hive, parentPath, 0, KEY_READ | KEY_WOW64_64KEY, &parent) != ERROR_SUCCESS) return;
    for (DWORD index = 0; index < 512 && entries.size() < kMaxEntries; ++index) {
        wchar_t keyName[512]{};
        DWORD length = _countof(keyName);
        const LONG result = RegEnumKeyExW(parent, index, keyName, &length, nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        if (wcsncmp(keyName, kDisabledPrefix, wcslen(kDisabledPrefix)) == 0) continue;

        HKEY child{};
        if (RegOpenKeyExW(parent, keyName, 0, KEY_READ | KEY_WOW64_64KEY, &child) != ERROR_SUCCESS) continue;
        wchar_t display[1024]{};
        ReadStringValue(child, nullptr, display, _countof(display));
        if (!display[0]) ReadStringValue(child, L"MUIVerb", display, _countof(display));
        MenuEntry entry;
        entry.hive = hiveName;
        entry.parentPath = parentPath;
        entry.keyName = keyName;
        entry.originalKeyName = keyName;
        entry.displayName = display[0] ? display : keyName;
        entry.context = context;

        HKEY commandKey{};
        if (RegOpenKeyExW(child, L"command", 0, KEY_READ | KEY_WOW64_64KEY, &commandKey) == ERROR_SUCCESS) {
            wchar_t command[2048]{};
            ReadStringValue(commandKey, nullptr, command, _countof(command));
            entry.command = command;
            RegCloseKey(commandKey);
        } else {
            wchar_t handler[512]{};
            ReadStringValue(child, nullptr, handler, _countof(handler));
            entry.command = handler;
        }
        const wchar_t* handlerValues[] = {
            L"ExplorerCommandHandler", L"DelegateExecute", L"ExtendedSubCommandsKey", L"CommandStateHandler"
        };
        for (const auto* valueName : handlerValues) {
            wchar_t value[512]{};
            ReadStringValue(child, valueName, value, _countof(value));
            if (value[0]) {
                if (!entry.command.empty()) entry.command += L" | ";
                entry.command += valueName;
                entry.command += L"=";
                entry.command += value;
            }
        }
        entries.push_back(std::move(entry));
        RegCloseKey(child);
    }
    RegCloseKey(parent);
}

void ScanExtensionKeys(HKEY hive, const wchar_t* hiveName, std::vector<MenuEntry>& entries) {
    HKEY classes{};
    if (RegOpenKeyExW(hive, L"Software\\Classes", 0, KEY_READ | KEY_WOW64_64KEY, &classes) != ERROR_SUCCESS) return;
    for (DWORD i = 0; i < 4096 && entries.size() < kMaxEntries; ++i) {
        wchar_t name[256]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(classes, i, name, &length, nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS || name[0] != L'.') continue;
        const std::wstring base = L"Software\\Classes\\" + std::wstring(name);
        const std::wstring shell = base + L"\\shell";
        const std::wstring handlers = base + L"\\shellex\\ContextMenuHandlers";
        ScanKey(hive, hiveName, shell.c_str(), L"按文件扩展名", entries);
        ScanKey(hive, hiveName, handlers.c_str(), L"扩展名 COM 处理器", entries);
    }
    RegCloseKey(classes);
}

void ScanSystemFileAssociationMenus(HKEY hive, const wchar_t* hiveName, std::vector<MenuEntry>& entries) {
    HKEY root{};
    if (RegOpenKeyExW(hive, L"Software\\Classes\\SystemFileAssociations", 0,
        KEY_READ | KEY_WOW64_64KEY, &root) != ERROR_SUCCESS) return;
    for (DWORD i = 0; i < 2048 && entries.size() < kMaxEntries; ++i) {
        wchar_t name[256]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(root, i, name, &length, nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        const std::wstring base = L"Software\\Classes\\SystemFileAssociations\\" + std::wstring(name);
        const std::wstring shell = base + L"\\shell";
        const std::wstring handlers = base + L"\\shellex\\ContextMenuHandlers";
        ScanKey(hive, hiveName, shell.c_str(), L"系统文件类型", entries);
        ScanKey(hive, hiveName, handlers.c_str(), L"系统文件类型 COM 处理器", entries);
    }
    RegCloseKey(root);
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
        e.backupKey = r.backup;
        e.disabled = true;
        entries.push_back(std::move(e));
    }
}
}

bool EnumerateMenuEntries(std::vector<MenuEntry>& entries) {
    entries.clear();
    const wchar_t* roots[] = {
        L"Software\\Classes\\*\\shell",
        L"Software\\Classes\\AllFilesystemObjects\\shell",
        L"Software\\Classes\\Directory\\shell",
        L"Software\\Classes\\Directory\\Background\\shell",
        L"Software\\Classes\\Drive\\shell",
        L"Software\\Classes\\Folder\\shell",
        L"Software\\Classes\\DesktopBackground\\shell",
        L"Software\\Classes\\*\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\Directory\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\Drive\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\AllFilesystemObjects\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\Directory\\Background\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\Folder\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\DesktopBackground\\shellex\\ContextMenuHandlers"
    };
    const wchar_t* contexts[] = {
        L"所有文件", L"文件/文件夹", L"文件夹", L"文件夹空白处", L"磁盘",
        L"文件夹对象", L"桌面空白处", L"COM 扩展处理器", L"COM 扩展处理器", L"COM 扩展处理器",
        L"COM 扩展处理器", L"COM 扩展处理器", L"COM 扩展处理器", L"COM 扩展处理器"
    };
    for (size_t i = 0; i < _countof(roots); ++i) {
        ScanKey(HKEY_CURRENT_USER, L"HKCU", roots[i], contexts[i], entries);
        ScanKey(HKEY_LOCAL_MACHINE, L"HKLM", roots[i], contexts[i], entries);
    }
    ScanExtensionKeys(HKEY_CURRENT_USER, L"HKCU", entries);
    ScanExtensionKeys(HKEY_LOCAL_MACHINE, L"HKLM", entries);
    ScanSystemFileAssociationMenus(HKEY_CURRENT_USER, L"HKCU", entries);
    ScanSystemFileAssociationMenus(HKEY_LOCAL_MACHINE, L"HKLM", entries);
    AppendDisabled(entries);
    return true;
}

bool SetMenuEntryDisabled(const MenuEntry& entry, bool disabled, std::wstring& error) {
    error.clear();
    if (!IsAllowedParent(entry.parentPath) || entry.keyName.empty() ||
        (!entry.disabled && entry.keyName.find(L'\\') != std::wstring::npos)) {
        error = L"该注册位置不在 WinContext 允许管理的范围内。";
        return false;
    }
    if (entry.hive != L"HKCU" && entry.hive != L"HKLM") {
        error = L"未知的注册表配置单元。";
        return false;
    }
    if (entry.disabled &&
        (entry.originalKeyName.empty() ||
         entry.originalKeyName.find(L'\\') != std::wstring::npos ||
         entry.originalKeyName.find(L'/') != std::wstring::npos ||
         entry.backupKey.rfind(L"Software\\WinContext\\RegistryBackups\\", 0) != 0 ||
         entry.backupKey.find(L"..") != std::wstring::npos)) {
        error = L"隔离记录或备份路径无效，已拒绝恢复。";
        return false;
    }
    HKEY hive = GetHive(entry.hive);
    HKEY parent{};
    if (RegOpenKeyExW(hive, entry.parentPath.c_str(), 0, KEY_READ | KEY_WRITE | DELETE | KEY_WOW64_64KEY, &parent) != ERROR_SUCCESS) {
        error = L"没有权限修改该注册表位置。HKLM 项目需要以管理员身份重新打开 WinContext. [PARENT_OPEN_FAILED]";
        return false;
    }

    if (!disabled) {
        if (!entry.disabled || entry.backupKey.empty()) {
            RegCloseKey(parent);
            error = L"所选项目不是 WinContext 备份隔离的项目。";
            return false;
        }
        HKEY existing{};
        if (RegOpenKeyExW(parent, entry.originalKeyName.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &existing) == ERROR_SUCCESS) {
            RegCloseKey(existing);
            RegCloseKey(parent);
            error = L"原始菜单项名称已被其他程序重新创建。为避免覆盖，WinContext 没有恢复。";
            return false;
        }
        HKEY backup{}, destination{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, entry.backupKey.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &backup) != ERROR_SUCCESS ||
            RegCreateKeyExW(parent, entry.originalKeyName.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
                KEY_ALL_ACCESS | KEY_WOW64_64KEY, nullptr, &destination, nullptr) != ERROR_SUCCESS) {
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
            if (r.hive == entry.hive && r.parent == entry.parentPath && r.disabled == entry.keyName && !r.restored) {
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
        return true;
    }

    if (entry.disabled || IsProtectedVerb(entry.keyName)) {
        RegCloseKey(parent);
        error = L"该项目已禁用，或属于 Windows 常用默认动词，WinContext 不会修改它。";
        return false;
    }

    const std::wstring disabledName = NewGuidName();
    if (disabledName.empty()) {
        RegCloseKey(parent);
        error = L"无法生成安全的隔离标识。";
        return false;
    }
    const std::wstring backupPath = MakeBackupKey(disabledName);
    DWORD backupError = ERROR_SUCCESS;
    if (!CreateRegistryBackup(hive, entry.parentPath, entry.keyName, backupPath, &backupError)) {
        RegCloseKey(parent);
        error = L"无法创建注册表备份快照，操作已取消. [BACKUP_CREATE_FAILED code=" +
            std::to_wstring(backupError) + L"]";
        return false;
    }

    const LONG deleteResult = RegDeleteTreeW(parent, entry.keyName.c_str());
    if (deleteResult != ERROR_SUCCESS) {
        RegCloseKey(parent);
        // Keep the snapshot even when the active registration could not be removed.
        error = deleteResult == ERROR_ACCESS_DENIED
            ? L"没有权限修改该项目。HKLM 项目需要以管理员身份重新打开 WinContext. [REGISTRY_DELETE_FAILED]"
            : L"无法从活动菜单注册位置移除该项目；未完成更改。";
        return false;
    }

    auto records = LoadJournal();
    JournalRecord record;
    record.hive = entry.hive;
    record.parent = entry.parentPath;
    record.original = entry.keyName;
    record.disabled = disabledName;
    record.display = entry.displayName;
    record.context = entry.context;
    record.backup = backupPath;
    records.push_back(std::move(record));
    if (!SaveJournal(records)) {
        HKEY backup{}, destination{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, backupPath.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &backup) == ERROR_SUCCESS &&
            RegCreateKeyExW(parent, entry.keyName.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
                KEY_WRITE | KEY_WOW64_64KEY, nullptr, &destination, nullptr) == ERROR_SUCCESS) {
            RegCopyTreeW(backup, nullptr, destination);
            RegCloseKey(destination);
            RegCloseKey(backup);
        } else {
            if (backup) RegCloseKey(backup);
        }
        RegCloseKey(parent);
        error = L"操作记录写入失败，已尝试从备份恢复原始菜单项. [JOURNAL_SAVE_FAILED]";
        return false;
    }
    RegCloseKey(parent);
    return true;
}
