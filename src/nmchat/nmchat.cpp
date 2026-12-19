// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmchat.dll
// Reference ImageBase: 0x6AA00000 (.text = 34,713 bytes, 1 export)
//   @1 CreateAppletLoaderInterface @ 0x6AA01D20
//
// Provides the T.120 Chat Applet Loader and an interactive classic Win32 Chat window
// matching retail nmchat.dll menus (&File, &Edit, &View, &Help) and MCS Chat PDU framing.

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <richedit.h>
#include <array>
#include <vector>
#include <stdint.h>

#include <string>

#include "mcs_gcc.h"
#include "nm_ui.h"
#include "nm_artwork.h"
#include "resource.h"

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

// Original nmchat.dll dialogs 103 and 108. Preferences are local to this
// applet instance. Message content and wire encoding are unchanged.
struct ChatDisplay {
    bool name = true, date = false, time = false;
    int format = IDC_BELOW;
};
ChatDisplay g_display;
HICON g_chatIcon{};
HICON g_formatIcons[3]{};

// NetMeeting 3.01 nmchat.dll RT_DIALOG 108 at 0x6AA10BC8 uses these
// separate controls for incoming, incoming private, sent and sent private.
enum Category { Received, ReceivedPrivate, Sent, SentPrivate, CategoryCount };
constexpr int kFontButtons[] = {1017,1019,1016,1018};
constexpr int kFontSamples[] = {1021,1022,1023,1024};
struct MessageFont {
    LOGFONTA font{};
    COLORREF color = GetSysColor(COLOR_WINDOWTEXT);
    int points = 0;
};
using FontSet = std::array<MessageFont,CategoryCount>;
struct Entry {
    Category category;
    std::string text;
};
FontSet g_fonts;
std::vector<Entry> g_history;
HMODULE g_richEdit{};

int VerticalDpi(HWND hwnd) {
    HDC dc = GetDC(hwnd);
    int dpi = GetDeviceCaps(dc,LOGPIXELSY);
    ReleaseDC(hwnd,dc);
    return dpi ? dpi : 96;
}

struct OptionsDraft {
    FontSet fonts = g_fonts;
    HFONT samples[CategoryCount]{};
    ~OptionsDraft() {
        for (HFONT font : samples) if (font) DeleteObject(font);
    }

    void Preview(HWND dlg, int i) {
        const auto &setting = fonts[i];
        LOGFONTA display = setting.font;
        // Keep the face and effects visible inside the fixed 14-DLU field.
        if (display.lfHeight < -15 || display.lfHeight>15) display.lfHeight = -15;
        HFONT h = CreateFontIndirectA(&display);
        if (h) {
            SendDlgItemMessageA(dlg,kFontSamples[i],WM_SETFONT,reinterpret_cast<WPARAM>(h),TRUE);
            if (samples[i]) DeleteObject(samples[i]);
            samples[i] = h;
        }
        std::string summary = std::string(setting.font.lfFaceName) + ", " +
                              std::to_string(setting.points/10) + " pt";
        SetDlgItemTextA(dlg,kFontSamples[i],summary.c_str());
    }

    void Pick(HWND dlg, int i) {
        MessageFont choice = fonts[i];
        CHOOSEFONTA cf{};
        cf.lStructSize = sizeof(cf);
        cf.hwndOwner = dlg;
        cf.lpLogFont = &choice.font;
        cf.rgbColors = choice.color;
        // Retail sets 0x10141 at 0x6AA05E89, then calls ChooseFontA at 0x6AA05EA0.
        cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_EFFECTS | CF_FORCEFONTEXIST;
        if (ChooseFontA(&cf)) {
            choice.color = cf.rgbColors;
            choice.points = cf.iPointSize;
            fonts[i] = choice;
            Preview(dlg,i);
        } else if (CommDlgExtendedError()) {
            MessageBoxA(dlg,"Unable to open the font dialog.","Chat",MB_ICONWARNING);
        }
    }
};

void InsertEntry(HWND edit, const Entry &entry) {
    int end = GetWindowTextLengthA(edit);
    SendMessageA(edit,EM_SETSEL,end,end);
    if (g_richEdit) {
        const auto &setting = g_fonts[entry.category];
        const auto &font = setting.font;
        CHARFORMATA style{};
        style.cbSize = sizeof(style);
        style.dwMask = CFM_FACE | CFM_SIZE | CFM_CHARSET | CFM_COLOR |
                       CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE | CFM_STRIKEOUT;
        if (font.lfWeight >= FW_BOLD) style.dwEffects |= CFE_BOLD;
        if (font.lfItalic) style.dwEffects |= CFE_ITALIC;
        if (font.lfUnderline) style.dwEffects |= CFE_UNDERLINE;
        if (font.lfStrikeOut) style.dwEffects |= CFE_STRIKEOUT;
        style.yHeight = setting.points * 2; // tenths of a point to twips
        style.crTextColor = setting.color;
        style.bCharSet = font.lfCharSet;
        style.bPitchAndFamily = font.lfPitchAndFamily;
        lstrcpynA(style.szFaceName,font.lfFaceName,LF_FACESIZE);
        SendMessageA(edit,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&style));
    }
    SendMessageA(edit,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(entry.text.c_str()));
}

void RenderHistory(HWND hwnd) {
    HWND edit = GetDlgItem(hwnd,kIdcTranscript);
    SendMessageA(edit,WM_SETREDRAW,FALSE,0);
    SetWindowTextA(edit,"");
    for (const auto &entry : g_history) InsertEntry(edit,entry);
    SendMessageA(edit,WM_SETREDRAW,TRUE,0);
    SendMessageA(edit,EM_SCROLLCARET,0,0);
    InvalidateRect(edit,nullptr,TRUE);
}

void AppendTranscript(HWND hwnd, Category category, const std::string &text) {
    g_history.push_back({category,text+"\r\n"});
    HWND edit = GetDlgItem(hwnd,kIdcTranscript);
    InsertEntry(edit,g_history.back());
    SendMessageA(edit,EM_SCROLLCARET,0,0);
}

void ChatLayout(HWND hwnd);

std::string DisplayLine(const std::string &sender, const std::string &body) {
    SYSTEMTIME now{};
    GetLocalTime(&now);
    std::string info;
    auto append = [&](const std::string &part) {
        if (!info.empty()) info += " ";
        info += part;
    };
    char text[128]{};
    if (g_display.name) append(sender);
    if (g_display.date && GetDateFormatA(LOCALE_USER_DEFAULT,DATE_SHORTDATE,&now,nullptr,text,sizeof(text)))
        append(text);
    if (g_display.time && GetTimeFormatA(LOCALE_USER_DEFAULT,0,&now,nullptr,text,sizeof(text)))
        append(text);
    std::string message = body;
    if (g_display.format==IDC_ONE_LINE) {
        size_t split;
        while ((split = message.find("\r\n")) != std::string::npos) message.replace(split,2," ");
        for (char &c : message) if (c=='\n' || c=='\r') c=' ';
    }
    if (info.empty()) return message;
    return info + (g_display.format==IDC_BELOW ? "\r\n        " : "  ") + message;
}

// The standard edit control chooses its wrapping behavior at creation.
bool MakeTranscript(HWND owner, bool oneLine) {
    HWND previous = GetDlgItem(owner,kIdcTranscript);
    DWORD style = WS_CHILD | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY;
    if (oneLine) style |= WS_HSCROLL | ES_AUTOHSCROLL;
    HWND edit = CreateWindowExA(WS_EX_CLIENTEDGE,g_richEdit ? "RichEdit20A" : "EDIT","",
                                style,0,0,0,0,owner,nullptr,g_hInst,nullptr);
    if (!edit) return false;
    if (g_richEdit) SendMessageA(edit,EM_EXLIMITTEXT,0,0x7fffffff);
    if (previous) DestroyWindow(previous);
    SetWindowLongPtrA(edit,GWLP_ID,kIdcTranscript);
    SendMessageA(edit,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),FALSE);
    ShowWindow(edit,SW_SHOW);
    if (previous) {
        ChatLayout(owner);
        SendMessageA(edit,EM_SETSEL,-1,-1);
        SendMessageA(edit,EM_SCROLLCARET,0,0);
    }
    return true;
}

void FormatPreview(const DRAWITEMSTRUCT &item, int index) {
    HDC dc = item.hDC;
    RECT r = item.rcItem;
    FillRect(dc,&r,GetSysColorBrush(COLOR_BTNFACE));
    if (g_formatIcons[index]) {
        DrawIconEx(dc,r.left,r.top,g_formatIcons[index],r.right-r.left,r.bottom-r.top,0,nullptr,DI_NORMAL);
        return;
    }
    InflateRect(&r,-1,-3);
    FillRect(dc,&r,GetSysColorBrush(COLOR_WINDOW));
    FrameRect(dc,&r,GetSysColorBrush(COLOR_BTNSHADOW));
    RECT name{r.left+3,r.top+5,r.left+10,r.top+7};
    FillRect(dc,&name,GetSysColorBrush(COLOR_HIGHLIGHT));
    for (int i=0; i<(index==0 ? 1 : 2); ++i) {
        int y = r.top+5+4*i+(index==2 ? 4 : 0);
        RECT line{index==2 ? r.left+7 : (i ? r.left+3 : r.left+12),y,r.right-3-3*i,y+1};
        FillRect(dc,&line,GetSysColorBrush(COLOR_WINDOWTEXT));
    }
}

INT_PTR CALLBACK ChatDialog(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    auto *draft = reinterpret_cast<OptionsDraft *>(GetWindowLongPtrA(dlg,DWLP_USER));
    if (msg==WM_INITDIALOG) {
        draft = reinterpret_cast<OptionsDraft *>(lp);
        SetWindowLongPtrA(dlg,DWLP_USER,lp);
        if (GetDlgItem(dlg,IDC_CHAT_ICON)) {
            SendDlgItemMessageA(dlg,IDC_CHAT_ICON,STM_SETICON,reinterpret_cast<WPARAM>(g_chatIcon),0);
        } else {
            for (int i=0;i<CategoryCount;++i) {
                EnableWindow(GetDlgItem(dlg,kFontButtons[i]),g_richEdit!=nullptr);
                draft->Preview(dlg,i);
            }
            CheckDlgButton(dlg,IDC_SHOW_NAME,g_display.name);
            CheckDlgButton(dlg,IDC_SHOW_DATE,g_display.date);
            CheckDlgButton(dlg,IDC_SHOW_TIME,g_display.time);
            CheckRadioButton(dlg,IDC_ONE_LINE,IDC_BELOW,g_display.format);
        }
        return TRUE;
    }
    if (draft && msg==WM_CTLCOLORSTATIC) {
        int id = GetDlgCtrlID(reinterpret_cast<HWND>(lp));
        for (int i=0;i<CategoryCount;++i) {
            if (id!=kFontSamples[i]) continue;
            HDC dc = reinterpret_cast<HDC>(wp);
            SetTextColor(dc,draft->fonts[i].color);
            SetBkColor(dc,GetSysColor(COLOR_WINDOW));
            return reinterpret_cast<INT_PTR>(GetSysColorBrush(COLOR_WINDOW));
        }
    }
    if (draft && msg==WM_COMMAND && HIWORD(wp)==BN_CLICKED) {
        for (int i=0;i<CategoryCount;++i) {
            if (LOWORD(wp)!=kFontButtons[i]) continue;
            draft->Pick(dlg,i);
            return TRUE;
        }
    }
    if (msg==WM_DRAWITEM && wp>=IDC_PREVIEW_ONE && wp<=IDC_PREVIEW_BELOW) {
        FormatPreview(*reinterpret_cast<DRAWITEMSTRUCT *>(lp),static_cast<int>(wp)-IDC_PREVIEW_ONE);
        return TRUE;
    }
    if (msg==WM_COMMAND && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        if (LOWORD(wp)==IDOK && GetDlgItem(dlg,IDC_SHOW_NAME)) {
            int next = IsDlgButtonChecked(dlg,IDC_ONE_LINE) ? IDC_ONE_LINE :
                       IsDlgButtonChecked(dlg,IDC_NEXT_TO) ? IDC_NEXT_TO : IDC_BELOW;
            if ((next==IDC_ONE_LINE)!=(g_display.format==IDC_ONE_LINE) &&
                !MakeTranscript(GetParent(dlg),next==IDC_ONE_LINE)) {
                MessageBoxA(dlg,"Unable to change the message layout.","Chat",MB_ICONWARNING);
                return TRUE;
            }
            g_display.name = IsDlgButtonChecked(dlg,IDC_SHOW_NAME)==BST_CHECKED;
            g_display.date = IsDlgButtonChecked(dlg,IDC_SHOW_DATE)==BST_CHECKED;
            g_display.time = IsDlgButtonChecked(dlg,IDC_SHOW_TIME)==BST_CHECKED;
            g_display.format = next;
            g_fonts = draft->fonts;
            RenderHistory(GetParent(dlg));
        }
        EndDialog(dlg,LOWORD(wp));
        return TRUE;
    }
    return FALSE;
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
    AppendMenuA(view,MF_STRING,IDM_CHAT_OPTIONS,"&Options...");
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
        MoveWindow(GetDlgItem(hwnd,id),x,top,width,height,FALSE);
    };
    move(kIdcTranscript,0,0,w,y-122);
    move(kIdcLblMsg,1,y-115,w-2,16);
    move(kIdcMessage,1,y-97,w-55,46);
    move(kIdcSendBtn,w-46,y-97,46,46);
    move(kIdcLblTo,1,y-44,w-2,16);
    move(kIdcSendTo,1,y-27,w-2,90);
    // Repaint once all children have vacated their old positions.
    RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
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
            g_display = {};
            g_history.clear();
            // RichEdit20A is the historical Windows transcript class.
            // Keep the plain edit control available on minimal systems.
            g_richEdit = LoadLibraryExW(L"riched20.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            for (auto &setting : g_fonts) {
                setting = {};
                GetObjectA(GetStockObject(DEFAULT_GUI_FONT),sizeof(LOGFONTA),&setting.font);
                setting.points = 10 * MulDiv(abs(setting.font.lfHeight),72,VerticalDpi(hwnd));
                if (!setting.points) setting.points = 80;
            }
            if (!MakeTranscript(hwnd,false)) return -1;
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
                if (nm::t120::decode_nm_chat_pdu(wire,m)) AppendTranscript(hwnd,Received,DisplayLine("Darkahn",m.textUtf8));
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
                        AppendTranscript(hwnd,privateChat ? SentPrivate : Sent,DisplayLine(name,decoded.textUtf8));
                        SetWindowTextA(edit,"");
                    }
                    SetFocus(edit);
                    return 0;
                }
                case 103: DestroyWindow(hwnd); return 0;
                case 201: SendMessageA(edit,WM_CUT,0,0); return 0;
                case 202: SendMessageA(GetFocus()==transcript ? transcript : edit,WM_COPY,0,0); return 0;
                case 203: SendMessageA(edit,WM_PASTE,0,0); return 0;
                case 204: g_history.clear(); SetWindowTextA(transcript,""); return 0;
                case 401: {
                    bool show = !IsWindowVisible(status);
                    ShowWindow(status,show ? SW_SHOW : SW_HIDE);
                    CheckMenuItem(GetMenu(hwnd),401,show ? MF_CHECKED : MF_UNCHECKED);
                    ChatLayout(hwnd);
                    return 0;
                }
                case IDM_CHAT_OPTIONS: {
                    OptionsDraft draft;
                    DialogBoxParamA(g_hInst,MAKEINTRESOURCEA(IDD_CHAT_OPTIONS),hwnd,ChatDialog,
                                    reinterpret_cast<LPARAM>(&draft));
                    return 0;
                }
                case 501:
                    DialogBoxParamA(g_hInst,MAKEINTRESOURCEA(IDD_CHAT_ABOUT),hwnd,ChatDialog,0);
                    return 0;
            }
            break;
        case WM_NCDESTROY:
            if (g_richEdit) { FreeLibrary(g_richEdit); g_richEdit = nullptr; }
            g_history.clear();
            break;
        case WM_DESTROY:
            if (g_strip) { DeleteObject(g_strip); g_strip = nullptr; }
            if (g_chatIcon) { DestroyIcon(g_chatIcon); g_chatIcon = nullptr; }
            for (auto &icon : g_formatIcons) {
                if (icon) DestroyIcon(icon);
                icon = nullptr;
            }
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
            g_chatIcon = art.Icon(105,32);
            if (!g_chatIcon) g_chatIcon = nm::ui::SmallIcon(nm::ui::Symbol::Chat);
            for (int i=0;i<3;++i) g_formatIcons[i] = art.Icon(237-i,32);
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
