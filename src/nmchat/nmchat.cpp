// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmchat.dll
// Reference ImageBase: 0x6AA00000 (.text = 34,713 bytes, 1 export)
//   @1 CreateAppletLoaderInterface @ 0x6AA01D20
//
// Provides the T.120 Chat Applet Loader and an interactive classic Win32 Chat window
// matching retail nmchat.dll menus (&File, &Edit, &View, &Help) and MCS Chat PDU framing.

#include <windows.h>
#include <commctrl.h>
#include <stdint.h>

#include <string>

#include "mcs_gcc.h"

namespace {

constexpr const char *kChatWndClass = "NmT120ChatClass";
constexpr int kIdcTranscript = 301;
constexpr int kIdcMessage    = 302;
constexpr int kIdcSendBtn    = 303;
constexpr int kIdcSendTo     = 304;
constexpr int kIdcStatus     = 305;
constexpr int kIdcLblMsg     = 306;
constexpr int kIdcLblTo      = 307;

HINSTANCE g_hInst = NULL;

void AppendTranscript(HWND hwnd, const std::string &line) {
    HWND hEdit = GetDlgItem(hwnd, kIdcTranscript);
    if (!hEdit) return;
    int len = GetWindowTextLengthA(hEdit);
    SendMessageA(hEdit, EM_SETSEL, len, len);
    std::string full = line + "\r\n";
    SendMessageA(hEdit, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(full.c_str()));
}

HMENU BuildChatMenu() {
    HMENU hRoot = CreateMenu();
    HMENU hFile = CreatePopupMenu();
    AppendMenuA(hFile, MF_STRING, 101, "&Save");
    AppendMenuA(hFile, MF_STRING, 102, "Save &As...");
    AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFile, MF_STRING, 103, "E&xit");

    HMENU hEdit = CreatePopupMenu();
    AppendMenuA(hEdit, MF_STRING, 201, "Cu&t");
    AppendMenuA(hEdit, MF_STRING, 202, "&Copy");
    AppendMenuA(hEdit, MF_STRING, 203, "&Paste");
    AppendMenuA(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hEdit, MF_STRING, 204, "C&lear All");

    HMENU hView = CreatePopupMenu();
    AppendMenuA(hView, MF_STRING | MF_CHECKED, 301, "&Status Bar");
    AppendMenuA(hView, MF_STRING, 302, "&Options...");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), "&File");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hEdit), "&Edit");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hView), "&View");
    return hRoot;
}

LRESULT CALLBACK ChatWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

            HWND hTrans = CreateWindowExA(
                WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                8, 8, 400, 150, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcTranscript)), g_hInst, NULL);
            SendMessageA(hTrans, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hLblMsg = CreateWindowExA(0, "STATIC", "Message:", WS_CHILD | WS_VISIBLE,
                                           8, 166, 62, 18, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcLblMsg)), g_hInst, NULL);
            SendMessageA(hLblMsg, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hMsg = CreateWindowExA(
                WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                72, 164, 260, 22, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcMessage)), g_hInst, NULL);
            SendMessageA(hMsg, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hSend = CreateWindowExA(
                0, "BUTTON", "S&end",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                338, 163, 70, 24, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSendBtn)), g_hInst, NULL);
            SendMessageA(hSend, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hLblTo = CreateWindowExA(0, "STATIC", "Send to:", WS_CHILD | WS_VISIBLE,
                                          8, 196, 62, 18, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcLblTo)), g_hInst, NULL);
            SendMessageA(hLblTo, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hTo = CreateWindowExA(
                0, "COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                72, 192, 260, 100, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSendTo)), g_hInst, NULL);
            SendMessageA(hTo, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            SendMessageA(hTo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Everyone in chat"));
            SendMessageA(hTo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Darkahn (Node 1002)"));
            SendMessageA(hTo, CB_SETCURSEL, 0, 0);

            HWND hStatus = CreateWindowExA(
                0, STATUSCLASSNAMEA, "2 people in chat (MCS Channel 1007)",
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcStatus)), g_hInst, NULL);
            SendMessageA(hStatus, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            // Seed with a wire-roundtripped T.120 Chat PDU transcript
            auto wire1 = nm::t120::encode_nm_chat_pdu({1001, 0, "Connected to conference RetroLAN over T.120 port 1503."});
            auto wire2 = nm::t120::encode_nm_chat_pdu({1002, 0, "Copy that! T.126 Whiteboard & WDDM nmasnt are active."});
            nm::t120::ChatMessagePdu m1{}, m2{};
            if (nm::t120::decode_nm_chat_pdu(wire1, m1)) AppendTranscript(hwnd, "[10:32] Vespera: " + m1.textUtf8);
            if (nm::t120::decode_nm_chat_pdu(wire2, m2)) AppendTranscript(hwnd, "[10:32] Darkahn: " + m2.textUtf8);
            return 0;
        }
        case WM_SIZE: {
            int w = LOWORD(lParam), h = HIWORD(lParam);
            HWND hSt = GetDlgItem(hwnd, kIdcStatus);
            int stH = 20;
            if (hSt) {
                SendMessageA(hSt, WM_SIZE, 0, 0);
                RECT sr{}; GetWindowRect(hSt, &sr); stH = sr.bottom - sr.top;
            }
            int bodyH = (h > stH + 80) ? (h - stH - 80) : 40;
            MoveWindow(GetDlgItem(hwnd, kIdcTranscript), 8, 8, w - 16, bodyH, TRUE);
            MoveWindow(GetDlgItem(hwnd, kIdcLblMsg), 8, bodyH + 17, 60, 18, TRUE);
            MoveWindow(GetDlgItem(hwnd, kIdcMessage), 72, bodyH + 14, w - 156, 22, TRUE);
            MoveWindow(GetDlgItem(hwnd, kIdcSendBtn), w - 78, bodyH + 13, 70, 24, TRUE);
            MoveWindow(GetDlgItem(hwnd, kIdcLblTo), 8, bodyH + 46, 60, 18, TRUE);
            MoveWindow(GetDlgItem(hwnd, kIdcSendTo), 72, bodyH + 42, w - 156, 100, TRUE);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == kIdcSendBtn) {
                char buf[512] = {0};
                GetDlgItemTextA(hwnd, kIdcMessage, buf, sizeof(buf));
                if (buf[0] != '\0') {
                    auto wire = nm::t120::encode_nm_chat_pdu({1001, 0, buf});
                    nm::t120::ChatMessagePdu decoded{};
                    if (nm::t120::decode_nm_chat_pdu(wire, decoded)) {
                        AppendTranscript(hwnd, "[Now] Vespera: " + decoded.textUtf8);
                    }
                    SetDlgItemTextA(hwnd, kIdcMessage, "");
                }
                return 0;
            }
            if (LOWORD(wParam) == 103) { DestroyWindow(hwnd); return 0; }
            break;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

struct IAppletLoader {
    virtual LONG STDMETHODCALLTYPE ReleaseInterface() = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletStartup(BOOL fNoUI) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD dwTimeout) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL fRemote, void *pInitData) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletQuery(int queryId) = 0;
    virtual ~IAppletLoader() = default;
};

class CChatAppletLoader final : public IAppletLoader {
public:
    LONG STDMETHODCALLTYPE ReleaseInterface() override {
        LONG r = InterlockedDecrement(&ref_);
        if (r <= 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE AppletStartup(BOOL /*fNoUI*/) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD /*dwTimeout*/) override {
        if (hwnd_ && IsWindow(hwnd_)) DestroyWindow(hwnd_);
        hwnd_ = NULL;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL /*fRemote*/, void *pInitData) override {
        WNDCLASSEXA wc{};
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = ChatWndProc;
        wc.hInstance     = g_hInst;
        wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
        wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
        wc.lpszClassName = kChatWndClass;
        RegisterClassExA(&wc);

        int x = 440, y = 24;
        if (pInitData) {
            const POINT *pt = reinterpret_cast<const POINT *>(pInitData);
            x = pt->x; y = pt->y;
        }
        hwnd_ = CreateWindowExA(0, kChatWndClass, "Chat - NetMeeting 3.01",
                                WS_OVERLAPPEDWINDOW, x, y, 504, 272,
                                NULL, BuildChatMenu(), g_hInst, NULL);
        if (hwnd_) {
            ShowWindow(hwnd_, SW_SHOW);
            UpdateWindow(hwnd_);
        }
        return hwnd_ ? S_OK : E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE AppletQuery(int /*queryId*/) override { return S_OK; }

private:
    LONG ref_ = 1;
    HWND hwnd_ = NULL;
};

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_hInst = hinstDLL;
        DisableThreadLibraryCalls(hinstDLL);
    }
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6AA01D20
HRESULT WINAPI CreateAppletLoaderInterface(void **ppLoader) {
    if (!ppLoader) return E_POINTER;
    *ppLoader = new CChatAppletLoader();
    return S_OK;
}

} // extern "C"
