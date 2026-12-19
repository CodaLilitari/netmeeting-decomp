// Optional integration smoke test for an isolated desktop. Only inspects windows
// belonging to the rebuilt process started here. No input simulation or capture.
#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <string>

namespace {
struct Query {
    const char *className;
    HWND result{};
    HWND owner{};
};

BOOL CALLBACK MatchWindow(HWND hwnd, LPARAM data) {
    auto &query = *reinterpret_cast<Query *>(data);
    if (query.owner && GetWindow(hwnd,GW_OWNER)!=query.owner) return TRUE;
    char cls[64]{};
    GetClassNameA(hwnd,cls,sizeof(cls));
    if (lstrcmpA(cls,query.className)) return TRUE;
    query.result = hwnd;
    return FALSE;
}

HWND WaitFor(DWORD thread, const char *name, HWND owner=nullptr) {
    Query q{name,nullptr,owner};
    for (int i=0; i<100; ++i) {
        EnumThreadWindows(thread,MatchWindow,reinterpret_cast<LPARAM>(&q));
        if (q.result && IsWindowVisible(q.result)) return q.result;
        Sleep(50);
    }
    return nullptr;
}

std::string Text(HWND wnd) {
    char s[4096]{};
    SendMessageA(wnd,WM_GETTEXT,sizeof(s),reinterpret_cast<LPARAM>(s));
    return s;
}

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"Check failed at %d: %s\n",__LINE__,#condition); return false; } } while (false)

bool VerifyWhiteboard(HWND board) {
    // Original menu 900 and accelerators 140. All actions target child windows
    // of the rebuilt program and avoid the desktop, clipboard and file dialogs.
    auto command = [&](int id) { SendMessageA(board,WM_COMMAND,id,0); };
    auto drag = [&](int x,int y,int endX,int endY,bool ctrl=false) {
        int keys = ctrl ? MK_CONTROL : 0;
        SendMessageA(board,WM_LBUTTONDOWN,MK_LBUTTON | keys,MAKELPARAM(x,y));
        SendMessageA(board,WM_MOUSEMOVE,MK_LBUTTON | keys,MAKELPARAM(endX,endY));
        SendMessageA(board,WM_LBUTTONUP,keys,MAKELPARAM(endX,endY));
    };
    auto click = [&](int x,int y) { drag(x,y,x,y); };
    command(12550); // hollow rectangle
    drag(280,175,90,44);
    command(12546);
    click(138,90);
    HWND edit = GetDlgItem(board,412);
    CHECK(edit && IsWindowVisible(edit));
    SendMessageA(edit,WM_SETTEXT,0,reinterpret_cast<LPARAM>("Whiteboard"));
    RECT window{};
    GetWindowRect(board,&window);
    SetWindowPos(board,nullptr,0,0,488,400,SWP_NOMOVE | SWP_NOZORDER);
    CHECK(GetDlgItem(board,412)==edit && Text(edit)=="Whiteboard");
    command(413); // accept inline edit
    CHECK(!GetDlgItem(board,412));
    command(12544);
    click(210,145); // empty interior
    SendMessageA(board,WM_KEYDOWN,VK_DELETE,0);
    click(90,110);
    command(13844); // bring the outline in front of the text
    drag(146,96,146,96,true);
    drag(90,95,119,124);
    command(12546);
    click(148,96);
    CHECK(GetDlgItem(board,412) && Text(GetDlgItem(board,412)).empty());
    command(414); // cancel
    click(175,125);
    edit = GetDlgItem(board,412);
    CHECK(edit && Text(edit)=="Whiteboard");
    SendMessageA(edit,WM_SETTEXT,0,reinterpret_cast<LPARAM>("Draft"));
    SendMessageA(edit,WM_KEYDOWN,VK_ESCAPE,0);
    CHECK(!GetDlgItem(board,412));
    command(12545);
    click(119,146);
    command(12546);
    click(175,125);
    CHECK(Text(GetDlgItem(board,412))=="Whiteboard");
    SendMessageA(GetDlgItem(board,412),WM_SETTEXT,0,reinterpret_cast<LPARAM>("Updated"));
    command(413);
    command(13848); // restore only the erased outline
    command(12544);
    click(119,146);
    drag(175,125,175,125,true);
    drag(119,146,98,120);
    command(12546);
    click(151,99);
    CHECK(Text(GetDlgItem(board,412))=="Updated");
    command(414);
    command(40025);
    SendMessageA(board,WM_KEYDOWN,VK_DELETE,0);
    command(12546);
    click(151,99);
    CHECK(GetDlgItem(board,412) && Text(GetDlgItem(board,412)).empty());
    command(414);
    command(13848);
    command(12546);
    click(151,99);
    CHECK(Text(GetDlgItem(board,412))=="Updated");
    command(414);
    command(13830); // hide Tool Bar
    click(99,99);
    CHECK(Text(GetDlgItem(board,412))=="Updated");
    command(414);
    command(13832); // hide Status Bar
    SendMessageA(board,WM_HSCROLL,SB_LINERIGHT,reinterpret_cast<LPARAM>(GetDlgItem(board,410)));
    click(83,99);
    CHECK(Text(GetDlgItem(board,412))=="Updated");
    command(414);
    SendMessageA(board,WM_HSCROLL,SB_LINELEFT,reinterpret_cast<LPARAM>(GetDlgItem(board,410)));
    command(13832);
    command(13830);
    command(12548); // return to Pen
    SetWindowPos(board,nullptr,0,0,window.right-window.left,window.bottom-window.top,SWP_NOMOVE | SWP_NOZORDER);
    return true;
}

bool Verify(DWORD thread, bool artwork) {
    HWND main = WaitFor(thread,"MPWClass");
    HWND chat = WaitFor(thread,"NmT120ChatClass");
    HWND board = WaitFor(thread,"NmT126WhiteboardClass");
    CHECK(main && chat && board);
    CHECK(VerifyWhiteboard(board));
    HWND list = GetDlgItem(main,1005), log = GetDlgItem(main,1006);
    CHECK(Text(main)=="NetMeeting - Not in a Call");
    CHECK(Text(chat)=="Chat - Not in a call");
    CHECK(Text(board)=="Untitled - Whiteboard - Not in a call");
    CHECK(IsWindowVisible(list) && ListView_GetItemCount(list)==0 && !IsWindowVisible(log));
    CHECK(!IsWindowEnabled(GetDlgItem(main,1003)));
    SendMessageA(main,WM_COMMAND,2302,0);
    CHECK(IsWindowVisible(log) && !IsWindowVisible(list));
    CHECK(Text(log).find(artwork ? "matched local conf.exe" : "built-in GDI")!=std::string::npos);
    SendMessageA(main,WM_COMMAND,1017,0);
    CHECK(IsWindowVisible(GetDlgItem(main,1011)) && !IsWindowVisible(log));
    SendMessageA(main,WM_COMMAND,1017,0);
    CHECK(IsWindowVisible(list));
    SetWindowPos(main,nullptr,0,0,330,540,SWP_NOMOVE | SWP_NOZORDER);
    RECT video{}, people{}, tools{};
    GetWindowRect(GetDlgItem(main,1014),&video);
    GetWindowRect(list,&people);
    GetWindowRect(GetDlgItem(main,1007),&tools);
    CHECK(video.bottom<people.top && people.bottom<tools.top && people.right-people.left>250);

    SendMessageA(main,WM_COMMAND,2305,0);
    CHECK(!IsWindowVisible(GetDlgItem(main,1014)));
    CHECK(!IsWindowVisible(GetDlgItem(main,1017)));
    RECT expanded{};
    GetWindowRect(list,&expanded);
    CHECK(expanded.top<people.top && expanded.bottom==people.bottom);
    SendMessageA(main,WM_COMMAND,2305,0);
    CHECK(IsWindowVisible(GetDlgItem(main,1014)));
    CHECK(IsWindowVisible(GetDlgItem(main,1017)));

    PostMessageA(main,WM_COMMAND,2201,0);
    HWND about = WaitFor(thread,"#32770");
    CHECK(about && Text(about)=="About Windows NetMeeting");
    CHECK(Text(GetDlgItem(about,1018))=="127.0.0.1");
    CHECK(Text(GetDlgItem(about,1141)).find(artwork ? "original local" : "built-in")!=std::string::npos);
    SendMessageA(about,WM_COMMAND,IDOK,0);
    PostMessageA(main,WM_COMMAND,2001,0);
    HWND dial = WaitFor(thread,"#32770");
    CHECK(dial && Text(dial)=="Place A Call");
    CHECK(!IsWindowEnabled(GetDlgItem(dial,IDOK)));
    CHECK(GetDlgItem(dial,2000) && !IsWindowEnabled(GetDlgItem(dial,2000)));
    CHECK(GetDlgItem(dial,1402) && GetDlgItem(dial,1406));
    PostMessageA(dial,WM_COMMAND,1406,0);
    HWND directory = WaitFor(thread,"#32770",dial);
    CHECK(directory && Text(directory)=="Find Someone");
    HWND peopleList = GetDlgItem(directory,1001), source = GetDlgItem(directory,1011);
    HWND search = GetDlgItem(directory,1021), call = GetDlgItem(directory,IDOK);
    CHECK(peopleList && source && search && call && ListView_GetItemCount(peopleList)==2);
    CHECK(IsWindowEnabled(call) && !IsWindowEnabled(GetDlgItem(directory,9017)));
    RECT before{}, after{}, action{};
    GetWindowRect(peopleList,&before);
    SetWindowPos(directory,nullptr,0,0,470,350,SWP_NOMOVE | SWP_NOZORDER);
    GetWindowRect(peopleList,&after);
    GetWindowRect(call,&action);
    CHECK(after.right-after.left < before.right-before.left && after.bottom<action.top);
    SendMessageA(search,WM_SETTEXT,0,reinterpret_cast<LPARAM>("missing"));
    CHECK(!IsWindowEnabled(call));
    SendMessageA(search,WM_SETTEXT,0,reinterpret_cast<LPARAM>("Ret"));
    SendMessageA(directory,WM_COMMAND,4151,0);
    CHECK(IsWindowEnabled(call) && ListView_GetNextItem(peopleList,-1,LVNI_SELECTED)==1);
    SendMessageA(source,CB_SETCURSEL,2,0); // incoming history
    SendMessageA(directory,WM_COMMAND,MAKEWPARAM(1011,CBN_SELCHANGE),reinterpret_cast<LPARAM>(source));
    CHECK(ListView_GetItemCount(peopleList)==0 && !IsWindowEnabled(call));
    SendMessageA(source,CB_SETCURSEL,0,0);
    SendMessageA(directory,WM_COMMAND,MAKEWPARAM(1011,CBN_SELCHANGE),reinterpret_cast<LPARAM>(source));
    SendMessageA(directory,WM_COMMAND,IDOK,0);
    for (int i=0;i<100 && !IsWindowEnabled(GetDlgItem(dial,IDOK));++i) Sleep(25);
    CHECK(SendDlgItemMessageA(dial,1403,CB_GETCURSEL,0,0)==1 && IsWindowEnabled(GetDlgItem(dial,IDOK)));
    SendMessageA(dial,WM_COMMAND,IDCANCEL,0);
    CHECK(Text(GetDlgItem(main,1001)).empty());
    CHECK(ListView_GetItemCount(list)==0);
    SendMessageA(GetDlgItem(main,1001),WM_SETTEXT,0,reinterpret_cast<LPARAM>("127.0.0.1"));
    SendMessageA(main,WM_COMMAND,1002,0);
    CHECK(Text(main)=="NetMeeting - 1 Connection");
    CHECK(ListView_GetItemCount(list)==2 && IsWindowEnabled(GetDlgItem(main,1003)));
    CHECK(Text(chat)=="Chat - chatting with 1 other(s)");
    CHECK(Text(board).find("using whiteboard with 1 other(s)")!=std::string::npos);
    PostMessageA(main,WM_COMMAND,2004,0);
    HWND properties = WaitFor(thread,"#32770");
    CHECK(properties && Text(properties)=="Meeting Properties");
    CHECK(Text(GetDlgItem(properties,1177))=="RetroLAN");
    SendMessageA(properties,WM_COMMAND,IDOK,0);
    SendMessageA(GetDlgItem(chat,302),WM_SETTEXT,0,reinterpret_cast<LPARAM>("Hello loopback"));
    SendMessageA(chat,WM_COMMAND,303,0);
    CHECK(Text(GetDlgItem(chat,301)).find("Hello loopback")!=std::string::npos);
    CHECK(Text(GetDlgItem(chat,302)).empty());
    PostMessageA(chat,WM_COMMAND,502,0);
    HWND options = WaitFor(thread,"#32770");
    CHECK(options && Text(options)=="Options");
    for (int id : {1021,1022,1023,1024}) CHECK(!Text(GetDlgItem(options,id)).empty());
    char historyClass[64]{};
    GetClassNameA(GetDlgItem(chat,301),historyClass,sizeof(historyClass));
    bool rich = !lstrcmpiA(historyClass,"RichEdit20A");
    for (int id : {1016,1017,1018,1019}) {
        HWND button = GetDlgItem(options,id);
        CHECK(button && !!IsWindowEnabled(button)==rich);
        if (!rich) continue;
        PostMessageA(button,BM_CLICK,0,0);
        HWND picker = WaitFor(thread,"#32770",options);
        CHECK(picker && GetDlgItem(picker,0x472)); // cmb3 (font size)
        SendMessageA(picker,WM_COMMAND,IDCANCEL,0);
    }
    CHECK(IsDlgButtonChecked(options,402) && IsDlgButtonChecked(options,408));
    SendMessageA(GetDlgItem(options,402),BM_CLICK,0,0);
    SendMessageA(GetDlgItem(options,406),BM_CLICK,0,0);
    SendMessageA(options,WM_COMMAND,IDOK,0);
    HWND history = GetDlgItem(chat,301);
    CHECK(Text(history).find("Hello loopback")!=std::string::npos);
    SendMessageA(GetDlgItem(chat,302),WM_SETTEXT,0,reinterpret_cast<LPARAM>("one\r\nline"));
    SendMessageA(chat,WM_COMMAND,303,0);
    CHECK(Text(history).find("Hello loopback\r\none line\r\n")!=std::string::npos);
    PostMessageA(chat,WM_COMMAND,502,0);
    options = WaitFor(thread,"#32770");
    CHECK(options && !IsDlgButtonChecked(options,402) && IsDlgButtonChecked(options,406));
    SendMessageA(GetDlgItem(options,408),BM_CLICK,0,0);
    SendMessageA(options,WM_COMMAND,IDCANCEL,0);
    CHECK(GetDlgItem(chat,301)==history);
    PostMessageA(chat,WM_COMMAND,501,0);
    HWND chatAbout = WaitFor(thread,"#32770");
    CHECK(chatAbout && Text(chatAbout)=="About Chat");
    CHECK(Text(GetDlgItem(chatAbout,1002)).find("3.01")!=std::string::npos);
    SendMessageA(chatAbout,WM_COMMAND,IDOK,0);
    SendMessageA(main,WM_COMMAND,1003,0);
    CHECK(ListView_GetItemCount(list)==0 && Text(main)=="NetMeeting - Not in a Call");
    CHECK(Text(chat)=="Chat - Not in a call" && Text(board)=="Untitled - Whiteboard - Not in a call");

    PostMessageA(main,WM_COMMAND,40136,0);
    HWND speed = WaitFor(thread,"#32770",main);
    CHECK(speed && Text(speed)=="Create SpeedDial");
    CHECK(IsDlgButtonChecked(speed,1037) && !IsWindowEnabled(GetDlgItem(speed,1035)));
    SendMessageA(GetDlgItem(speed,1060),WM_SETTEXT,0,reinterpret_cast<LPARAM>("localhost"));
    SendMessageA(speed,WM_COMMAND,IDOK,0);
    PostMessageA(main,WM_COMMAND,40119,0);
    directory = WaitFor(thread,"#32770",main);
    CHECK(directory && SendDlgItemMessageA(directory,1011,CB_GETCURSEL,0,0)==1);
    CHECK(ListView_GetItemCount(GetDlgItem(directory,1001))==1);
    SendMessageA(directory,WM_COMMAND,IDOK,0);
    // The main window starts its loopback handshake after the nested dialog returns.
    for (int i=0;i<100 && Text(main)!="NetMeeting - 1 Connection";++i) Sleep(25);
    CHECK(Text(main)=="NetMeeting - 1 Connection" && Text(GetDlgItem(main,1001))=="localhost");
    PostMessageA(main,WM_COMMAND,1004,0);
    directory = WaitFor(thread,"#32770",main);
    CHECK(directory && !IsWindowEnabled(GetDlgItem(directory,IDOK)));
    SendMessageA(directory,WM_COMMAND,IDCANCEL,0);
    SendMessageA(main,WM_COMMAND,1003,0);
    CHECK(ListView_GetItemCount(list)==0 && Text(main)=="NetMeeting - Not in a Call");
    return true;
}
} // namespace

int main(int argc, char **argv) {
    bool artwork = argc==2 && !lstrcmpA(argv[1],"--expect-artwork");
    wchar_t self[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr,self,MAX_PATH);
    if (!n || n>=MAX_PATH) return 2;
    std::wstring path(self);
    path.resize(path.find_last_of(L'\\')+1);
    path += L"conf.exe";
    wchar_t command[64] = L"conf.exe --applets";
    if (!GetEnvironmentVariableW(L"NETMEETING_ARTWORK_DIR",nullptr,0))
        lstrcatW(command,L" --built-in");
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    // Keep the child on the same desktop as the test runner.
    wchar_t desktop[256]{};
    DWORD bytes=0;
    if (!GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,
                                   desktop,sizeof(desktop),&bytes)) return 2;
    startup.lpDesktop=desktop;
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(path.c_str(),command,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&child)) return 2;
    bool ok = Verify(child.dwThreadId,artwork);
    Query host{"MPWClass"};
    EnumThreadWindows(child.dwThreadId,MatchWindow,reinterpret_cast<LPARAM>(&host));
    if (host.result) PostMessageA(host.result,WM_CLOSE,0,0);
    if (WaitForSingleObject(child.hProcess,5000)!=WAIT_OBJECT_0) ok = false;
    CloseHandle(child.hThread);
    CloseHandle(child.hProcess);
    if (ok) std::puts("NetMeeting UI checks passed.");
    return ok ? 0 : 1;
}
