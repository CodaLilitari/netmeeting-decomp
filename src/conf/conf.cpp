// Modernized Microsoft NetMeeting 3.01 (4.4.3399.0) conf.exe LocalServer32 host
// Registers CLSID_NmManager ({068B0700-718C-11D0-8B1A-00A0C91BC90E}) and implements
// IInternalConfExe (slot 10: ShellCalltoProtocolHandler, slot 12: LaunchApplet) so
// cb32.exe, wb32.exe, and msconf.dll interoperate with our decompiled conf.exe.

#include <winsock2.h>
#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <commctrl.h>

#include <string>

#include "nm_guids.h"
#include "nm_internal.h"
#include "callto_parser.h"
#include "t120_proto.h"

namespace {

constexpr const char *kMainWndClass = "MPWClass"; // Original NetMeeting main window class
HWND g_hwndMain = NULL;
HWND g_hwndLog  = NULL;

void AppendLog(const std::string &line) {
    if (!g_hwndLog) return;
    int len = GetWindowTextLengthA(g_hwndLog);
    SendMessageA(g_hwndLog, EM_SETSEL, len, len);
    std::string msg = line + "\r\n";
    SendMessageA(g_hwndLog, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(msg.c_str()));
}

std::string BstrToUtf8(BSTR bstr) {
    if (!bstr) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, bstr, -1, NULL, 0, NULL, NULL);
    if (len <= 1) return {};
    std::string out(static_cast<size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, bstr, -1, &out[0], len - 1, NULL, NULL);
    return out;
}

class CConfExeObject final : public IInternalConfExe {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IInternalConfExe)) {
            *ppv = static_cast<IInternalConfExe *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = NULL;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&refCount_)); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG r = static_cast<ULONG>(InterlockedDecrement(&refCount_));
        if (r == 0) delete this;
        return r;
    }

    HRESULT STDMETHODCALLTYPE ReservedSlot03() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ReservedSlot04() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ReservedSlot05() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ReservedSlot06() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ReservedSlot07() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ReservedSlot08() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ReservedSlot09() override { return E_NOTIMPL; }

    HRESULT STDMETHODCALLTYPE ShellCalltoProtocolHandler(BSTR bstrUrl, BOOL /*bStrict*/) override {
        std::string url = BstrToUtf8(bstrUrl);
        nm::callto::CallToUri parsed{};
        if (nm::callto::parse_callto_uri(url, parsed)) {
            AppendLog("[callto] Target=" + parsed.address +
                      (parsed.type.empty() ? "" : " type=" + parsed.type) +
                      (parsed.displayName.empty() ? "" : " displayName=" + parsed.displayName));
            return S_OK;
        }
        return E_INVALIDARG;
    }

    HRESULT STDMETHODCALLTYPE ReservedSlot11() override { return E_NOTIMPL; }

    HRESULT STDMETHODCALLTYPE LaunchApplet(DWORD dwAppletId, BSTR bstrCmdLine) override {
        std::string arg = BstrToUtf8(bstrCmdLine);
        const char *name = "Unknown";
        switch (dwAppletId) {
            case NM_APPID_CHAT:            name = "Chat (nmchat.dll)"; break;
            case NM_APPID_T126_WHITEBOARD: name = "T.126 Whiteboard (nmwb.dll)"; break;
            case NM_APPID_OLD_WHITEBOARD:  name = "Legacy 2.x Whiteboard (nmoldwb.dll)"; break;
            case NM_APPID_FILE_TRANSFER:   name = "File Transfer (nmft.dll)"; break;
            case NM_APPID_APP_SHARING:     name = "Application Sharing (nmas.dll)"; break;
        }
        AppendLog(std::string("[LaunchApplet] ") + name + (arg.empty() ? "" : " file=" + arg));
        return S_OK;
    }

private:
    LONG refCount_ = 1;
};

class CConfClassFactory final : public IClassFactory {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *ppv = static_cast<IClassFactory *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = NULL;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }

    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv) override {
        if (pUnkOuter) return CLASS_E_NOAGGREGATION;
        auto *obj = new CConfExeObject();
        HRESULT hr = obj->QueryInterface(riid, ppv);
        obj->Release();
        return hr;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL /*fLock*/) override { return S_OK; }
};

CConfClassFactory g_factory;

LRESULT CALLBACK ConfWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            g_hwndLog = CreateWindowExA(
                WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                0, 0, 100, 100, hwnd, NULL, GetModuleHandleA(NULL), NULL);
            AppendLog("Microsoft NetMeeting 3.01 (Decomp 4.4.3399.0)");
            AppendLog("COM LocalServer32 registered for CLSID_NmManager ({068B0700-718C-11D0-8B1A-00A0C91BC90E})");
            AppendLog("Ready for cb32.exe, wb32.exe, msconf.dll callto:, and T.120 port 1503.");
            return 0;
        case WM_SIZE:
            if (g_hwndLog) {
                MoveWindow(g_hwndLog, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrev*/, LPSTR /*lpCmdLine*/, int nCmdShow) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);

    DWORD dwReg = 0;
    CoRegisterClassObject(CLSID_NmManager, &g_factory, CLSCTX_LOCAL_SERVER, REGCLS_MULTIPLEUSE, &dwReg);

    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = ConfWndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kMainWndClass;
    RegisterClassExA(&wc);

    g_hwndMain = CreateWindowExA(
        0, kMainWndClass, "NetMeeting 3.01 (Decomp)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 460, 360,
        NULL, NULL, hInstance, NULL);

    if (g_hwndMain) {
        ShowWindow(g_hwndMain, nCmdShow);
        UpdateWindow(g_hwndMain);

        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    if (dwReg) {
        CoRevokeClassObject(dwReg);
    }
    WSACleanup();
    CoUninitialize();
    return 0;
}
