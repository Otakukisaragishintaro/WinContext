#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <atomic>
#include <new>
#include "Config.h"

static std::atomic<long> g_objects{0};
static std::wstring GetLockHunterPath() {
    wchar_t localAppData[MAX_PATH]{};
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};
    const std::wstring configPath = std::wstring(localAppData) +
        L"\\LockHunterWin11Menu\\config.ini";
    wchar_t executable[MAX_PATH]{};
    GetPrivateProfileStringW(L"LockHunter", L"ExePath", L"", executable,
        MAX_PATH, configPath.c_str());
    return executable;
}

static const CLSID CLSID_LockHunterCommand =
{ 0x6b05a1d2, 0x9d4c, 0x4c1e, { 0xa1, 0x62, 0x7b, 0x5e, 0x39, 0x81, 0x20, 0x43 } };

static std::wstring QuoteArgument(const std::wstring& value) {
    std::wstring result = L"\"";
    unsigned int backslashes = 0;

    for (wchar_t ch : value) {
        if (ch == L'\\') {
            ++backslashes;
            continue;
        }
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

class LockHunterCommand final : public IExplorerCommand {
    std::atomic<ULONG> refs{1};

public:
    LockHunterCommand() { ++g_objects; }
    ~LockHunterCommand() { --g_objects; }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;

        if (IsEqualIID(riid, IID_IUnknown) ||
            IsEqualIID(riid, IID_IExplorerCommand)) {
            *object = static_cast<IExplorerCommand*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }

    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG remaining = --refs;
        if (remaining == 0) delete this;
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE GetTitle(IShellItemArray*, LPWSTR* title) override {
        if (!title) return E_POINTER;
        return SHStrDupW(L"使用 LockHunter 检查占用", title);
    }

    HRESULT STDMETHODCALLTYPE GetIcon(IShellItemArray*, LPWSTR* icon) override {
        if (!icon) return E_POINTER;
        if (icon) *icon = nullptr;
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

    HRESULT STDMETHODCALLTYPE GetState(
        IShellItemArray* selection, BOOL, EXPCMDSTATE* state) override {
        if (!state) return E_POINTER;
        *state = ECS_HIDDEN;
        if (!selection) return S_OK;

        DWORD count = 0;
        if (SUCCEEDED(selection->GetCount(&count)) && count > 0)
            *state = ECS_ENABLED;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Invoke(IShellItemArray* selection, IBindCtx*) override {
        if (!selection) return E_INVALIDARG;

        DWORD count = 0;
        HRESULT hr = selection->GetCount(&count);
        if (FAILED(hr) || count == 0) return E_INVALIDARG;

        const std::wstring lockHunterPath = GetLockHunterPath();
        if (lockHunterPath.empty() || GetFileAttributesW(lockHunterPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
            MessageBoxW(nullptr,
                L"找不到 LockHunter64.exe。请重新运行 Install-Release.ps1 并选择正确的程序路径。",
                L"LockHunter Win11 Menu", MB_OK | MB_ICONERROR);
            return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        }

        bool launched = false;
        DWORD launchError = ERROR_FILE_NOT_FOUND;
        for (DWORD index = 0; index < count; ++index) {
            IShellItem* item = nullptr;
            if (FAILED(selection->GetItemAt(index, &item)) || !item)
                continue;

            PWSTR path = nullptr;
            const HRESULT pathResult = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
            item->Release();

            if (SUCCEEDED(pathResult) && path) {
                std::wstring targetPath(path);
                // LockHunter documents drive targets as "K:". Explorer may
                // return a drive root with a trailing slash ("K:\\").
                if (PathIsRootW(targetPath.c_str()) &&
                    targetPath.size() == 3 && targetPath[1] == L':') {
                    targetPath.resize(2);
                }
                const std::wstring parameters = QuoteArgument(targetPath);

                SHELLEXECUTEINFOW executeInfo{};
                executeInfo.cbSize = sizeof(executeInfo);
                executeInfo.fMask = SEE_MASK_FLAG_NO_UI;
                executeInfo.lpVerb = L"open";
                executeInfo.lpFile = lockHunterPath.c_str();
                executeInfo.lpParameters = parameters.c_str();
                executeInfo.nShow = SW_SHOWNORMAL;

                if (ShellExecuteExW(&executeInfo)) {
                    launched = true;
                } else {
                    launchError = GetLastError();
                }

                CoTaskMemFree(path);
            }
        }

        return launched ? S_OK : HRESULT_FROM_WIN32(launchError);
    }

    HRESULT STDMETHODCALLTYPE GetFlags(EXPCMDFLAGS* flags) override {
        if (!flags) return E_POINTER;
        *flags = ECF_DEFAULT;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE EnumSubCommands(IEnumExplorerCommand** commands) override {
        if (commands) *commands = nullptr;
        return E_NOTIMPL;
    }
};

class LockHunterClassFactory final : public IClassFactory {
    std::atomic<ULONG> refs{1};

public:
    LockHunterClassFactory() { ++g_objects; }
    ~LockHunterClassFactory() { --g_objects; }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override {
        if (!object) return E_POINTER;
        *object = nullptr;

        if (IsEqualIID(riid, IID_IUnknown) ||
            IsEqualIID(riid, IID_IClassFactory)) {
            *object = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }

    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG remaining = --refs;
        if (remaining == 0) delete this;
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE CreateInstance(
        IUnknown* outer, REFIID riid, void** object) override {
        if (outer) return CLASS_E_NOAGGREGATION;

        auto* command = new (std::nothrow) LockHunterCommand();
        if (!command) return E_OUTOFMEMORY;

        const HRESULT hr = command->QueryInterface(riid, object);
        command->Release();
        return hr;
    }

    HRESULT STDMETHODCALLTYPE LockServer(BOOL) override { return S_OK; }
};

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(instance);
    return TRUE;
}

extern "C" HRESULT __stdcall LH_DllGetClassObject(
    REFCLSID clsid, REFIID riid, void** object) {
    if (!IsEqualCLSID(clsid, CLSID_LockHunterCommand))
        return CLASS_E_CLASSNOTAVAILABLE;

    auto* factory = new (std::nothrow) LockHunterClassFactory();
    if (!factory) return E_OUTOFMEMORY;

    const HRESULT hr = factory->QueryInterface(riid, object);
    factory->Release();
    return hr;
}

extern "C" HRESULT __stdcall LH_DllCanUnloadNow() {
    return g_objects.load() == 0 ? S_OK : S_FALSE;
}
