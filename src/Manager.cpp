// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>
#include "Config.h"
#include "MenuManager.h"

// WinContext native profile manager. Keep UI and profile validation in this process;
// Explorer-facing COM callbacks live in ContextMenu.cpp and must remain lightweight.

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {
enum : int {
    IDC_PROFILES = 1001, IDC_NAME = 1002, IDC_EXE = 1003, IDC_ARGS = 1004,
    IDC_BROWSE = 1005, IDC_ADD = 1006, IDC_SAVE = 1007, IDC_DELETE = 1008,
    IDC_TOGGLE = 1009, IDC_QUICK = 1010, IDC_SCAN = 1011, IDC_FILES = 1012,
    IDC_FOLDERS = 1013, IDC_DRIVES = 1014, IDC_LISTMODE = 1015, IDC_STATUS = 1016, IDC_INSTALL = 1017, IDC_UNINSTALL = 1018, IDC_EXTENSIONS = 1019, IDC_BROWSE_FOLDER = 1020, IDC_PARENT = 1021, IDC_ADD_GROUP = 1022, IDC_SELECT_ALL = 1023, IDC_CLEAR_SELECTION = 1024, IDC_BULK_DELETE = 1025, IDC_BULK_GROUP = 1026, IDC_BULK_APPLY = 1027, IDC_BULK_TOGGLE = 1028, IDC_BULK_GROUP_LABEL = 1029, IDC_ABOUT = 1030,
    IDC_ABOUT_GITHUB = 1031, IDC_ABOUT_CLOSE = 1032,
    IDC_PAGE_CONFIG = 1033, IDC_PAGE_LEGACY = 1034,
    IDC_LEGACY_SEARCH = 2201, IDC_LEGACY_FILTER = 2202, IDC_LEGACY_LIST = 2203,
    IDC_LEGACY_DETAILS = 2204, IDC_LEGACY_REFRESH = 2205, IDC_LEGACY_DISABLE = 2206,
    IDC_LEGACY_RESTORE = 2207, IDC_LEGACY_ELEVATE = 2208,
    IDC_LEGACY_NAME = 2209, IDC_LEGACY_EXE = 2210, IDC_LEGACY_ARGS = 2211,
    IDC_LEGACY_BROWSE = 2212, IDC_LEGACY_FILES = 2213, IDC_LEGACY_FOLDERS = 2214,
    IDC_LEGACY_BACKGROUND = 2215, IDC_LEGACY_DRIVES = 2216, IDC_LEGACY_ADD = 2217,
    IDC_LEGACY_EXT_EDIT = 2218, IDC_LEGACY_EXT_APPLY = 2219, IDC_LEGACY_EXT_ADD = 2220
};
// Keep this display version aligned with Package/AppxManifest.xml and the Git tag.
constexpr wchar_t kWinContextVersion[] = L"1.2.0.0";
// Canonical public project URL used by the About window and its launch button.
constexpr wchar_t kWinContextRepository[] = L"https://github.com/Otakukisaragishintaro/WinContext";
HWND g_window{}, g_profiles{}, g_name{}, g_exe{}, g_args{}, g_status{}, g_aboutWindow{};
HWND g_files{}, g_folders{}, g_drives{}, g_listMode{}, g_extensions{}, g_parentGroup{};
HWND g_labelParent{}, g_bulkGroup{}, g_bulkGroupLabel{};
std::vector<std::wstring> g_parentIds, g_bulkParentIds;
HWND g_title{}, g_labelProfiles{}, g_labelName{}, g_labelExe{}, g_labelArgs{}, g_labelScope{}, g_labelExtensions{};
std::vector<ToolProfile> g_items;
int g_selected = -1;
bool g_loading = false;
std::vector<HWND> g_configPageControls, g_legacyPageControls;
bool g_buildingLegacyPage = false;
bool g_legacyPageActive = false;
HWND g_legacySearch{}, g_legacyFilter{}, g_legacyList{}, g_legacyDetails{}, g_legacyStatus{};
HWND g_legacyName{}, g_legacyExe{}, g_legacyArgs{};
HWND g_legacyExtensionEdit{}, g_legacyExtensionAdd{};
HWND g_legacyIntro{}, g_legacySearchLabel{}, g_legacySectionTitle{};
HWND g_legacyNameLabel{}, g_legacyExeLabel{}, g_legacyArgsLabel{}, g_legacyArgsHint{};
HWND g_legacyScopeLabel{}, g_legacyAddHint{};
HWND g_legacyExtensionLabel{}, g_legacyExtensionAddLabel{}, g_legacyExtensionAddHint{};
std::vector<MenuEntry> g_systemEntries;
std::vector<size_t> g_visibleMenuEntryIndices;
MenuInventorySummary g_inventorySummary{};

void Status(const std::wstring& text);

std::wstring GetManagerFolder() {
    wchar_t path[32768]{};
    DWORD n = GetModuleFileNameW(nullptr, path, _countof(path));
    if (!n || n >= _countof(path)) return L".";
    std::wstring value(path, n);
    const size_t slash = value.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : value.substr(0, slash);
}

bool RunPackageScript(const wchar_t* script) {
    const std::wstring folder = GetManagerFolder();
    const std::wstring fullPath = folder + L"\\" + script;
    if (!PathFileExistsW(fullPath.c_str())) {
        MessageBoxW(g_window, (L"找不到安装脚本：\n" + fullPath).c_str(), L"文件缺失", MB_ICONERROR);
        return false;
    }
    std::wstring params = L"-NoProfile -ExecutionPolicy Bypass -File " + QuoteWindowsArgument(fullPath);
    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS;
    info.lpVerb = L"runas";
    info.lpFile = L"powershell.exe";
    info.lpParameters = params.c_str();
    info.lpDirectory = folder.c_str();
    info.nShow = SW_HIDE;
    if (!ShellExecuteExW(&info)) {
        if (GetLastError() != ERROR_CANCELLED)
            MessageBoxW(g_window, L"无法启动安装操作。", L"启动失败", MB_ICONERROR);
        return false;
    }
    Status(L"正在执行安装操作，请稍候……");
    WaitForSingleObject(info.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(info.hProcess, &code);
    CloseHandle(info.hProcess);
    if (code == 0) {
        Status(L"扩展安装操作完成。必要时重新启动资源管理器。");
        return true;
    }
    Status(L"安装操作未成功完成，请检查 Windows 应用部署日志。");
    return false;
}

HWND Control(DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style,
    int x, int y, int w, int h, int id) {
    HWND control = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style,
        x, y, w, h, g_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    if (control && id != IDC_ABOUT && id != IDC_PAGE_CONFIG && id != IDC_PAGE_LEGACY)
        (g_buildingLegacyPage ? g_legacyPageControls : g_configPageControls).push_back(control);
    return control;
}

void LayoutMainWindow(HWND hwnd) {
    if (!hwnd) return;
    RECT client{};
    GetClientRect(hwnd, &client);
    const UINT dpi = GetDpiForWindow(hwnd);
    const auto s = [dpi](int value) { return MulDiv(value, static_cast<int>(dpi ? dpi : 96), 96); };
    const int width = MulDiv(client.right, 96, static_cast<int>(dpi ? dpi : 96));
    const int height = MulDiv(client.bottom, 96, static_cast<int>(dpi ? dpi : 96));
    const int margin = 20;
    const int leftWidth = 310;
    const int rightX = 354;
    const int rightWidth = (std::max)(480, width - rightX - margin);
    const int listHeight = (std::max)(160, height - 306);
    auto move = [&](HWND control, int x, int y, int w, int h) {
        if (control) SetWindowPos(control, nullptr, s(x), s(y), s(w), s(h), SWP_NOZORDER | SWP_NOACTIVATE);
    };
    move(g_title, margin, 14, width - margin * 2 - 390, 28);
    move(GetDlgItem(hwnd, IDC_PAGE_CONFIG), width - margin - 362, 10, 112, 30);
    move(GetDlgItem(hwnd, IDC_PAGE_LEGACY), width - margin - 240, 10, 150, 30);
    move(GetDlgItem(hwnd, IDC_ABOUT), width - margin - 78, 10, 78, 30);
    move(g_labelProfiles, margin, 50, leftWidth, 22);
    move(g_profiles, margin, 76, leftWidth, listHeight);
    move(GetDlgItem(hwnd, IDC_SELECT_ALL), margin, 86 + listHeight, 88, 30);
    move(GetDlgItem(hwnd, IDC_CLEAR_SELECTION), margin + 96, 86 + listHeight, 88, 30);
    move(GetDlgItem(hwnd, IDC_BULK_DELETE), margin + 192, 86 + listHeight, 118, 30);
    move(GetDlgItem(hwnd, IDC_BULK_TOGGLE), margin, 122 + listHeight, 110, 30);
    move(g_bulkGroupLabel, margin, 158 + listHeight + 4, 86, 22);
    move(g_bulkGroup, margin + 88, 158 + listHeight, 142, 148);
    move(GetDlgItem(hwnd, IDC_BULK_APPLY), margin + 238, 158 + listHeight, 72, 30);
    move(g_labelName, rightX, 50, rightWidth, 22);
    move(g_name, rightX, 76, rightWidth, 28);
    move(g_labelExe, rightX, 116, rightWidth, 22);
    move(g_exe, rightX, 142, rightWidth - 184, 28);
    move(GetDlgItem(hwnd, IDC_BROWSE), rightX + rightWidth - 174, 142, 82, 28);
    move(GetDlgItem(hwnd, IDC_BROWSE_FOLDER), rightX + rightWidth - 84, 142, 84, 28);
    move(g_labelArgs, rightX, 184, rightWidth, 34);
    move(g_args, rightX, 220, rightWidth, 54);
    move(g_labelScope, rightX, 286, rightWidth, 22);
    move(g_files, rightX, 312, 70, 26);
    move(g_folders, rightX + 86, 312, 90, 26);
    move(g_drives, rightX + 192, 312, 70, 26);
    move(g_labelExtensions, rightX, 350, rightWidth, 34);
    move(g_extensions, rightX, 386, rightWidth, 28);
    move(g_listMode, rightX, 424, rightWidth, 26);
    move(g_labelParent, rightX, 552, 100, 22);
    move(g_parentGroup, rightX + 104, 548, 280, 180);
    move(GetDlgItem(hwnd, IDC_TOGGLE), rightX, 466, 112, 34);
    move(GetDlgItem(hwnd, IDC_QUICK), rightX + 126, 466, 154, 34);
    move(GetDlgItem(hwnd, IDC_SCAN), rightX + 294, 466, 170, 34);
    move(GetDlgItem(hwnd, IDC_INSTALL), rightX, 510, 154, 34);
    move(GetDlgItem(hwnd, IDC_UNINSTALL), rightX + 166, 510, 116, 34);
    const int bottomY = height - 58;
    move(GetDlgItem(hwnd, IDC_ADD), margin, bottomY, 82, 34);
    move(GetDlgItem(hwnd, IDC_SAVE), margin + 90, bottomY, 100, 34);
    move(GetDlgItem(hwnd, IDC_DELETE), margin + 198, bottomY, 102, 34);
    move(GetDlgItem(hwnd, IDC_ADD_GROUP), margin + 310, bottomY, 110, 34);
    move(g_status, margin, height - 28, width - margin * 2, 22);

    // The classic-menu page uses a dedicated responsive layout. Labels are
    // placed on their own line above the edit controls; the add button sits in
    // its own footer row so it cannot cover or overlap the argument editor.
    const int sectionY = (std::max)(340, height - 340);
    const int listBottom = sectionY - 48;
    const int legacyListHeight = (std::max)(150, listBottom - 116);
    const int legacyListWidth = (std::max)(360, (width - 70) / 2);
    const int legacyDetailsX = margin + legacyListWidth + 20;
    const int legacyDetailsWidth = (std::max)(300, width - legacyDetailsX - margin);
    const int detailsTextHeight = (std::max)(84, legacyListHeight - 62);
    const int extensionRowY = 116 + detailsTextHeight + 6;
    const int actionY = sectionY - 36;
    const int availableWidth = (std::max)(600, width - margin * 2);
    const int nameWidth = (std::max)(250, availableWidth / 3);
    const int exeX = margin + nameWidth + 24;
    const int browseX = width - margin - 90;
    const int exeWidth = (std::max)(160, browseX - exeX - 8);

    move(g_legacyIntro, margin, 48, width - margin * 2, 28);
    move(g_legacySearchLabel, margin, 84, 44, 24);
    move(g_legacySearch, 72, 80, 330, 28);
    move(g_legacyFilter, 418, 80, 230, 180);
    move(g_legacyList, margin, 116, legacyListWidth, legacyListHeight);
    move(g_legacyDetails, legacyDetailsX, 116, legacyDetailsWidth, detailsTextHeight);
    move(g_legacyExtensionLabel, legacyDetailsX, extensionRowY + 2, 88, 22);
    move(g_legacyExtensionEdit, legacyDetailsX + 92, extensionRowY, legacyDetailsWidth - 174, 28);
    move(GetDlgItem(hwnd, IDC_LEGACY_EXT_APPLY), legacyDetailsX + legacyDetailsWidth - 76, extensionRowY, 76, 28);

    move(GetDlgItem(hwnd, IDC_LEGACY_REFRESH), margin, actionY, 100, 30);
    move(GetDlgItem(hwnd, IDC_LEGACY_DISABLE), margin + 112, actionY, 178, 30);
    move(GetDlgItem(hwnd, IDC_LEGACY_RESTORE), margin + 302, actionY, 110, 30);
    move(GetDlgItem(hwnd, IDC_LEGACY_ELEVATE), margin + 424, actionY, 110, 30);

    move(g_legacySectionTitle, margin, sectionY, width - margin * 2, 24);
    move(g_legacyNameLabel, margin, sectionY + 30, nameWidth, 20);
    move(g_legacyName, margin, sectionY + 50, nameWidth, 28);
    move(g_legacyExeLabel, exeX, sectionY + 30, exeWidth + 98, 20);
    move(g_legacyExe, exeX, sectionY + 50, exeWidth, 28);
    move(GetDlgItem(hwnd, IDC_LEGACY_BROWSE), browseX, sectionY + 50, 90, 28);

    move(g_legacyArgsLabel, margin, sectionY + 88, 110, 20);
    move(g_legacyArgsHint, margin + 112, sectionY + 88, width - margin * 2 - 112, 20);
    move(g_legacyArgs, margin, sectionY + 110, width - margin * 2, 30);

    move(g_legacyExtensionAddLabel, margin, sectionY + 148, 260, 20);
    move(g_legacyExtensionAdd, margin, sectionY + 170, 390, 28);
    move(g_legacyExtensionAddHint, margin + 402, sectionY + 174, width - margin * 2 - 402, 22);

    move(g_legacyScopeLabel, margin, sectionY + 210, 90, 22);
    move(GetDlgItem(hwnd, IDC_LEGACY_FILES), margin + 94, sectionY + 208, 76, 28);
    move(GetDlgItem(hwnd, IDC_LEGACY_FOLDERS), margin + 178, sectionY + 208, 92, 28);
    move(GetDlgItem(hwnd, IDC_LEGACY_BACKGROUND), margin + 278, sectionY + 208, 142, 28);
    move(GetDlgItem(hwnd, IDC_LEGACY_DRIVES), margin + 428, sectionY + 208, 76, 28);

    move(g_legacyAddHint, margin, sectionY + 252, width - margin * 2 - 190, 34);
    move(GetDlgItem(hwnd, IDC_LEGACY_ADD), width - margin - 176, sectionY + 250, 176, 36);
    move(g_legacyStatus, margin, height - 28, width - margin * 2, 22);
}

void Status(const std::wstring& text) { SetWindowTextW(g_status, text.c_str()); }

int GroupDepth(const ToolProfile& profile) {
    std::wstring current = profile.parentId;
    std::vector<std::wstring> visited;
    int depth = 0;
    while (!current.empty() && depth < 8) {
        if (std::find(visited.begin(), visited.end(), current) != visited.end()) break;
        visited.push_back(current);
        const auto parent = std::find_if(g_items.begin(), g_items.end(), [&](const ToolProfile& item) {
            return item.id == current && item.action == L"group";
        });
        if (parent == g_items.end()) break;
        current = parent->parentId;
        ++depth;
    }
    return depth;
}

std::wstring GroupDisplayPath(const ToolProfile& group) {
    std::vector<std::wstring> parts;
    const ToolProfile* current = &group;
    std::vector<std::wstring> visited;
    for (size_t depth = 0; current && depth < 8; ++depth) {
        if (std::find(visited.begin(), visited.end(), current->id) != visited.end()) break;
        visited.push_back(current->id);
        parts.push_back(current->name);
        if (current->parentId.empty()) break;
        const auto parent = std::find_if(g_items.begin(), g_items.end(), [&](const ToolProfile& item) {
            return item.id == current->parentId && item.action == L"group";
        });
        current = parent == g_items.end() ? nullptr : &*parent;
    }
    std::wstring result;
    for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
        if (!result.empty()) result += L" / ";
        result += *it;
    }
    return result;
}

void RefreshList() {
    std::vector<int> selectedIndices;
    const LRESULT selectedCount = SendMessageW(g_profiles, LB_GETSELCOUNT, 0, 0);
    if (selectedCount > 0 && selectedCount < 10000) {
        selectedIndices.resize(static_cast<size_t>(selectedCount));
        SendMessageW(g_profiles, LB_GETSELITEMS, selectedCount, reinterpret_cast<LPARAM>(selectedIndices.data()));
    }
    SendMessageW(g_profiles, LB_RESETCONTENT, 0, 0);
    for (const auto& p : g_items) {
        std::wstring label = p.enabled ? L"[启用] " : L"[停用] ";
        if (!p.parentId.empty())
            label += std::wstring(static_cast<size_t>(GroupDepth(p) * 2), L' ') + L"↳ ";
        label += p.name;
        if (p.action != L"group" && !p.executable.empty() &&
            GetFileAttributesW(p.executable.c_str()) == INVALID_FILE_ATTRIBUTES) label += L"（程序不存在）";
        SendMessageW(g_profiles, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
    g_parentIds.clear();
    SendMessageW(g_parentGroup, CB_RESETCONTENT, 0, 0);
    g_bulkParentIds.clear();
    SendMessageW(g_bulkGroup, CB_RESETCONTENT, 0, 0);
    SendMessageW(g_bulkGroup, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"选择目标分组…"));
    g_bulkParentIds.push_back(L"#unchanged#");
    SendMessageW(g_bulkGroup, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"不分组（显示在 WinContext 菜单）"));
    g_bulkParentIds.push_back(L"");
    SendMessageW(g_parentGroup, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"不分组（显示在 WinContext 菜单）"));
    g_parentIds.push_back(L"");
    for (const auto& candidate : g_items) {
        if (candidate.action != L"group") continue;
        const LRESULT bulkIndex = SendMessageW(g_bulkGroup, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GroupDisplayPath(candidate).c_str()));
        if (bulkIndex != CB_ERR && bulkIndex != CB_ERRSPACE) g_bulkParentIds.push_back(candidate.id);
    }
    if (!g_items.empty()) {
        if (g_selected < 0) g_selected = 0;
        if (g_selected >= static_cast<int>(g_items.size())) g_selected = static_cast<int>(g_items.size()) - 1;
        SendMessageW(g_profiles, LB_SETSEL, FALSE, -1);
        for (int index : selectedIndices)
            if (index >= 0 && index < static_cast<int>(g_items.size())) SendMessageW(g_profiles, LB_SETSEL, TRUE, index);
        if (selectedIndices.empty() && g_selected >= 0) SendMessageW(g_profiles, LB_SETSEL, TRUE, g_selected);
        SendMessageW(g_profiles, LB_SETCARETINDEX, g_selected, FALSE);
    } else g_selected = -1;
}

bool IsGroupWithin(const std::wstring& candidateId, const std::wstring& ancestorId) {
    if (candidateId.empty() || ancestorId.empty()) return false;
    std::wstring current = candidateId;
    std::vector<std::wstring> visited;
    for (size_t depth = 0; depth <= g_items.size(); ++depth) {
        if (current == ancestorId) return true;
        if (std::find(visited.begin(), visited.end(), current) != visited.end()) return true;
        visited.push_back(current);
        const auto found = std::find_if(g_items.begin(), g_items.end(), [&](const ToolProfile& item) {
            return item.id == current && item.action == L"group";
        });
        if (found == g_items.end()) return false;
        current = found->parentId;
        if (current.empty()) return false;
    }
    return true;
}

void PopulateParentChoices(const ToolProfile& current) {
    g_parentIds.clear();
    SendMessageW(g_parentGroup, CB_RESETCONTENT, 0, 0);
    SendMessageW(g_parentGroup, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(L"不分组（显示在 WinContext 菜单）"));
    g_parentIds.push_back(L"");
    for (const auto& candidate : g_items) {
        if (candidate.action != L"group") continue;
        if (current.action == L"group" &&
            (candidate.id == current.id || IsGroupWithin(candidate.id, current.id))) continue;
        const LRESULT index = SendMessageW(g_parentGroup, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GroupDisplayPath(candidate).c_str()));
        if (index != CB_ERR && index != CB_ERRSPACE) g_parentIds.push_back(candidate.id);
    }
}

std::wstring BuiltinActionDescription(const ToolProfile& p) {
    if (p.action == L"group") return L"分组容器：不直接启动程序，子菜单由下方配置项组成。";
    if (p.action == L"7z-add-dialog") return L"自动生成：7zG.exe a -ad …（打开添加到压缩包对话框）";
    if (p.action == L"7z-add-7z") return L"自动生成：7z.exe a -t7z …（直接创建 7z 压缩包）";
    if (p.action == L"7z-add-zip") return L"自动生成：7z.exe a -tzip …（直接创建 ZIP 压缩包）";
    if (p.action == L"7z-extract-dialog") return L"自动生成：7zG.exe x -ad …（打开解压对话框）";
    if (p.action == L"7z-extract-here") return L"自动生成：7z.exe x …（解压到当前目录）";
    if (p.action == L"7z-extract-folder") return L"自动生成：7z.exe x -o…（解压到同名文件夹）";
    if (p.action == L"7z-test") return L"自动生成：7z.exe t …（测试压缩包）";
    if (p.action == L"7z-open") return L"自动生成：7zFM.exe <压缩包路径>（在文件管理器中打开）";
    return {};
}

bool IsBuiltinProfile(const ToolProfile& p) {
    return p.action == L"group" || p.action.rfind(L"7z-", 0) == 0;
}

void ShowSelected() {
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) return;
    const auto& p = g_items[g_selected];
    const bool group = p.action == L"group";
    g_loading = true;
    SetWindowTextW(g_name, p.name.c_str());
    SetWindowTextW(g_exe, p.executable.c_str());
    const bool builtin = IsBuiltinProfile(p);
    EnableWindow(g_name, TRUE);
    EnableWindow(g_exe, !group);
    EnableWindow(g_args, !builtin);
    EnableWindow(g_extensions, !group);
    EnableWindow(g_parentGroup, TRUE);
    PopulateParentChoices(p);
    const std::wstring actionDescription = BuiltinActionDescription(p);
    SetWindowTextW(g_args, builtin ? actionDescription.c_str() : p.arguments.c_str());
    EnableWindow(g_args, !builtin);
    EnableWindow(g_listMode, !builtin);
    SetWindowTextW(g_extensions, p.fileExtensions.c_str());
    SendMessageW(g_files, BM_SETCHECK, (p.itemTypes & ProfileFiles) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_folders, BM_SETCHECK, (p.itemTypes & ProfileDirectories) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_drives, BM_SETCHECK, (p.itemTypes & ProfileDrives) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_listMode, BM_SETCHECK, p.passSelectionAsList ? BST_CHECKED : BST_UNCHECKED, 0);

    const bool showExecutable = !group;
    ShowWindow(g_labelExe, showExecutable ? SW_SHOW : SW_HIDE);
    ShowWindow(g_exe, showExecutable ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_window, IDC_BROWSE), showExecutable ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_window, IDC_BROWSE_FOLDER), showExecutable ? SW_SHOW : SW_HIDE);
    const bool showLeafOptions = !group;
    ShowWindow(g_labelArgs, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_args, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_labelScope, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_files, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_folders, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_drives, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_labelExtensions, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_extensions, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_listMode, showLeafOptions ? SW_SHOW : SW_HIDE);
    ShowWindow(g_labelParent, SW_SHOW);
    ShowWindow(g_parentGroup, SW_SHOW);

    LRESULT parentIndex = 0;
    for (size_t i = 0; i < g_parentIds.size(); ++i)
        if (g_parentIds[i] == p.parentId) { parentIndex = static_cast<LRESULT>(i); break; }
    SendMessageW(g_parentGroup, CB_SETCURSEL, parentIndex, 0);
    g_loading = false;
}

bool ReadFields(ToolProfile& p) {
    wchar_t name[512]{}, exe[32768]{}, args[8192]{}, extensions[4096]{};
    GetWindowTextW(g_name, name, _countof(name));
    GetWindowTextW(g_exe, exe, _countof(exe));
    if (!IsBuiltinProfile(p)) GetWindowTextW(g_args, args, _countof(args));
    GetWindowTextW(g_extensions, extensions, _countof(extensions));
    p.name = name;
    const bool group = p.action == L"group";
    p.executable = group ? L"" : std::wstring(exe);
    if (!IsBuiltinProfile(p)) p.arguments = args;
    p.fileExtensions = group ? L"" : std::wstring(extensions);
    p.itemTypes = 0;
    if (!group) {
        if (SendMessageW(g_files, BM_GETCHECK, 0, 0) == BST_CHECKED) p.itemTypes |= ProfileFiles;
        if (SendMessageW(g_folders, BM_GETCHECK, 0, 0) == BST_CHECKED) p.itemTypes |= ProfileDirectories;
        if (SendMessageW(g_drives, BM_GETCHECK, 0, 0) == BST_CHECKED) p.itemTypes |= ProfileDrives;
    }
    p.passSelectionAsList = !group && SendMessageW(g_listMode, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const LRESULT parentSelection = SendMessageW(g_parentGroup, CB_GETCURSEL, 0, 0);
    if (parentSelection < 0 || parentSelection >= static_cast<LRESULT>(g_parentIds.size())) {
        MessageBoxW(g_window, L"请选择有效的所属分组。", L"分组无效", MB_ICONWARNING);
        return false;
    }
    p.parentId = g_parentIds[static_cast<size_t>(parentSelection)];
    if (group && !p.parentId.empty() && IsGroupWithin(p.parentId, p.id)) {
        MessageBoxW(g_window, L"不能将分组放入自身或自己的下级分组中。", L"分组层级冲突", MB_ICONWARNING);
        return false;
    }
    if (group) {
        if (p.name.empty()) {
            MessageBoxW(g_window, L"请填写分组名称。", L"信息不完整", MB_ICONWARNING);
            return false;
        }
        return true;
    }
    if (p.name.empty() || p.executable.empty() || p.itemTypes == 0) {
        MessageBoxW(g_window, L"请填写菜单名称、程序路径，并至少选择一种生效范围。", L"信息不完整", MB_ICONWARNING);
        return false;
    }
    if (!PathFileExistsW(p.executable.c_str())) {
        MessageBoxW(g_window, L"所选程序不存在，请检查 EXE 路径。", L"程序路径无效", MB_ICONWARNING);
        return false;
    }
    if (p.arguments.find(L"\n") != std::wstring::npos || p.arguments.find(L"\r") != std::wstring::npos) {
        MessageBoxW(g_window, L"参数模板不能包含换行符。", L"参数无效", MB_ICONWARNING);
        return false;
    }
    if (p.passSelectionAsList && p.arguments.find(L"{selected_list}") == std::wstring::npos) {
        MessageBoxW(g_window, L"启用多选列表模式时，参数模板必须包含 {selected_list}。", L"多选参数未配置", MB_ICONWARNING);
        return false;
    }
    return true;
}

bool Persist() {
    if (!SaveProfiles(g_items)) {
        MessageBoxW(g_window, L"保存配置失败。请检查用户配置目录是否可写。", L"保存失败", MB_ICONERROR);
        Status(L"保存失败");
        return false;
    }
    RefreshList();
    if (g_selected >= 0 && g_selected < static_cast<int>(g_items.size())) {
        SendMessageW(g_profiles, LB_SETSEL, TRUE, g_selected);
        ShowSelected(); // Restore the saved parent selection after rebuilding the combo box.
    }
    Status(L"配置已保存。若资源管理器菜单未更新，请重新打开文件夹或重启资源管理器。");
    return true;
}

void AddProfile() {
    ToolProfile p;
    p.id = L"custom-" + std::to_wstring(GetTickCount64());
    p.name = L"新菜单项";
    p.arguments = L"{selected}";
    p.itemTypes = ProfileFiles | ProfileDirectories;
    if (g_selected >= 0 && g_selected < static_cast<int>(g_items.size()) &&
        g_items[g_selected].action == L"group")
        p.parentId = g_items[g_selected].id;
    g_items.push_back(p);
    g_selected = static_cast<int>(g_items.size()) - 1;
    RefreshList();
    ShowSelected();
    SetFocus(g_name);
    SendMessageW(g_name, EM_SETSEL, 0, -1);
}

void AddGroup() {
    int slot = -1;
    for (int i = 0; i < 16; ++i) {
        const std::wstring id = L"user-group-slot-" + std::to_wstring(i);
        const bool used = std::any_of(g_items.begin(), g_items.end(), [&](const ToolProfile& p) {
            return p.id == id && p.action == L"group";
        });
        if (!used) { slot = i; break; }
    }
    if (slot < 0) {
        MessageBoxW(g_window, L"最多支持 16 个用户自定义分组。删除不再使用的分组后即可创建新的分组。", L"分组数量已达上限", MB_ICONINFORMATION);
        return;
    }
    ToolProfile group;
    group.id = L"user-group-slot-" + std::to_wstring(slot);
    group.name = L"新建分组";
    group.action = L"group";
    group.enabled = true;
    g_items.push_back(std::move(group));
    g_selected = static_cast<int>(g_items.size()) - 1;
    if (Persist()) ShowSelected();
}

std::vector<int> SelectedProfileIndices() {
    const LRESULT count = SendMessageW(g_profiles, LB_GETSELCOUNT, 0, 0);
    if (count <= 0 || count > static_cast<LRESULT>(g_items.size())) return {};
    std::vector<int> indices(static_cast<size_t>(count));
    SendMessageW(g_profiles, LB_GETSELITEMS, count, reinterpret_cast<LPARAM>(indices.data()));
    return indices;
}

void SelectAllProfiles() { SendMessageW(g_profiles, LB_SETSEL, TRUE, -1); }
void ClearProfileSelection() { SendMessageW(g_profiles, LB_SETSEL, FALSE, -1); }

void ApplyBulkGroup() {
    const auto indices = SelectedProfileIndices();
    const LRESULT choice = SendMessageW(g_bulkGroup, CB_GETCURSEL, 0, 0);
    if (indices.empty() || choice <= 0 || choice >= static_cast<LRESULT>(g_bulkParentIds.size())) {
        Status(L"请先多选菜单项，再选择目标分组。");
        return;
    }
    const std::wstring targetId = g_bulkParentIds[static_cast<size_t>(choice)];
    size_t moved = 0, skipped = 0;
    for (int index : indices) {
        if (index < 0 || index >= static_cast<int>(g_items.size())) continue;
        auto& item = g_items[index];
        if (item.action == L"group" && !targetId.empty() &&
            (item.id == targetId || IsGroupWithin(targetId, item.id))) {
            ++skipped;
            continue;
        }
        item.parentId = targetId;
        ++moved;
    }
    if (moved == 0) {
        Status(L"所选分组会造成循环嵌套，未应用更改。");
        return;
    }
    g_selected = indices.front();
    Persist();
    ClearProfileSelection();
    for (int index : indices) SendMessageW(g_profiles, LB_SETSEL, TRUE, index);
    Status(L"已移动 " + std::to_wstring(moved) + L" 项；跳过 " +
        std::to_wstring(skipped) + L" 个会造成循环嵌套的分组。");
}

void DeleteSelectedProfiles() {
    const auto indices = SelectedProfileIndices();
    if (indices.empty()) return;
    if (MessageBoxW(g_window, (L"确定删除选中的 " + std::to_wstring(indices.size()) + L" 个配置项吗？\n\n删除分组时，其子菜单项会保留并移回独立菜单。不会卸载或删除目标软件。\n\n分组容器本身不能被移动到其他分组。" ).c_str(), L"批量删除菜单配置", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    std::vector<bool> remove(g_items.size(), false);
    for (int index : indices) if (index >= 0 && index < static_cast<int>(remove.size())) remove[static_cast<size_t>(index)] = true;
    std::vector<std::wstring> removedGroups;
    for (size_t i=0;i<g_items.size();++i) if (remove[i] && g_items[i].action == L"group") removedGroups.push_back(g_items[i].id);
    for (auto& item : g_items)
        if (std::find(removedGroups.begin(), removedGroups.end(), item.parentId) != removedGroups.end()) item.parentId.clear();
    std::vector<ToolProfile> kept;
    kept.reserve(g_items.size());
    for (size_t i=0;i<g_items.size();++i) if (!remove[i]) kept.push_back(std::move(g_items[i]));
    g_items = std::move(kept);
    g_selected = g_items.empty() ? -1 : 0;
    ClearProfileSelection();
    Persist();
    if (g_selected >= 0) ShowSelected();
}

void ToggleSelectedProfiles() {
    const auto indices = SelectedProfileIndices();
    if (indices.empty()) return;
    bool shouldEnable = false;
    for (int index : indices) if (index >= 0 && index < static_cast<int>(g_items.size()) && !g_items[index].enabled) shouldEnable = true;
    for (int index : indices) if (index >= 0 && index < static_cast<int>(g_items.size())) g_items[index].enabled = shouldEnable;
    g_selected = indices.front();
    Persist();
    ClearProfileSelection();
    for (int index : indices) if (index < static_cast<int>(g_items.size())) SendMessageW(g_profiles, LB_SETSEL, TRUE, index);
    Status(shouldEnable ? L"已批量启用所选菜单项。" : L"已批量停用所选菜单项。");
}

void SaveSelected() {
    const auto selected = SelectedProfileIndices();
    if (selected.size() > 1) {
        Status(L"当前为多选状态。请使用左侧批量分组、批量启停或批量删除；单项编辑请只选择一个菜单项。");
        return;
    }
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) { AddProfile(); return; }
    ToolProfile updated = g_items[g_selected];
    if (!ReadFields(updated)) return;
    g_items[g_selected] = std::move(updated);
    Persist();
}

void DeleteSelected() {
    if (SelectedProfileIndices().size() > 1) { DeleteSelectedProfiles(); return; }
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) return;
    const std::wstring prompt = L"确定删除 WinContext 配置项“" + g_items[g_selected].name +
        L"”吗？\n\n这只会删除 WinContext 保存的配置，不会卸载或删除目标软件。";
    if (MessageBoxW(g_window, prompt.c_str(), L"删除菜单配置", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    const std::wstring removedId = g_items[g_selected].id;
    if (g_items[g_selected].action == L"group") {
        for (auto& item : g_items)
            if (item.parentId == removedId) item.parentId.clear(); // Preserve children as standalone commands.
    }
    g_items.erase(g_items.begin() + g_selected);
    --g_selected;
    Persist();
    ShowSelected();
}

void ToggleSelected() {
    if (SelectedProfileIndices().size() > 1) { ToggleSelectedProfiles(); return; }
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) return;
    g_items[g_selected].enabled = !g_items[g_selected].enabled;
    Persist();
    ShowSelected();
}

bool IsKnownLockHunterExecutable(const std::wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    const std::wstring filename = slash == std::wstring::npos ? path : path.substr(slash + 1);
    return _wcsicmp(filename.c_str(), L"LockHunter.exe") == 0 ||
        _wcsicmp(filename.c_str(), L"LockHunter64.exe") == 0 ||
        _wcsicmp(filename.c_str(), L"LockHunterPortable.exe") == 0;
}

void ApplyDetectedProgramDefaults(const std::wstring& executable) {
    if (!IsKnownLockHunterExecutable(executable)) return;
    if (g_selected >= 0 && g_selected < static_cast<int>(g_items.size()) &&
        IsBuiltinProfile(g_items[g_selected])) {
        Status(L"已识别 LockHunter。请先点击“添加”创建自定义菜单项，再浏览选择 LockHunter EXE，以自动填写配置。");
        return;
    }

    // Portable copies are not registered in the uninstall registry. Selecting
    // the actual LockHunter executable is enough to configure a usable profile.
    SetWindowTextW(g_name, L"使用 LockHunter 检查占用");
    SetWindowTextW(g_args, L"{selected}");
    SetWindowTextW(g_extensions, L"");
    SendMessageW(g_files, BM_SETCHECK, BST_CHECKED, 0);
    SendMessageW(g_folders, BM_SETCHECK, BST_CHECKED, 0);
    SendMessageW(g_drives, BM_SETCHECK, BST_CHECKED, 0);
    SendMessageW(g_listMode, BM_SETCHECK, BST_UNCHECKED, 0);
    Status(L"已识别 LockHunter（包括便携版）：已自动填写菜单名称、参数和适用范围；点击“保存修改”即可。");
}

void BrowseExecutable() {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return;
    COMDLG_FILTERSPEC filter{ L"应用程序 (*.exe)", L"*.exe" };
    dialog->SetFileTypes(1, &filter);
    dialog->SetTitle(L"选择程序 EXE；选择 LockHunter.exe / LockHunter64.exe 可自动适配便携版");
    dialog->SetOptions(FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);
    if (SUCCEEDED(dialog->Show(g_window))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                const std::wstring selectedPath(path);
                SetWindowTextW(g_exe, selectedPath.c_str());
                ApplyDetectedProgramDefaults(selectedPath);
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dialog->Release();
}
void BrowseLockHunterFolder() {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return;
    dialog->SetTitle(L"选择 LockHunter 便携版所在文件夹");
    dialog->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    if (SUCCEEDED(dialog->Show(g_window))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR folder = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &folder))) {
                const std::wstring directory(folder);
                const wchar_t* candidates[] = {
                    L"LockHunter64.exe", L"LockHunter.exe", L"LockHunterPortable.exe"
                };
                std::wstring executable;
                for (const auto* candidate : candidates) {
                    std::wstring path = directory;
                    if (!path.empty() && path.back() != L'\\' && path.back() != L'/') path += L'\\';
                    path += candidate;
                    if (PathFileExistsW(path.c_str())) { executable = std::move(path); break; }
                }
                if (!executable.empty()) {
                    SetWindowTextW(g_exe, executable.c_str());
                    ApplyDetectedProgramDefaults(executable);
                } else {
                    MessageBoxW(g_window,
                        L"所选文件夹中没有找到 LockHunter64.exe、LockHunter.exe 或 LockHunterPortable.exe。请确认选择的是包含主程序 EXE 的目录。",
                        L"未找到 LockHunter", MB_ICONINFORMATION);
                }
                CoTaskMemFree(folder);
            }
            item->Release();
        }
    }
    dialog->Release();
}


std::wstring EnvPath(const wchar_t* variable, const wchar_t* suffix) {
    wchar_t root[32768]{};
    DWORD n = GetEnvironmentVariableW(variable, root, _countof(root));
    if (!n || n >= _countof(root)) return {};
    return std::wstring(root) + suffix;
}

bool ContainsInsensitive(std::wstring value, const std::wstring& needle) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
    std::wstring target = needle;
    std::transform(target.begin(), target.end(), target.begin(), [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
    return value.find(target) != std::wstring::npos;
}

std::wstring ReadRegistryString(HKEY hive, const std::wstring& keyPath, const wchar_t* valueName, REGSAM view) {
    HKEY key{};
    if (RegOpenKeyExW(hive, keyPath.c_str(), 0, KEY_READ | view, &key) != ERROR_SUCCESS) return {};
    wchar_t buffer[4096]{};
    DWORD bytes = sizeof(buffer);
    DWORD type = 0;
    const LONG result = RegQueryValueExW(key, valueName, nullptr, &type, reinterpret_cast<BYTE*>(buffer), &bytes);
    RegCloseKey(key);
    if (result != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) return {};
    if (type == REG_EXPAND_SZ) {
        wchar_t expanded[4096]{};
        if (ExpandEnvironmentStringsW(buffer, expanded, _countof(expanded)) > 0) return expanded;
    }
    return buffer;
}

std::vector<std::wstring> FindUninstallLocations(bool zstandardEdition) {
    std::vector<std::wstring> paths;
    const wchar_t* uninstallRoot = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall";
    const REGSAM views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    const HKEY hives[] = { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
    for (HKEY hive : hives) {
        for (REGSAM view : views) {
            HKEY root{};
            if (RegOpenKeyExW(hive, uninstallRoot, 0, KEY_READ | view, &root) != ERROR_SUCCESS) continue;
            for (DWORD i = 0; i < 4096; ++i) {
                wchar_t subkey[512]{};
                DWORD length = _countof(subkey);
                const LONG result = RegEnumKeyExW(root, i, subkey, &length, nullptr, nullptr, nullptr, nullptr);
                if (result == ERROR_NO_MORE_ITEMS) break;
                if (result != ERROR_SUCCESS) continue;
                const std::wstring full = std::wstring(uninstallRoot) + L"\\" + subkey;
                const std::wstring display = ReadRegistryString(hive, full, L"DisplayName", view);
                if (zstandardEdition) {
                    if (!ContainsInsensitive(display, L"7-zip zs")) continue;
                } else {
                    if (!ContainsInsensitive(display, L"7-zip") || ContainsInsensitive(display, L"7-zip zs")) continue;
                }
                std::wstring install = ReadRegistryString(hive, full, L"InstallLocation", view);
                if (install.empty()) continue;
                while (!install.empty() && (install.back() == L'\\' || install.back() == L'/')) install.pop_back();
                const std::wstring executable = install + L"\\7zG.exe";
                if (PathFileExistsW(executable.c_str())) paths.push_back(executable);
            }
            RegCloseKey(root);
        }
    }
    return paths;
}

bool AddPreset(const std::wstring& id, const std::wstring& name, const std::wstring& exe, DWORD types) {
    if (exe.empty() || !PathFileExistsW(exe.c_str())) return false;
    for (const auto& p : g_items) {
        if (_wcsicmp(p.executable.c_str(), exe.c_str()) == 0 && p.name == name) return false;
    }
    ToolProfile p;
    p.id = id; p.name = name; p.executable = exe;
    p.arguments = L"{selected}";
    p.itemTypes = types;
    g_items.push_back(std::move(p));
    return true;
}

bool AddSevenZipPreset(const std::wstring& idPrefix, const std::wstring& name,
    const std::vector<std::wstring>& candidates, DWORD itemTypes,
    bool& added, std::wstring& warnings) {
    std::vector<std::wstring> valid;
    for (const auto& candidate : candidates) {
        if (candidate.empty() || !PathFileExistsW(candidate.c_str())) continue;
        if (std::none_of(valid.begin(), valid.end(), [&](const std::wstring& v) { return _wcsicmp(v.c_str(), candidate.c_str()) == 0; }))
            valid.push_back(candidate);
    }
    if (valid.size() > 1) {
        warnings += name + L"：检测到多个安装位置，请使用手动选择明确指定版本。\n";
        return false;
    }
    if (valid.empty()) return false;

    const std::wstring& exe = valid.front();
    const bool exists = std::any_of(g_items.begin(), g_items.end(), [&](const ToolProfile& p) {
        return p.action == L"group" && p.id.rfind(idPrefix + L"group-", 0) == 0 && p.name == name;
    });
    if (exists) return false;

    ToolProfile group;
    group.id = idPrefix + L"group-" + std::to_wstring(GetTickCount64());
    group.name = name;
    // A group is a pure menu container. Every action stores its own executable.
    group.executable.clear();
    group.action = L"group";
    group.itemTypes = itemTypes;
    g_items.push_back(group);

    struct ActionPreset { const wchar_t* suffix; const wchar_t* title; const wchar_t* action; DWORD types; const wchar_t* extensions; };
    const wchar_t* standardArchives = L".7z;.zip;.rar;.tar;.gz;.bz2;.xz;.wim;.iso;.cab;.arj;.z;.lz;.lzma;.lzh;.chm;.rpm;.deb;.vhd;.vhdx;.001";
    const wchar_t* zsArchives = L".7z;.zip;.rar;.tar;.gz;.bz2;.xz;.wim;.iso;.cab;.arj;.z;.lz;.lzma;.lzh;.chm;.rpm;.deb;.vhd;.vhdx;.001;.zst;.tzst";
    const wchar_t* archiveExtensions = (name == L"7-Zip ZS") ? zsArchives : standardArchives;
    const ActionPreset actions[] = {
        { L"add-dialog", L"添加到压缩包…", L"7z-add-dialog", ProfileFiles | ProfileDirectories, L"" },
        { L"add7z", L"添加到“文件名.7z”", L"7z-add-7z", ProfileFiles | ProfileDirectories, L"" },
        { L"addzip", L"压缩为“文件名.zip”", L"7z-add-zip", ProfileFiles | ProfileDirectories, L"" },
        { L"extract-dialog", L"解压文件…", L"7z-extract-dialog", ProfileFiles, archiveExtensions },
        { L"extract-here", L"解压到此处", L"7z-extract-here", ProfileFiles, archiveExtensions },
        { L"extract-folder", L"解压到“文件名”文件夹", L"7z-extract-folder", ProfileFiles, archiveExtensions },
        { L"test", L"测试压缩包", L"7z-test", ProfileFiles, archiveExtensions },
        { L"open", L"打开压缩包", L"7z-open", ProfileFiles, archiveExtensions }
    };
    for (const auto& action : actions) {
        ToolProfile child;
        child.id = group.id + L"-" + action.suffix;
        child.parentId = group.id;
        child.name = action.title;
        child.executable = GetSevenZipActionExecutable(exe, action.action);
        child.action = action.action;
        child.itemTypes = action.types;
        child.fileExtensions = action.extensions;
        g_items.push_back(std::move(child));
    }
    added = true;
    return true;
}

bool AddSingleDetectedPreset(const std::wstring& idPrefix, const std::wstring& name,
    const std::vector<std::wstring>& candidates, DWORD itemTypes,
    bool& added, std::wstring& warnings) {
    std::vector<std::wstring> valid;
    for (const auto& candidate : candidates) {
        if (candidate.empty() || !PathFileExistsW(candidate.c_str())) continue;
        const bool duplicate = std::any_of(valid.begin(), valid.end(),
            [&](const std::wstring& current) { return _wcsicmp(current.c_str(), candidate.c_str()) == 0; });
        if (!duplicate) valid.push_back(candidate);
    }
    if (valid.size() > 1) {
        warnings += name + L"：检测到多个安装位置，请使用手动浏览选择要使用的版本。\n";
        return false;
    }
    if (valid.size() == 1) {
        const bool result = AddPreset(idPrefix + std::to_wstring(GetTickCount64()), name, valid.front(), itemTypes);
        added |= result;
        return result;
    }
    return false;
}

void QuickAdd() {
    const auto originalItems = g_items;
    // Remove only the exact legacy one-click 7-Zip launcher profiles created by
    // the previous WinContext preset; leave user-created profiles untouched.
    g_items.erase(std::remove_if(g_items.begin(), g_items.end(), [](const ToolProfile& p) {
        const bool old7z = p.id.rfind(L"preset-7zip-", 0) == 0 && p.name == L"7-Zip 打开";
        const bool oldZs = p.id.rfind(L"preset-7zipzs-", 0) == 0 && p.name == L"7-Zip ZS 打开";
        return old7z || oldZs;
    }), g_items.end());
    const size_t originalCount = g_items.size();
    bool added = false;
    const DWORD common = ProfileFiles | ProfileDirectories;
    std::wstring warnings;

    std::vector<std::wstring> sevenZipPaths = {
        EnvPath(L"ProgramFiles", L"\\7-Zip\\7zG.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\7-Zip\\7zG.exe")
    };
    const auto registeredSevenZip = FindUninstallLocations(false);
    sevenZipPaths.insert(sevenZipPaths.end(), registeredSevenZip.begin(), registeredSevenZip.end());
    AddSevenZipPreset(L"preset-7zip-", L"7-Zip", sevenZipPaths, common, added, warnings);

    std::vector<std::wstring> zsPaths = {
        EnvPath(L"ProgramFiles", L"\\7-Zip-ZS\\7zG.exe"),
        EnvPath(L"ProgramFiles", L"\\7-Zip ZS\\7zG.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\7-Zip-ZS\\7zG.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\7-Zip ZS\\7zG.exe")
    };
    const auto registeredZs = FindUninstallLocations(true);
    zsPaths.insert(zsPaths.end(), registeredZs.begin(), registeredZs.end());
    AddSevenZipPreset(L"preset-7zipzs-", L"7-Zip ZS", zsPaths, common, added, warnings);

    std::vector<std::wstring> lockHunterPaths = {
        EnvPath(L"ProgramFiles", L"\\LockHunter\\LockHunter64.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\LockHunter\\LockHunter64.exe")
    };
    AddSingleDetectedPreset(L"preset-lockhunter-", L"使用 LockHunter 检查占用",
        lockHunterPaths, common | ProfileDrives, added, warnings);

    if (added) {
        std::wstring summary = L"即将添加以下右键菜单配置：\n\n";
        for (size_t i = originalCount; i < g_items.size(); ++i) {
            const auto& p = g_items[i];
            std::wstring scope;
            if (p.itemTypes & ProfileFiles) scope += L"文件 ";
            if (p.itemTypes & ProfileDirectories) scope += L"文件夹 ";
            if (p.itemTypes & ProfileDrives) scope += L"磁盘 ";
            const std::wstring parameterInfo = IsBuiltinProfile(p)
                ? BuiltinActionDescription(p) : (L"参数：" + p.arguments);
            summary += p.name + L"\n" + p.executable + L"\n" + parameterInfo +
                L"\n生效范围：" + scope + L"\n\n";
        }
        summary += L"确认保存这些配置，并安装 / 更新 WinContext 资源管理器扩展吗？";
        if (MessageBoxW(g_window, summary.c_str(), L"确认一键配置", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            if (Persist()) {
                RunPackageScript(L"Install-Release.ps1");
            } else {
                g_items = originalItems;
                g_selected = g_items.empty() ? -1 : static_cast<int>(g_items.size()) - 1;
                RefreshList();
                if (g_selected >= 0) ShowSelected();
            }
        } else {
            g_items = originalItems;
            g_selected = g_items.empty() ? -1 : static_cast<int>(g_items.size()) - 1;
            RefreshList();
            if (g_selected >= 0) ShowSelected();
            Status(L"已取消一键配置，未保存新菜单项。");
        }
    } else if (warnings.empty()) {
        if (g_items.size() != originalItems.size()) {
            if (Persist()) RunPackageScript(L"Install-Release.ps1");
            else g_items = originalItems;
        } else MessageBoxW(g_window,
            L"没有新增配置。可能未检测到安装，也可能这些软件已经添加。\n\n如果软件安装在自定义目录，请使用“添加 / 浏览”手动选择 EXE。",
            L"没有新增配置", MB_ICONINFORMATION);
    }
    if (!warnings.empty())
        MessageBoxW(g_window, warnings.c_str(), L"发现多个安装位置", MB_ICONINFORMATION);
}

// The classic-menu page is deliberately separate from modern WinContext
// profiles. It inventories registry-backed legacy verbs/handlers and supports
// reversible quarantine plus creation of new classic shell verbs.
std::wstring LegacyEntryLabel(const MenuEntry& entry) {
    std::wstring label = entry.disabled ? L"[已隔离] " : L"";
    label += entry.hive + (entry.registryView == KEY_WOW64_32KEY ? L" [32位] " : L" [64位] ");
    label += entry.context + L" / " + entry.displayName;
    if (!entry.fileExtensions.empty()) label += L" [" + entry.fileExtensions + L"]";
    else if (!entry.appliesTo.empty()) label += L" [AppliesTo]";
    if (entry.managedByWinContext) label = L"[WinContext] " + label;
    return label;
}

bool LegacyEntryMatchesFilter(const MenuEntry& entry, int filter) {
    switch (filter) {
    case 1: return !entry.disabled;
    case 2: return entry.disabled;
    case 3: return entry.registryType.find(L"传统") != std::wstring::npos;
    case 4: return entry.registryType.find(L"COM") != std::wstring::npos ||
                   entry.registryType.find(L"处理器") != std::wstring::npos;
    case 5: return !entry.canDisable;
    case 6: return entry.managedByWinContext;
    default: return true;
    }
}

void ShowLegacySelectionDetails();

void UpdateLegacyList() {
    if (!g_legacyList) return;
    wchar_t queryBuffer[1024]{};
    if (g_legacySearch) GetWindowTextW(g_legacySearch, queryBuffer, _countof(queryBuffer));
    const std::wstring query(queryBuffer);
    const LRESULT selectedFilter = SendMessageW(g_legacyFilter, CB_GETCURSEL, 0, 0);
    const int filter = selectedFilter == CB_ERR ? 0 : static_cast<int>(selectedFilter);
    SendMessageW(g_legacyList, LB_RESETCONTENT, 0, 0);
    g_visibleMenuEntryIndices.clear();
    for (size_t i = 0; i < g_systemEntries.size(); ++i) {
        const auto& entry = g_systemEntries[i];
        if (!LegacyEntryMatchesFilter(entry, filter)) continue;
        if (!query.empty() &&
            !ContainsInsensitive(entry.displayName, query) &&
            !ContainsInsensitive(entry.command, query) &&
            !ContainsInsensitive(entry.parentPath, query) &&
            !ContainsInsensitive(entry.context, query) &&
            !ContainsInsensitive(entry.registryType, query) &&
            !ContainsInsensitive(entry.hive, query) &&
            !ContainsInsensitive(entry.appliesTo, query) &&
            !ContainsInsensitive(entry.fileExtensions, query)) continue;
        const std::wstring label = LegacyEntryLabel(entry);
        SendMessageW(g_legacyList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        g_visibleMenuEntryIndices.push_back(i);
    }
    if (g_visibleMenuEntryIndices.empty())
        SendMessageW(g_legacyList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"（没有符合筛选条件的菜单项）"));
    SendMessageW(g_legacyList, LB_SETCURSEL, g_visibleMenuEntryIndices.empty() ? -1 : 0, 0);
    ShowLegacySelectionDetails();
}

int SelectedMenuEntry() {
    if (!g_legacyList) return -1;
    const LRESULT row = SendMessageW(g_legacyList, LB_GETCURSEL, 0, 0);
    if (row == LB_ERR || row < 0 || row >= static_cast<LRESULT>(g_visibleMenuEntryIndices.size())) return -1;
    return static_cast<int>(g_visibleMenuEntryIndices[static_cast<size_t>(row)]);
}

void ShowLegacySelectionDetails() {
    if (!g_legacyDetails) return;
    const int index = SelectedMenuEntry();
    if (index < 0 || index >= static_cast<int>(g_systemEntries.size())) {
        SetWindowTextW(g_legacyDetails,
            L"选择左侧的传统菜单项以查看注册来源、菜单类型和执行命令。\r\n\r\n"
            L"注意：Windows 11 的新版菜单、打包应用扩展和部分第三方 Shell 扩展不一定使用传统注册表动词。"
            L"此页面会显示可识别的注册来源，不会对无法安全识别的项目执行删除。");
        EnableWindow(GetDlgItem(g_window, IDC_LEGACY_DISABLE), FALSE);
        EnableWindow(GetDlgItem(g_window, IDC_LEGACY_RESTORE), FALSE);
        SetWindowTextW(g_legacyExtensionEdit, L"");
        EnableWindow(g_legacyExtensionEdit, FALSE);
        EnableWindow(GetDlgItem(g_window, IDC_LEGACY_EXT_APPLY), FALSE);
        return;
    }
    const auto& entry = g_systemEntries[static_cast<size_t>(index)];
    std::wstring detail;
    detail += L"菜单名称： " + entry.displayName + L"\r\n";
    detail += L"注册类型： " + entry.registryType + L"\r\n";
    detail += L"上下文： " + entry.context + L"\r\n";
    detail += L"注册表位置： " + entry.hive + (entry.registryView == KEY_WOW64_32KEY ? L"（32 位视图）" : L"（64 位视图）") + L"\r\n";
    detail += L"父级路径： " + entry.parentPath + L"\r\n";
    detail += L"键名称： " + entry.keyName + L"\r\n";
    detail += L"状态： " + std::wstring(entry.disabled ? L"已由 WinContext 隔离，可恢复" : L"当前注册有效") + L"\r\n";
    detail += L"管理能力： " + std::wstring(entry.canDisable ? L"支持备份后隔离 / 恢复" : L"只读（不执行修改）") + L"\r\n";
    detail += L"WinContext 创建： " + std::wstring(entry.managedByWinContext ? L"是" : L"否") + L"\r\n";
    if (entry.appliesTo.empty()) {
        detail += L"文件后缀限制：不限\r\n";
    } else if (entry.extensionFilterSimple) {
        detail += L"文件后缀限制： " + entry.fileExtensions + L"\r\n";
    } else {
        detail += L"高级 AppliesTo 条件： " + entry.appliesTo + L"\r\n";
    }
    detail += L"图标： " + (entry.icon.empty() ? L"（未指定）" : entry.icon) + L"\r\n";
    detail += L"命令 / COM 标识：\r\n" + (entry.command.empty() ? L"（未发现 command 或处理器值）" : entry.command);
    SetWindowTextW(g_legacyDetails, detail.c_str());
    SetWindowTextW(g_legacyExtensionEdit,
        (entry.extensionFilterSimple ? entry.fileExtensions : entry.appliesTo).c_str());
    EnableWindow(g_legacyExtensionEdit, !entry.disabled && entry.canEditExtensionFilter);
    EnableWindow(GetDlgItem(g_window, IDC_LEGACY_EXT_APPLY), !entry.disabled && entry.canEditExtensionFilter);
    EnableWindow(GetDlgItem(g_window, IDC_LEGACY_DISABLE), !entry.disabled && entry.canDisable);
    EnableWindow(GetDlgItem(g_window, IDC_LEGACY_RESTORE), entry.disabled);
}

void RefreshMenuInventory() {
    if (!g_legacyList) return;
    EnumerateMenuEntries(g_systemEntries, &g_inventorySummary);
    UpdateLegacyList();
    std::wstring status = L"已读取 " + std::to_wstring(g_inventorySummary.entryCount) +
        L" 个可识别的传统注册项（包含 HKCU/HKLM、32/64 位视图）。";
    if (g_inventorySummary.truncated)
        status += L" 已达到 20,000 项安全上限，请缩小范围后再次扫描。";
    status += L" 现代打包扩展和部分私有 COM 提供程序不在通用注册表清单范围内。";
    SetWindowTextW(g_legacyStatus, status.c_str());
}

void DisableSelectedMenuEntry() {
    const int index = SelectedMenuEntry();
    if (index < 0 || index >= static_cast<int>(g_systemEntries.size())) return;
    const auto& entry = g_systemEntries[static_cast<size_t>(index)];
    if (entry.disabled || !entry.canDisable) {
        MessageBoxW(g_window, L"该项目已隔离或属于只读注册类型。", L"无法修改", MB_ICONINFORMATION);
        return;
    }
    const std::wstring prompt = L"确定从“" + entry.context + L"”中隔离“" + entry.displayName +
        L"”吗？\r\n\r\nWinContext 会先备份完整的菜单注册表子树，再移除这个上下文对应的注册项。"
        L"不会卸载目标软件，不会注销共享 COM 类，也不会删除 DLL / EXE。此操作可恢复。";
    if (MessageBoxW(g_window, prompt.c_str(), L"备份后隔离传统菜单", MB_YESNO | MB_ICONWARNING) != IDYES) return;
    std::wstring error;
    if (!SetMenuEntryDisabled(entry, true, error)) {
        MessageBoxW(g_window, error.c_str(), L"无法隔离菜单项", MB_ICONWARNING);
        return;
    }
    RefreshMenuInventory();
}

void RestoreSelectedMenuEntry() {
    const int index = SelectedMenuEntry();
    if (index < 0 || index >= static_cast<int>(g_systemEntries.size())) return;
    const auto& entry = g_systemEntries[static_cast<size_t>(index)];
    if (!entry.disabled) return;
    std::wstring error;
    if (!SetMenuEntryDisabled(entry, false, error)) {
        MessageBoxW(g_window, error.c_str(), L"恢复失败", MB_ICONWARNING);
        return;
    }
    RefreshMenuInventory();
}

void ApplyLegacyExtensionFilter() {
    const int index = SelectedMenuEntry();
    if (index < 0 || index >= static_cast<int>(g_systemEntries.size())) return;
    const MenuEntry selected = g_systemEntries[static_cast<size_t>(index)];
    if (!selected.canEditExtensionFilter || selected.disabled) {
        MessageBoxW(g_window, L"该项目不支持直接修改 AppliesTo 条件。COM 处理器和只读菜单不能在这里编辑。", L"无法修改", MB_ICONINFORMATION);
        return;
    }
    wchar_t value[4096]{};
    GetWindowTextW(g_legacyExtensionEdit, value, _countof(value));
    std::wstring error;
    if (!UpdateLegacyMenuEntryExtensionFilter(selected, value, error)) {
        MessageBoxW(g_window, error.c_str(), L"无法保存文件后缀限制", MB_ICONWARNING);
        return;
    }
    RefreshMenuInventory();
    for (size_t row = 0; row < g_visibleMenuEntryIndices.size(); ++row) {
        const auto& candidate = g_systemEntries[g_visibleMenuEntryIndices[row]];
        if (candidate.hive == selected.hive && candidate.parentPath == selected.parentPath &&
            candidate.keyName == selected.keyName && candidate.registryView == selected.registryView) {
            SendMessageW(g_legacyList, LB_SETCURSEL, static_cast<WPARAM>(row), 0);
            ShowLegacySelectionDetails();
            break;
        }
    }
    SetWindowTextW(g_legacyStatus, L"文件后缀限制已保存；Explorer 已收到关联变更通知。");
}

void ReopenManagerElevated() {
    wchar_t path[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, path, _countof(path));
    if (!n || n >= _countof(path)) return;
    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS;
    info.lpVerb = L"runas";
    info.lpFile = path;
    info.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&info)) {
        if (GetLastError() != ERROR_CANCELLED)
            MessageBoxW(g_window, L"无法以管理员身份重新打开 WinContext。", L"启动失败", MB_ICONERROR);
        return;
    }
    if (info.hProcess) CloseHandle(info.hProcess);
}

void BrowseLegacyExecutable() {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return;
    COMDLG_FILTERSPEC filter{ L"应用程序 (*.exe)", L"*.exe" };
    dialog->SetFileTypes(1, &filter);
    dialog->SetTitle(L"选择要添加到传统右键菜单的程序 EXE");
    dialog->SetOptions(FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);
    if (SUCCEEDED(dialog->Show(g_window))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR selected = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &selected))) {
                SetWindowTextW(g_legacyExe, selected);
                CoTaskMemFree(selected);
            }
            item->Release();
        }
    }
    dialog->Release();
}

void AddLegacyMenuFromPage() {
    wchar_t name[512]{}, executable[32768]{}, arguments[8192]{}, fileExtensions[4096]{};
    GetWindowTextW(g_legacyName, name, _countof(name));
    GetWindowTextW(g_legacyExe, executable, _countof(executable));
    GetWindowTextW(g_legacyArgs, arguments, _countof(arguments));
    GetWindowTextW(g_legacyExtensionAdd, fileExtensions, _countof(fileExtensions));
    LegacyMenuSpec spec;
    spec.name = name;
    spec.executable = executable;
    spec.arguments = arguments[0] ? arguments : L"{selected}";
    spec.fileExtensions = fileExtensions;
    spec.itemScopes = 0;
    if (SendMessageW(GetDlgItem(g_window, IDC_LEGACY_FILES), BM_GETCHECK, 0, 0) == BST_CHECKED) spec.itemScopes |= LegacyScopeFiles;
    if (SendMessageW(GetDlgItem(g_window, IDC_LEGACY_FOLDERS), BM_GETCHECK, 0, 0) == BST_CHECKED) spec.itemScopes |= LegacyScopeFolders;
    if (SendMessageW(GetDlgItem(g_window, IDC_LEGACY_BACKGROUND), BM_GETCHECK, 0, 0) == BST_CHECKED) spec.itemScopes |= LegacyScopeDirectoryBackground;
    if (SendMessageW(GetDlgItem(g_window, IDC_LEGACY_DRIVES), BM_GETCHECK, 0, 0) == BST_CHECKED) spec.itemScopes |= LegacyScopeDrives;
    std::vector<MenuEntry> created;
    std::wstring error;
    if (!AddLegacyMenuEntry(spec, created, error)) {
        MessageBoxW(g_window, error.c_str(), L"无法创建传统菜单项", MB_ICONWARNING);
        return;
    }
    SetWindowTextW(g_legacyName, L"");
    SetWindowTextW(g_legacyArgs, L"{selected}");
    SetWindowTextW(g_legacyExtensionAdd, L"");
    RefreshMenuInventory();
    for (size_t row = 0; row < g_visibleMenuEntryIndices.size(); ++row) {
        const auto& candidate = g_systemEntries[g_visibleMenuEntryIndices[row]];
        const bool found = std::any_of(created.begin(), created.end(), [&](const MenuEntry& item) {
            return item.parentPath == candidate.parentPath && item.keyName == candidate.keyName;
        });
        if (found) {
            SendMessageW(g_legacyList, LB_SETCURSEL, static_cast<WPARAM>(row), 0);
            ShowLegacySelectionDetails();
            break;
        }
    }
    MessageBoxW(g_window,
        L"传统右键菜单项已添加。Windows 11 通常会将这类旧式 Shell 菜单显示在“显示更多选项”中。\r\n\r\n"
        L"如果添加了多个适用范围，同一个菜单名称会分别注册到对应的文件、文件夹、文件夹空白处或磁盘上下文。",
        L"添加成功", MB_ICONINFORMATION);
}

void ShowMainPage(bool legacy) {
    g_legacyPageActive = legacy;
    for (HWND control : g_configPageControls) ShowWindow(control, legacy ? SW_HIDE : SW_SHOW);
    for (HWND control : g_legacyPageControls) ShowWindow(control, legacy ? SW_SHOW : SW_HIDE);
    if (legacy) {
        RefreshMenuInventory();
        SetFocus(g_legacySearch);
    } else {
        SetFocus(g_profiles);
    }
    InvalidateRect(g_window, nullptr, TRUE);
}

void ScanSystemMenus() { ShowMainPage(true); }

LRESULT CALLBACK AboutProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        const auto font = reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT));
        auto add = [&](const wchar_t* cls, const wchar_t* text, DWORD style,
            int x, int y, int width, int height, int id) {
            HWND control = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                x, y, width, height, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                GetModuleHandleW(nullptr), nullptr);
            if (control) SendMessageW(control, WM_SETFONT, font, TRUE);
            return control;
        };
        add(L"STATIC", L"WinContext", SS_LEFT, 24, 22, 360, 30, 0);
        add(L"STATIC", (std::wstring(L"版本：") + kWinContextVersion).c_str(),
            SS_LEFT, 24, 58, 360, 24, 0);
        add(L"STATIC", L"Windows 11 右键菜单扩展管理器", SS_LEFT, 24, 88, 360, 24, 0);
        add(L"STATIC", L"源码许可：WNCAL 1.0（非商业署名）", SS_LEFT, 24, 118, 360, 24, 0);
        add(L"STATIC", L"GitHub：", SS_LEFT, 24, 154, 70, 24, 0);
        add(L"STATIC", kWinContextRepository, SS_LEFT | SS_NOPREFIX,
            92, 154, 330, 24, 0);
        add(L"BUTTON", L"打开 GitHub 仓库", BS_PUSHBUTTON | WS_TABSTOP,
            24, 202, 150, 32, IDC_ABOUT_GITHUB);
        add(L"BUTTON", L"关闭", BS_DEFPUSHBUTTON | WS_TABSTOP,
            328, 202, 94, 32, IDC_ABOUT_CLOSE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDC_ABOUT_GITHUB) {
            ShellExecuteW(hwnd, L"open", kWinContextRepository, nullptr, nullptr, SW_SHOWNORMAL);
            return 0;
        }
        if (LOWORD(wp) == IDC_ABOUT_CLOSE) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (g_aboutWindow == hwnd) g_aboutWindow = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void ShowAbout() {
    if (g_aboutWindow && IsWindow(g_aboutWindow)) {
        ShowWindow(g_aboutWindow, SW_SHOW);
        SetForegroundWindow(g_aboutWindow);
        return;
    }
    WNDCLASSW wc{};
    wc.lpfnWndProc = AboutProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"WinContextAboutWindow";
    RegisterClassW(&wc);
    g_aboutWindow = CreateWindowExW(WS_EX_DLGMODALFRAME, wc.lpszClassName,
        L"关于 WinContext", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 470, 292, g_window, nullptr, wc.hInstance, nullptr);
    if (!g_aboutWindow) return;
    RECT owner{}, dialog{};
    GetWindowRect(g_window, &owner);
    GetWindowRect(g_aboutWindow, &dialog);
    const int x = owner.left + ((owner.right - owner.left) - (dialog.right - dialog.left)) / 2;
    const int y = owner.top + ((owner.bottom - owner.top) - (dialog.bottom - dialog.top)) / 2;
    SetWindowPos(g_aboutWindow, HWND_TOP, x, y, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
    UpdateWindow(g_aboutWindow);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_window = hwnd;
        Control(0, L"BUTTON", L"新版菜单配置", BS_PUSHBUTTON | WS_TABSTOP, 740, 10, 112, 30, IDC_PAGE_CONFIG);
        Control(0, L"BUTTON", L"旧版右键菜单", BS_PUSHBUTTON | WS_TABSTOP, 862, 10, 150, 30, IDC_PAGE_LEGACY);
        Control(0, L"BUTTON", L"关于", BS_PUSHBUTTON | WS_TABSTOP, 1020, 10, 78, 30, IDC_ABOUT);
        g_title = Control(0, L"STATIC", L"WinContext — Windows 11 新版菜单配置", SS_LEFT, 20, 14, 700, 28, 0);
        g_labelProfiles = Control(0, L"STATIC", L"我的菜单项", SS_LEFT, 20, 50, 310, 22, 0);
        g_profiles = Control(WS_EX_CLIENTEDGE, L"LISTBOX", L"", LBS_NOTIFY | LBS_EXTENDEDSEL | WS_VSCROLL | WS_TABSTOP, 20, 76, 310, 500, IDC_PROFILES);
        Control(0, L"BUTTON", L"全选", BS_PUSHBUTTON | WS_TABSTOP, 20, 670, 88, 30, IDC_SELECT_ALL);
        Control(0, L"BUTTON", L"取消选择", BS_PUSHBUTTON | WS_TABSTOP, 116, 670, 88, 30, IDC_CLEAR_SELECTION);
        Control(0, L"BUTTON", L"批量删除", BS_PUSHBUTTON | WS_TABSTOP, 212, 670, 118, 30, IDC_BULK_DELETE);
        Control(0, L"BUTTON", L"批量启用 / 停用", BS_PUSHBUTTON | WS_TABSTOP, 20, 706, 110, 30, IDC_BULK_TOGGLE);
        g_bulkGroupLabel = Control(0, L"STATIC", L"批量所属分组", SS_LEFT, 20, 738, 86, 22, IDC_BULK_GROUP_LABEL);
        g_bulkGroup = Control(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 108, 738, 142, 148, IDC_BULK_GROUP);
        Control(0, L"BUTTON", L"应用分组", BS_PUSHBUTTON | WS_TABSTOP, 258, 706, 72, 30, IDC_BULK_APPLY);
        g_labelName = Control(0, L"STATIC", L"菜单显示名称", SS_LEFT, 354, 50, 700, 22, 0);
        g_name = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 354, 76, 700, 28, IDC_NAME);
        g_labelExe = Control(0, L"STATIC", L"目标 EXE 路径", SS_LEFT, 354, 116, 700, 22, 0);
        g_exe = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 354, 142, 606, 28, IDC_EXE);
        Control(0, L"BUTTON", L"选 EXE…", BS_PUSHBUTTON | WS_TABSTOP, 880, 142, 82, 28, IDC_BROWSE);
        Control(0, L"BUTTON", L"选目录…", BS_PUSHBUTTON | WS_TABSTOP, 970, 142, 84, 28, IDC_BROWSE_FOLDER);
        g_labelArgs = Control(0, L"STATIC", L"启动参数模板 / 内置操作说明（支持 {selected}、{selected_list}、{directory}、{filename}、{extension}）", SS_LEFT | SS_NOPREFIX, 354, 184, 700, 34, 0);
        g_args = Control(WS_EX_CLIENTEDGE, L"EDIT", L"{selected}", ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, 354, 220, 700, 54, IDC_ARGS);
        g_labelScope = Control(0, L"STATIC", L"生效范围", SS_LEFT, 354, 286, 700, 22, 0);
        g_files = Control(0, L"BUTTON", L"文件", BS_AUTOCHECKBOX | WS_TABSTOP, 354, 312, 70, 26, IDC_FILES);
        g_folders = Control(0, L"BUTTON", L"文件夹", BS_AUTOCHECKBOX | WS_TABSTOP, 440, 312, 90, 26, IDC_FOLDERS);
        g_drives = Control(0, L"BUTTON", L"磁盘", BS_AUTOCHECKBOX | WS_TABSTOP, 546, 312, 70, 26, IDC_DRIVES);
        g_labelExtensions = Control(0, L"STATIC", L"文件后缀限制（可选；留空表示所有文件；用分号分隔，例如 .zip;.7z;.tar.gz）", SS_LEFT, 354, 350, 700, 34, 0);
        g_labelParent = Control(0, L"STATIC", L"所属分组", SS_LEFT, 354, 552, 90, 22, 0);
        g_parentGroup = Control(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 458, 548, 280, 180, IDC_PARENT);
        g_extensions = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 354, 386, 700, 28, IDC_EXTENSIONS);
        g_listMode = Control(0, L"BUTTON", L"将多选路径作为一个参数列表传递（需使用 {selected_list}）", BS_AUTOCHECKBOX | WS_TABSTOP, 354, 424, 700, 26, IDC_LISTMODE);
        Control(0, L"BUTTON", L"添加", BS_PUSHBUTTON | WS_TABSTOP, 20, 620, 82, 34, IDC_ADD);
        Control(0, L"BUTTON", L"保存修改", BS_DEFPUSHBUTTON | WS_TABSTOP, 110, 620, 100, 34, IDC_SAVE);
        Control(0, L"BUTTON", L"删除配置", BS_PUSHBUTTON | WS_TABSTOP, 218, 620, 102, 34, IDC_DELETE);
        Control(0, L"BUTTON", L"新建分组", BS_PUSHBUTTON | WS_TABSTOP, 330, 620, 110, 34, IDC_ADD_GROUP);
        Control(0, L"BUTTON", L"启用 / 停用", BS_PUSHBUTTON | WS_TABSTOP, 354, 466, 112, 34, IDC_TOGGLE);
        Control(0, L"BUTTON", L"一键配置常用软件", BS_PUSHBUTTON | WS_TABSTOP, 480, 466, 154, 34, IDC_QUICK);
        Control(0, L"BUTTON", L"管理旧版右键菜单 →", BS_PUSHBUTTON | WS_TABSTOP, 648, 466, 170, 34, IDC_SCAN);
        Control(0, L"BUTTON", L"安装 / 更新扩展", BS_PUSHBUTTON | WS_TABSTOP, 354, 510, 154, 34, IDC_INSTALL);
        Control(0, L"BUTTON", L"卸载扩展", BS_PUSHBUTTON | WS_TABSTOP, 520, 510, 116, 34, IDC_UNINSTALL);
        g_status = Control(0, L"STATIC", L"正在读取配置…", SS_LEFT, 20, 700, 1100, 22, IDC_STATUS);

        // Create a second control set in the same top-level window. The legacy
        // page is laid out as a searchable inventory followed by a clearly
        // labelled add form; labels never share the edit controls' row.
        g_buildingLegacyPage = true;
        g_legacyIntro = Control(0, L"STATIC",
            L"管理传统右键菜单（通常显示在“显示更多选项”中）。选择左侧条目查看来源和命令；无法安全识别的项目仅供查看。",
            SS_LEFT | SS_NOPREFIX, 20, 48, 1100, 28, 0);
        g_legacySearchLabel = Control(0, L"STATIC", L"搜索菜单", SS_LEFT, 20, 84, 48, 24, 0);
        g_legacySearch = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 72, 80, 330, 28, IDC_LEGACY_SEARCH);
        g_legacyFilter = Control(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 418, 80, 230, 180, IDC_LEGACY_FILTER);
        const wchar_t* legacyFilters[] = { L"全部注册项", L"当前有效", L"已隔离", L"传统 Shell 命令", L"COM 处理器", L"只读项目", L"WinContext 添加" };
        for (const auto* filter : legacyFilters) SendMessageW(g_legacyFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(filter));
        SendMessageW(g_legacyFilter, CB_SETCURSEL, 0, 0);
        g_legacyList = Control(WS_EX_CLIENTEDGE, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP, 20, 116, 450, 250, IDC_LEGACY_LIST);
        g_legacyDetails = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP, 490, 116, 640, 190, IDC_LEGACY_DETAILS);
        g_legacyExtensionLabel = Control(0, L"STATIC", L"文件后缀 / AQS", SS_LEFT, 490, 314, 88, 22, 0);
        g_legacyExtensionEdit = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 582, 310, 470, 28, IDC_LEGACY_EXT_EDIT);
        Control(0, L"BUTTON", L"保存限制", BS_PUSHBUTTON | WS_TABSTOP, 1056, 310, 76, 28, IDC_LEGACY_EXT_APPLY);
        Control(0, L"BUTTON", L"刷新扫描", BS_PUSHBUTTON | WS_TABSTOP, 20, 376, 100, 30, IDC_LEGACY_REFRESH);
        Control(0, L"BUTTON", L"隔离所选项（可恢复）", BS_PUSHBUTTON | WS_TABSTOP, 132, 376, 178, 30, IDC_LEGACY_DISABLE);
        Control(0, L"BUTTON", L"恢复所选项", BS_PUSHBUTTON | WS_TABSTOP, 322, 376, 110, 30, IDC_LEGACY_RESTORE);
        Control(0, L"BUTTON", L"管理员模式", BS_PUSHBUTTON | WS_TABSTOP, 444, 376, 110, 30, IDC_LEGACY_ELEVATE);

        g_legacySectionTitle = Control(0, L"STATIC", L"新增传统右键菜单项", SS_LEFT, 20, 440, 1100, 24, 0);
        g_legacyNameLabel = Control(0, L"STATIC", L"菜单显示名称", SS_LEFT, 20, 470, 320, 20, 0);
        g_legacyName = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 20, 490, 320, 28, IDC_LEGACY_NAME);
        g_legacyExeLabel = Control(0, L"STATIC", L"目标程序（EXE 完整路径）", SS_LEFT, 364, 470, 600, 20, 0);
        g_legacyExe = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 364, 490, 600, 28, IDC_LEGACY_EXE);
        Control(0, L"BUTTON", L"浏览…", BS_PUSHBUTTON | WS_TABSTOP, 980, 490, 90, 28, IDC_LEGACY_BROWSE);

        g_legacyArgsLabel = Control(0, L"STATIC", L"启动参数模板", SS_LEFT, 20, 530, 110, 20, 0);
        g_legacyArgsHint = Control(0, L"STATIC",
            L"{selected} = 单个选中路径；{selected_list} = 多选路径列表；文件夹空白处的 {selected} = 当前目录",
            SS_LEFT | SS_NOPREFIX, 136, 530, 930, 20, 0);
        g_legacyArgs = Control(WS_EX_CLIENTEDGE, L"EDIT", L"{selected}", ES_AUTOHSCROLL | WS_TABSTOP, 20, 552, 1050, 30, IDC_LEGACY_ARGS);

        g_legacyExtensionAddLabel = Control(0, L"STATIC", L"文件后缀限制（留空表示不限）", SS_LEFT, 20, 590, 260, 20, 0);
        g_legacyExtensionAdd = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 20, 612, 390, 28, IDC_LEGACY_EXT_ADD);
        g_legacyExtensionAddHint = Control(0, L"STATIC", L"示例：.zip;.7z；也可填写 System.FileExtension:= 等 AQS 条件。仅对“文件右键”范围生效。", SS_LEFT | SS_NOPREFIX, 424, 616, 650, 22, 0);
        g_legacyScopeLabel = Control(0, L"STATIC", L"菜单出现位置", SS_LEFT, 20, 654, 90, 22, 0);
        Control(0, L"BUTTON", L"文件右键", BS_AUTOCHECKBOX | WS_TABSTOP, 114, 652, 94, 28, IDC_LEGACY_FILES);
        Control(0, L"BUTTON", L"文件夹右键", BS_AUTOCHECKBOX | WS_TABSTOP, 216, 652, 112, 28, IDC_LEGACY_FOLDERS);
        Control(0, L"BUTTON", L"文件夹空白处", BS_AUTOCHECKBOX | WS_TABSTOP, 336, 652, 142, 28, IDC_LEGACY_BACKGROUND);
        Control(0, L"BUTTON", L"磁盘右键", BS_AUTOCHECKBOX | WS_TABSTOP, 486, 652, 94, 28, IDC_LEGACY_DRIVES);

        g_legacyAddHint = Control(0, L"STATIC",
            L"新项目只写入当前用户注册表；创建后可在上方列表中搜索、隔离或恢复。",
            SS_LEFT | SS_NOPREFIX, 20, 632, 850, 32, 0);
        Control(0, L"BUTTON", L"添加到旧版菜单", BS_DEFPUSHBUTTON | WS_TABSTOP, 900, 630, 170, 36, IDC_LEGACY_ADD);
        g_legacyStatus = Control(0, L"STATIC", L"切换到本页后扫描当前系统的传统菜单注册项。", SS_LEFT, 20, 704, 1100, 22, 0);
        g_buildingLegacyPage = false;

        LayoutMainWindow(hwnd);
        SendMessageW(g_files, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(g_folders, BM_SETCHECK, BST_CHECKED, 0);
        LoadProfiles(g_items);
        RefreshList();
        if (g_selected >= 0) ShowSelected();
        SendMessageW(GetDlgItem(g_window, IDC_LEGACY_FILES), BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(GetDlgItem(g_window, IDC_LEGACY_FOLDERS), BM_SETCHECK, BST_CHECKED, 0);
        ShowMainPage(false);
        Status(L"编辑新版菜单配置后点击“保存修改”；旧版菜单请切换到上方“旧版右键菜单”页面。");
        return 0;
    }
    case WM_SIZE:
        LayoutMainWindow(hwnd);
        return 0;
    case WM_GETMINMAXINFO: {
        auto* limits = reinterpret_cast<MINMAXINFO*>(lp);
        if (limits) {
            const UINT dpi = GetDpiForWindow(hwnd);
            const int scale = static_cast<int>(dpi ? dpi : 96);
            limits->ptMinTrackSize.x = MulDiv(980, scale, 96);
            limits->ptMinTrackSize.y = MulDiv(740, scale, 96);
        }
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_PROFILES:
            if (HIWORD(wp) == LBN_SELCHANGE) {
                const auto selected = SelectedProfileIndices();
                if (selected.size() == 1) { g_selected = selected.front(); ShowSelected(); }
                else if (selected.size() > 1) {
                    g_selected = selected.front();
                    EnableWindow(g_name, FALSE); EnableWindow(g_exe, FALSE); EnableWindow(g_args, FALSE);
                    EnableWindow(g_extensions, FALSE); EnableWindow(g_parentGroup, FALSE);
                    Status(L"已选择 " + std::to_wstring(selected.size()) + L" 个菜单项。可批量更改所属分组、启用 / 停用或删除；单项编辑请只保留一个选择。");
                } else { EnableWindow(g_name, TRUE); EnableWindow(g_exe, TRUE); EnableWindow(g_args, TRUE); EnableWindow(g_extensions, TRUE); EnableWindow(g_parentGroup, TRUE); }
            }
            return 0;
        case IDC_ABOUT: ShowAbout(); return 0;
        case IDC_PAGE_CONFIG: ShowMainPage(false); return 0;
        case IDC_PAGE_LEGACY: ShowMainPage(true); return 0;
        case IDC_LEGACY_SEARCH: if (HIWORD(wp) == EN_CHANGE) UpdateLegacyList(); return 0;
        case IDC_LEGACY_FILTER: if (HIWORD(wp) == CBN_SELCHANGE) UpdateLegacyList(); return 0;
        case IDC_LEGACY_LIST: if (HIWORD(wp) == LBN_SELCHANGE) ShowLegacySelectionDetails(); return 0;
        case IDC_LEGACY_REFRESH: RefreshMenuInventory(); return 0;
        case IDC_LEGACY_DISABLE: DisableSelectedMenuEntry(); return 0;
        case IDC_LEGACY_EXT_APPLY: ApplyLegacyExtensionFilter(); return 0;
        case IDC_LEGACY_RESTORE: RestoreSelectedMenuEntry(); return 0;
        case IDC_LEGACY_ELEVATE: ReopenManagerElevated(); return 0;
        case IDC_LEGACY_BROWSE: BrowseLegacyExecutable(); return 0;
        case IDC_LEGACY_ADD: AddLegacyMenuFromPage(); return 0;
        case IDC_BROWSE: BrowseExecutable(); return 0;
        case IDC_BROWSE_FOLDER: BrowseLockHunterFolder(); return 0;
        case IDC_ADD: AddProfile(); return 0;
        case IDC_ADD_GROUP: AddGroup(); return 0;
        case IDC_SELECT_ALL: SelectAllProfiles(); return 0;
        case IDC_CLEAR_SELECTION: ClearProfileSelection(); EnableWindow(g_name, TRUE); EnableWindow(g_exe, TRUE); EnableWindow(g_args, TRUE); EnableWindow(g_extensions, TRUE); EnableWindow(g_parentGroup, TRUE); return 0;
        case IDC_BULK_DELETE: DeleteSelectedProfiles(); return 0;
        case IDC_BULK_GROUP: return 0;
        case IDC_BULK_APPLY: ApplyBulkGroup(); return 0;
        case IDC_BULK_TOGGLE: ToggleSelectedProfiles(); return 0;
        case IDC_SAVE: SaveSelected(); return 0;
        case IDC_DELETE: DeleteSelected(); return 0;
        case IDC_TOGGLE: ToggleSelected(); return 0;
        case IDC_QUICK: QuickAdd(); return 0;
        case IDC_SCAN: ScanSystemMenus(); return 0;
        case IDC_INSTALL: RunPackageScript(L"Install-Release.ps1"); return 0;
        case IDC_UNINSTALL:
            if (MessageBoxW(g_window, L"确定卸载 WinContext 资源管理器扩展吗？\n\n不会删除已配置的第三方软件，也会保留 WinContext 配置文件。", L"确认卸载", MB_YESNO | MB_ICONQUESTION) == IDYES) RunPackageScript(L"Uninstall-Release.ps1");
            return 0;
        }
        break;
    case WM_DESTROY:
        if (g_aboutWindow && IsWindow(g_aboutWindow)) DestroyWindow(g_aboutWindow);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&controls);
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"WinContextManagerWindow";
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassW(&wc);
    HWND window = CreateWindowExW(0, wc.lpszClassName, L"WinContext 管理器",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 820,
        nullptr, nullptr, instance, nullptr);
    if (!window) { CoUninitialize(); return 1; }
    ShowWindow(window, show);
    UpdateWindow(window);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    CoUninitialize();
    return static_cast<int>(msg.wParam);
}
