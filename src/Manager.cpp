#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include "Config.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {
enum : int {
    IDC_PROFILES = 1001, IDC_NAME = 1002, IDC_EXE = 1003, IDC_ARGS = 1004,
    IDC_BROWSE = 1005, IDC_ADD = 1006, IDC_SAVE = 1007, IDC_DELETE = 1008,
    IDC_TOGGLE = 1009, IDC_QUICK = 1010, IDC_SCAN = 1011, IDC_FILES = 1012,
    IDC_FOLDERS = 1013, IDC_DRIVES = 1014, IDC_LISTMODE = 1015, IDC_STATUS = 1016, IDC_INSTALL = 1017, IDC_UNINSTALL = 1018
};
HWND g_window{}, g_profiles{}, g_name{}, g_exe{}, g_args{}, g_status{};
HWND g_files{}, g_folders{}, g_drives{}, g_listMode{};
std::vector<ToolProfile> g_items;
int g_selected = -1;
bool g_loading = false;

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
    return control;
}

void Status(const std::wstring& text) { SetWindowTextW(g_status, text.c_str()); }

void RefreshList() {
    SendMessageW(g_profiles, LB_RESETCONTENT, 0, 0);
    for (const auto& p : g_items) {
        std::wstring label = p.enabled ? L"[启用] " : L"[停用] ";
        label += p.name;
        if (GetFileAttributesW(p.executable.c_str()) == INVALID_FILE_ATTRIBUTES) label += L"（程序不存在）";
        SendMessageW(g_profiles, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
    if (!g_items.empty()) {
        if (g_selected < 0) g_selected = 0;
        if (g_selected >= static_cast<int>(g_items.size())) g_selected = static_cast<int>(g_items.size()) - 1;
        SendMessageW(g_profiles, LB_SETCURSEL, g_selected, 0);
    } else g_selected = -1;
}

void ShowSelected() {
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) return;
    const auto& p = g_items[g_selected];
    g_loading = true;
    SetWindowTextW(g_name, p.name.c_str());
    SetWindowTextW(g_exe, p.executable.c_str());
    SetWindowTextW(g_args, p.arguments.c_str());
    SendMessageW(g_files, BM_SETCHECK, (p.itemTypes & ProfileFiles) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_folders, BM_SETCHECK, (p.itemTypes & ProfileDirectories) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_drives, BM_SETCHECK, (p.itemTypes & ProfileDrives) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_listMode, BM_SETCHECK, p.passSelectionAsList ? BST_CHECKED : BST_UNCHECKED, 0);
    g_loading = false;
}

bool ReadFields(ToolProfile& p) {
    wchar_t name[512]{}, exe[32768]{}, args[8192]{};
    GetWindowTextW(g_name, name, _countof(name));
    GetWindowTextW(g_exe, exe, _countof(exe));
    GetWindowTextW(g_args, args, _countof(args));
    p.name = name; p.executable = exe; p.arguments = args;
    p.itemTypes = 0;
    if (SendMessageW(g_files, BM_GETCHECK, 0, 0) == BST_CHECKED) p.itemTypes |= ProfileFiles;
    if (SendMessageW(g_folders, BM_GETCHECK, 0, 0) == BST_CHECKED) p.itemTypes |= ProfileDirectories;
    if (SendMessageW(g_drives, BM_GETCHECK, 0, 0) == BST_CHECKED) p.itemTypes |= ProfileDrives;
    p.passSelectionAsList = SendMessageW(g_listMode, BM_GETCHECK, 0, 0) == BST_CHECKED;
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

void Persist() {
    if (!SaveProfiles(g_items)) {
        MessageBoxW(g_window, L"保存配置失败。请检查用户配置目录是否可写。", L"保存失败", MB_ICONERROR);
        Status(L"保存失败");
        return;
    }
    RefreshList();
    Status(L"配置已保存。若资源管理器菜单未更新，请重新打开文件夹或重启资源管理器。");
}

void AddProfile() {
    ToolProfile p;
    p.id = L"custom-" + std::to_wstring(GetTickCount64());
    p.name = L"新菜单项";
    p.arguments = L"{selected}";
    p.itemTypes = ProfileFiles | ProfileDirectories;
    g_items.push_back(p);
    g_selected = static_cast<int>(g_items.size()) - 1;
    RefreshList();
    ShowSelected();
    SetFocus(g_name);
    SendMessageW(g_name, EM_SETSEL, 0, -1);
}

void SaveSelected() {
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) { AddProfile(); return; }
    ToolProfile updated = g_items[g_selected];
    if (!ReadFields(updated)) return;
    g_items[g_selected] = std::move(updated);
    Persist();
}

void DeleteSelected() {
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) return;
    const std::wstring prompt = L"确定删除 WinContext 配置项“" + g_items[g_selected].name +
        L"”吗？\n\n这只会删除 WinContext 保存的配置，不会卸载或删除目标软件。";
    if (MessageBoxW(g_window, prompt.c_str(), L"删除菜单配置", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    g_items.erase(g_items.begin() + g_selected);
    --g_selected;
    Persist();
    ShowSelected();
}

void ToggleSelected() {
    if (g_selected < 0 || g_selected >= static_cast<int>(g_items.size())) return;
    g_items[g_selected].enabled = !g_items[g_selected].enabled;
    Persist();
    ShowSelected();
}

void BrowseExecutable() {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return;
    COMDLG_FILTERSPEC filter{ L"应用程序 (*.exe)", L"*.exe" };
    dialog->SetFileTypes(1, &filter);
    dialog->SetTitle(L"选择要添加到右键菜单的程序");
    dialog->SetOptions(FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);
    if (SUCCEEDED(dialog->Show(g_window))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                SetWindowTextW(g_exe, path);
                CoTaskMemFree(path);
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

void QuickAdd() {
    bool added = false;
    const DWORD common = ProfileFiles | ProfileDirectories;
    std::vector<std::wstring> sevenZipPaths = {
        EnvPath(L"ProgramFiles", L"\\7-Zip\\7zFM.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\7-Zip\\7zFM.exe")
    };
    for (const auto& path : sevenZipPaths)
        added |= AddPreset(L"preset-7zip-" + std::to_wstring(g_items.size()), L"7-Zip 打开", path, common);

    std::vector<std::wstring> zsPaths = {
        EnvPath(L"ProgramFiles", L"\\7-Zip-ZS\\7zFM.exe"),
        EnvPath(L"ProgramFiles", L"\\7-Zip ZS\\7zFM.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\7-Zip-ZS\\7zFM.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\7-Zip ZS\\7zFM.exe")
    };
    for (const auto& path : zsPaths)
        added |= AddPreset(L"preset-7zipzs-" + std::to_wstring(g_items.size()), L"7-Zip ZS 打开", path, common);

    std::vector<std::wstring> lockHunterPaths = {
        EnvPath(L"ProgramFiles", L"\\LockHunter\\LockHunter64.exe"),
        EnvPath(L"ProgramFiles(x86)", L"\\LockHunter\\LockHunter64.exe")
    };
    for (const auto& path : lockHunterPaths)
        added |= AddPreset(L"preset-lockhunter-" + std::to_wstring(g_items.size()),
            L"使用 LockHunter 检查占用", path, common | ProfileDrives);

    if (added) {
        Persist();
        Status(L"已添加检测到的常用软件。请检查路径和参数后再使用。");
    } else {
        MessageBoxW(g_window,
            L"没有检测到尚未添加的 7-Zip、7-Zip ZS 或 LockHunter 默认安装路径。\n\n如果软件安装在自定义目录，请使用“添加 / 浏览”手动选择 EXE。",
            L"未发现可添加的软件", MB_ICONINFORMATION);
    }
}

void ScanRegistryKey(HKEY hive, const wchar_t* hiveName, const wchar_t* keyPath,
    const wchar_t* context, std::vector<std::wstring>& rows) {
    HKEY key{};
    if (RegOpenKeyExW(hive, keyPath, 0, KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS) return;
    for (DWORD index = 0; index < 512; ++index) {
        wchar_t subkey[512]{};
        DWORD length = _countof(subkey);
        const LONG result = RegEnumKeyExW(key, index, subkey, &length, nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        HKEY child{};
        if (RegOpenKeyExW(key, subkey, 0, KEY_READ | KEY_WOW64_64KEY, &child) != ERROR_SUCCESS) continue;
        wchar_t display[1024]{};
        DWORD bytes = sizeof(display);
        DWORD type = 0;
        RegQueryValueExW(child, nullptr, nullptr, &type, reinterpret_cast<BYTE*>(display), &bytes);
        std::wstring row = L"[";
        row += hiveName; row += L"] "; row += context; row += L" / ";
        row += display[0] ? display : subkey;
        row += L"  —  "; row += keyPath; row += L"\\";
        row += subkey;
        HKEY commandKey{};
        if (RegOpenKeyExW(child, L"command", 0, KEY_READ | KEY_WOW64_64KEY, &commandKey) == ERROR_SUCCESS) {
            wchar_t command[2048]{};
            DWORD commandBytes = sizeof(command);
            DWORD commandType = 0;
            if (RegQueryValueExW(commandKey, nullptr, nullptr, &commandType,
                reinterpret_cast<BYTE*>(command), &commandBytes) == ERROR_SUCCESS && command[0]) {
                row += L"\n    命令：";
                row += command;
            }
            RegCloseKey(commandKey);
        }
        rows.push_back(std::move(row));
        RegCloseKey(child);
        if (rows.size() >= 300) break;
    }
    RegCloseKey(key);
}

void ScanExtensionSpecificMenus(HKEY hive, const wchar_t* hiveName, std::vector<std::wstring>& rows) {
    HKEY classes{};
    if (RegOpenKeyExW(hive, L"Software\\Classes", 0, KEY_READ | KEY_WOW64_64KEY, &classes) != ERROR_SUCCESS) return;
    for (DWORD i = 0; i < 4096 && rows.size() < 300; ++i) {
        wchar_t name[256]{};
        DWORD length = _countof(name);
        const LONG result = RegEnumKeyExW(classes, i, name, &length, nullptr, nullptr, nullptr, nullptr);
        if (result == ERROR_NO_MORE_ITEMS) break;
        if (result != ERROR_SUCCESS) continue;
        if (name[0] != L'.') continue;
        const std::wstring base = L"Software\\Classes\\" + std::wstring(name);
        const std::wstring shell = base + L"\\shell";
        const std::wstring handlers = base + L"\\shellex\\ContextMenuHandlers";
        ScanRegistryKey(hive, hiveName, shell.c_str(), L"按文件扩展名", rows);
        ScanRegistryKey(hive, hiveName, handlers.c_str(), L"扩展名 COM 处理器", rows);
    }
    RegCloseKey(classes);
}

void ScanSystemMenus() {
    std::vector<std::wstring> rows;
    const wchar_t* roots[] = {
        L"Software\\Classes\\*\\shell",
        L"Software\\Classes\\AllFilesystemObjects\\shell",
        L"Software\\Classes\\Directory\\shell",
        L"Software\\Classes\\Directory\\Background\\shell",
        L"Software\\Classes\\Drive\\shell",
        L"Software\\Classes\\Folder\\shell",
        L"Software\\Classes\\DesktopBackground\\shell"
    };
    const wchar_t* contexts[] = { L"所有文件", L"文件/文件夹", L"文件夹", L"文件夹空白处", L"磁盘", L"文件夹对象", L"桌面空白处" };
    for (size_t i = 0; i < _countof(roots); ++i) {
        ScanRegistryKey(HKEY_CURRENT_USER, L"HKCU", roots[i], contexts[i], rows);
        ScanRegistryKey(HKEY_LOCAL_MACHINE, L"HKLM", roots[i], contexts[i], rows);
    }
    ScanExtensionSpecificMenus(HKEY_CURRENT_USER, L"HKCU", rows);
    ScanExtensionSpecificMenus(HKEY_LOCAL_MACHINE, L"HKLM", rows);
    const wchar_t* handlerRoots[] = {
        L"Software\\Classes\\*\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\Directory\\shellex\\ContextMenuHandlers",
        L"Software\\Classes\\Drive\\shellex\\ContextMenuHandlers"
    };
    for (const auto* root : handlerRoots) {
        ScanRegistryKey(HKEY_CURRENT_USER, L"HKCU", root, L"COM 扩展处理器", rows);
        ScanRegistryKey(HKEY_LOCAL_MACHINE, L"HKLM", root, L"COM 扩展处理器", rows);
    }
    std::wstring report = L"系统右键菜单扫描完成（只读）。\n\n";
    report += L"发现项目数：" + std::to_wstring(rows.size()) + L"\n\n";
    report += L"注意：本版本仅枚举常见注册位置，不会修改任何第三方注册表项。";
    const size_t shown = (std::min)(rows.size(), static_cast<size_t>(24));
    for (size_t i = 0; i < shown; ++i) {
        report += L"\n\n"; report += rows[i];
    }
    if (rows.size() > shown) report += L"\n\n其余项目已省略。";
    MessageBoxW(g_window, report.c_str(), L"系统右键菜单清单（只读）", MB_OK | MB_ICONINFORMATION);
    Status(L"已完成只读扫描；当前不会禁用或删除第三方菜单。");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_window = hwnd;
        Control(0, L"STATIC", L"WinContext — Windows 11 右键菜单管理器", SS_LEFT, 20, 14, 700, 28, 0);
        Control(0, L"STATIC", L"我的菜单项", SS_LEFT, 20, 50, 280, 22, 0);
        g_profiles = Control(WS_EX_CLIENTEDGE, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP, 20, 76, 300, 380, IDC_PROFILES);
        Control(0, L"STATIC", L"菜单显示名称", SS_LEFT, 344, 50, 250, 22, 0);
        g_name = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 344, 76, 500, 26, IDC_NAME);
        Control(0, L"STATIC", L"目标 EXE 路径", SS_LEFT, 344, 116, 500, 22, 0);
        g_exe = Control(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 344, 142, 405, 26, IDC_EXE);
        Control(0, L"BUTTON", L"浏览…", BS_PUSHBUTTON | WS_TABSTOP, 760, 142, 84, 26, IDC_BROWSE);
        Control(0, L"STATIC", L"启动参数模板（支持 {selected}、{selected_list}、{directory}、{filename}、{extension}）", SS_LEFT, 344, 184, 520, 22, 0);
        g_args = Control(WS_EX_CLIENTEDGE, L"EDIT", L"{selected}", ES_AUTOHSCROLL | WS_TABSTOP, 344, 210, 500, 26, IDC_ARGS);
        Control(0, L"STATIC", L"生效范围", SS_LEFT, 344, 254, 200, 22, 0);
        g_files = Control(0, L"BUTTON", L"文件", BS_AUTOCHECKBOX | WS_TABSTOP, 344, 280, 70, 24, IDC_FILES);
        g_folders = Control(0, L"BUTTON", L"文件夹", BS_AUTOCHECKBOX | WS_TABSTOP, 430, 280, 90, 24, IDC_FOLDERS);
        g_drives = Control(0, L"BUTTON", L"磁盘", BS_AUTOCHECKBOX | WS_TABSTOP, 536, 280, 70, 24, IDC_DRIVES);
        g_listMode = Control(0, L"BUTTON", L"将多选路径作为一个参数列表传递（需使用 {selected_list}）", BS_AUTOCHECKBOX | WS_TABSTOP, 344, 318, 480, 24, IDC_LISTMODE);
        Control(0, L"BUTTON", L"添加", BS_PUSHBUTTON | WS_TABSTOP, 20, 472, 82, 32, IDC_ADD);
        Control(0, L"BUTTON", L"保存修改", BS_DEFPUSHBUTTON | WS_TABSTOP, 110, 472, 100, 32, IDC_SAVE);
        Control(0, L"BUTTON", L"删除配置", BS_PUSHBUTTON | WS_TABSTOP, 218, 472, 102, 32, IDC_DELETE);
        Control(0, L"BUTTON", L"启用 / 停用", BS_PUSHBUTTON | WS_TABSTOP, 344, 376, 112, 32, IDC_TOGGLE);
        Control(0, L"BUTTON", L"一键检测常用软件", BS_PUSHBUTTON | WS_TABSTOP, 470, 376, 150, 32, IDC_QUICK);
        Control(0, L"BUTTON", L"扫描系统右键菜单", BS_PUSHBUTTON | WS_TABSTOP, 634, 376, 160, 32, IDC_SCAN);
        Control(0, L"BUTTON", L"安装 / 更新扩展", BS_PUSHBUTTON | WS_TABSTOP, 344, 430, 150, 32, IDC_INSTALL);
        Control(0, L"BUTTON", L"卸载扩展", BS_PUSHBUTTON | WS_TABSTOP, 510, 430, 110, 32, IDC_UNINSTALL);
        g_status = Control(0, L"STATIC", L"正在读取配置…", SS_LEFT, 20, 526, 820, 24, IDC_STATUS);
        SendMessageW(g_files, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(g_folders, BM_SETCHECK, BST_CHECKED, 0);
        LoadProfiles(g_items);
        RefreshList();
        if (g_selected >= 0) ShowSelected();
        Status(L"配置自动保存。系统菜单扫描目前为只读，不会修改第三方注册表。");
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_PROFILES:
            if (HIWORD(wp) == LBN_SELCHANGE) { g_selected = static_cast<int>(SendMessageW(g_profiles, LB_GETCURSEL, 0, 0)); ShowSelected(); }
            return 0;
        case IDC_BROWSE: BrowseExecutable(); return 0;
        case IDC_ADD: AddProfile(); return 0;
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
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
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
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 640,
        nullptr, nullptr, instance, nullptr);
    if (!window) { CoUninitialize(); return 1; }
    ShowWindow(window, show);
    UpdateWindow(window);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    CoUninitialize();
    return static_cast<int>(msg.wParam);
}
