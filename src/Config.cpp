// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <algorithm>
#include <cwctype>
#include <vector>
#include "Config.h"

// Per-user INI persistence, profile validation, safe argument expansion, and
// process launching. Keep hierarchy validation centralized here so every caller
// (manager, migration, and tests) shares the same storage invariants.

namespace {
constexpr wchar_t kAppDirectory[] = L"\\WinContext";
constexpr wchar_t kProfileFile[] = L"\\profiles.ini";
constexpr wchar_t kLegacyDirectory[] = L"\\LockHunterWin11Menu\\config.ini";
constexpr size_t kMaxProfiles = 64;

std::wstring GetLocalAppData() {
    wchar_t value[32768]{};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", value, static_cast<DWORD>(_countof(value)));
    return n && n < _countof(value) ? std::wstring(value, n) : std::wstring{};
}

std::wstring ReadString(const wchar_t* section, const wchar_t* key, const wchar_t* fallback, const std::wstring& path) {
    std::vector<wchar_t> buffer(32768);
    GetPrivateProfileStringW(section, key, fallback, buffer.data(), static_cast<DWORD>(buffer.size()), path.c_str());
    return buffer.data();
}

bool ReadBool(const wchar_t* section, const wchar_t* key, bool fallback, const std::wstring& path) {
    return GetPrivateProfileIntW(section, key, fallback ? 1 : 0, path.c_str()) != 0;
}

// Parent links must resolve to groups, cannot point to the profile itself, and
// must form an acyclic tree no deeper than the Explorer group's supported limit.
bool HasValidParentHierarchy(const std::vector<ToolProfile>& profiles) {
    for (const auto& profile : profiles) {
        if (profile.parentId.empty()) continue;
        auto parent = std::find_if(profiles.begin(), profiles.end(), [&](const ToolProfile& candidate) {
            return candidate.id == profile.parentId && candidate.action == L"group";
        });
        if (parent == profiles.end() || parent->id == profile.id) return false;
        if (profile.action != L"group") continue;

        std::vector<std::wstring> visited{ profile.id };
        std::wstring current = profile.parentId;
        size_t depth = 1;
        while (!current.empty()) {
            if (std::find(visited.begin(), visited.end(), current) != visited.end()) return false;
            if (depth > 8) return false;
            visited.push_back(current);
            const auto ancestor = std::find_if(profiles.begin(), profiles.end(), [&](const ToolProfile& candidate) {
                return candidate.id == current && candidate.action == L"group";
            });
            if (ancestor == profiles.end()) return false;
            current = ancestor->parentId;
            ++depth;
        }
    }
    return true;
}

std::wstring ReplaceToken(const std::wstring& input, const std::wstring& token, const std::wstring& value) {
    std::wstring result = input;
    size_t position = 0;
    while ((position = result.find(token, position)) != std::wstring::npos) {
        result.replace(position, token.size(), value);
        position += value.size();
    }
    return result;
}

std::wstring BuildParameters(const ToolProfile& profile, const std::vector<std::wstring>& paths) {
    std::wstring result = profile.arguments;
    if (paths.empty()) return result;
    std::wstring all;
    for (const auto& path : paths) {
        if (!all.empty()) all += L" ";
        all += QuoteWindowsArgument(path);
    }
    const auto& first = paths.front();
    const size_t slash = first.find_last_of(L"\\/");
    const std::wstring directory = slash == std::wstring::npos ? L"" : first.substr(0, slash);
    const std::wstring filename = slash == std::wstring::npos ? first : first.substr(slash + 1);
    const size_t dot = filename.find_last_of(L'.');
    const std::wstring extension = dot == std::wstring::npos ? L"" : filename.substr(dot);
    result = ReplaceToken(result, L"{selected_list}", all);
    result = ReplaceToken(result, L"{selected}", QuoteWindowsArgument(first));
    result = ReplaceToken(result, L"{directory}", QuoteWindowsArgument(directory));
    result = ReplaceToken(result, L"{filename}", QuoteWindowsArgument(filename));
    result = ReplaceToken(result, L"{extension}", QuoteWindowsArgument(extension));
    return result;
}
}

std::wstring GetProfileStorePath() {
    const auto base = GetLocalAppData();
    return base.empty() ? std::wstring{} : base + kAppDirectory + kProfileFile;
}

std::wstring GetSevenZipActionExecutable(const std::wstring& installationExecutable, const std::wstring& action) {
    const size_t slash = installationExecutable.find_last_of(L"\\/");
    const std::wstring directory = slash == std::wstring::npos ? L"" : installationExecutable.substr(0, slash + 1);
    const wchar_t* filename = L"7z.exe";
    if (action == L"7z-add-dialog" || action == L"7z-extract-dialog" || action == L"group") filename = L"7zG.exe";
    else if (action == L"7z-open") filename = L"7zFM.exe";
    return directory + filename;
}

std::wstring QuoteWindowsArgument(const std::wstring& value) {
    std::wstring result = L"\"";
    size_t backslashes = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') { ++backslashes; continue; }
        if (ch == L'"') {
            result.append(backslashes * 2 + 1, L'\\');
            result += L'"';
            backslashes = 0;
            continue;
        }
        result.append(backslashes, L'\\');
        backslashes = 0;
        result += ch;
    }
    result.append(backslashes * 2, L'\\');
    result += L'"';
    return result;
}

bool LoadProfiles(std::vector<ToolProfile>& profiles) {
    profiles.clear();
    const auto path = GetProfileStorePath();
    if (path.empty()) return false;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        const auto base = GetLocalAppData();
        if (!base.empty()) {
            const auto legacy = base + kLegacyDirectory;
            wchar_t oldExe[32768]{};
            GetPrivateProfileStringW(L"LockHunter", L"ExePath", L"", oldExe,
                static_cast<DWORD>(_countof(oldExe)), legacy.c_str());
            if (oldExe[0]) {
                ToolProfile old;
                old.id = L"lockhunter-migrated";
                old.name = L"使用 LockHunter 检查占用";
                old.executable = oldExe;
                old.arguments = L"{selected}";
                old.itemTypes = ProfileFiles | ProfileDirectories | ProfileDrives;
                profiles.push_back(std::move(old));
                return SaveProfiles(profiles);
            }
        }
        return true;
    }

    const int rawCount = static_cast<int>(GetPrivateProfileIntW(L"Profiles", L"Count", 0, path.c_str()));
    const int count = (std::max)(0, (std::min)(rawCount, static_cast<int>(kMaxProfiles)));
    for (int i = 0; i < count; ++i) {
        const std::wstring section = L"Profile" + std::to_wstring(i);
        ToolProfile p;
        p.id = ReadString(section.c_str(), L"Id", L"", path);
        p.parentId = ReadString(section.c_str(), L"ParentId", L"", path);
        p.action = ReadString(section.c_str(), L"Action", L"", path);
        p.name = ReadString(section.c_str(), L"Name", L"", path);
        p.executable = ReadString(section.c_str(), L"Executable", L"", path);
        p.icon = ReadString(section.c_str(), L"Icon", L"", path);
        p.arguments = ReadString(section.c_str(), L"Arguments", L"{selected}", path);
        p.fileExtensions = ReadString(section.c_str(), L"FileExtensions", L"", path);
        p.itemTypes = static_cast<DWORD>(GetPrivateProfileIntW(section.c_str(), L"ItemTypes", ProfileFiles | ProfileDirectories, path.c_str()));
        p.enabled = ReadBool(section.c_str(), L"Enabled", true, path);
        p.passSelectionAsList = ReadBool(section.c_str(), L"PassSelectionAsList", false, path);
        const bool isGroup = p.action == L"group";
        if (!p.id.empty() && !p.name.empty() && (isGroup || !p.executable.empty()))
            profiles.push_back(std::move(p));
    }

    // Normalize legacy presets: each child stores the executable it actually launches.
    for (auto& p : profiles) {
        if (p.action.rfind(L"7z-", 0) != 0) continue;
        const auto parent = std::find_if(profiles.begin(), profiles.end(), [&](const ToolProfile& candidate) {
            return candidate.id == p.parentId && candidate.action == L"group";
        });
        // New-format groups intentionally have no executable path. Prefer the
        // legacy group anchor only when it actually exists; otherwise derive the
        // sibling tool from this child's persisted full executable path. Without
        // this guard, an empty group path turns "7zFM.exe" into a bare filename
        // on every manager restart and Explorer cannot launch the action.
        const std::wstring& anchor =
            parent != profiles.end() && !parent->executable.empty()
                ? parent->executable
                : p.executable;
        if (!anchor.empty())
            p.executable = GetSevenZipActionExecutable(anchor, p.action);
    }

    // Group containers do not own executables. Older 7-Zip preset files stored
    // the installation's 7zG.exe on the group; action children already retain
    // their concrete executable paths, so clear the obsolete container value.
    for (auto& p : profiles)
        if (p.action == L"group") p.executable.clear();

    // Upgrade existing 7-Zip presets in memory so their suffix rules appear
    // in the manager and work immediately without requiring users to re-add them.
    for (auto& p : profiles) {
        const bool archiveAction = p.action == L"7z-extract-dialog" || p.action == L"7z-extract-here" ||
            p.action == L"7z-extract-folder" || p.action == L"7z-test" || p.action == L"7z-open";
        if (!archiveAction || !p.fileExtensions.empty()) continue;
        const auto parent = std::find_if(profiles.begin(), profiles.end(), [&](const ToolProfile& candidate) {
            return candidate.id == p.parentId && candidate.action == L"group";
        });
        const bool zstandard = parent != profiles.end() && parent->name == L"7-Zip ZS";
        p.fileExtensions = zstandard
            ? L".7z;.zip;.rar;.tar;.gz;.bz2;.xz;.wim;.iso;.cab;.arj;.z;.lz;.lzma;.lzh;.chm;.rpm;.deb;.vhd;.vhdx;.001;.zst;.tzst"
            : L".7z;.zip;.rar;.tar;.gz;.bz2;.xz;.wim;.iso;.cab;.arj;.z;.lz;.lzma;.lzh;.chm;.rpm;.deb;.vhd;.vhdx;.001";
    }
    return true;
}

bool SaveProfiles(const std::vector<ToolProfile>& profiles) {
    if (profiles.size() > kMaxProfiles || !HasValidParentHierarchy(profiles)) return false;
    const auto path = GetProfileStorePath();
    if (path.empty()) return false;
    const auto directory = path.substr(0, path.find_last_of(L"\\/"));
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;

    const std::wstring temp = path + L".tmp";
    DeleteFileW(temp.c_str());
    bool ok = WritePrivateProfileStringW(L"Profiles", L"Count", std::to_wstring(profiles.size()).c_str(), temp.c_str()) != FALSE;
    for (size_t i = 0; i < profiles.size(); ++i) {
        const std::wstring section = L"Profile" + std::to_wstring(i);
        const auto& p = profiles[i];
        ok = (WritePrivateProfileStringW(section.c_str(), L"Id", p.id.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"ParentId", p.parentId.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Action", p.action.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Name", p.name.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Executable", p.executable.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Icon", p.icon.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Arguments", p.arguments.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"FileExtensions", p.fileExtensions.c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"ItemTypes", std::to_wstring(p.itemTypes).c_str(), temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"Enabled", p.enabled ? L"1" : L"0", temp.c_str()) != FALSE) && ok;
        ok = (WritePrivateProfileStringW(section.c_str(), L"PassSelectionAsList", p.passSelectionAsList ? L"1" : L"0", temp.c_str()) != FALSE) && ok;
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, temp.c_str());
    if (!ok) {
        DeleteFileW(temp.c_str());
        return false;
    }
    return MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

namespace {
std::wstring Lowercase(std::wstring value) {
    for (auto& ch : value) ch = static_cast<wchar_t>(towlower(ch));
    return value;
}

bool HasListedSuffix(const std::wstring& path, const std::wstring& list) {
    const size_t slash = path.find_last_of(L"\\/");
    const std::wstring filename = Lowercase(slash == std::wstring::npos ? path : path.substr(slash + 1));
    size_t start = 0;
    while (start < list.size()) {
        while (start < list.size() && (list[start] == L';' || list[start] == L',' || iswspace(list[start]))) ++start;
        size_t end = start;
        while (end < list.size() && list[end] != L';' && list[end] != L',' && !iswspace(list[end])) ++end;
        if (end > start) {
            std::wstring suffix = Lowercase(list.substr(start, end - start));
            if (!suffix.empty() && suffix.front() != L'.') suffix.insert(suffix.begin(), L'.');
            const bool valid = suffix.size() > 1 &&
                suffix.find_first_of(L"\\/:*?\"<>|") == std::wstring::npos;
            if (valid && filename.size() >= suffix.size() &&
                filename.compare(filename.size() - suffix.size(), suffix.size(), suffix) == 0)
                return true;
        }
        start = end;
    }
    return false;
}
}

bool IsArchivePath(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) return false;
    static const std::wstring known =
        L".7z;.zip;.rar;.tar;.gz;.bz2;.xz;.wim;.iso;.cab;.arj;.z;.lz;.lzma;.lzh;.chm;.rpm;.deb;.vhd;.vhdx;.001;.zst;.tzst";
    return HasListedSuffix(path, known);
}

bool IsProfileFileExtensionAllowed(const ToolProfile& profile, const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) return false;
    if (profile.fileExtensions.empty()) {
        if (profile.action == L"7z-extract-dialog" || profile.action == L"7z-extract-here" ||
            profile.action == L"7z-extract-folder" || profile.action == L"7z-test" ||
            profile.action == L"7z-open")
            return IsArchivePath(path); // Backward compatibility for existing presets.
        return true;
    }
    return HasListedSuffix(path, profile.fileExtensions);
}

bool IsProfilePathSupported(const ToolProfile& profile, const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) return false;
    if (PathIsRootW(path.c_str())) return (profile.itemTypes & ProfileDrives) != 0;
    if (attributes & FILE_ATTRIBUTE_DIRECTORY) return (profile.itemTypes & ProfileDirectories) != 0;
    if ((profile.itemTypes & ProfileFiles) == 0) return false;
    return IsProfileFileExtensionAllowed(profile, path);
}

bool LaunchProfile(const ToolProfile& profile, const std::vector<std::wstring>& selectedPaths, DWORD* errorCode) {
    if (errorCode) *errorCode = ERROR_SUCCESS;
    if (!profile.enabled || profile.executable.empty() ||
        GetFileAttributesW(profile.executable.c_str()) == INVALID_FILE_ATTRIBUTES || selectedPaths.empty()) {
        if (errorCode) *errorCode = ERROR_FILE_NOT_FOUND;
        return false;
    }

    std::vector<std::wstring> accepted;
    for (const auto& path : selectedPaths) {
        if (!IsProfilePathSupported(profile, path)) {
            if (errorCode) *errorCode = ERROR_NOT_SUPPORTED;
            return false;
        }
        accepted.push_back(path);
    }
    if (accepted.empty()) {
        if (errorCode) *errorCode = ERROR_NOT_SUPPORTED;
        return false;
    }

    // Built-in 7-Zip / 7-Zip ZS actions use the executable suited to each
    // operation: 7zG.exe for interactive dialogs, 7z.exe for silent quick
    // operations, and 7zFM.exe for opening the file manager.
    if (profile.action.rfind(L"7z-", 0) == 0) {
        std::wstring tool = profile.executable;
        std::wstring params;
        const size_t exeSlash = tool.find_last_of(L"\\/");
        const std::wstring exeDirectory = exeSlash == std::wstring::npos ? L"" : tool.substr(0, exeSlash + 1);
        auto siblingTool = [&](const wchar_t* filename) {
            return exeDirectory + filename;
        };
        const auto& selected = accepted.front();
        const size_t slash = selected.find_last_of(L"\\/");
        const std::wstring parent = slash == std::wstring::npos ? L"." : selected.substr(0, slash);
        const std::wstring leaf = slash == std::wstring::npos ? selected : selected.substr(slash + 1);
        const size_t dot = leaf.find_last_of(L'.');
        const std::wstring stem = (dot == std::wstring::npos || dot == 0) ? leaf : leaf.substr(0, dot);

        if (profile.action == L"7z-open") {
            tool = siblingTool(L"7zFM.exe");
            if (accepted.size() != 1 || !IsProfileFileExtensionAllowed(profile, selected)) {
                if (errorCode) *errorCode = ERROR_NOT_SUPPORTED;
                return false;
            }
            params = QuoteWindowsArgument(selected);
        } else if (profile.action == L"7z-extract-dialog" || profile.action == L"7z-extract-here" || profile.action == L"7z-extract-folder" || profile.action == L"7z-test") {
            if (accepted.size() != 1 || !IsProfileFileExtensionAllowed(profile, selected)) {
                if (errorCode) *errorCode = ERROR_NOT_SUPPORTED;
                return false;
            }
            if (profile.action == L"7z-test") {
                tool = siblingTool(L"7z.exe");
                params = L"t -- " + QuoteWindowsArgument(selected);
            } else if (profile.action == L"7z-extract-dialog") {
                // 7zG.exe requires -ad to open the interactive extract dialog.
                params = L"x -ad " + QuoteWindowsArgument(selected);
            } else {
                tool = siblingTool(L"7z.exe");
                if (profile.action == L"7z-extract-folder")
                    params = L"x " + QuoteWindowsArgument(L"-o" + parent + L"\\" + stem) + L" -- " + QuoteWindowsArgument(selected);
                else
                    params = L"x -- " + QuoteWindowsArgument(selected);
            }
        } else if (profile.action == L"7z-add-dialog") {
            std::wstring archive = parent + L"\\";
            archive += accepted.size() == 1 ? stem : L"压缩包";
            archive += L".7z";
            // Keep the GUI command syntax consistent with 7-Zip's documented
            // "a -ad archive files..." form; do not inject the CLI end-switch marker.
            params = L"a -ad " + QuoteWindowsArgument(archive);
            for (const auto& path : accepted) params += L" " + QuoteWindowsArgument(path);
        } else if (profile.action == L"7z-add-7z" || profile.action == L"7z-add-zip") {
            const std::wstring format = profile.action == L"7z-add-zip" ? L"zip" : L"7z";
            std::wstring archive = parent + L"\\";
            archive += accepted.size() == 1 ? stem : L"压缩包";
            archive += format == L"zip" ? L".zip" : L".7z";
            tool = siblingTool(L"7z.exe");
            params = L"a -t" + format + L" -- " + QuoteWindowsArgument(archive);
            for (const auto& path : accepted) params += L" " + QuoteWindowsArgument(path);
        } else {
            if (errorCode) *errorCode = ERROR_NOT_SUPPORTED;
            return false;
        }

        if (GetFileAttributesW(tool.c_str()) == INVALID_FILE_ATTRIBUTES) {
            if (errorCode) *errorCode = ERROR_FILE_NOT_FOUND;
            return false;
        }
        SHELLEXECUTEINFOW info{};
        info.cbSize = sizeof(info);
        info.fMask = SEE_MASK_FLAG_NO_UI;
        info.lpVerb = L"open";
        info.lpFile = tool.c_str();
        info.lpParameters = params.c_str();
        info.lpDirectory = parent.c_str();
        info.nShow = SW_SHOWNORMAL;
        if (!ShellExecuteExW(&info)) {
            if (errorCode) *errorCode = GetLastError();
            return false;
        }
        return true;
    }

    const bool hasListToken = profile.arguments.find(L"{selected_list}") != std::wstring::npos;
    if (accepted.size() > 1 && !(profile.passSelectionAsList && hasListToken)) {
        for (const auto& path : accepted) {
            const std::wstring parameters = BuildParameters(profile, { path });
            SHELLEXECUTEINFOW info{};
            info.cbSize = sizeof(info);
            info.fMask = SEE_MASK_FLAG_NO_UI;
            info.lpVerb = L"open";
            info.lpFile = profile.executable.c_str();
            info.lpParameters = parameters.c_str();
            info.nShow = SW_SHOWNORMAL;
            if (!ShellExecuteExW(&info)) {
                if (errorCode) *errorCode = GetLastError();
                return false;
            }
        }
        return true;
    }

    const std::wstring parameters = BuildParameters(profile, accepted);
    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_FLAG_NO_UI;
    info.lpVerb = L"open";
    info.lpFile = profile.executable.c_str();
    info.lpParameters = parameters.c_str();
    info.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&info)) {
        if (errorCode) *errorCode = GetLastError();
        return false;
    }
    return true;
}
