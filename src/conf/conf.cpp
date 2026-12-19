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

#include "nm_ui.h"
#include "nm_artwork.h"
#include "art_setup.h"
#include "resource.h"
#include "directory.h"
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
constexpr int kIdcBtnFt        = ID_FILES;
constexpr int kIdcChkMic       = 1011;
constexpr int kIdcChkSpk       = 1012;
constexpr int kIdcStatusBar    = 1013;

constexpr UINT kIdmCallPlace   = ID_CALL_NEW;
constexpr UINT kIdmCallHangup  = 2002;
constexpr UINT kIdmCallExit    = 2003;
constexpr UINT kIdmToolChat    = ID_CHAT;
constexpr UINT kIdmToolWb      = ID_BOARD;
constexpr UINT kIdmToolShare   = ID_SHARE;
constexpr UINT kIdmHelpAbout   = 2201;
constexpr UINT kIdmArtwork     = 2202;
constexpr UINT kIdmProperties  = 2004;
constexpr UINT kIdmDataOnly    = 2305;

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
bool      g_dataOnly    = false;
std::string g_roomName;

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

void AddParticipant(const char *name) {
    if (!g_hwndPart) return;
    int idx = ListView_GetItemCount(g_hwndPart);
    LVITEMA item{};
    item.mask = LVIF_TEXT | LVIF_IMAGE;
    item.iItem = idx;
    item.pszText = const_cast<LPSTR>(name);
    ListView_InsertItem(g_hwndPart, &item);
}

BOOL CALLBACK NotifyApplet(HWND hwnd, LPARAM) {
    char name[48]{};
    GetClassNameA(hwnd,name,sizeof(name));
    if (!lstrcmpA(name,"NmT120ChatClass") || !lstrcmpA(name,"NmT126WhiteboardClass"))
        SendMessageA(hwnd,nm::ui::CallState,g_inCall,g_demoMode && g_inCall);
    return TRUE;
}

// Executable applets are always siblings of the rebuilt host. In particular,
// never fall through to a copy in the artwork directory or working directory.
HMODULE OpenApplet(const nm::art::Source &source) {
    wchar_t path[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr,path,MAX_PATH);
    if (!n || n>=MAX_PATH) return nullptr;
    std::wstring target(path);
    target.resize(target.find_last_of(L'\\')+1);
    target += source.name;
    HANDLE file = CreateFileW(target.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                              OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return nullptr;
    HMODULE mod = nullptr;
    if (!nm::art::Matches(file,source.sha256)) mod = LoadLibraryW(target.c_str());
    CloseHandle(file);
    return mod;
}

bool LaunchDllApplet(const char *dllName, IAppletLoader *&slot, POINT pos) {
    if (!slot) {
        HMODULE hMod = OpenApplet(!lstrcmpA(dllName,"nmchat.dll") ? nm::art::chat : nm::art::board);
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
    if (FAILED(slot->AppletInvoke(FALSE, &pos))) return false;
    EnumThreadWindows(GetCurrentThreadId(),NotifyApplet,0);
    return true;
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
                    g_roomName = confName;
                    AddParticipant("Vespera (Local)");
                    AddParticipant("Darkahn (127.0.0.1)");
                    AppendLog("[T.120] X.224 CC + MCS Connect-Response OK (node=" +
                              std::to_string(cr.calledConnectId) + ", room=" + confName + ")");
                    AppendLog("[ILS] Filter: " + build_ils_search_filter());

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
            LaunchDllApplet("nmchat.dll", g_chatLoader, {298, 12});
        } else if (dwAppletId == NM_APPID_T126_WHITEBOARD) {
            LaunchDllApplet("nmwb.dll", g_wbLoader, {298, 340});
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

// The 2001 reference has a 244 x 433 client at 96 DPI. Keep non-client
// metrics native so the content stays the same size under other themes.
constexpr DWORD kMainStyle = (WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX) | WS_CLIPCHILDREN;
constexpr int kVideo = 1014, kPlay = 1015, kInset = 1016, kAudio = 1017;
constexpr int kPeople = 2301, kLog = 2302, kAlwaysOnTop = 2303, kStatus = 2304;
int g_panel = kPeople;

using nm::ui::Symbol;
struct Tool {
    int id;
    Symbol icon;
    const char *name;
    int resource;
    HBITMAP strip{};
};

HBITMAP g_splash{};
HICON g_aboutIcon{}, g_meetingIcon{};
Tool kButtons[] = {
    {kIdcBtnCall, Symbol::Phone, "Place Call", 121},
    {kIdcBtnHangup, Symbol::HangUp, "End Call", 122},
    {kIdcBtnDir, Symbol::Book, "Find Someone in a Directory", 119},
    {kPlay, Symbol::Play, "Start Video", 139},
    {kInset, Symbol::Inset, "Picture in Picture", 142},
    {kAudio, Symbol::Sound, "Adjust Audio Volume", 141},
    {kIdcBtnShare, Symbol::Share, "Share Program", 123},
    {kIdcBtnChat, Symbol::Chat, "Chat", 124},
    {kIdcBtnWb, Symbol::Board, "Whiteboard", 120},
    {kIdcBtnFt, Symbol::Files, "Transfer Files", 183},
};

LRESULT CALLBACK VideoPanelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(dc,&rc,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        // Original overlapping screens, no embedded OEM splash or live feed.
        int cx = rc.right / 2, cy = rc.bottom / 2;
        if (g_splash) {
            nm::art::Paint(dc,g_splash,cx-60,cy-36,120,72,0,0,false);
            EndPaint(hwnd,&ps);
            return 0;
        }
        constexpr COLORREF colors[] = {RGB(100,156,240), RGB(236,154,93), RGB(101,218,81), RGB(255,217,0)};
        for (int i = 0; i < 4; ++i) {
            RECT screen{cx-48+9*i,cy-4-9*i,cx-15+9*i,cy+21-9*i};
            HBRUSH border = CreateSolidBrush(colors[i]);
            FillRect(dc,&screen,border);
            DeleteObject(border);
            InflateRect(&screen,-3,-3);
            FillRect(dc,&screen,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        }
        nm::ui::Glyph(dc,Symbol::Computers,cx-15,cy-29);
        HFONT font = CreateFontA(-15,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,"Arial");
        HGDIOBJ oldFont = SelectObject(dc,font);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(255,255,255));
        TextOutA(dc,cx-38,cy+2,"Windows",7);
        TextOutA(dc,cx-17,cy+15,"NetMeeting",10);
        SelectObject(dc,oldFont);
        DeleteObject(font);
        EndPaint(hwnd,&ps);
        return 0;
    }
    return DefWindowProcA(hwnd,msg,wParam,lParam);
}

void ChooseArtwork(HWND owner, bool change) {
    const auto selected = art_setup::choose(owner,L"NetMeeting-3.01",L"NetMeeting 3.01",
        L"Select the original conf.exe from a folder that also contains nmchat.dll and nmwb.dll.",
        {{L"conf.exe",L"*.exe",nm::art::ValidateInstall,nm::art::InstallIssue}},change);
    // The main window owns its artwork for its lifetime. Keep later applet
    // launches consistent with that choice until the entire host restarts.
    if (!change && !selected.empty() && !selected[0].empty()) {
        auto dir = nm::art::FolderOf(selected[0]);
        if (!dir.empty()) SetEnvironmentVariableW(nm::art::kDirectory,dir.c_str());
    }
}

INT_PTR CALLBACK InfoProc(HWND dialog, UINT msg, WPARAM wp, LPARAM) {
    if (msg==WM_INITDIALOG) {
        HICON icon = GetDlgItem(dialog,IDC_ROOM_NAME) ? g_meetingIcon : g_aboutIcon;
        SendDlgItemMessageA(dialog,IDC_APP_ICON,STM_SETICON,reinterpret_cast<WPARAM>(icon),0);
        if (GetDlgItem(dialog,IDC_ROOM_NAME))
            SetDlgItemTextA(dialog,IDC_ROOM_NAME,g_roomName.c_str());
        else
            SetDlgItemTextA(dialog,IDC_ART_STATE,g_splash
                ? "The main window uses the original local NetMeeting artwork."
                : "The main window uses the built-in artwork.");
        return TRUE;
    }
    if (msg==WM_COMMAND && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        EndDialog(dialog,LOWORD(wp));
        return TRUE;
    }
    return FALSE;
}

HMENU BuildMainMenu() {
    HMENU menu = CreateMenu();
    auto submenu = [&](const char *title) {
        HMENU sub = CreatePopupMenu();
        AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),title);
        return sub;
    };
    HMENU call = submenu("&Call");
    AppendMenuA(call,MF_STRING,kIdmCallPlace,"&New Call...\tCtrl+N");
    AppendMenuA(call,MF_GRAYED,0,"Host &Meeting...");
    AppendMenuA(call,MF_GRAYED,kIdmProperties,"Meeting &Properties...");
    AppendMenuA(call,MF_SEPARATOR,0,nullptr);
    AppendMenuA(call,MF_GRAYED,0,"&Log On to Microsoft Internet Directory");
    AppendMenuA(call,MF_STRING,ID_CALL_DIRECTORY,"&Directory");
    AppendMenuA(call,MF_SEPARATOR,0,nullptr);
    AppendMenuA(call,MF_GRAYED,0,"D&o Not Disturb");
    AppendMenuA(call,MF_GRAYED,0,"A&utomatically Accept Calls");
    AppendMenuA(call,MF_STRING,ID_CALL_SPEEDDIAL,"Create &SpeedDial...");
    AppendMenuA(call,MF_SEPARATOR,0,nullptr);
    AppendMenuA(call,MF_GRAYED,kIdmCallHangup,"&Hang Up");
    AppendMenuA(call,MF_STRING,kIdmCallExit,"E&xit");

    HMENU view = submenu("&View");
    AppendMenuA(view,MF_CHECKED,kStatus,"&Status Bar");
    AppendMenuA(view,MF_GRAYED,0,"&Dial Pad\tCtrl+D");
    AppendMenuA(view,MF_GRAYED,0,"&Picture-in-Picture");
    AppendMenuA(view,MF_GRAYED,0,"&My Video (New Window)");
    AppendMenuA(view,MF_SEPARATOR,0,nullptr);
    AppendMenuA(view,MF_STRING,kIdmDataOnly,"Data &Only");
    AppendMenuA(view,MF_SEPARATOR,0,nullptr);
    AppendMenuA(view,MF_CHECKED,kPeople,"P&eople in Meeting");
    AppendMenuA(view,MF_STRING,kAudio,"Audio &Controls");
    AppendMenuA(view,MF_STRING,kLog,"Activity &Log");
    AppendMenuA(view,MF_SEPARATOR,0,nullptr);
    AppendMenuA(view,MF_STRING,kAlwaysOnTop,"&Always on Top");

    HMENU tools = submenu("&Tools");
    AppendMenuA(tools,MF_GRAYED,0,"&Video");
    AppendMenuA(tools,MF_GRAYED,0,"&Audio Tuning Wizard...");
    AppendMenuA(tools,MF_SEPARATOR,0,nullptr);
    AppendMenuA(tools,MF_STRING,kIdmToolShare,"&Sharing\tCtrl+S");
    AppendMenuA(tools,MF_STRING,kIdmToolChat,"Cha&t\tCtrl+T");
    AppendMenuA(tools,MF_STRING,kIdmToolWb,"&Whiteboard\tCtrl+W");
    AppendMenuA(tools,MF_STRING,kIdcBtnFt,"&File Transfer\tCtrl+F");
    AppendMenuA(tools,MF_SEPARATOR,0,nullptr);
    AppendMenuA(tools,MF_GRAYED,0,"&Remote Desktop Sharing...");
    AppendMenuA(tools,MF_GRAYED,0,"&Options...");
    HMENU help = submenu("&Help");
    AppendMenuA(help,MF_STRING,kIdmArtwork,"Art&work...");
    AppendMenuA(help,MF_SEPARATOR,0,nullptr);
    AppendMenuA(help,MF_STRING,kIdmHelpAbout,"&About Windows NetMeeting");
    return menu;
}

void SelectPanel(HWND hwnd, int panel) {
    g_panel = panel;
    for (int id : {kPeople,kAudio,kLog})
        CheckMenuItem(GetMenu(hwnd),id,MF_BYCOMMAND | (panel == id ? MF_CHECKED : MF_UNCHECKED));
    ShowWindow(g_hwndPart,panel == kPeople ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hwndLog,panel == kLog ? SW_SHOW : SW_HIDE);
    for (int id : {kIdcChkMic,kIdcChkSpk})
        ShowWindow(GetDlgItem(hwnd,id),panel == kAudio ? SW_SHOW : SW_HIDE);
    InvalidateRect(GetDlgItem(hwnd,kAudio),nullptr,TRUE);
}

void Layout(HWND hwnd) {
    RECT rc{}, sb{};
    GetClientRect(hwnd,&rc);
    SendMessageA(g_hwndStatus,WM_SIZE,0,0);
    GetWindowRect(g_hwndStatus,&sb);
    if (!(GetWindowLongPtrA(g_hwndStatus,GWL_STYLE) & WS_VISIBLE)) sb = {};
    int w = rc.right, footer = rc.bottom - (sb.bottom - sb.top) - 53;
    int parts[] = {w-42,-1};
    SendMessageA(g_hwndStatus,SB_SETPARTS,2,reinterpret_cast<LPARAM>(parts));
    auto move = [&](int id, int x, int y, int cx, int cy) {
        MoveWindow(GetDlgItem(hwnd,id),x,y,cx,cy,TRUE);
    };
    move(kIdcAddressCombo,7,11,w-64,110);
    move(kVideo,7,44,w-64,148);
    for (int i=0; i<3; ++i) {
        move(kButtons[i].id,w-53,6+i*38,44,34);
        move(kButtons[3+i].id,(w-64)*(1+2*i)/6-15,198,44,34);
    }
    for (int i=0; i<4; ++i)
        move(kButtons[6+i].id,12+i*(w-73)/3,footer,46,46);
    // Data Only removes the media pane. Keep the call buttons in their
    // existing column and give the vacated space to the participant list.
    int panelTop = g_dataOnly ? 44 : 238;
    int panelWidth = g_dataOnly ? w-64 : w-16;
    move(kIdcParticipants,7,panelTop,panelWidth,footer-panelTop-4);
    GetClientRect(g_hwndPart,&rc);
    ListView_SetColumnWidth(g_hwndPart,0,rc.right);
    move(kIdcLog,7,panelTop,panelWidth,footer-panelTop-4);
    move(kIdcChkMic,16,245,w-32,18);
    move(kIdcChkSpk,16,267,w-32,18);
}

void ToggleDataOnly(HWND hwnd) {
    g_dataOnly = !g_dataOnly;
    if (g_dataOnly && g_panel==kAudio) SelectPanel(hwnd,kPeople);
    CheckMenuItem(GetMenu(hwnd),kIdmDataOnly,g_dataOnly ? MF_CHECKED : MF_UNCHECKED);
    EnableMenuItem(GetMenu(hwnd),kAudio,g_dataOnly ? MF_GRAYED : MF_ENABLED);
    for (int id : {kVideo,kPlay,kInset,kAudio})
        ShowWindow(GetDlgItem(hwnd,id),g_dataOnly ? SW_HIDE : SW_SHOW);
    Layout(hwnd);
}

void SyncCallState(HWND hwnd) {
    EnumThreadWindows(GetCurrentThreadId(),NotifyApplet,0);
    SetWindowTextA(hwnd,g_inCall ? "NetMeeting - 1 Connection" : "NetMeeting - Not in a Call");
    EnableWindow(GetDlgItem(hwnd,kIdcBtnHangup),g_inCall);
    EnableMenuItem(GetMenu(hwnd),kIdmProperties,g_inCall ? MF_ENABLED : MF_GRAYED);
    EnableMenuItem(GetMenu(hwnd),kIdmCallHangup,g_inCall ? MF_ENABLED : MF_GRAYED);
    EnableWindow(GetDlgItem(hwnd,kIdcBtnCall),!g_inCall);
    EnableMenuItem(GetMenu(hwnd),kIdmCallPlace,g_inCall ? MF_GRAYED : MF_ENABLED);
    SetStatusText(g_inCall ? "In a call (loopback)" : "Not in a call");
}

void ExplainDemo(HWND owner) {
    MessageBoxA(owner,"This build supports only a local test call. Choose 127.0.0.1 to run the loopback demo.",
                "NetMeeting",MB_OK | MB_ICONINFORMATION);
}

using nm::directory::IsLoopback;

INT_PTR CALLBACK DialProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    HWND addr = GetDlgItem(dlg,IDC_TO);
    HWND edit = reinterpret_cast<HWND>(SendMessageA(addr,CBEM_GETEDITCONTROL,0,0));
    switch (msg) {
        case WM_INITDIALOG: {
            char address[256]{};
            GetDlgItemTextA(GetParent(dlg),kIdcAddressCombo,address,sizeof(address));
            SendMessageA(edit,EM_SETLIMITTEXT,255,0);
            for (const char *endpoint : {"127.0.0.1","localhost","callto:127.0.0.1+type=ip"}) {
                COMBOBOXEXITEMA item{};
                item.mask = CBEIF_TEXT;
                item.iItem = -1;
                item.pszText = const_cast<char *>(endpoint);
                SendMessageA(addr,CBEM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&item));
            }
            SetWindowTextA(edit,address);
            for (const char *kind : {"Automatic","Network"})
                SendDlgItemMessageA(dlg,IDC_USING,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(kind));
            SendDlgItemMessageA(dlg,IDC_USING,CB_SETCURSEL,0,0);
            EnableWindow(GetDlgItem(dlg,IDOK),address[0] != 0);
            return TRUE;
        }
        case WM_HELP:
            ExplainDemo(dlg);
            return TRUE;
        case WM_DRAWITEM:
            if (wp == IDC_BOOK) {
                nm::ui::Button(*reinterpret_cast<DRAWITEMSTRUCT *>(lp),Symbol::Book,false);
                return TRUE;
            }
            break;
        case WM_COMMAND:
            switch (LOWORD(wp)) {
                case IDC_TO:
                    if (HIWORD(wp) == CBN_EDITCHANGE || HIWORD(wp) == CBN_SELCHANGE)
                        EnableWindow(GetDlgItem(dlg,IDOK),HIWORD(wp) == CBN_SELCHANGE || GetWindowTextLengthA(edit)>0);
                    return TRUE;
                case IDC_BOOK: {
                    auto selected = nm::directory::Find(dlg,true);
                    if (!selected.empty()) {
                        SetWindowTextA(edit,selected.c_str());
                        SendDlgItemMessageA(dlg,IDC_USING,CB_SETCURSEL,1,0);
                        EnableWindow(GetDlgItem(dlg,IDOK),TRUE);
                        SetFocus(GetDlgItem(dlg,IDOK));
                    }
                    return TRUE;
                }
                case IDOK: {
                    char text[256]{};
                    GetWindowTextA(edit,text,sizeof(text));
                    if (!IsLoopback(text)) {
                        ExplainDemo(dlg);
                        return TRUE;
                    }
                    SetDlgItemTextA(GetParent(dlg),kIdcAddressCombo,text);
                    EndDialog(dlg,IDOK);
                    return TRUE;
                }
                case IDCANCEL:
                    EndDialog(dlg,IDCANCEL);
                    return TRUE;
            }
    }
    return FALSE;
}

void StartCall(HWND hwnd, bool prompt) {
    if (g_inCall) return;
    char address[256]{};
    GetDlgItemTextA(hwnd,kIdcAddressCombo,address,sizeof(address));
    if ((prompt || !IsLoopback(address)) &&
        DialogBoxParamA(g_hInst,MAKEINTRESOURCEA(IDD_DIAL),hwnd,DialProc,0) != IDOK) return;
    RunLoopbackT120Demo();
    SyncCallState(hwnd);
    if (!g_inCall) SetStatusText("Loopback call failed");
}

void MakeControls(HWND hwnd) {
    HWND tips = CreateWindowExA(WS_EX_TOPMOST,TOOLTIPS_CLASSA,nullptr,WS_POPUP | TTS_ALWAYSTIP,
                                0,0,0,0,hwnd,nullptr,g_hInst,nullptr);
    auto child = [&](int id, const char *cls, const char *title, DWORD style, DWORD ex=0) {
        HWND h = CreateWindowExA(ex,cls,title,WS_CHILD | style,0,0,0,0,hwnd,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),g_hInst,nullptr);
        SendMessageA(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),FALSE);
        return h;
    };
    HWND addr = child(kIdcAddressCombo,"COMBOBOX","",WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWN | CBS_AUTOHSCROLL);
    SendMessageA(addr,CB_LIMITTEXT,255,0);
    SendMessageA(addr,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("127.0.0.1"));
    SendMessageA(addr,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("callto:127.0.0.1+type=ip"));
    g_hwndVideo = child(kVideo,kVideoWndClass,"",WS_VISIBLE,WS_EX_CLIENTEDGE);
    for (const auto &tool : kButtons) {
        HWND btn = child(tool.id,"BUTTON",tool.name,WS_VISIBLE | BS_OWNERDRAW | WS_TABSTOP);
        TOOLINFOA tip{};
        tip.cbSize = sizeof(tip);
        tip.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
        tip.hwnd = hwnd;
        tip.uId = reinterpret_cast<UINT_PTR>(btn);
        tip.lpszText = const_cast<char *>(tool.name);
        SendMessageA(tips,TTM_ADDTOOLA,0,reinterpret_cast<LPARAM>(&tip));
    }
    g_hwndPart = child(kIdcParticipants,WC_LISTVIEWA,"",WS_VISIBLE | WS_TABSTOP | LVS_REPORT |
                       LVS_SINGLESEL,WS_EX_CLIENTEDGE);
    ListView_SetExtendedListViewStyle(g_hwndPart,LVS_EX_FULLROWSELECT);
    HIMAGELIST people = ImageList_Create(16,16,ILC_COLOR24 | ILC_MASK,1,1);
    HICON person = nm::ui::SmallIcon(Symbol::Person);
    ImageList_AddIcon(people,person);
    DestroyIcon(person);
    ListView_SetImageList(g_hwndPart,people,LVSIL_SMALL);
    LVCOLUMNA col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.pszText = const_cast<LPSTR>("Name");
    col.cx = 220;
    ListView_InsertColumn(g_hwndPart,0,&col);
    child(kIdcChkMic,"BUTTON","&Microphone",BS_AUTOCHECKBOX | WS_TABSTOP);
    child(kIdcChkSpk,"BUTTON","&Speaker",BS_AUTOCHECKBOX | WS_TABSTOP);
    CheckDlgButton(hwnd,kIdcChkMic,BST_CHECKED);
    CheckDlgButton(hwnd,kIdcChkSpk,BST_CHECKED);
    g_hwndLog = child(kIdcLog,"EDIT","",WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL |
                       ES_READONLY,WS_EX_CLIENTEDGE);
    g_hwndStatus = child(kIdcStatusBar,STATUSCLASSNAMEA,"",WS_VISIBLE);
    Layout(hwnd);
    SendMessageA(g_hwndStatus,SB_SETTEXTA,1 | SBT_OWNERDRAW,0);
    AppendLog("NetMeeting 3.01 (clean-room build)");
    AppendLog("Only local loopback calling is supported.");
    AppendLog(g_splash ? "Artwork: matched local conf.exe (3.01)." : "Artwork: built-in GDI.");
    if (g_demoMode) RunLoopbackT120Demo();
    SyncCallState(hwnd);
    if (g_openApplets) {
        LaunchDllApplet("nmchat.dll",g_chatLoader,{298,12});
        LaunchDllApplet("nmwb.dll",g_wbLoader,{298,340});
    }
}

LRESULT CALLBACK ConfWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_GETMINMAXINFO: {
            RECT minSize{0,0,244,366};
            AdjustWindowRectEx(&minSize,kMainStyle,TRUE,0);
            auto *limits = reinterpret_cast<MINMAXINFO *>(lParam);
            limits->ptMinTrackSize = {minSize.right-minSize.left,minSize.bottom-minSize.top};
            return 0;
        }
        case WM_CREATE:
            MakeControls(hwnd);
            return 0;
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED && g_hwndStatus) Layout(hwnd);
            return 0;
        case WM_DRAWITEM: {
            auto &item = *reinterpret_cast<DRAWITEMSTRUCT *>(lParam);
            if (item.CtlID == kIdcStatusBar) {
                nm::ui::Glyph(item.hDC,Symbol::Computers,item.rcItem.left+9,item.rcItem.top-1);
                return TRUE;
            }
            for (const auto &tool : kButtons) {
                if (item.CtlID == static_cast<UINT>(tool.id)) {
                    bool audio = tool.id == kAudio && g_panel == kAudio;
                    if (tool.strip) nm::art::DrawButton(item,tool.strip,audio ? 1 : 0);
                    else nm::ui::Button(item,tool.icon,true,audio);
                    return TRUE;
                }
            }
            break;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case kIdcBtnCall:
                case kIdmCallPlace:
                    StartCall(hwnd,LOWORD(wParam) == kIdmCallPlace);
                    return 0;
                case kIdcBtnHangup:
                case kIdmCallHangup:
                    g_inCall = false;
                    g_roomName.clear();
                    ListView_DeleteAllItems(g_hwndPart);
                    SyncCallState(hwnd);
                    AppendLog("[Call] Disconnected.");
                    return 0;
                case kIdmDataOnly:
                    ToggleDataOnly(hwnd);
                    return 0;
                case kPeople:
                case kLog:
                case kAudio:
                    if (g_dataOnly && LOWORD(wParam) == kAudio) return 0;
                    SelectPanel(hwnd,g_panel == LOWORD(wParam) ? kPeople : LOWORD(wParam));
                    return 0;
                case kStatus: {
                    bool show = !IsWindowVisible(g_hwndStatus);
                    ShowWindow(g_hwndStatus,show ? SW_SHOW : SW_HIDE);
                    CheckMenuItem(GetMenu(hwnd),kStatus,show ? MF_CHECKED : MF_UNCHECKED);
                    Layout(hwnd);
                    return 0;
                }
                case kAlwaysOnTop: {
                    bool top = !(GetWindowLongPtrA(hwnd,GWL_EXSTYLE) & WS_EX_TOPMOST);
                    SetWindowPos(hwnd,top ? HWND_TOPMOST : HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE | SWP_NOSIZE);
                    CheckMenuItem(GetMenu(hwnd),kAlwaysOnTop,top ? MF_CHECKED : MF_UNCHECKED);
                    return 0;
                }
                case kIdcBtnDir:
                case ID_CALL_DIRECTORY: {
                    auto selected = nm::directory::Find(hwnd,!g_inCall);
                    if (!selected.empty()) {
                        SetDlgItemTextA(hwnd,kIdcAddressCombo,selected.c_str());
                        StartCall(hwnd,false);
                    }
                    return 0;
                }
                case ID_CALL_SPEEDDIAL: {
                    char address[256]{};
                    GetDlgItemTextA(hwnd,kIdcAddressCombo,address,sizeof(address));
                    if (nm::directory::CreateSpeedDial(hwnd,address))
                        SetStatusText("Added to Speed Dial (session only)");
                    return 0;
                }
                case kIdcBtnChat:
                case kIdmToolChat:
                    LaunchDllApplet("nmchat.dll",g_chatLoader,{298,12});
                    return 0;
                case kIdcBtnWb:
                case kIdmToolWb:
                    LaunchDllApplet("nmwb.dll",g_wbLoader,{298,340});
                    return 0;
                case kIdcBtnShare:
                case kIdmToolShare:
                case kIdcBtnFt:
                case kPlay:
                case kInset:
                    MessageBoxA(hwnd,"This tool is unavailable in the local loopback build.",
                                "NetMeeting",MB_OK | MB_ICONINFORMATION);
                    return 0;
                case kIdmCallExit:
                    DestroyWindow(hwnd);
                    return 0;
                case kIdmArtwork:
                    ChooseArtwork(hwnd,true);
                    return 0;
                case kIdmProperties:
                    if (g_inCall) DialogBoxParamA(g_hInst,MAKEINTRESOURCEA(IDD_MEETING),hwnd,InfoProc,0);
                    return 0;
                case kIdmHelpAbout:
                    DialogBoxParamA(g_hInst,MAKEINTRESOURCEA(IDD_ABOUT),hwnd,InfoProc,0);
                    return 0;
            }
            break;
        case WM_DESTROY:
            if (g_chatLoader) { g_chatLoader->AppletCleanup(0); g_chatLoader->ReleaseInterface(); g_chatLoader = nullptr; }
            if (g_wbLoader)   { g_wbLoader->AppletCleanup(0);   g_wbLoader->ReleaseInterface();   g_wbLoader   = nullptr; }
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd,msg,wParam,lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrev*/, LPSTR lpCmdLine, int nCmdShow) {
    g_hInst = hInstance;
    if (lpCmdLine) {
        if (std::strstr(lpCmdLine, "--demo") != nullptr)    g_demoMode = true;
        if (std::strstr(lpCmdLine, "--applets") != nullptr) g_openApplets = true;
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_USEREX_CLASSES};
    InitCommonControlsEx(&icc);

    // No interactive prompt for headless runs, COM activation or an explicit
    // artwork override. --built-in also suppresses that override for this run.
    if (lpCmdLine && std::strstr(lpCmdLine,"--built-in"))
        SetEnvironmentVariableW(nm::art::kDirectory,nullptr);
    else if ((!lpCmdLine || !*lpCmdLine) && !GetEnvironmentVariableW(nm::art::kDirectory,nullptr,0))
        ChooseArtwork(nullptr,false);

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
    {
        nm::art::Resources art(nm::art::host);
        g_splash = art.Bitmap(202);
        for (auto &tool : kButtons) tool.strip = art.Bitmap(tool.resource);
        // 3.01 conf.exe RT_DIALOG 152 references group 2. Dialog 143 uses 90.
        g_aboutIcon = art.Icon(2,32);
        g_meetingIcon = art.Icon(90,32);
        if (!g_aboutIcon) g_aboutIcon = nm::ui::SmallIcon(Symbol::Computers);
        if (!g_meetingIcon) g_meetingIcon = nm::ui::SmallIcon(Symbol::Person);
        wc.hIconSm = art.Icon(2);
        if (!wc.hIconSm) wc.hIconSm = nm::ui::SmallIcon(Symbol::Computers);
    }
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

    RECT initial{0,0,244,433};
    AdjustWindowRectEx(&initial,kMainStyle,TRUE,0);
    g_hwndMain = CreateWindowExA(
        0, kMainWndClass, "NetMeeting - Not in a Call", kMainStyle,
        24, 24, initial.right-initial.left, initial.bottom-initial.top,
        NULL, BuildMainMenu(), hInstance, NULL);

    if (g_hwndMain) {
        ShowWindow(g_hwndMain, nCmdShow);
        UpdateWindow(g_hwndMain);

        HACCEL keys = LoadAcceleratorsA(hInstance,MAKEINTRESOURCEA(IDR_KEYS));
        HWND address = GetDlgItem(g_hwndMain,kIdcAddressCombo);
        SetFocus(address);
        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            if ((msg.hwnd == g_hwndMain || IsChild(g_hwndMain,msg.hwnd)) &&
                TranslateAcceleratorA(g_hwndMain,keys,&msg)) continue;
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN &&
                (msg.hwnd == address || IsChild(address,msg.hwnd)) &&
                !SendMessageA(address,CB_GETDROPPEDSTATE,0,0)) {
                StartCall(g_hwndMain,false);
                continue;
            }
            HWND root = GetAncestor(msg.hwnd,GA_ROOT);
            if (root == g_hwndMain && IsDialogMessageA(root,&msg)) continue;
            if (root && root != g_hwndMain && msg.message == WM_KEYDOWN && msg.wParam == VK_TAB) {
                char name[48]{};
                GetClassNameA(root,name,sizeof(name));
                if (!lstrcmpA(name,"NmT120ChatClass") && IsDialogMessageA(root,&msg)) continue;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    DestroyIcon(wc.hIconSm);
    DestroyIcon(g_aboutIcon);
    DestroyIcon(g_meetingIcon);
    if (g_splash) DeleteObject(g_splash);
    for (auto &tool : kButtons) if (tool.strip) DeleteObject(tool.strip);
    if (dwReg) CoRevokeClassObject(dwReg);
    WSACleanup();
    CoUninitialize();
    return 0;
}
