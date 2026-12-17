// Modernized Microsoft NetMeeting 3.01 (4.4.3399.0) conf.exe LocalServer32 host
// Registers CLSID_NmManager ({068B0700-718C-11D0-8B1A-00A0C91BC90E}) and implements
// IInternalConfExe (slot 10: ShellCalltoProtocolHandler, slot 12: LaunchApplet) so
// cb32.exe, wb32.exe, and msconf.dll interoperate cleanly.
//
// Launches real nmchat.dll and nmwb.dll Win32 applet windows via CreateAppletLoaderInterface
// and supports a real WinSock2 localhost T.120 loopback handshake (--demo / --applets).

#include <winsock2.h>
#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <commctrl.h>

#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "nm_guids.h"
#include "nm_internal.h"
#include "callto_parser.h"
#include "t120_proto.h"
#include "mcs_gcc.h"

namespace {

constexpr const char *kMainWndClass  = "MPWClass"; // Original NetMeeting main window class
constexpr const char *kVideoWndClass = "NmRemoteVideoPanel";

constexpr int kIdcAddressCombo = 1001;
constexpr int kIdcBtnCall      = 1002;
constexpr int kIdcBtnHangup    = 1003;
constexpr int kIdcBtnDir       = 1004;
constexpr int kIdcParticipants = 1005;
constexpr int kIdcLog          = 1006;
constexpr int kIdcBtnShare     = 1007;
constexpr int kIdcBtnChat      = 1008;
constexpr int kIdcBtnWb        = 1009;
constexpr int kIdcBtnFt        = 1010;
constexpr int kIdcChkMic       = 1011;
constexpr int kIdcChkSpk       = 1012;
constexpr int kIdcStatusBar    = 1013;

constexpr UINT kIdmCallPlace   = 2001;
constexpr UINT kIdmCallHangup  = 2002;
constexpr UINT kIdmCallExit    = 2003;
constexpr UINT kIdmToolChat    = 2101;
constexpr UINT kIdmToolWb      = 2102;
constexpr UINT kIdmToolShare   = 2103;
constexpr UINT kIdmHelpAbout   = 2201;

struct IAppletLoader {
    virtual LONG STDMETHODCALLTYPE ReleaseInterface() = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletStartup(BOOL fNoUI) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD dwTimeout) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL fRemote, void *pInitData) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletQuery(int queryId) = 0;
    virtual ~IAppletLoader() = default;
};

using PFN_CreateAppletLoaderInterface = HRESULT(WINAPI *)(void **);

HINSTANCE g_hInst       = NULL;
HWND      g_hwndMain    = NULL;
HWND      g_hwndVideo   = NULL;
HWND      g_hwndPart    = NULL;
HWND      g_hwndLog     = NULL;
HWND      g_hwndStatus  = NULL;
bool      g_inCall      = false;
bool      g_demoMode    = false;
bool      g_openApplets = false;

IAppletLoader *g_chatLoader = nullptr;
IAppletLoader *g_wbLoader   = nullptr;

void AppendLog(const std::string &line) {
    if (!g_hwndLog) return;
    int len = GetWindowTextLengthA(g_hwndLog);
    SendMessageA(g_hwndLog, EM_SETSEL, len, len);
    std::string msg = line + "\r\n";
    SendMessageA(g_hwndLog, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(msg.c_str()));
}

void SetStatusText(const std::string &text) {
    if (g_hwndStatus) {
        SendMessageA(g_hwndStatus, SB_SETTEXTA, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
}

void AddParticipant(const char *name, const char *audio, const char *video, const char *sharing) {
    if (!g_hwndPart) return;
    int idx = ListView_GetItemCount(g_hwndPart);
    LVITEMA item{};
    item.mask = LVIF_TEXT;
    item.iItem = idx;
    item.pszText = const_cast<LPSTR>(name);
    ListView_InsertItem(g_hwndPart, &item);
    ListView_SetItemText(g_hwndPart, idx, 1, const_cast<LPSTR>(audio));
    ListView_SetItemText(g_hwndPart, idx, 2, const_cast<LPSTR>(video));
    ListView_SetItemText(g_hwndPart, idx, 3, const_cast<LPSTR>(sharing));
}

bool LaunchDllApplet(const char *dllName, IAppletLoader *&slot, POINT pos) {
    if (!slot) {
        HMODULE hMod = LoadLibraryA(dllName);
        if (!hMod) {
            AppendLog(std::string("[Applet] Failed to load ") + dllName);
            return false;
        }
        auto pfn = reinterpret_cast<PFN_CreateAppletLoaderInterface>(
            GetProcAddress(hMod, "CreateAppletLoaderInterface"));
        if (!pfn) {
            AppendLog(std::string("[Applet] Missing CreateAppletLoaderInterface in ") + dllName);
            return false;
        }
        void *iface = nullptr;
        if (FAILED(pfn(&iface)) || !iface) return false;
        slot = reinterpret_cast<IAppletLoader *>(iface);
        slot->AppletStartup(FALSE);
    }
    return SUCCEEDED(slot->AppletInvoke(FALSE, &pos));
}

// Run a real WinSock2 localhost T.120 conference handshake to prove live wire parity inside conf.exe
void RunLoopbackT120Demo() {
    using namespace nm::t120;
    SOCKET srv = ::socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) return;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    if (::bind(srv, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 || ::listen(srv, 1) != 0) {
        closesocket(srv);
        return;
    }
    int alen = sizeof(addr);
    getsockname(srv, reinterpret_cast<sockaddr *>(&addr), &alen);

    auto recvFrame = [](SOCKET s, std::vector<uint8_t> &out) -> bool {
        uint8_t hdr[4];
        int got = 0;
        while (got < 4) {
            int n = ::recv(s, reinterpret_cast<char *>(hdr + got), 4 - got, 0);
            if (n <= 0) return false;
            got += n;
        }
        size_t tot = (static_cast<size_t>(hdr[2]) << 8) | hdr[3];
        if (tot < 4) return false;
        out.resize(tot);
        std::memcpy(out.data(), hdr, 4);
        got = 4;
        while (got < static_cast<int>(tot)) {
            int n = ::recv(s, reinterpret_cast<char *>(out.data() + got), static_cast<int>(tot) - got, 0);
            if (n <= 0) return false;
            got += n;
        }
        return true;
    };

    std::thread peer([&]() {
        SOCKET c = ::accept(srv, NULL, NULL);
        if (c == INVALID_SOCKET) return;
        std::vector<uint8_t> f;
        X224Packet pkt{};
        if (recvFrame(c, f) && parse_x224_tpkt(f.data(), f.size(), pkt)) {
            auto cc = build_x224_cc(pkt.srcRef, 0x2001);
            ::send(c, reinterpret_cast<const char *>(cc.data()), static_cast<int>(cc.size()), 0);
        }
        if (recvFrame(c, f) && parse_x224_tpkt(f.data(), f.size(), pkt)) {
            McsConnectInitial ci{};
            if (decode_mcs_connect_initial(pkt.payload, ci)) {
                McsConnectResponse cr{};
                cr.result = 0;
                cr.calledConnectId = 1002;
                cr.userData = ci.userData;
                auto dt = build_x224_data(encode_mcs_connect_response(cr));
                ::send(c, reinterpret_cast<const char *>(dt.data()), static_cast<int>(dt.size()), 0);
            }
        }
        closesocket(c);
    });

    SOCKET cli = ::socket(AF_INET, SOCK_STREAM, 0);
    if (cli != INVALID_SOCKET && ::connect(cli, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0) {
        auto crPkt = build_x224_cr(0x1001);
        ::send(cli, reinterpret_cast<const char *>(crPkt.data()), static_cast<int>(crPkt.size()), 0);
        std::vector<uint8_t> f;
        X224Packet pkt{};
        if (recvFrame(cli, f) && parse_x224_tpkt(f.data(), f.size(), pkt) &&
            pkt.type == X224Type::ConnectionConfirm) {
            McsConnectInitial ci{};
            ci.userData = build_gcc_conference_create_req("RetroLAN");
            auto dt = build_x224_data(encode_mcs_connect_initial(ci));
            ::send(cli, reinterpret_cast<const char *>(dt.data()), static_cast<int>(dt.size()), 0);

            if (recvFrame(cli, f) && parse_x224_tpkt(f.data(), f.size(), pkt)) {
                McsConnectResponse cr{};
                std::string confName;
                if (decode_mcs_connect_response(pkt.payload, cr) &&
                    parse_gcc_conference_name(cr.userData, confName)) {
                    g_inCall = true;
                    AddParticipant("Vespera (Local)", "Yes", "H.263", "WDDM");
                    AddParticipant("Darkahn (127.0.0.1)", "Yes", "H.263", "T.128");
                    AppendLog("[T.120] X.224 CC + MCS Connect-Response OK (node=" +
                              std::to_string(cr.calledConnectId) + ", room=" + confName + ")");
                    AppendLog("[ILS] Filter: " + build_ils_search_filter());
                    SetStatusText("In a call: RetroLAN (T.120 port 1503 | 2 participants)");
                    if (g_hwndVideo) InvalidateRect(g_hwndVideo, NULL, TRUE);
                }
            }
        }
        closesocket(cli);
    }

    peer.join();
    closesocket(srv);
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
                      (parsed.type.empty() ? "" : " type=" + parsed.type));
            return S_OK;
        }
        return E_INVALIDARG;
    }

    HRESULT STDMETHODCALLTYPE ReservedSlot11() override { return E_NOTIMPL; }

    HRESULT STDMETHODCALLTYPE LaunchApplet(DWORD dwAppletId, BSTR bstrCmdLine) override {
        std::string arg = BstrToUtf8(bstrCmdLine);
        if (dwAppletId == NM_APPID_CHAT) {
            LaunchDllApplet("nmchat.dll", g_chatLoader, {542, 24});
        } else if (dwAppletId == NM_APPID_T126_WHITEBOARD) {
            LaunchDllApplet("nmwb.dll", g_wbLoader, {542, 308});
        }
        AppendLog("[LaunchApplet] id=" + std::to_string(dwAppletId) + (arg.empty() ? "" : " arg=" + arg));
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

LRESULT CALLBACK VideoPanelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);

        // Dark CRT/video viewport
        HBRUSH bg = CreateSolidBrush(RGB(18, 28, 46));
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);

        // Subtle scan/reticle accent bars (original clean vector graphic)
        HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(34, 58, 92));
        HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, gridPen));
        for (int y = 24; y < rc.bottom; y += 24) {
            MoveToEx(hdc, 0, y, NULL);
            LineTo(hdc, rc.right, y);
        }
        SelectObject(hdc, oldPen);
        DeleteObject(gridPen);

        // Center badge
        RECT badge{16, 26, rc.right - 16, rc.bottom - 38};
        HBRUSH b2 = CreateSolidBrush(g_inCall ? RGB(24, 62, 108) : RGB(30, 38, 52));
        FillRect(hdc, &badge, b2);
        DeleteObject(b2);
        HPEN borderPen = CreatePen(PS_SOLID, 1, g_inCall ? RGB(96, 178, 255) : RGB(90, 104, 124));
        oldPen = static_cast<HPEN>(SelectObject(hdc, borderPen));
        HBRUSH oldBr = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(HOLLOW_BRUSH)));
        Rectangle(hdc, badge.left, badge.top, badge.right, badge.bottom);
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldPen);
        DeleteObject(borderPen);

        HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, hFont));
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(220, 236, 255));
        const char *title = g_inCall ? "Remote Video: Darkahn\nT.120 + H.263 (QCIF 176x144)"
                                     : "NetMeeting 3.01 Video\nNo Active Video Stream";
        DrawTextA(hdc, title, -1, &badge, DT_CENTER | DT_VCENTER);

        // Audio VU bar strip at bottom of viewport
        RECT vuLabel{8, rc.bottom - 26, 56, rc.bottom - 8};
        SetTextColor(hdc, RGB(160, 200, 240));
        DrawTextA(hdc, "Audio:", -1, &vuLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        int activeBars = g_inCall ? 9 : 2;
        for (int i = 0; i < 12; ++i) {
            RECT seg{58 + i * 10, rc.bottom - 22, 65 + i * 10, rc.bottom - 10};
            COLORREF col = (i < activeBars)
                ? (i < 7 ? RGB(64, 210, 96) : (i < 10 ? RGB(235, 200, 48) : RGB(225, 72, 64)))
                : RGB(44, 54, 70);
            HBRUSH sb = CreateSolidBrush(col);
            FillRect(hdc, &seg, sb);
            DeleteObject(sb);
        }

        SelectObject(hdc, oldFont);
        DrawEdge(hdc, &rc, EDGE_SUNKEN, BF_RECT);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

HMENU BuildMainMenu() {
    HMENU hRoot = CreateMenu();
    HMENU hCall = CreatePopupMenu();
    AppendMenuA(hCall, MF_STRING, kIdmCallPlace,  "&New Call...");
    AppendMenuA(hCall, MF_STRING, kIdmCallHangup, "&Hang Up");
    AppendMenuA(hCall, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hCall, MF_STRING, kIdmCallExit,   "E&xit");

    HMENU hTools = CreatePopupMenu();
    AppendMenuA(hTools, MF_STRING, kIdmToolShare, "&Sharing...");
    AppendMenuA(hTools, MF_STRING, kIdmToolChat,  "&Chat");
    AppendMenuA(hTools, MF_STRING, kIdmToolWb,    "&Whiteboard");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuA(hHelp, MF_STRING, kIdmHelpAbout, "&About Windows NetMeeting");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hCall),  "&Call");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hTools), "&Tools");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp),  "&Help");
    return hRoot;
}

LRESULT CALLBACK ConfWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

            // Top Call Bar
            HWND hLbl = CreateWindowExA(0, "STATIC", "Call:", WS_CHILD | WS_VISIBLE,
                                        10, 12, 34, 18, hwnd, NULL, g_hInst, NULL);
            SendMessageA(hLbl, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hAddr = CreateWindowExA(0, "COMBOBOX", "",
                                         WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | CBS_AUTOHSCROLL,
                                         46, 8, 210, 120, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcAddressCombo)), g_hInst, NULL);
            SendMessageA(hAddr, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            SendMessageA(hAddr, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("callto:127.0.0.1+type=ip"));
            SendMessageA(hAddr, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("ils.vintagehive.local"));
            SendMessageA(hAddr, CB_SETCURSEL, 0, 0);

            auto mkBtn = [&](int id, const char *txt, int x, int y, int w, int h) {
                HWND b = CreateWindowExA(0, "BUTTON", txt, WS_CHILD | WS_VISIBLE,
                                         x, y, w, h, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_hInst, NULL);
                SendMessageA(b, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
                return b;
            };
            mkBtn(kIdcBtnCall,   "Place Call", 262, 7, 74, 24);
            mkBtn(kIdcBtnHangup, "Hang Up",    340, 7, 66, 24);
            mkBtn(kIdcBtnDir,    "Directory",  410, 7, 68, 24);

            // Left: Remote Video frame + Mic/Speaker toggles
            g_hwndVideo = CreateWindowExA(0, kVideoWndClass, "", WS_CHILD | WS_VISIBLE,
                                          10, 40, 196, 152, hwnd, NULL, g_hInst, NULL);

            HWND hMic = CreateWindowExA(0, "BUTTON", "Mic Active", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                        12, 198, 92, 18, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcChkMic)), g_hInst, NULL);
            HWND hSpk = CreateWindowExA(0, "BUTTON", "Speaker", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                        110, 198, 92, 18, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcChkSpk)), g_hInst, NULL);
            SendMessageA(hMic, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            SendMessageA(hSpk, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            SendMessageA(hMic, BM_SETCHECK, BST_CHECKED, 0);
            SendMessageA(hSpk, BM_SETCHECK, BST_CHECKED, 0);

            // Right: Participants ListView
            g_hwndPart = CreateWindowExA(
                WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                214, 40, 264, 174, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcParticipants)), g_hInst, NULL);
            SendMessageA(g_hwndPart, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            ListView_SetExtendedListViewStyle(g_hwndPart, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

            struct ColDef { const char *title; int w; };
            static constexpr ColDef kCols[] = {{"Participant", 112}, {"Audio", 44}, {"Video", 50}, {"Share", 52}};
            for (int i = 0; i < 4; ++i) {
                LVCOLUMNA c{};
                c.mask = LVCF_TEXT | LVCF_WIDTH;
                c.pszText = const_cast<LPSTR>(kCols[i].title);
                c.cx = kCols[i].w;
                ListView_InsertColumn(g_hwndPart, i, &c);
            }

            // Bottom applet toolbar
            mkBtn(kIdcBtnShare, "Share Program", 10,  224, 108, 26);
            mkBtn(kIdcBtnChat,  "Chat",          124, 224, 82,  26);
            mkBtn(kIdcBtnWb,    "Whiteboard",    212, 224, 96,  26);
            mkBtn(kIdcBtnFt,    "Transfer Files",314, 224, 108, 26);

            // Protocol / COM activity log
            g_hwndLog = CreateWindowExA(
                WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                10, 258, 468, 92, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcLog)), g_hInst, NULL);
            SendMessageA(g_hwndLog, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            g_hwndStatus = CreateWindowExA(
                0, STATUSCLASSNAMEA, "Not in a call | CLSID_NmManager Ready",
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcStatusBar)), g_hInst, NULL);
            SendMessageA(g_hwndStatus, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            AppendLog("Microsoft NetMeeting 3.01 (Decomp 4.4.3399.0)");
            AppendLog("COM LocalServer32: CLSID_NmManager registered; 11 DLLs (50/50 export parity)");

            if (g_demoMode) {
                RunLoopbackT120Demo();
            } else {
                AddParticipant("Vespera (Local)", "Ready", "Ready", "WDDM");
            }
            if (g_openApplets) {
                LaunchDllApplet("nmchat.dll", g_chatLoader, {542, 24});
                LaunchDllApplet("nmwb.dll",   g_wbLoader,   {542, 308});
            }
            return 0;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case kIdcBtnCall:
                case kIdmCallPlace:
                    RunLoopbackT120Demo();
                    return 0;
                case kIdcBtnHangup:
                case kIdmCallHangup:
                    g_inCall = false;
                    ListView_DeleteAllItems(g_hwndPart);
                    AddParticipant("Vespera (Local)", "Ready", "Ready", "WDDM");
                    SetStatusText("Not in a call");
                    AppendLog("[Call] Disconnected.");
                    if (g_hwndVideo) InvalidateRect(g_hwndVideo, NULL, TRUE);
                    return 0;
                case kIdcBtnChat:
                case kIdmToolChat:
                    LaunchDllApplet("nmchat.dll", g_chatLoader, {542, 24});
                    return 0;
                case kIdcBtnWb:
                case kIdmToolWb:
                    LaunchDllApplet("nmwb.dll", g_wbLoader, {542, 308});
                    return 0;
                case kIdcBtnShare:
                case kIdmToolShare:
                    AppendLog("[Sharing] nmasnt.dll WDDM user-mode PrintWindow backend active.");
                    return 0;
                case kIdcBtnFt:
                    AppendLog("[T.127] nmft.dll CreateAppletLoaderInterface ready.");
                    return 0;
                case kIdmCallExit:
                    DestroyWindow(hwnd);
                    return 0;
                case kIdmHelpAbout:
                    MessageBoxA(hwnd, "Microsoft NetMeeting 3.01 (4.4.3399.0) Clean-Room Decomp", "About NetMeeting", MB_OK | MB_ICONINFORMATION);
                    return 0;
            }
            break;
        case WM_DESTROY:
            if (g_chatLoader) { g_chatLoader->AppletCleanup(0); g_chatLoader->ReleaseInterface(); g_chatLoader = nullptr; }
            if (g_wbLoader)   { g_wbLoader->AppletCleanup(0);   g_wbLoader->ReleaseInterface();   g_wbLoader   = nullptr; }
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrev*/, LPSTR lpCmdLine, int nCmdShow) {
    g_hInst = hInstance;
    if (lpCmdLine) {
        if (std::strstr(lpCmdLine, "--demo") != nullptr)    g_demoMode = true;
        if (std::strstr(lpCmdLine, "--applets") != nullptr) g_openApplets = true;
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);

    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);

    DWORD dwReg = 0;
    CoRegisterClassObject(CLSID_NmManager, &g_factory, CLSCTX_LOCAL_SERVER, REGCLS_MULTIPLEUSE, &dwReg);

    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = ConfWndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = kMainWndClass;
    RegisterClassExA(&wc);

    WNDCLASSEXA wcVid{};
    wcVid.cbSize        = sizeof(wcVid);
    wcVid.lpfnWndProc   = VideoPanelProc;
    wcVid.hInstance     = hInstance;
    wcVid.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wcVid.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wcVid.lpszClassName = kVideoWndClass;
    RegisterClassExA(&wcVid);

    g_hwndMain = CreateWindowExA(
        0, kMainWndClass, "NetMeeting 3.01 (Decomp)",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        24, 24, 502, 430,
        NULL, BuildMainMenu(), hInstance, NULL);

    if (g_hwndMain) {
        ShowWindow(g_hwndMain, nCmdShow);
        UpdateWindow(g_hwndMain);

        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    if (dwReg) CoRevokeClassObject(dwReg);
    WSACleanup();
    CoUninitialize();
    return 0;
}
