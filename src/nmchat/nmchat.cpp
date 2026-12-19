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
#include "nm_ui.h"
#include "nm_artwork.h"

namespace {

HBITMAP g_strip{};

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
    HMENU menu = CreateMenu();
    auto add = [&](const char *name) {
        HMENU sub = CreatePopupMenu();
        AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),name);
        return sub;
    };
    HMENU file = add("&File");
    AppendMenuA(file,MF_STRING,kIdcSendBtn,"S&end Message\tEnter");
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    AppendMenuA(file,MF_GRAYED,0,"&Save");
    AppendMenuA(file,MF_GRAYED,0,"Save &As...");
    AppendMenuA(file,MF_GRAYED,0,"&Print");
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    AppendMenuA(file,MF_STRING,103,"E&xit");

    HMENU edit = add("&Edit");
    AppendMenuA(edit,MF_STRING,201,"Cu&t\tCtrl+X");
    AppendMenuA(edit,MF_STRING,202,"&Copy\tCtrl+C");
    AppendMenuA(edit,MF_STRING,203,"&Paste\tCtrl+V");
    AppendMenuA(edit,MF_SEPARATOR,0,nullptr);
    AppendMenuA(edit,MF_STRING,204,"C&lear All");

    HMENU view = add("&View");
    AppendMenuA(view,MF_CHECKED,401,"&Status Bar");
    AppendMenuA(view,MF_GRAYED,0,"&Edit Window");
    AppendMenuA(view,MF_GRAYED,0,"&Options...");
    AppendMenuA(add("&Help"),MF_STRING,501,"&About Chat");
    return menu;
}

LRESULT CALLBACK MessageProc(HWND edit, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_CHAR && wp == '\r' && !(GetKeyState(VK_SHIFT) & 0x8000)) {
        SendMessageA(GetParent(edit),WM_COMMAND,kIdcSendBtn,0);
        return 0;
    }
    return DefSubclassProc(edit,msg,wp,lp);
}

void ChatLayout(HWND hwnd) {
    HWND status = GetDlgItem(hwnd,kIdcStatus);
    SendMessageA(status,WM_SIZE,0,0);
    RECT client{}, sb{};
    GetClientRect(hwnd,&client);
    if (GetWindowLongPtrA(status,GWL_STYLE) & WS_VISIBLE)
        GetWindowRect(status,&sb);
    int w = client.right, y = client.bottom - (sb.bottom - sb.top);
    auto move = [&](int id, int x, int top, int width, int height) {
        MoveWindow(GetDlgItem(hwnd,id),x,top,width,height,TRUE);
    };
    move(kIdcTranscript,0,0,w,y-122);
    move(kIdcLblMsg,1,y-115,w-2,16);
    move(kIdcMessage,1,y-97,w-55,46);
    move(kIdcSendBtn,w-46,y-97,46,46);
    move(kIdcLblTo,1,y-44,w-2,16);
    move(kIdcSendTo,1,y-27,w-2,90);
}

LRESULT CALLBACK ChatWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    HWND edit = GetDlgItem(hwnd,kIdcMessage);
    HWND transcript = GetDlgItem(hwnd,kIdcTranscript);
    HWND to = GetDlgItem(hwnd,kIdcSendTo);
    HWND status = GetDlgItem(hwnd,kIdcStatus);
    switch (msg) {
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize = {238,246};
            return 0;
        case WM_CREATE: {
            auto child = [&](int id, const char *cls, const char *title, DWORD style, DWORD ex=0) {
                HWND h = CreateWindowExA(ex,cls,title,WS_CHILD | WS_VISIBLE | style,0,0,0,0,hwnd,
                                        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),g_hInst,nullptr);
                SendMessageA(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),FALSE);
                return h;
            };
            child(kIdcTranscript,"EDIT","",WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL |
                  ES_READONLY,WS_EX_CLIENTEDGE);
            child(kIdcLblMsg,"STATIC","&Message:",0);
            edit = child(kIdcMessage,"EDIT","",WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,WS_EX_CLIENTEDGE);
            SendMessageA(edit,EM_SETLIMITTEXT,511,0);
            SetWindowSubclass(edit,MessageProc,1,0);
            child(kIdcSendBtn,"BUTTON","Send Message",WS_TABSTOP | BS_OWNERDRAW);
            child(kIdcLblTo,"STATIC","Send &To:",0);
            to = child(kIdcSendTo,"COMBOBOX","",WS_TABSTOP | CBS_DROPDOWNLIST);
            SendMessageA(to,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Everyone In Chat"));
            SendMessageA(to,CB_SETCURSEL,0,0);
            child(kIdcStatus,STATUSCLASSNAMEA,"Chat is not active",SBARS_SIZEGRIP);
            ChatLayout(hwnd);
            return 0;
        }
        case nm::ui::CallState:
            SetWindowTextA(hwnd,wParam ? "Chat - chatting with 1 other(s)" : "Chat - Not in a call");
            SendMessageA(status,SB_SETTEXTA,0,reinterpret_cast<LPARAM>(wParam ? "Chat is active (loopback)" : "Chat is not active"));
            if (wParam && SendMessageA(to,CB_GETCOUNT,0,0)==1)
                SendMessageA(to,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Darkahn"));
            if (!wParam) {
                SendMessageA(to,CB_DELETESTRING,1,0);
                SendMessageA(to,CB_SETCURSEL,0,0);
            }
            if (lParam && !GetWindowLongPtrA(hwnd,GWLP_USERDATA)) {
                SetWindowLongPtrA(hwnd,GWLP_USERDATA,1);
                auto wire = nm::t120::encode_nm_chat_pdu({1001,0,"Welcome to the RetroLAN loopback demo."});
                nm::t120::ChatMessagePdu m{};
                if (nm::t120::decode_nm_chat_pdu(wire,m)) AppendTranscript(hwnd,"Vespera\r\n        " + m.textUtf8);
            }
            return 0;
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) ChatLayout(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            if (transcript && reinterpret_cast<HWND>(lParam) == transcript) {
                HDC dc = reinterpret_cast<HDC>(wParam);
                SetTextColor(dc,GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor(dc,GetSysColor(COLOR_WINDOW));
                return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
            }
            break;
        case WM_DRAWITEM:
            if (wParam == kIdcSendBtn) {
                auto &item = *reinterpret_cast<DRAWITEMSTRUCT *>(lParam);
                if (g_strip) nm::art::DrawButton(item,g_strip,0,2);
                else nm::ui::Button(item,nm::ui::Symbol::Send);
                return TRUE;
            }
            break;
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case kIdcSendBtn: {
                    char buf[512]{};
                    GetWindowTextA(edit,buf,sizeof(buf));
                    if (!buf[0]) return 0;
                    bool privateChat = SendMessageA(to,CB_GETCURSEL,0,0) == 1;
                    auto wire = nm::t120::encode_nm_chat_pdu({1001,static_cast<uint16_t>(privateChat ? 1002 : 0),buf});
                    nm::t120::ChatMessagePdu decoded{};
                    if (nm::t120::decode_nm_chat_pdu(wire,decoded)) {
                        std::string name = privateChat ? "Vespera (to Darkahn)" : "Vespera";
                        if (SendMessageA(to,CB_GETCOUNT,0,0)==1) name += " (local preview)";
                        AppendTranscript(hwnd,name + "\r\n        " + decoded.textUtf8);
                        SetWindowTextA(edit,"");
                    }
                    SetFocus(edit);
                    return 0;
                }
                case 103: DestroyWindow(hwnd); return 0;
                case 201: SendMessageA(edit,WM_CUT,0,0); return 0;
                case 202: SendMessageA(GetFocus()==transcript ? transcript : edit,WM_COPY,0,0); return 0;
                case 203: SendMessageA(edit,WM_PASTE,0,0); return 0;
                case 204: SetWindowTextA(transcript,""); return 0;
                case 401: {
                    bool show = !IsWindowVisible(status);
                    ShowWindow(status,show ? SW_SHOW : SW_HIDE);
                    CheckMenuItem(GetMenu(hwnd),401,show ? MF_CHECKED : MF_UNCHECKED);
                    ChatLayout(hwnd);
                    return 0;
                }
                case 501:
                    MessageBoxA(hwnd,"NetMeeting Chat\nLocal PDU preview only.","About Chat",MB_ICONINFORMATION);
                    return 0;
            }
            break;
        case WM_DESTROY:
            if (g_strip) { DeleteObject(g_strip); g_strip = nullptr; }
            DestroyIcon(reinterpret_cast<HICON>(SendMessageA(hwnd,WM_SETICON,ICON_SMALL,0)));
            return 0;
    }
    return DefWindowProcA(hwnd,msg,wParam,lParam);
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
        if (IsWindow(hwnd_)) {
            if (IsIconic(hwnd_)) ShowWindow(hwnd_,SW_RESTORE);
            SetForegroundWindow(hwnd_);
            return S_OK;
        }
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
        hwnd_ = CreateWindowExA(0, kChatWndClass, "Chat - Not in a call",
                                WS_OVERLAPPEDWINDOW, x, y, 326, 314,
                                NULL, BuildChatMenu(), g_hInst, NULL);
        if (hwnd_) {
            nm::art::Resources art(nm::art::chat);
            g_strip = art.Bitmap(270);
            HICON icon = art.Icon(105);
            if (!icon) icon = nm::ui::SmallIcon(nm::ui::Symbol::Chat);
            SendMessageA(hwnd_,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));
            ShowWindow(hwnd_, SW_SHOW);
            SetFocus(GetDlgItem(hwnd_,kIdcMessage));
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
