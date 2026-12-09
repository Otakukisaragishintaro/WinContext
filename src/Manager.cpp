#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {
constexpr int IDC_PATH = 1001;
constexpr int IDC_BROWSE = 1002;
constexpr int IDC_INSTALL = 1003;
constexpr int IDC_UNINSTALL = 1004;
constexpr int IDC_STATUS = 1005;
HWND g_window{}, g_path{}, g_status{}, g_install{}, g_uninstall{};
std::wstring g_root;

std::wstring QuoteArg(const std::wstring& value) {
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') { ++slashes; continue; }
        if (ch == L'"') {
            out.append(slashes * 2 + 1, L'\\');
            out += L'"';
            slashes = 0;
            continue;
        }
        out.append(slashes, L'\\');
        slashes = 0;
        out += ch;
    }
    out.append(slashes * 2, L'\\');
    out += L'"';
    return out;
}

std::wstring GetExeFolder() {
    std::vector<wchar_t> buffer(32768);
    DWORD n = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (!n || n >= buffer.size()) return L".";
    std::wstring path(buffer.data(), n);
    const auto pos = path.find_last_of(L"\\/");
    return pos == std::wstring::npos ? L"." : path.substr(0, pos);
}

std::wstring GetSavedPath() {
    wchar_t local[MAX_PATH]{};
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH)) return {};
    std::wstring ini = std::wstring(local) + L"\\LockHunterWin11Menu\\config.ini";
    wchar_t value[32768]{};
    GetPrivateProfileStringW(L"LockHunter", L"ExePath", L"", value, 32768, ini.c_str());
    return value;
}

bool IsInstalled() {
    SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE };
    HANDLE readPipe{}, writePipe{};
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) return false;
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);
    std::wstring command = L"powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \"if (Get-AppxPackage -Name 'Local.LockHunter.Win11ContextMenu') { 'YES' } else { 'NO' }\"";
    STARTUPINFOW si{}; si.cb = sizeof(si); si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_HIDE; si.hStdOutput = writePipe; si.hStdError = writePipe; si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(writePipe);
    if (!ok) { CloseHandle(readPipe); return false; }
    std::string output;
    char chunk[128]; DWORD got{};
    while (ReadFile(readPipe, chunk, sizeof(chunk), &got, nullptr) && got) output.append(chunk, got);
    CloseHandle(readPipe);
    WaitForSingleObject(pi.hProcess, 5000);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return output.find("YES") != std::string::npos;
}

void RefreshStatus() {
    const bool installed = IsInstalled();
    SetWindowTextW(g_status, installed ? L"状态：已安装" : L"状态：尚未安装");
    EnableWindow(g_uninstall, installed);
    EnableWindow(g_install, TRUE);
    if (installed) {
        const auto saved = GetSavedPath();
        if (!saved.empty()) SetWindowTextW(g_path, saved.c_str());
    }
}

void Browse() {
    IFileOpenDialog* dialog = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
    if (FAILED(hr)) return;
    COMDLG_FILTERSPEC filters[] = { { L"LockHunter executable", L"LockHunter64.exe" }, { L"Executable files", L"*.exe" } };
    dialog->SetFileTypes(2, filters);
    dialog->SetTitle(L"选择 LockHunter64.exe");
    dialog->SetOptions(FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);
    if (SUCCEEDED(dialog->Show(g_window))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                SetWindowTextW(g_path, path);
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dialog->Release();
}

bool RunElevatedScript(const std::wstring& script, const std::wstring& extraArgs) {
    const std::wstring scriptPath = g_root + L"\\" + script;
    if (!PathFileExistsW(scriptPath.c_str())) {
        MessageBoxW(g_window, (L"找不到安装文件：\n" + scriptPath + L"\n\n请将管理器与安装文件放在同一个文件夹中。").c_str(), L"文件缺失", MB_ICONERROR);
        return false;
    }
    std::wstring params = L"-NoProfile -ExecutionPolicy Bypass -File " + QuoteArg(scriptPath) + extraArgs;
    SHELLEXECUTEINFOW sei{}; sei.cbSize = sizeof(sei); sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas"; sei.lpFile = L"powershell.exe"; sei.lpParameters = params.c_str();
    sei.lpDirectory = g_root.c_str(); sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei)) {
        if (GetLastError() != ERROR_CANCELLED)
            MessageBoxW(g_window, L"无法启动安装操作。请检查 Windows PowerShell 是否可用。", L"启动失败", MB_ICONERROR);
        return false;
    }
    SetWindowTextW(g_status, L"状态：正在执行，请稍候……");
    EnableWindow(g_install, FALSE); EnableWindow(g_uninstall, FALSE);
    MSG msg{};
    DWORD wait = WAIT_TIMEOUT;
    while (wait == WAIT_TIMEOUT) {
        wait = WaitForSingleObject(sei.hProcess, 100);
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
    }
    DWORD exitCode = 1; GetExitCodeProcess(sei.hProcess, &exitCode); CloseHandle(sei.hProcess);
    RefreshStatus();
    if (exitCode == 0) {
        MessageBoxW(g_window, L"操作已完成。\n\n如果资源管理器菜单没有立即更新，请重启文件资源管理器。", L"完成", MB_ICONINFORMATION);
        return true;
    }
    MessageBoxW(g_window, L"操作未能成功完成，或已取消 UAC 授权。\n\n请确认 ZIP 文件已完整解压，并重试。", L"操作未完成", MB_ICONWARNING);
    return false;
}

void Install() {
    wchar_t path[32768]{}; GetWindowTextW(g_path, path, 32768);
    std::wstring selected(path);
    if (selected.empty() || !PathFileExistsW(selected.c_str()) || _wcsicmp(PathFindFileNameW(selected.data()), L"LockHunter64.exe") != 0) {
        MessageBoxW(g_window, L"请先选择有效的 LockHunter64.exe 文件。", L"需要选择程序路径", MB_ICONWARNING);
        return;
    }
    RunElevatedScript(L"Install-Release.ps1", L" -LockHunterPath " + QuoteArg(selected));
}

void Uninstall() {
    if (MessageBoxW(g_window, L"确定要卸载 LockHunter Win11 右键菜单吗？\n\n这会移除右键菜单扩展、签名证书和保存的路径，不会删除 LockHunter64.exe。", L"确认卸载", MB_YESNO | MB_ICONQUESTION) == IDYES)
        RunElevatedScript(L"Uninstall-Release.ps1", L"");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HFONT font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        auto make = [&](DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
            HWND c = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE); return c;
        };
        make(0, L"STATIC", L"LockHunter Windows 11 右键菜单", SS_LEFT, 24, 20, 500, 30, 0);
        make(0, L"STATIC", L"选择 LockHunter64.exe，然后安装或卸载右键菜单扩展。", SS_LEFT, 24, 54, 500, 24, 0);
        g_status = make(0, L"STATIC", L"状态：正在检测……", SS_LEFT, 24, 92, 500, 24, IDC_STATUS);
        make(0, L"STATIC", L"LockHunter 程序路径：", SS_LEFT, 24, 132, 500, 22, 0);
        g_path = make(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 24, 158, 400, 28, IDC_PATH);
        g_path = g_path;
        g_install = make(0, L"BUTTON", L"安装 / 更新", BS_DEFPUSHBUTTON | WS_TABSTOP, 24, 210, 140, 36, IDC_INSTALL);
        g_uninstall = make(0, L"BUTTON", L"卸载", BS_PUSHBUTTON | WS_TABSTOP, 174, 210, 100, 36, IDC_UNINSTALL);
        g_uninstall = g_uninstall;
        make(0, L"BUTTON", L"浏览…", BS_PUSHBUTTON | WS_TABSTOP, 434, 158, 90, 28, IDC_BROWSE);
        make(0, L"STATIC", L"提示：管理器需与 ZIP 中的安装文件放在同一文件夹。", SS_LEFT, 24, 266, 510, 22, 0);
        RefreshStatus();
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BROWSE: Browse(); return 0;
        case IDC_INSTALL: Install(); return 0;
        case IDC_UNINSTALL: Uninstall(); return 0;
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
    g_root = GetExeFolder();
    WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"LockHunterMenuManagerWindow";
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassW(&wc);
    g_window = CreateWindowExW(0, wc.lpszClassName, L"LockHunter Win11 Menu 管理器", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 570, 350, nullptr, nullptr, instance, nullptr);
    if (!g_window) return 1;
    ShowWindow(g_window, show); UpdateWindow(g_window);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    CoUninitialize();
    return static_cast<int>(msg.wParam);
}
