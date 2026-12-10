// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <atomic>
#include <new>
#include "Config.h"

// Windows 11 Explorer COM entry points. IExplorerCommand subcommands cannot
// themselves own subcommands, so nested profile groups are flattened to leaf
// commands with readable group-path prefixes inside one top-level flyout.

static std::atomic<long> g_objects{0};
static const CLSID CLSID_WinContextCommand =
{ 0x6b05a1d2, 0x9d4c, 0x4c1e, { 0xa1, 0x62, 0x7b, 0x5e, 0x39, 0x81, 0x20, 0x43 } };
static const CLSID CLSID_WinContextSevenZip =
{ 0x3d8e4f71, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x01, 0x01 } };
static const CLSID CLSID_WinContextSevenZipZs =
{ 0x3d8e4f72, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x01, 0x02 } };
static const CLSID CLSID_WinContextLockHunter =
{ 0x3d8e4f73, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x01, 0x03 } };
static const CLSID CLSID_WinContextUserGroup0 =
{ 0x3d8e4f80, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x01 } };
static const CLSID CLSID_WinContextUserGroup1 =
{ 0x3d8e4f81, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x02 } };
static const CLSID CLSID_WinContextUserGroup2 =
{ 0x3d8e4f82, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x03 } };
static const CLSID CLSID_WinContextUserGroup3 =
{ 0x3d8e4f83, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x04 } };
static const CLSID CLSID_WinContextUserGroup4 =
{ 0x3d8e4f84, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x05 } };
static const CLSID CLSID_WinContextUserGroup5 =
{ 0x3d8e4f85, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x06 } };
static const CLSID CLSID_WinContextUserGroup6 =
{ 0x3d8e4f86, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x07 } };
static const CLSID CLSID_WinContextUserGroup7 =
{ 0x3d8e4f87, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x08 } };
static const CLSID CLSID_WinContextUserGroup8 =
{ 0x3d8e4f88, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x09 } };
static const CLSID CLSID_WinContextUserGroup9 =
{ 0x3d8e4f89, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x0a } };
static const CLSID CLSID_WinContextUserGroup10 =
{ 0x3d8e4f8a, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x0b } };
static const CLSID CLSID_WinContextUserGroup11 =
{ 0x3d8e4f8b, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x0c } };
static const CLSID CLSID_WinContextUserGroup12 =
{ 0x3d8e4f8c, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x0d } };
static const CLSID CLSID_WinContextUserGroup13 =
{ 0x3d8e4f8d, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x0e } };
static const CLSID CLSID_WinContextUserGroup14 =
{ 0x3d8e4f8e, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x0f } };
static const CLSID CLSID_WinContextUserGroup15 =
{ 0x3d8e4f8f, 0x2b6a, 0x4a90, { 0x9c, 0x31, 0x5f, 0x7a, 0x11, 0x20, 0x02, 0x10 } };

enum class CommandScope { General, SevenZip, SevenZipZs, LockHunterDirect, UserGroup0, UserGroup1, UserGroup2, UserGroup3, UserGroup4, UserGroup5, UserGroup6, UserGroup7, UserGroup8, UserGroup9, UserGroup10, UserGroup11, UserGroup12, UserGroup13, UserGroup14, UserGroup15 };

static bool IsLockHunterProfile(const ToolProfile& profile) {
    if (profile.action == L"group" || profile.executable.empty()) return false;
    const size_t slash = profile.executable.find_last_of(L"\\/");
    const std::wstring filename = slash == std::wstring::npos
        ? profile.executable : profile.executable.substr(slash + 1);
    return _wcsicmp(filename.c_str(), L"LockHunter.exe") == 0 ||
        _wcsicmp(filename.c_str(), L"LockHunter64.exe") == 0 ||
        _wcsicmp(filename.c_str(), L"LockHunterPortable.exe") == 0;
}

static bool LoadLockHunterProfile(ToolProfile& result) {
    std::vector<ToolProfile> profiles;
    if (!LoadProfiles(profiles)) return false;
    const auto found = std::find_if(profiles.begin(), profiles.end(),
        [](const ToolProfile& p) { return p.enabled && IsLockHunterProfile(p); });
    if (found == profiles.end()) return false;
    result = *found;
    return true;
}

static int GetUserGroupSlot(CommandScope scope) {
    const int value = static_cast<int>(scope) - static_cast<int>(CommandScope::UserGroup0);
    return value >= 0 && value < 16 ? value : -1;
}

static std::wstring GetUserGroupId(int slot) {
    return L"user-group-slot-" + std::to_wstring(slot);
}

static const ToolProfile* FindUserGroup(const std::vector<ToolProfile>& profiles, CommandScope scope) {
    const int slot = GetUserGroupSlot(scope);
    if (slot < 0) return nullptr;
    const std::wstring id = GetUserGroupId(slot);
    const auto found = std::find_if(profiles.begin(), profiles.end(), [&](const ToolProfile& p) {
        return p.enabled && p.action == L"group" && p.id == id;
    });
    return found == profiles.end() ? nullptr : &*found;
}

static bool IsScopeGroup(const ToolProfile& profile, CommandScope scope) {
    if (profile.action != L"group") return false;
    if (scope == CommandScope::SevenZip) return profile.id.rfind(L"preset-7zip-group-", 0) == 0;
    if (scope == CommandScope::SevenZipZs) return profile.id.rfind(L"preset-7zipzs-group-", 0) == 0;
    const int slot = GetUserGroupSlot(scope);
    return slot >= 0 && profile.id == GetUserGroupId(slot);
}

static bool SelectionMatchesProfile(IShellItemArray* selection, const ToolProfile& profile) {
    if (!selection) return false;
    DWORD count = 0;
    if (FAILED(selection->GetCount(&count)) || count == 0) return false;
    for (DWORD i = 0; i < count; ++i) {
        IShellItem* item = nullptr;
        if (FAILED(selection->GetItemAt(i, &item)) || !item) return false;
        PWSTR path = nullptr;
        const HRESULT pathResult = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
        item->Release();
        if (FAILED(pathResult) || !path) {
            if (path) CoTaskMemFree(path);
            return false;
        }
        const DWORD fileAttributes = GetFileAttributesW(path);
        if (fileAttributes == INVALID_FILE_ATTRIBUTES) {
            CoTaskMemFree(path);
            return false;
        }
        const bool isDrive = PathIsRootW(path) != FALSE;
        // Do not use SFGAO_FOLDER to classify filesystem files: Windows may
        // expose ZIP and other compressed files as Shell folders/containers.
        // The filesystem attribute is authoritative for file-vs-directory
        // menu scope and prevents ZIP files being mistaken for directories.
        const bool isFolder = !isDrive && (fileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        const bool extensionMatches = isDrive || isFolder || IsProfileFileExtensionAllowed(profile, path);
        CoTaskMemFree(path);
        const bool supported = isDrive ? ((profile.itemTypes & ProfileDrives) != 0)
            : (isFolder ? ((profile.itemTypes & ProfileDirectories) != 0)
                        : ((profile.itemTypes & ProfileFiles) != 0));
        if (!supported || !extensionMatches) return false;
    }
    return true;
}

// Collect enabled leaf actions recursively. Explorer receives a single-level
// list; the copied profile's display name carries its complete logical group path.
static void AppendGroupLeafCommands(const std::vector<ToolProfile>& profiles,
    const std::wstring& groupId, const std::wstring& prefix,
    std::vector<ToolProfile>& visible, unsigned depth = 0) {
    if (depth > 8) return;
    for (const auto& child : profiles) {
        if (!child.enabled || child.parentId != groupId || child.name.empty()) continue;
        if (child.action == L"group") {
            AppendGroupLeafCommands(profiles, child.id, prefix + child.name + L" / ", visible, depth + 1);
        } else if (!child.executable.empty() && !IsLockHunterProfile(child)) {
            ToolProfile flattened = child;
            flattened.name = prefix + child.name;
            visible.push_back(std::move(flattened));
        }
    }
}

static bool GroupHasVisibleChild(IShellItemArray* selection,
    const std::vector<ToolProfile>& profiles, const std::wstring& groupId, unsigned depth = 0) {
    if (depth > 8) return false; // Guard against malformed/cyclic profile hierarchies.
    for (const auto& child : profiles) {
        if (!child.enabled || child.parentId != groupId || child.name.empty()) continue;
        if (child.action == L"group") {
            if (GroupHasVisibleChild(selection, profiles, child.id, depth + 1)) return true;
            continue;
        }
        if (!child.executable.empty() && !IsLockHunterProfile(child) &&
            SelectionMatchesProfile(selection, child)) return true;
    }
    return false;
}

class WinContextCommand;

class ProfileEnumerator final : public IEnumExplorerCommand {
    std::atomic<ULONG> refs{1};
    std::vector<ToolProfile> profiles;
    ULONG position = 0;
public:
    explicit ProfileEnumerator(std::vector<ToolProfile> value, ULONG start = 0)
        : profiles(std::move(value)), position(start) { ++g_objects; }
    ~ProfileEnumerator() { --g_objects; }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IEnumExplorerCommand)) {
            *object = static_cast<IEnumExplorerCommand*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG remaining = --refs;
        if (!remaining) delete this;
        return remaining;
    }
    HRESULT STDMETHODCALLTYPE Next(ULONG count, IExplorerCommand** commands, ULONG* fetched) override;
    HRESULT STDMETHODCALLTYPE Skip(ULONG count) override {
        const ULONG remaining = static_cast<ULONG>(profiles.size()) - (position < profiles.size() ? position : static_cast<ULONG>(profiles.size()));
        const ULONG advance = (count < remaining) ? count : remaining;
        position += advance;
        return advance == count ? S_OK : S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE Reset() override { position = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE Clone(IEnumExplorerCommand** result) override {
        if (!result) return E_POINTER;
        *result = new (std::nothrow) ProfileEnumerator(profiles, position);
        return *result ? S_OK : E_OUTOFMEMORY;
    }
};

class WinContextCommand final : public IExplorerCommand {
    std::atomic<ULONG> refs{1};
    bool root = true;
    CommandScope scope = CommandScope::General;
    ToolProfile profile;
public:
    explicit WinContextCommand(CommandScope value = CommandScope::General) : root(true), scope(value) { ++g_objects; }
    explicit WinContextCommand(const ToolProfile& value) : root(false), profile(value) { ++g_objects; }
    ~WinContextCommand() { --g_objects; }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IExplorerCommand)) {
            *object = static_cast<IExplorerCommand*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG remaining = --refs;
        if (!remaining) delete this;
        return remaining;
    }
    HRESULT STDMETHODCALLTYPE GetTitle(IShellItemArray*, LPWSTR* title) override {
        if (!title) return E_POINTER;
        if (!root) return SHStrDupW(profile.name.c_str(), title);
        if (scope == CommandScope::LockHunterDirect) {
            ToolProfile lockHunter;
            return LoadLockHunterProfile(lockHunter)
                ? SHStrDupW(lockHunter.name.c_str(), title) : E_FAIL;
        }
        if (GetUserGroupSlot(scope) >= 0) {
            std::vector<ToolProfile> profiles;
            if (!LoadProfiles(profiles)) return E_FAIL;
            const auto* group = FindUserGroup(profiles, scope);
            return group ? SHStrDupW(group->name.c_str(), title) : E_FAIL;
        }
        const wchar_t* rootTitle = scope == CommandScope::SevenZip ? L"7-Zip"
            : scope == CommandScope::SevenZipZs ? L"7-Zip ZS" : L"WinContext";
        return SHStrDupW(rootTitle, title);
    }
    HRESULT STDMETHODCALLTYPE GetIcon(IShellItemArray*, LPWSTR* icon) override {
        if (!icon) return E_POINTER;
        *icon = nullptr;
        if (!root) return profile.icon.empty() ? E_NOTIMPL : SHStrDupW(profile.icon.c_str(), icon);
        if (scope == CommandScope::LockHunterDirect) {
            ToolProfile lockHunter;
            if (LoadLockHunterProfile(lockHunter) && !lockHunter.icon.empty())
                return SHStrDupW(lockHunter.icon.c_str(), icon);
        }
        return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE GetToolTip(IShellItemArray*, LPWSTR* tooltip) override {
        if (tooltip) *tooltip = nullptr;
        return E_NOTIMPL;
    }
    HRESULT STDMETHODCALLTYPE GetCanonicalName(GUID* commandName) override {
        if (!commandName) return E_POINTER;
        *commandName = GUID_NULL;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetState(IShellItemArray* selection, BOOL, EXPCMDSTATE* state) override {
        if (!state) return E_POINTER;
        *state = ECS_HIDDEN;
        if (!selection) return S_OK;
        DWORD count = 0;
        if (FAILED(selection->GetCount(&count)) || count == 0) return S_OK;

        if (root && scope == CommandScope::LockHunterDirect) {
            ToolProfile lockHunter;
            if (LoadLockHunterProfile(lockHunter) &&
                SelectionMatchesProfile(selection, lockHunter))
                *state = ECS_ENABLED;
            return S_OK;
        }

        if (root) {
            std::vector<ToolProfile> profiles;
            if (!LoadProfiles(profiles)) return S_OK;
            if (scope == CommandScope::General) {
                for (const auto& p : profiles) {
                    if (!p.enabled || !p.parentId.empty() || p.action == L"group" ||
                        p.executable.empty() || IsLockHunterProfile(p)) continue;
                    if (SelectionMatchesProfile(selection, p)) {
                        *state = ECS_ENABLED;
                        break;
                    }
                }
            } else {
                const ToolProfile* group = nullptr;
                if (GetUserGroupSlot(scope) >= 0) group = FindUserGroup(profiles, scope);
                else {
                    const auto found = std::find_if(profiles.begin(), profiles.end(),
                        [&](const ToolProfile& p) { return p.enabled && IsScopeGroup(p, scope); });
                    if (found != profiles.end()) group = &*found;
                }
                if (group && group->parentId.empty() &&
                    GroupHasVisibleChild(selection, profiles, group->id))
                    *state = ECS_ENABLED;
            }
            return S_OK;
        }

        if (profile.enabled && profile.action == L"group") {
            std::vector<ToolProfile> profiles;
            if (LoadProfiles(profiles) && GroupHasVisibleChild(selection, profiles, profile.id))
                *state = ECS_ENABLED;
            return S_OK;
        }
        if (profile.enabled && !profile.executable.empty()) {
            if (SelectionMatchesProfile(selection, profile)) {
            bool actionMatches = true;
            if (profile.action == L"7z-extract-dialog" || profile.action == L"7z-extract-here" || profile.action == L"7z-extract-folder" || profile.action == L"7z-test" || profile.action == L"7z-open") {
                DWORD selectedCount = 0;
                actionMatches = SUCCEEDED(selection->GetCount(&selectedCount)) && selectedCount == 1;
                if (actionMatches) {
                    IShellItem* item = nullptr;
                    PWSTR path = nullptr;
                    actionMatches = SUCCEEDED(selection->GetItemAt(0, &item)) && item &&
                        SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path && IsProfileFileExtensionAllowed(profile, path);
                    if (path) CoTaskMemFree(path);
                    if (item) item->Release();
                }
            }
            if (actionMatches) *state = ECS_ENABLED;
            }
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Invoke(IShellItemArray* selection, IBindCtx*) override {
        if (!selection || (!root && profile.action == L"group")) return E_INVALIDARG;
        ToolProfile directProfile;
        const ToolProfile* target = &profile;
        if (root) {
            if (scope != CommandScope::LockHunterDirect || !LoadLockHunterProfile(directProfile))
                return E_INVALIDARG;
            target = &directProfile;
        }
        DWORD count = 0;
        HRESULT hr = selection->GetCount(&count);
        if (FAILED(hr) || count == 0) return E_INVALIDARG;

        std::vector<std::wstring> paths;
        paths.reserve(count);
        for (DWORD i = 0; i < count; ++i) {
            IShellItem* item = nullptr;
            if (FAILED(selection->GetItemAt(i, &item)) || !item) continue;
            PWSTR path = nullptr;
            const HRESULT pathHr = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
            item->Release();
            if (FAILED(pathHr) || !path) {
                if (path) CoTaskMemFree(path);
                return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
            }
            paths.emplace_back(path);
            CoTaskMemFree(path);
        }
        if (paths.empty()) return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
        DWORD error = ERROR_SUCCESS;
        if (!LaunchProfile(*target, paths, &error))
            return HRESULT_FROM_WIN32(error ? error : ERROR_GEN_FAILURE);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetFlags(EXPCMDFLAGS* flags) override {
        if (!flags) return E_POINTER;
        *flags = (root && scope != CommandScope::LockHunterDirect) ? ECF_HASSUBCOMMANDS : ECF_DEFAULT;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE EnumSubCommands(IEnumExplorerCommand** commands) override {
        if (!commands) return E_POINTER;
        *commands = nullptr;
        if (!root || scope == CommandScope::LockHunterDirect) return E_NOTIMPL;
        std::vector<ToolProfile> profiles;
        if (!LoadProfiles(profiles)) return E_FAIL;
        std::vector<ToolProfile> visible;
        if (!root) {
            for (const auto& child : profiles) {
                if (!child.enabled || child.parentId != profile.id || child.name.empty()) continue;
                if (child.action == L"group" || !child.executable.empty())
                    visible.push_back(child);
            }
        } else if (scope == CommandScope::General) {
            // General/custom commands are direct leaf entries. Group profiles
            // are exposed through their own registered command CLSIDs below.
            for (const auto& p : profiles) {
                if (p.enabled && p.parentId.empty() && p.action != L"group" &&
                    !IsLockHunterProfile(p) && !p.name.empty() && !p.executable.empty())
                    visible.push_back(p);
            }
        } else {
            const ToolProfile* group = nullptr;
            if (GetUserGroupSlot(scope) >= 0) group = FindUserGroup(profiles, scope);
            else {
                const auto found = std::find_if(profiles.begin(), profiles.end(),
                    [&](const ToolProfile& p) { return p.enabled && IsScopeGroup(p, scope); });
                if (found != profiles.end()) group = &*found;
            }
            if (group && group->parentId.empty())
                AppendGroupLeafCommands(profiles, group->id, L"", visible);
        }
        auto* enumerator = new (std::nothrow) ProfileEnumerator(std::move(visible));
        if (!enumerator) return E_OUTOFMEMORY;
        *commands = enumerator;
        return S_OK;
    }
};

HRESULT ProfileEnumerator::Next(ULONG count, IExplorerCommand** commands, ULONG* fetched) {
    if (!commands) return E_POINTER;
    if (count != 1 && !fetched) return E_INVALIDARG;
    ULONG produced = 0;
    while (produced < count && position < profiles.size()) {
        auto* command = new (std::nothrow) WinContextCommand(profiles[position++]);
        if (!command) break;
        commands[produced++] = command;
    }
    if (fetched) *fetched = produced;
    return produced == count ? S_OK : S_FALSE;
}

class WinContextClassFactory final : public IClassFactory {
    std::atomic<ULONG> refs{1};
    CommandScope scope;
public:
    explicit WinContextClassFactory(CommandScope value) : scope(value) { ++g_objects; }
    ~WinContextClassFactory() { --g_objects; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *object = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG remaining = --refs;
        if (!remaining) delete this;
        return remaining;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer, REFIID riid, void** object) override {
        if (outer) return CLASS_E_NOAGGREGATION;
        auto* command = new (std::nothrow) WinContextCommand(scope);
        if (!command) return E_OUTOFMEMORY;
        const HRESULT hr = command->QueryInterface(riid, object);
        command->Release();
        return hr;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) override { return S_OK; }
};

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(instance);
    return TRUE;
}

extern "C" HRESULT __stdcall LH_DllGetClassObject(REFCLSID clsid, REFIID riid, void** object) {
    CommandScope scope;
    if (IsEqualCLSID(clsid, CLSID_WinContextCommand)) scope = CommandScope::General;
    else if (IsEqualCLSID(clsid, CLSID_WinContextSevenZip)) scope = CommandScope::SevenZip;
    else if (IsEqualCLSID(clsid, CLSID_WinContextSevenZipZs)) scope = CommandScope::SevenZipZs;
    else if (IsEqualCLSID(clsid, CLSID_WinContextLockHunter)) scope = CommandScope::LockHunterDirect;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup0)) scope = CommandScope::UserGroup0;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup1)) scope = CommandScope::UserGroup1;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup2)) scope = CommandScope::UserGroup2;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup3)) scope = CommandScope::UserGroup3;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup4)) scope = CommandScope::UserGroup4;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup5)) scope = CommandScope::UserGroup5;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup6)) scope = CommandScope::UserGroup6;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup7)) scope = CommandScope::UserGroup7;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup8)) scope = CommandScope::UserGroup8;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup9)) scope = CommandScope::UserGroup9;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup10)) scope = CommandScope::UserGroup10;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup11)) scope = CommandScope::UserGroup11;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup12)) scope = CommandScope::UserGroup12;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup13)) scope = CommandScope::UserGroup13;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup14)) scope = CommandScope::UserGroup14;
    else if (IsEqualCLSID(clsid, CLSID_WinContextUserGroup15)) scope = CommandScope::UserGroup15;
    else return CLASS_E_CLASSNOTAVAILABLE;
    auto* factory = new (std::nothrow) WinContextClassFactory(scope);
    if (!factory) return E_OUTOFMEMORY;
    const HRESULT hr = factory->QueryInterface(riid, object);
    factory->Release();
    return hr;
}

extern "C" HRESULT __stdcall LH_DllCanUnloadNow() {
    return g_objects.load() == 0 ? S_OK : S_FALSE;
}
