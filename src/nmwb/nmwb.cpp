// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmwb.dll
// Reference ImageBase: 0x6A900000 (.text = 130,071 bytes, 1 export)
//   @1 CreateAppletLoaderInterface @ 0x6A91E7F4
//
// Provides the T.126 Whiteboard Applet Loader and an interactive classic Win32
// GDI Whiteboard canvas (Selector, Pen, Highlighter, Line, Rectangle, Ellipse, Text).

#include <windows.h>
#include <commctrl.h>
#include <windowsx.h>
#include "nm_ui.h"
#include "nm_artwork.h"
#include <stdint.h>

#include <string>
#include <utility>
#include <vector>

namespace {

HBITMAP g_strip{};

constexpr const char *kWbWndClass = "NmT126WhiteboardClass";
constexpr int kToolPanelWidth = 52;
constexpr int kColorBarHeight = 59;

struct WbShape {
    enum Kind { Line, Rect, Ellipse, Freehand, Text } kind;
    COLORREF color;
    int width;
    std::vector<POINT> pts;
    std::string text;
    bool filled = false;
    bool highlight = false;
};

struct WbState {
    std::vector<WbShape> shapes;
    bool drawing = false;
    bool demoShown = false;
    struct Stroke {
        COLORREF color;
        int widthIndex;
    };
    Stroke drawingPen{RGB(0,0,0),0}, highlighter{RGB(255,255,0),3};
    int activeTool = 4;
    Stroke &CurrentStroke() { return activeTool==3 ? highlighter : drawingPen; }
    const Stroke &CurrentStroke() const { return activeTool==3 ? highlighter : drawingPen; }
    const char *status = "";
    WbShape current{};
};

void PopulateSampleDiagram(WbState &st) {
    // Clean original vector primitives exercising every T.126 drawing tool
    WbShape hdr{};
    hdr.kind = WbShape::Text;
    hdr.color = RGB(20, 48, 112);
    hdr.pts = {{88, 22}};
    hdr.text = "T.126 Shared Whiteboard - NetMeeting 3.01 (Decomp)";
    st.shapes.push_back(hdr);

    WbShape box1{};
    box1.kind = WbShape::Rect;
    box1.color = RGB(0, 96, 176);
    box1.width = 2;
    box1.pts = {{92, 62}, {228, 126}};
    st.shapes.push_back(box1);

    WbShape lbl1{};
    lbl1.kind = WbShape::Text;
    lbl1.color = RGB(0, 64, 128);
    lbl1.pts = {{112, 86}};
    lbl1.text = "conf.exe (T.120)";
    st.shapes.push_back(lbl1);

    WbShape arrow{};
    arrow.kind = WbShape::Line;
    arrow.color = RGB(180, 40, 40);
    arrow.width = 2;
    arrow.pts = {{228, 94}, {296, 94}};
    st.shapes.push_back(arrow);

    WbShape box2{};
    box2.kind = WbShape::Rect;
    box2.color = RGB(24, 128, 64);
    box2.width = 2;
    box2.pts = {{296, 62}, {446, 126}};
    st.shapes.push_back(box2);

    WbShape lbl2{};
    lbl2.kind = WbShape::Text;
    lbl2.color = RGB(16, 96, 48);
    lbl2.pts = {{310, 86}};
    lbl2.text = "nmasnt (WDDM)";
    st.shapes.push_back(lbl2);

    WbShape ell{};
    ell.kind = WbShape::Ellipse;
    ell.color = RGB(160, 80, 0);
    ell.width = 2;
    ell.pts = {{124, 152}, {292, 224}};
    st.shapes.push_back(ell);

    WbShape lbl3{};
    lbl3.kind = WbShape::Text;
    lbl3.color = RGB(128, 60, 0);
    lbl3.pts = {{152, 180}};
    lbl3.text = "MCS Channel 1007";
    st.shapes.push_back(lbl3);

    WbShape wave{};
    wave.kind = WbShape::Freehand;
    wave.color = RGB(140, 24, 140);
    wave.width = 3;
    wave.pts = {{312, 198}, {336, 168}, {360, 206}, {386, 164}, {416, 202}, {440, 174}};
    st.shapes.push_back(wave);
}

constexpr COLORREF kColors[] = {
    RGB(0,0,0), RGB(128,128,128), RGB(128,0,0), RGB(128,128,0), RGB(0,128,0), RGB(0,128,128),
    RGB(0,0,128), RGB(128,0,128), RGB(128,128,64), RGB(0,64,64), RGB(0,128,255), RGB(0,64,128),
    RGB(64,0,128), RGB(128,64,0),
    RGB(255,255,255), RGB(192,192,192), RGB(255,0,0), RGB(255,255,0), RGB(0,255,0), RGB(0,255,255),
    RGB(0,0,255), RGB(255,0,255), RGB(255,255,128), RGB(0,255,128), RGB(128,255,255), RGB(128,128,255),
    RGB(255,0,128), RGB(255,128,64)
};
constexpr int kWidths[] = {1,3,6,12};
constexpr int kHorizontal = 410, kVertical = 411;
constexpr int kScroll = 17;
constexpr int kPaperWidth = 1024, kPaperHeight = 768;

RECT Paper(HWND hwnd) {
    RECT r{};
    GetClientRect(hwnd,&r);
    return {kToolPanelWidth+2,2,r.right-kScroll-2,r.bottom-kColorBarHeight-kScroll-2};
}

void SizeBoard(HWND hwnd) {
    RECT paper = Paper(hwnd);
    for (int id : {kHorizontal,kVertical}) {
        bool hor = id == kHorizontal;
        int span = hor ? paper.right-paper.left : paper.bottom-paper.top;
        HWND bar = GetDlgItem(hwnd,id);
        MoveWindow(bar,hor ? paper.left : paper.right,hor ? paper.bottom : paper.top,
                   hor ? span : kScroll,hor ? kScroll : span,TRUE);
        SCROLLINFO si{sizeof(si),SIF_RANGE | SIF_PAGE | SIF_DISABLENOSCROLL};
        si.nMax = (hor ? kPaperWidth : kPaperHeight) - 1;
        si.nPage = span;
        SetScrollInfo(bar,SB_CTL,&si,TRUE);
    }
    InvalidateRect(hwnd,nullptr,TRUE);
}

void Scroll(HWND hwnd, HWND bar, WPARAM wp) {
    SCROLLINFO info{sizeof(info),SIF_ALL};
    GetScrollInfo(bar,SB_CTL,&info);
    switch (LOWORD(wp)) {
        case SB_LINEUP: info.nPos -= 16; break;
        case SB_LINEDOWN: info.nPos += 16; break;
        case SB_PAGEUP: info.nPos -= info.nPage; break;
        case SB_PAGEDOWN: info.nPos += info.nPage; break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: info.nPos = info.nTrackPos; break;
        default: return;
    }
    SetScrollPos(bar,SB_CTL,info.nPos,TRUE);
    RECT rc = Paper(hwnd);
    InvalidateRect(hwnd,&rc,FALSE);
}

RECT Swatch(int index, int top) {
    int x = 34 + index%14*16;
    int y = top + 3 + index/14*16;
    return {x,y,x+16,y+16};
}

RECT ToolButton(int index) {
    int x = 2+(index%2)*23, y = (index/2)*22;
    return {x,y,x+23,y+22};
}

RECT WidthButton(int index, int top) {
    return {3,top-83+20*index,kToolPanelWidth-5,top-63+20*index};
}

void DrawTool(HDC dc, const RECT &r, int id) {
    int saved = SaveDC(dc);
    OffsetViewportOrgEx(dc,r.left+2,r.top+2,nullptr);
    SelectObject(dc,GetStockObject(DC_PEN));
    SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    SetDCPenColor(dc,RGB(0,0,0));
    auto line = [&](int x, int y, int x2, int y2) {
        MoveToEx(dc,x,y,nullptr);
        LineTo(dc,x2,y2);
    };
    if (id==0 || id==1) {
        POINT pts[] = {{5,2},{5,15},{8,11},{11,16},{13,15},{10,10},{15,10}};
        Polygon(dc,pts,7);
        if (id==1) Rectangle(dc,12,10,18,17);
    } else if (id==2) {
        TextOutA(dc,4,2,"A",1);
    } else if (id==3 || id==4) {
        POINT pts[] = {{3,15},{4,12},{14,2},{16,4},{6,14}};
        SelectObject(dc,GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc,id==3 ? RGB(255,255,0) : RGB(0,200,208));
        Polygon(dc,pts,5);
    } else if (id==5) line(3,3,16,16);
    else if (id>=6 && id<=9) {
        if (id%2) SelectObject(dc,GetStockObject(BLACK_BRUSH));
        if (id<8) Rectangle(dc,3,3,16,16);
        else Ellipse(dc,3,3,16,16);
    } else if (id==10) {
        Ellipse(dc,2,2,13,13);
        line(11,11,17,17);
    } else if (id==11) {
        line(2,9,17,9); line(11,4,17,9); line(11,14,17,9);
    } else if (id==12 || id==13) {
        Rectangle(dc,2,2,12,14);
        Rectangle(dc,6,6,16,18);
        if (id==12) Ellipse(dc,9,10,14,15);
    } else {
        RECT focus{2,4,16,16};
        DrawFocusRect(dc,&focus);
        line(3,6,14,6);
    }
    RestoreDC(dc,saved);
}

void PaintWhiteboard(HWND hwnd, HDC hdc, const WbState &st) {
    int saved = SaveDC(hdc);
    RECT rc{};
    GetClientRect(hwnd,&rc);
    int top = rc.bottom - kColorBarHeight;
    FillRect(hdc,&rc,GetSysColorBrush(COLOR_BTNFACE));
    SelectObject(hdc,GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(hdc,TRANSPARENT);
    for (int i=0; i<16; ++i) {
        RECT r = ToolButton(i);
        if (i==st.activeTool) {
            FillRect(hdc,&r,GetSysColorBrush(COLOR_WINDOW));
            DrawEdge(hdc,&r,EDGE_SUNKEN,BF_RECT);
        }
        if (g_strip) nm::art::Paint(hdc,g_strip,r.left+3,r.top+3,16,15,16*i,0,false);
        else DrawTool(hdc,r,i);
    }
    for (int i=0; i<4; ++i) {
        RECT r = WidthButton(i,top);
        if (i==st.CurrentStroke().widthIndex) DrawEdge(hdc,&r,EDGE_SUNKEN,BF_RECT);
        int y = r.top+10-kWidths[i]/2;
        RECT pen{r.left+4,y,r.right-4,y+kWidths[i]};
        FillRect(hdc,&pen,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    }
    for (int i=-1; i<28; ++i) {
        RECT r = i<0 ? RECT{2,top+3,34,top+35} : Swatch(i,top);
        HBRUSH b = CreateSolidBrush(i<0 ? st.CurrentStroke().color : kColors[i]);
        FillRect(hdc,&r,b);
        DeleteObject(b);
        DrawEdge(hdc,&r,EDGE_SUNKEN,BF_RECT);
    }
    RECT page{rc.right-118,top+5,rc.right-8,top+28};
    DrawEdge(hdc,&page,EDGE_SUNKEN,BF_RECT);
    DrawTextA(hdc,"Page 1 of 1",-1,&page,DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    RECT status{1,rc.bottom-21,rc.right-1,rc.bottom-1};
    DrawEdge(hdc,&status,EDGE_SUNKEN,BF_RECT);
    status.left += 4;
    DrawTextA(hdc,st.status,-1,&status,DT_VCENTER | DT_SINGLELINE);

    RECT paper = Paper(hwnd);
    RECT frame{kToolPanelWidth,0,rc.right,top};
    DrawEdge(hdc,&frame,EDGE_SUNKEN,BF_RECT);
    FillRect(hdc,&paper,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    IntersectClipRect(hdc,paper.left,paper.top,paper.right,paper.bottom);
    OffsetViewportOrgEx(hdc,-GetScrollPos(GetDlgItem(hwnd,kHorizontal),SB_CTL),
                        -GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL),nullptr);


    // Render vector shapes
    auto drawShape = [&](const WbShape &sh) {
        HPEN pen = CreatePen(PS_SOLID, sh.width > 0 ? sh.width : 2, sh.color);
        HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, pen));
        HBRUSH oldBr = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(sh.filled ? DC_BRUSH : HOLLOW_BRUSH)));
        SetDCBrushColor(hdc,sh.color);
        if ((sh.kind == WbShape::Rect || sh.kind == WbShape::Ellipse) && sh.pts.size() >= 2) {
            POINT a = sh.pts.front(), b = sh.pts.back();
            if (a.x>b.x) std::swap(a.x,b.x);
            if (a.y>b.y) std::swap(a.y,b.y);
            if (sh.kind == WbShape::Rect) Rectangle(hdc,a.x,a.y,b.x,b.y);
            else Ellipse(hdc,a.x,a.y,b.x,b.y);
        } else if (sh.kind == WbShape::Line && sh.pts.size() >= 2) {
            MoveToEx(hdc, sh.pts[0].x, sh.pts[0].y, NULL);
            LineTo(hdc, sh.pts[1].x, sh.pts[1].y);
        } else if (sh.kind == WbShape::Freehand && sh.pts.size() >= 2) {
            // Masking lets dark ink remain visible underneath the marker.
            int previous = sh.highlight ? SetROP2(hdc,R2_MASKPEN) : 0;
            Polyline(hdc, sh.pts.data(), static_cast<int>(sh.pts.size()));
            if (previous) SetROP2(hdc,previous);
        } else if (sh.kind == WbShape::Text && !sh.pts.empty()) {
            SetTextColor(hdc, sh.color);
            TextOutA(hdc, sh.pts[0].x, sh.pts[0].y, sh.text.c_str(), static_cast<int>(sh.text.size()));
            SetTextColor(hdc, RGB(0, 0, 0));
        }
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    };

    for (const auto &sh : st.shapes) drawShape(sh);
    if (st.drawing) drawShape(st.current);
    RestoreDC(hdc,saved);
}

constexpr const char *kNames[] = {"&Selector", "Er&aser", "&Text", "&Highlighter", "&Pen", "&Line",
    "Unfilled &Rectangle", "&Filled Rectangle", "&Unfilled Ellipse", "Fille&d Ellipse"};

void ChooseTool(HWND hwnd, WbState &st, int tool) {
    if (tool<3 || tool>9) return;
    st.activeTool = tool;
    CheckMenuRadioItem(GetMenu(hwnd),201,210,201+tool,MF_BYCOMMAND);
    InvalidateRect(hwnd,nullptr,FALSE);
}

LRESULT CALLBACK WbWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto *st = reinterpret_cast<WbState *>(GetWindowLongPtrA(hwnd,GWLP_USERDATA));
    POINT pt{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
    POINT pos = pt;
    if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP) {
        pos.x += GetScrollPos(GetDlgItem(hwnd,kHorizontal),SB_CTL);
        pos.y += GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL);
    }
    switch (msg) {
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize = {414,386};
            return 0;
        case WM_CREATE: {
            st = new WbState();
            SetWindowLongPtrA(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(st));
            for (int id : {kHorizontal,kVertical}) {
                CreateWindowExA(0,"SCROLLBAR","",WS_VISIBLE | WS_CHILD | (id==kHorizontal ? SBS_HORZ : SBS_VERT),
                                0,0,0,0,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                reinterpret_cast<LPCREATESTRUCT>(lParam)->hInstance,nullptr);
            }
            ChooseTool(hwnd,*st,4);
            SizeBoard(hwnd);
            return 0;
        }
        case nm::ui::CallState:
            SetWindowTextA(hwnd,wParam ? "Untitled - Whiteboard - using whiteboard with 1 other(s)" :
                                         "Untitled - Whiteboard - Not in a call");
            if (lParam && !st->demoShown && st->shapes.empty()) PopulateSampleDiagram(*st);
            st->demoShown = true;
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_SIZE:
            if (wParam!=SIZE_MINIMIZED && st) SizeBoard(hwnd);
            return 0;
        case WM_HSCROLL:
        case WM_VSCROLL:
            Scroll(hwnd,reinterpret_cast<HWND>(lParam),wParam);
            return 0;
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case 104: DestroyWindow(hwnd); return 0;
                case 110:
                    if (!st->shapes.empty()) st->shapes.pop_back();
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                case 111:
                    if (!st->shapes.empty() &&
                        MessageBoxA(hwnd,"Clear this page?","Whiteboard",MB_YESNO | MB_ICONQUESTION)==IDYES)
                        st->shapes.clear();
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                case 112:
                    MessageBoxA(hwnd,"NetMeeting Whiteboard\nLocal drawing only.","About Whiteboard",MB_ICONINFORMATION);
                    return 0;
                default: ChooseTool(hwnd,*st,LOWORD(wParam)-201); return 0;
            }
        case WM_LBUTTONDOWN: {
            RECT rc{};
            GetClientRect(hwnd,&rc);
            int top = rc.bottom-kColorBarHeight;
            st->status = "";
            RECT paper = Paper(hwnd);
            if (PtInRect(&paper,pt)) {
                int tool = st->activeTool;
                WbShape::Kind kind = tool<=4 ? WbShape::Freehand : tool==5 ? WbShape::Line :
                                     tool<=7 ? WbShape::Rect : WbShape::Ellipse;
                const auto &stroke = st->CurrentStroke();
                st->current = WbShape{kind,stroke.color,kWidths[stroke.widthIndex],{pos,pos},"",
                                      tool==7 || tool==9,tool==3};
                st->drawing = true;
                SetCapture(hwnd);
                return 0;
            }
            for (int i=0; i<16; ++i) {
                RECT r = ToolButton(i);
                if (!PtInRect(&r,pt)) continue;
                if (i<3 || i>9) st->status = "This tool is unavailable in this build.";
                else ChooseTool(hwnd,*st,i);
            }
            for (int i=0; i<4; ++i) {
                RECT r = WidthButton(i,top);
                if (PtInRect(&r,pt)) st->CurrentStroke().widthIndex = i;
            }
            for (int i=0; i<28; ++i) {
                RECT r = Swatch(i,top);
                if (PtInRect(&r,pt)) st->CurrentStroke().color = kColors[i];
            }
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        }
        case WM_MOUSEMOVE:
        case WM_LBUTTONUP:
            if (st && st->drawing) {
                if (st->current.kind==WbShape::Freehand) st->current.pts.push_back(pos);
                else st->current.pts.back() = pos;
                if (msg==WM_LBUTTONUP) {
                    st->drawing = false;
                    st->shapes.push_back(std::move(st->current));
                    ReleaseCapture();
                }
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_CAPTURECHANGED:
            if (st && st->drawing) {
                st->drawing = false;
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd,&ps);
            if (st) PaintWhiteboard(hwnd,dc,*st);
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_DESTROY:
            if (g_strip) { DeleteObject(g_strip); g_strip = nullptr; }
            DestroyIcon(reinterpret_cast<HICON>(SendMessageA(hwnd,WM_SETICON,ICON_SMALL,0)));
            delete st;
            SetWindowLongPtrA(hwnd,GWLP_USERDATA,0);
            return 0;
    }
    return DefWindowProcA(hwnd,msg,wParam,lParam);
}

HMENU BuildWbMenu() {
    HMENU menu = CreateMenu();
    auto add = [&](const char *title) {
        HMENU sub = CreatePopupMenu();
        AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),title);
        return sub;
    };
    HMENU file = add("&File");
    AppendMenuA(file,MF_GRAYED,0,"&New...");
    AppendMenuA(file,MF_GRAYED,0,"&Open...");
    AppendMenuA(file,MF_GRAYED,0,"&Save");
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    AppendMenuA(file,MF_STRING,104,"E&xit");
    HMENU edit = add("&Edit");
    AppendMenuA(edit,MF_STRING,110,"&Undo");
    AppendMenuA(edit,MF_STRING,111,"Cle&ar Page...");
    AppendMenuA(add("&View"),MF_GRAYED,0,"&Zoom");
    HMENU tools = add("&Tools");
    for (int i=0; i<10; ++i)
        AppendMenuA(tools,i<3 ? MF_GRAYED : MF_STRING,201+i,kNames[i]);
    AppendMenuA(add("&Help"),MF_STRING,112,"&About Whiteboard");
    return menu;
}


HINSTANCE g_hInst = NULL;

struct IAppletLoader {
    virtual LONG STDMETHODCALLTYPE ReleaseInterface() = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletStartup(BOOL fNoUI) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD dwTimeout) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL fRemote, void *pInitData) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletQuery(int queryId) = 0;
    virtual ~IAppletLoader() = default;
};

class CWbAppletLoader final : public IAppletLoader {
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
        wc.lpfnWndProc   = WbWndProc;
        wc.hInstance     = g_hInst;
        wc.hCursor       = LoadCursorA(NULL, IDC_CROSS);
        wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
        wc.lpszClassName = kWbWndClass;
        RegisterClassExA(&wc);

        int x = 360, y = 260;
        if (pInitData) {
            const POINT *pt = reinterpret_cast<const POINT *>(pInitData);
            x = pt->x; y = pt->y;
        }
        hwnd_ = CreateWindowExA(0, kWbWndClass, "Untitled - Whiteboard - Not in a call",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, 563, 408,
                                NULL, BuildWbMenu(), g_hInst, NULL);
        if (hwnd_) {
            nm::art::Resources art(nm::art::board);
            g_strip = art.Bitmap(118);
            HICON icon = art.Icon(1);
            if (!icon) icon = nm::ui::SmallIcon(nm::ui::Symbol::Board);
            SendMessageA(hwnd_,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));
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

// Ordinal 1 @ 0x6A91E7F4
HRESULT WINAPI CreateAppletLoaderInterface(void **ppLoader) {
    if (!ppLoader) return E_POINTER;
    *ppLoader = new CWbAppletLoader();
    return S_OK;
}

} // extern "C"
