#include "CefWebView2Win.h"

#ifdef _WIN32

#include <objbase.h>
#include <stdio.h>
#include <string>

#include "WebView2.h"
#include "reallife/OmpCefHandshake.h"

namespace CefWebView2Win {
namespace {

using CreateEnvFn = HRESULT(STDAPICALLTYPE *)(
    PCWSTR browserExecutableFolder,
    PCWSTR userDataFolder,
    ICoreWebView2EnvironmentOptions *environmentOptions,
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *environmentCreatedHandler);

HMODULE g_loaderDll = nullptr;
HWND g_parentHwnd = nullptr;
ICoreWebView2Environment *g_env = nullptr;
ICoreWebView2Controller *g_controller = nullptr;
ICoreWebView2 *g_webview = nullptr;
bool g_initializing = false;
bool g_ready = false;
bool g_navigated = false;
bool g_visible = false;
bool g_inputEnabled = true;

static void SetWebViewInputEnabled(bool enabled) {
    if (!g_parentHwnd || enabled == g_inputEnabled) return;
    g_inputEnabled = enabled;
    printf("[GTASA-Win] WebView2 input -> %s\n", enabled ? "CEF (interactive)" : "GAME (click-through)");
    HWND child = GetWindow(g_parentHwnd, GW_CHILD);
    while (child) {
        LONG_PTR ex = GetWindowLongPtrA(child, GWL_EXSTYLE);
        if (enabled) ex &= ~WS_EX_TRANSPARENT;
        else ex |= WS_EX_TRANSPARENT;
        SetWindowLongPtrA(child, GWL_EXSTYLE, ex);
        EnableWindow(child, enabled ? TRUE : FALSE);
        child = GetWindow(child, GW_HWNDNEXT);
    }
    if (!enabled) {
        HWND fg = GetForegroundWindow();
        DWORD curTid = GetCurrentThreadId();
        DWORD fgTid = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
        if (fgTid && fgTid != curTid) AttachThreadInput(fgTid, curTid, TRUE);
        SetForegroundWindow(g_parentHwnd);
        SetActiveWindow(g_parentHwnd);
        SetFocus(g_parentHwnd);
        if (fgTid && fgTid != curTid) AttachThreadInput(fgTid, curTid, FALSE);
        printf("[GTASA-Win] Reclaimed focus to SDL HWND: %s\n",
               (GetFocus() == g_parentHwnd) ? "OK" : "FAILED");
    } else if (g_controller) {
        g_controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    }
}

static void UpdateBounds() {
    if (!g_controller || !g_parentHwnd) return;
    RECT rc{};
    GetClientRect(g_parentHwnd, &rc);
    g_controller->put_Bounds(rc);
}

static void NavigateIfReady() {
    if (!g_webview || g_navigated) return;
    if (!OmpCefHandshake::IsResourcesReady()) return;
    std::string url = OmpCefHandshake::GetLocalHostUrl();
    if (url.empty()) return;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, nullptr, 0);
    std::wstring wurl(wlen > 0 ? wlen - 1 : 0, L'\0');
    if (wlen > 1) MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, &wurl[0], wlen);

    g_navigated = true;
    g_visible = true;
    UpdateBounds();
    if (g_controller) {
        g_controller->put_IsVisible(TRUE);
    }
    g_webview->Navigate(wurl.c_str());
    printf("[GTASA-Win] Embedded WebView2 navigating to %s\n", url.c_str());
}

class ControllerCompletedHandler : public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&ref_); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG r = InterlockedDecrement(&ref_);
        if (r == 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler) {
            *ppv = this;
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller *controller) override {
        if (FAILED(result) || !controller) {
            printf("[GTASA-Win] WebView2 controller creation failed: 0x%08lX\n", result);
            return S_OK;
        }
        g_controller = controller;
        g_controller->AddRef();
        g_controller->get_CoreWebView2(&g_webview);

        // Transparent background so the 3D GTA:SA scene shows cleanly behind CEF UI
        ICoreWebView2Controller2 *ctrl2 = nullptr;
        if (SUCCEEDED(g_controller->QueryInterface(IID_ICoreWebView2Controller2, (void **)&ctrl2)) && ctrl2) {
            COREWEBVIEW2_COLOR transparent = {0, 0, 0, 0};
            ctrl2->put_DefaultBackgroundColor(transparent);
            ctrl2->Release();
        }

        if (g_webview) {
            ICoreWebView2Settings *settings = nullptr;
            if (SUCCEEDED(g_webview->get_Settings(&settings)) && settings) {
                settings->put_AreDefaultContextMenusEnabled(FALSE);
                settings->put_IsStatusBarEnabled(FALSE);
                settings->put_IsZoomControlEnabled(FALSE);
                settings->Release();
            }
        }

        g_controller->put_IsVisible(FALSE);
        UpdateBounds();
        g_ready = true;
        printf("[GTASA-Win] Embedded transparent WebView2 ready!\n");
        NavigateIfReady();
        return S_OK;
    }

private:
    LONG ref_ = 1;
};

class EnvCompletedHandler : public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler {
public:
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&ref_); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG r = InterlockedDecrement(&ref_);
        if (r == 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler) {
            *ppv = this;
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Environment *env) override {
        if (FAILED(result) || !env || !g_parentHwnd) {
            printf("[GTASA-Win] WebView2 env creation failed: 0x%08lX\n", result);
            return S_OK;
        }
        g_env = env;
        g_env->AddRef();
        g_env->CreateCoreWebView2Controller(g_parentHwnd, new ControllerCompletedHandler());
        return S_OK;
    }

private:
    LONG ref_ = 1;
};

} // namespace

void Init(HWND parentHwnd) {
    if (g_initializing || !parentHwnd) return;
    g_initializing = true;
    g_parentHwnd = parentHwnd;

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    g_loaderDll = LoadLibraryA("WebView2Loader.dll");
    if (!g_loaderDll) {
        printf("[GTASA-Win] WebView2Loader.dll not found — embedded CEF disabled\n");
        return;
    }

    auto createEnv = (CreateEnvFn)GetProcAddress(g_loaderDll, "CreateCoreWebView2EnvironmentWithOptions");
    if (!createEnv) {
        printf("[GTASA-Win] CreateCoreWebView2EnvironmentWithOptions not found\n");
        return;
    }

    wchar_t tempDir[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tempDir);
    std::wstring userData = std::wstring(tempDir) + L"RealLifeSampWebView2";

    HRESULT hr = createEnv(nullptr, userData.c_str(), nullptr, new EnvCompletedHandler());
    if (FAILED(hr)) {
        printf("[GTASA-Win] CreateCoreWebView2EnvironmentWithOptions failed: 0x%08lX\n", hr);
    }
}

void Tick() {
    if (g_ready && !g_navigated) {
        NavigateIfReady();
    }
    if (g_ready && g_navigated && g_visible) {
        bool wantFocus = OmpCefHandshake::HasFocusedBrowser();
        SetWebViewInputEnabled(wantFocus);
        if (!wantFocus && GetForegroundWindow() == g_parentHwnd && GetFocus() != g_parentHwnd) {
            SetFocus(g_parentHwnd);
        }
    }
}

void Resize(int, int) {
    UpdateBounds();
}

void ToggleVisible() {
    if (!g_controller) return;
    g_visible = !g_visible;
    g_controller->put_IsVisible(g_visible ? TRUE : FALSE);
    if (!g_visible && g_parentHwnd) {
        SetFocus(g_parentHwnd);
    }
}

bool IsVisible() {
    return g_visible && g_controller != nullptr && g_inputEnabled;
}

void Shutdown() {
    if (g_controller) {
        g_controller->Close();
        g_controller->Release();
        g_controller = nullptr;
    }
    if (g_webview) {
        g_webview->Release();
        g_webview = nullptr;
    }
    if (g_env) {
        g_env->Release();
        g_env = nullptr;
    }
    if (g_loaderDll) {
        FreeLibrary(g_loaderDll);
        g_loaderDll = nullptr;
    }
    g_ready = false;
    g_navigated = false;
    g_visible = false;
    g_initializing = false;
}

} // namespace CefWebView2Win
#endif
