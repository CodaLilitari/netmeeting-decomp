// NetMeeting 3.01, English 4.4.3399.0. Find Someone is a dynamically
// constructed window in the original host. See docs/REVERSE_ENGINEERING.md.
#include "directory.h"
#include <commctrl.h>
#include <vector>
#include "nm_artwork.h"
#include "nm_ui.h"
#include "resource.h"

namespace nm::directory {

bool IsLoopback(const char *address) {
    return !lstrcmpiA(address,"127.0.0.1") || !lstrcmpiA(address,"localhost") ||
           !lstrcmpiA(address,"callto:127.0.0.1+type=ip");
}

namespace {
enum Source { AddressBook, SpeedDial, History };
struct Person {
    std::string name, address;
};
const std::vector<Person> examples = {{"Darkahn","127.0.0.1"},{"RetroLAN","localhost"}};
std::vector<Person> shortcuts;
Source currentSource = AddressBook;

INT_PTR CALLBACK SpeedProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    HWND edit = GetDlgItem(dlg,IDC_SPEED_ADDRESS);
    if (msg==WM_INITDIALOG) {
        SendMessageA(edit,EM_SETLIMITTEXT,255,0);
        SendDlgItemMessageA(dlg,IDC_SPEED_USING,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Network"));
        SendDlgItemMessageA(dlg,IDC_SPEED_USING,CB_SETCURSEL,0,0);
        CheckDlgButton(dlg,IDC_SPEED_LIST,BST_CHECKED);
        SetWindowTextA(edit,reinterpret_cast<const char *>(lp));
        SendMessageA(edit,EM_SETSEL,0,-1);
        SetFocus(edit);
        return TRUE;
    }
    if (msg==WM_HELP) {
        MessageBoxA(dlg,"Enter 127.0.0.1 or localhost. Open Call > Directory and select Speed Dial "
                    "to place a local call. Entries last until you exit NetMeeting.","Create SpeedDial",MB_OK);
        return TRUE;
    }
    if (msg!=WM_COMMAND) return FALSE;
    switch (LOWORD(wp)) {
        case IDC_SPEED_ADDRESS:
            if (HIWORD(wp)==EN_CHANGE) EnableWindow(GetDlgItem(dlg,IDOK),GetWindowTextLengthA(edit)>0);
            return TRUE;
        case IDOK: {
            char address[256]{};
            GetWindowTextA(edit,address,sizeof(address));
            if (!IsLoopback(address)) {
                MessageBoxA(dlg,"Only local SpeedDials are available. Enter 127.0.0.1 or localhost.",
                            "Create SpeedDial",MB_OK | MB_ICONINFORMATION);
                SetFocus(edit);
                SendMessageA(edit,EM_SETSEL,0,-1);
                return TRUE;
            }
            bool known = false;
            for (const auto &item : shortcuts) if (!lstrcmpiA(item.address.c_str(),address)) known = true;
            if (!known) {
                std::string name = "RetroLAN";
                for (const auto &item : examples)
                    if (!lstrcmpiA(item.address.c_str(),address)) name = item.name;
                shortcuts.push_back({name,address});
            }
            currentSource = SpeedDial;
            EndDialog(dlg,IDOK);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(dlg,IDCANCEL);
            return TRUE;
    }
    return FALSE;
}

struct FindState {
    bool canCall;
    std::string selected;
    HICON icons[5]{};
    ~FindState() { for (auto icon : icons) if (icon) DestroyIcon(icon); }
};

constexpr int buttons[] = {IDC_FIND_DELETE,IDC_FIND_NEW,IDC_FIND_REFRESH,IDC_FIND_HELP};

// Distances follow the original resize routine (0x41F132). Adapt the
// buttons to the measured font and leave room for the resizable border.
void FindLayout(HWND dlg) {
    RECT r{};
    GetClientRect(dlg,&r);
    int w = r.right, h = r.bottom;
    HDC dc = GetDC(dlg);
    auto old = SelectObject(dc,reinterpret_cast<HFONT>(SendMessageA(dlg,WM_GETFONT,0,0)));
    SIZE label{},button{};
    GetTextExtentPoint32A(dc,"Select a directory:",lstrlenA("Select a directory:"),&label);
    GetTextExtentPoint32A(dc,"nnnnClose",9,&button);
    SelectObject(dc,old);
    ReleaseDC(dlg,dc);
    int bh = button.cy+12, bw = button.cx+4, inputHeight = label.cy+8;
    auto move = [&](int id,int x,int y,int width,int height) {
        MoveWindow(GetDlgItem(dlg,id),x,y,width,height,FALSE);
    };
    int groupY = 12+(inputHeight>24 ? inputHeight : 24);
    int groupEnd = h-bh-12, callY = groupEnd-bh-9;
    int queryY = groupY+18+label.cy+6, listY = queryY+inputHeight+6;
    move(IDC_FIND_LABEL,6,10,label.cx+2,label.cy);
    move(IDC_FIND_SOURCE,label.cx+12,6,w-label.cx-138,200);
    for (int i=0;i<4;++i) move(buttons[i],w-120+i*30,6,24,24);
    move(IDC_FIND_GROUP,6,groupY,w-12,groupEnd-groupY);
    move(IDC_FIND_PROMPT,18,groupY+18,w-36,label.cy);
    move(IDC_FIND_QUERY,18,queryY,(w-48)/2,inputHeight);
    move(IDC_FIND_NAMES,18,listY,w-36,callY-listY-6);
    move(IDC_FIND_SECURE,18,callY,w-bw-42,bh);
    move(IDOK,w-18-bw,callY,bw,bh);
    move(IDCANCEL,(w-bw)/2,groupEnd+6,bw,bh);
    HWND list = GetDlgItem(dlg,IDC_FIND_NAMES);
    GetClientRect(list,&r);
    ListView_SetColumnWidth(list,0,r.right/2);
    ListView_SetColumnWidth(list,1,r.right-r.right/2);
    RedrawWindow(dlg,nullptr,nullptr,RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

void SelectName(HWND dlg) {
    char query[256]{};
    GetDlgItemTextA(dlg,IDC_FIND_QUERY,query,sizeof(query));
    HWND list = GetDlgItem(dlg,IDC_FIND_NAMES);
    LVFINDINFOA info{};
    info.flags = LVFI_STRING | LVFI_PARTIAL;
    info.psz = query;
    int row = query[0] ? ListView_FindItem(list,-1,&info) : (ListView_GetItemCount(list) ? 0 : -1);
    ListView_SetItemState(list,-1,0,LVIS_SELECTED | LVIS_FOCUSED);
    if (row>=0) {
        ListView_SetItemState(list,row,LVIS_SELECTED | LVIS_FOCUSED,LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(list,row,FALSE);
    }
}

void Refresh(HWND dlg) {
    HWND list = GetDlgItem(dlg,IDC_FIND_NAMES);
    ListView_DeleteAllItems(list);
    EnableWindow(GetDlgItem(dlg,IDOK),FALSE);
    // History is incoming-only. The local host never receives remote calls.
    if (currentSource!=History) {
        const auto &entries = currentSource==SpeedDial ? shortcuts : examples;
        for (const auto &person : entries) {
            LVITEMA item{};
            item.mask = LVIF_TEXT;
            item.iItem = ListView_GetItemCount(list);
            item.pszText = const_cast<char *>(person.name.c_str());
            int row = ListView_InsertItem(list,&item);
            if (row>=0) ListView_SetItemText(list,row,1,const_cast<char *>(person.address.c_str()));
        }
    }
    SelectName(dlg);
}

LRESULT CALLBACK FindKey(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg==WM_KEYDOWN && wp==VK_F5) {
        SendMessageA(GetParent(hwnd),WM_COMMAND,IDC_FIND_REFRESH,0);
        return 0;
    }
    return DefSubclassProc(hwnd,msg,wp,lp);
}

void FindInit(HWND dlg, FindState &state) {
    HWND list = GetDlgItem(dlg,IDC_FIND_NAMES);
    HWND combo = GetDlgItem(dlg,IDC_FIND_SOURCE);
    for (const char *source : {"Windows Address Book (offline examples)","Speed Dial","History"})
        SendMessageA(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(source));
    SendMessageA(combo,CB_SETCURSEL,currentSource,0);
    SendDlgItemMessageA(dlg,IDC_FIND_QUERY,EM_SETLIMITTEXT,255,0);
    for (const char *name : {"Name","Address"}) {
        LVCOLUMNA col{};
        col.mask = LVCF_TEXT;
        col.pszText = const_cast<char *>(name);
        ListView_InsertColumn(list,Header_GetItemCount(ListView_GetHeader(list)),&col);
    }
    ListView_SetExtendedListViewStyle(list,LVS_EX_FULLROWSELECT);
    // 0x41EC04..0x41EC53 pairs each button with an icon group.
    constexpr int artIds[] = {196,195,192,191};
    constexpr nm::ui::Symbol fallback[] = {nm::ui::Symbol::Remove,nm::ui::Symbol::Computers,
                                          nm::ui::Symbol::Refresh,nm::ui::Symbol::Help};
    const char *tips[] = {"Delete the selected directory server","Open in a New Window","Refresh (F5)","Help"};
    HWND tooltip = CreateWindowExA(WS_EX_TOPMOST,TOOLTIPS_CLASSA,nullptr,WS_POPUP | TTS_ALWAYSTIP,
                                   0,0,0,0,dlg,nullptr,GetModuleHandleA(nullptr),nullptr);
    nm::art::Resources art(nm::art::host);
    state.icons[4] = art.Icon(190);
    if (!state.icons[4]) state.icons[4] = nm::ui::SmallIcon(nm::ui::Symbol::Book);
    SendMessageA(dlg,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(state.icons[4]));
    for (int i=0;i<4;++i) {
        state.icons[i] = art.Icon(artIds[i]);
        if (!state.icons[i]) state.icons[i] = nm::ui::SmallIcon(fallback[i]);
        HWND button = GetDlgItem(dlg,buttons[i]);
        SendMessageA(button,BM_SETIMAGE,IMAGE_ICON,reinterpret_cast<LPARAM>(state.icons[i]));
        TOOLINFOA tip{};
        tip.cbSize = sizeof(tip);
        tip.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
        tip.hwnd = dlg;
        tip.uId = reinterpret_cast<UINT_PTR>(button);
        tip.lpszText = const_cast<char *>(tips[i]);
        SendMessageA(tooltip,TTM_ADDTOOLA,0,reinterpret_cast<LPARAM>(&tip));
    }
    for (HWND child=GetWindow(dlg,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
        SetWindowSubclass(child,FindKey,1,0);
    RECT work{};
    SystemParametersInfoA(SPI_GETWORKAREA,0,&work,0);
    int w = work.right-work.left, h = work.bottom-work.top;
    if (w>800) w = 800;
    if (h>600) h = 600;
    SetWindowPos(dlg,nullptr,(work.left+work.right-w)/2,(work.top+work.bottom-h)/2,w,h,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    Refresh(dlg);
    SetFocus(GetDlgItem(dlg,IDC_FIND_QUERY));
}

INT_PTR CALLBACK FindProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    auto *state = reinterpret_cast<FindState *>(GetWindowLongPtrA(dlg,DWLP_USER));
    HWND list = GetDlgItem(dlg,IDC_FIND_NAMES);
    if (msg==WM_INITDIALOG) {
        SetWindowLongPtrA(dlg,DWLP_USER,lp);
        FindInit(dlg,*reinterpret_cast<FindState *>(lp));
        return FALSE;
    }
    if (msg==WM_GETMINMAXINFO) {
        reinterpret_cast<MINMAXINFO *>(lp)->ptMinTrackSize = {420,300};
        return TRUE;
    }
    if (!state) return FALSE;
    switch (msg) {
        case WM_SIZE:
            if (wp!=SIZE_MINIMIZED) FindLayout(dlg);
            return TRUE;
        case WM_NOTIFY: {
            auto *note = reinterpret_cast<NMHDR *>(lp);
            if (note->hwndFrom!=list) break;
            if (note->code==LVN_ITEMCHANGED)
                EnableWindow(GetDlgItem(dlg,IDOK),state->canCall && ListView_GetNextItem(list,-1,LVNI_SELECTED)>=0);
            if (note->code==NM_RETURN ||
                (note->code==NM_DBLCLK && reinterpret_cast<NMITEMACTIVATE *>(lp)->iItem>=0))
                SendMessageA(dlg,WM_COMMAND,IDOK,0);
            return FALSE;
        }
        case WM_HELP:
            SendMessageA(dlg,WM_COMMAND,IDC_FIND_HELP,0);
            return TRUE;
        case WM_COMMAND:
            switch (LOWORD(wp)) {
                case IDC_FIND_HELP:
                    MessageBoxA(dlg,"Select an offline example or a Speed Dial, then click Call. "
                        "All examples use this computer. History is empty because incoming calls are unavailable. "
                        "Use Call > Create SpeedDial to add a local shortcut.","Find Someone",MB_OK | MB_ICONINFORMATION);
                    return TRUE;
                case IDC_FIND_SOURCE:
                    if (HIWORD(wp)==CBN_SELCHANGE) {
                        int selected = static_cast<int>(SendDlgItemMessageA(dlg,IDC_FIND_SOURCE,CB_GETCURSEL,0,0));
                        if (selected>=AddressBook && selected<=History) currentSource = static_cast<Source>(selected);
                        SetDlgItemTextA(dlg,IDC_FIND_QUERY,"");
                        Refresh(dlg);
                    }
                    return TRUE;
                case IDC_FIND_QUERY:
                    if (HIWORD(wp)==EN_CHANGE) SelectName(dlg);
                    return TRUE;
                case IDC_FIND_REFRESH:
                    Refresh(dlg);
                    return TRUE;
                case IDOK: {
                    int row = ListView_GetNextItem(list,-1,LVNI_SELECTED);
                    if (row<0 || !state->canCall) return TRUE;
                    char address[256]{};
                    ListView_GetItemText(list,row,1,address,sizeof(address));
                    if (!IsLoopback(address)) return TRUE;
                    state->selected = address;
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
} // namespace

bool CreateSpeedDial(HWND owner, const char *initial) {
    return DialogBoxParamA(GetModuleHandleA(nullptr),MAKEINTRESOURCEA(IDD_SPEEDDIAL),owner,SpeedProc,
                           reinterpret_cast<LPARAM>(initial))==IDOK;
}

std::string Find(HWND owner, bool canCall) {
    FindState state{canCall};
    DialogBoxParamA(GetModuleHandleA(nullptr),MAKEINTRESOURCEA(IDD_FIND),owner,FindProc,
                    reinterpret_cast<LPARAM>(&state));
    return state.selected;
}
} // namespace nm::directory
