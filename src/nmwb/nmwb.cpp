// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmwb.dll
// Reference ImageBase: 0x6A900000 (.text = 130,071 bytes, 1 export)
//   @1 CreateAppletLoaderInterface @ 0x6A91E7F4
//
// Provides the T.126 Whiteboard Applet Loader and an interactive classic Win32
// GDI Whiteboard canvas (Selector, Pen, Highlighter, Line, Rectangle, Ellipse, Text).

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include "wb_geometry.h"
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

// English nmwb.dll menu 900 (0x6A924130), popup 139 (0x6A9248B0)
// and accelerators 140 (0x6A9249D0). These IDs are local to Whiteboard.
enum Command {
    Tool = 12544, Width = 13313, About = 12288, Exit = 13824, ClearPage = 13825,
    Font = 13826, ToolBar = 13830, StatusBar = 13832, Cut = 13836, Copy = 13837, Paste = 13838, Front = 13844, Back = 13845,
    DeleteSelection = 13847, Undelete = 13848, Colors = 40024, SelectAll = 40025,
    TextEditor = 412, ApplyText = 413, CancelText = 414
};
enum ToolIndex { Selector, Eraser, TextTool, Marker, Pen, StraightLine, OutlineRect, SolidRect,
                 OutlineEllipse, SolidEllipse };
enum class Gesture { None, Draw, Move, Select };
using nm::wb::Bounds;

struct WbShape {
    enum Kind { Line, Rect, Ellipse, Freehand, Text } kind;
    COLORREF color;
    int width;
    std::vector<POINT> pts;
    std::string text;
    bool filled = false;
    bool highlight = false;
    bool selected = false;
    LOGFONTA font{};
};

struct WbState {
    std::vector<WbShape> shapes;
    // String 13848 at 0x6A9287C8 describes restoring the last deletion.
    std::vector<std::pair<size_t,WbShape>> removed;
    Gesture gesture = Gesture::None;
    POINT start{}, end{};
    bool demoShown = false;
    bool toolsVisible = true;
    bool statusVisible = true;
    int BottomBand() const { return (toolsVisible ? kColorBarHeight-22 : 0) + (statusVisible ? 22 : 0); }
    struct Stroke {
        COLORREF color;
        int widthIndex;
    };
    Stroke drawingPen{RGB(0,0,0),0}, highlighter{RGB(255,255,0),3}, textPen{RGB(0,0,0),0};
    int activeTool = Pen;
    Stroke &CurrentStroke() { return activeTool==Marker ? highlighter : activeTool==TextTool ? textPen : drawingPen; }
    const Stroke &CurrentStroke() const { return activeTool==Marker ? highlighter : activeTool==TextTool ? textPen : drawingPen; }
    const char *status = "";
    WbShape current{};
    HWND editor{};
    int edited = -1;
    HFONT editFont{};
    LOGFONTA font{};
    COLORREF custom[16]{};

    void Deselect() { for (auto &shape : shapes) shape.selected = false; }
    bool HasSelection() const {
        return std::any_of(shapes.begin(),shapes.end(),[](const WbShape &s){return s.selected;});
    }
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
    const auto &st = *reinterpret_cast<WbState *>(GetWindowLongPtrA(hwnd,GWLP_USERDATA));
    RECT r{};
    GetClientRect(hwnd,&r);
    return {(st.toolsVisible ? kToolPanelWidth : 0)+2,2,r.right-kScroll-2,r.bottom-st.BottomBand()-kScroll-2};
}

int DocumentX(HWND hwnd) {
    // Existing document coordinates include the width of the default toolbox.
    return GetScrollPos(GetDlgItem(hwnd,kHorizontal),SB_CTL) + kToolPanelWidth+2-Paper(hwnd).left;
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

HFONT TextFont(const LOGFONTA &font) {
    if (font.lfFaceName[0]) return CreateFontIndirectA(&font);
    return nullptr;
}

RECT DrawLabel(HDC dc, const WbShape &shape, bool render) {
    int saved = SaveDC(dc);
    HFONT font = TextFont(shape.font);
    SelectObject(dc,font ? font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,shape.color);
    RECT r{shape.pts[0].x,shape.pts[0].y,0,0};
    constexpr UINT flags = DT_NOPREFIX | DT_EXPANDTABS;
    DrawTextA(dc,shape.text.c_str(),-1,&r,flags | DT_CALCRECT);
    if (render) DrawTextA(dc,shape.text.c_str(),-1,&r,flags | DT_NOCLIP);
    RestoreDC(dc,saved);
    if (font) DeleteObject(font);
    return r;
}

Bounds ObjectBox(HDC dc, const WbShape &shape) {
    if (shape.kind==WbShape::Text) {
        RECT r = DrawLabel(dc,shape,false);
        return {int(r.left),int(r.top),int(r.right),int(r.bottom)};
    }
    Bounds b = nm::wb::Box(shape.pts.front(),shape.pts.back());
    if (shape.kind==WbShape::Freehand) {
        for (auto p : shape.pts) {
            b.left = (std::min)(b.left,int(p.x));
            b.right = (std::max)(b.right,int(p.x));
            b.top = (std::min)(b.top,int(p.y));
            b.bottom = (std::max)(b.bottom,int(p.y));
        }
    }
    return b;
}

bool Hit(HDC dc, const WbShape &shape, POINT p) {
    int tol = shape.width/2 + 3;
    if (shape.kind==WbShape::Text) return ObjectBox(dc,shape).Contains(p.x,p.y,2);
    if (shape.kind==WbShape::Rect || shape.kind==WbShape::Ellipse)
        return nm::wb::HitBox(ObjectBox(dc,shape),p.x,p.y,shape.kind==WbShape::Ellipse,shape.filled,tol);
    for (size_t i=1;i<shape.pts.size();++i)
        if (nm::wb::HitSegment(shape.pts[i-1],shape.pts[i],p,tol)) return true;
    return false;
}

int PickObject(HWND hwnd, const WbState &st, POINT p, bool textOnly=false) {
    HDC dc = GetDC(hwnd);
    int hit = -1;
    for (int i=static_cast<int>(st.shapes.size())-1;i>=0;--i) {
        const auto &shape = st.shapes[i];
        if (textOnly && shape.kind!=WbShape::Text) continue;
        if (Hit(dc,shape,p)) { hit = i; break; }
    }
    ReleaseDC(hwnd,dc);
    return hit;
}

void RemoveSelected(WbState &st) {
    if (!st.HasSelection()) return;
    st.removed.clear();
    std::vector<WbShape> kept;
    for (size_t i=0;i<st.shapes.size();++i) {
        if (st.shapes[i].selected) {
            st.shapes[i].selected = false;
            st.removed.emplace_back(i,std::move(st.shapes[i]));
        } else kept.push_back(std::move(st.shapes[i]));
    }
    st.shapes.swap(kept);
}

void RestoreRemoved(WbState &st) {
    if (st.removed.empty()) return;
    st.Deselect();
    for (auto &entry : st.removed) {
        size_t i = (std::min)(entry.first,st.shapes.size());
        st.shapes.insert(st.shapes.begin()+i,std::move(entry.second));
    }
    st.removed.clear();
}

void SelectionBorder(HDC dc, const Bounds &b) {
    RECT r{b.left-3,b.top-3,b.right+4,b.bottom+4};
    DrawFocusRect(dc,&r);
    for (auto x : {r.left,r.right-1})
        for (auto y : {r.top,r.bottom-1}) {
            RECT handle{x-2,y-2,x+3,y+3};
            FillRect(dc,&handle,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        }
}

void FinishGesture(HWND hwnd, WbState &st, bool commit) {
    if (commit) {
        if (st.gesture==Gesture::Draw) {
            auto &shape = st.current;
            if (shape.kind==WbShape::Freehand || st.start.x!=st.end.x || st.start.y!=st.end.y) {
                if (shape.kind==WbShape::Freehand && shape.pts.size()<=3 &&
                    st.start.x==st.end.x && st.start.y==st.end.y) ++shape.pts.back().x;
                st.shapes.push_back(std::move(shape));
            }
        } else if (st.gesture==Gesture::Select) {
            Bounds region = nm::wb::Box(st.start,st.end);
            HDC dc = GetDC(hwnd);
            for (auto &shape : st.shapes)
                if (region.Covers(ObjectBox(dc,shape))) shape.selected = true;
            ReleaseDC(hwnd,dc);
        } else if (st.gesture==Gesture::Move) {
            for (auto &shape : st.shapes) if (shape.selected)
                for (auto &p : shape.pts) {
                    p.x += st.end.x-st.start.x;
                    p.y += st.end.y-st.start.y;
                }
        }
    }
    st.gesture = Gesture::None;
    st.current = {};
    if (GetCapture()==hwnd) ReleaseCapture();
    InvalidateRect(hwnd,nullptr,FALSE);
}

void UpdateGesture(HWND hwnd, WbState &st, POINT pos) {
    if (st.gesture==Gesture::Draw) {
        if (st.current.kind==WbShape::Freehand) st.current.pts.push_back(pos);
        else st.current.pts.back() = pos;
    } else if (st.gesture==Gesture::Move) {
        // Keep the group within the scrollable page, including after resize.
        HDC dc = GetDC(hwnd);
        for (const auto &shape : st.shapes) if (shape.selected) {
            Bounds b = ObjectBox(dc,shape);
            int dx = (std::min)(0,kToolPanelWidth+2-b.left);
            int dy = (std::min)(0,2-b.top);
            int right = (std::max)(0,kToolPanelWidth+kPaperWidth-b.right);
            int bottom = (std::max)(0,kPaperHeight-b.bottom);
            pos.x = std::clamp(pos.x,st.start.x+dx,st.start.x+right);
            pos.y = std::clamp(pos.y,st.start.y+dy,st.start.y+bottom);
        }
        ReleaseDC(hwnd,dc);
    }
    st.end = pos;
}

bool HasWidth(int tool) {
    return tool==Marker || tool==Pen || tool==StraightLine || tool==OutlineRect || tool==OutlineEllipse;
}

void PlaceEditor(HWND hwnd, WbState &st) {
    if (!st.editor) return;
    RECT paper = Paper(hwnd);
    int x = st.current.pts.front().x-3-DocumentX(hwnd);
    int y = st.current.pts.front().y-2-GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL);
    x = std::clamp(x,int(paper.left),int(paper.right)-60);
    y = std::clamp(y,int(paper.top),int(paper.bottom)-32);
    int h = (std::max)(65,3*std::abs(int(st.current.font.lfHeight))+14);
    MoveWindow(st.editor,x,y,paper.right-x,(std::min)(h,int(paper.bottom)-y),TRUE);
}

void SetEditorFont(HWND hwnd, WbState &st) {
    HFONT next = TextFont(st.current.font);
    SendMessageA(st.editor,WM_SETFONT,reinterpret_cast<WPARAM>(next ? next : GetStockObject(DEFAULT_GUI_FONT)),TRUE);
    if (st.editFont) DeleteObject(st.editFont);
    st.editFont = next;
    PlaceEditor(hwnd,st);
}

LRESULT CALLBACK TextProc(HWND edit, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg==WM_KEYDOWN && (wp==VK_ESCAPE || (wp==VK_RETURN && GetKeyState(VK_CONTROL)<0))) {
        SendMessageA(GetParent(edit),WM_COMMAND,wp==VK_ESCAPE ? CancelText : ApplyText,0);
        return 0;
    }
    if (msg==WM_KEYDOWN && wp=='A' && GetKeyState(VK_CONTROL)<0) {
        SendMessageA(edit,EM_SETSEL,0,-1);
        return 0;
    }
    return DefSubclassProc(edit,msg,wp,lp);
}

void StartEditor(HWND hwnd, WbState &st, POINT pos) {
    // conf_wb_text.htm, conf_wb_eraser.htm. Work on a draft so Escape
    // restores the original text object and its position in the stack.
    int index = PickObject(hwnd,st,pos,true);
    WbShape shape = index<0 ? WbShape{WbShape::Text,st.textPen.color,0,{pos},""} : st.shapes[index];
    if (index<0) shape.font = st.font;
    HWND edit = CreateWindowExA(0,"EDIT",shape.text.c_str(),WS_CHILD | WS_BORDER |
        ES_AUTOHSCROLL | ES_AUTOVSCROLL | ES_MULTILINE | ES_WANTRETURN,0,0,0,0,hwnd,
        reinterpret_cast<HMENU>(TextEditor),GetModuleHandleA(nullptr),nullptr);
    if (!edit) return;
    st.current = std::move(shape);
    st.edited = index;
    st.editor = edit;
    SetWindowSubclass(edit,TextProc,1,0);
    SetEditorFont(hwnd,st);
    ShowWindow(edit,SW_SHOW);
    SetFocus(edit);
    POINT local{pos.x-DocumentX(hwnd),
                pos.y-GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL)};
    MapWindowPoints(hwnd,edit,&local,1);
    int caret = LOWORD(SendMessageA(edit,EM_CHARFROMPOS,0,MAKELPARAM(local.x,local.y)));
    SendMessageA(edit,EM_SETSEL,caret,caret);
    st.status = "Ctrl+Enter to finish text. Esc to cancel.";
    InvalidateRect(hwnd,nullptr,FALSE);
}

void FinishEditor(HWND hwnd, WbState &st, bool commit) {
    if (!st.editor) return;
    HWND edit = st.editor;
    if (commit) {
        std::vector<char> text(GetWindowTextLengthA(edit)+1);
        GetWindowTextA(edit,text.data(),static_cast<int>(text.size()));
        st.current.text = text.data();
        if (!st.current.text.empty()) {
            if (st.edited<0) st.shapes.push_back(std::move(st.current));
            else st.shapes[st.edited] = std::move(st.current);
        } else if (st.edited>=0) {
            st.shapes[st.edited].selected = true;
            RemoveSelected(st);
        }
    }
    st.editor = nullptr;
    st.edited = -1;
    st.current = {};
    st.status = "";
    DestroyWindow(edit);
    if (st.editFont) DeleteObject(st.editFont);
    st.editFont = nullptr;
    SetFocus(hwnd);
    InvalidateRect(hwnd,nullptr,FALSE);
}

void SetInk(HWND hwnd, WbState &st, COLORREF color) {
    st.CurrentStroke().color = color;
    if (st.editor) {
        st.current.color = color;
        InvalidateRect(st.editor,nullptr,TRUE);
        SetFocus(st.editor);
    }
    for (auto &shape : st.shapes) if (shape.selected) shape.color = color;
    InvalidateRect(hwnd,nullptr,FALSE);
}

void ChooseInk(HWND hwnd, WbState &st) {
    CHOOSECOLORA cf{};
    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = hwnd;
    cf.lpCustColors = st.custom;
    cf.rgbResult = st.editor ? st.current.color : st.CurrentStroke().color;
    cf.Flags = CC_RGBINIT; // nmwb.dll 0x6A90E5A6, ChooseColorA at 0x6A90E5BF
    if (ChooseColorA(&cf)) SetInk(hwnd,st,cf.rgbResult);
    if (st.editor) SetFocus(st.editor);
}

void ChooseTypeface(HWND hwnd, WbState &st) {
    LOGFONTA font = st.editor ? st.current.font : st.font;
    CHOOSEFONTA cf{};
    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = hwnd;
    cf.lpLogFont = &font;
    cf.rgbColors = st.editor ? st.current.color : st.textPen.color;
    // nmwb.dll 0x6A915BF8 sets 0x1000141 before ChooseFontA at 0x6A915C25.
    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_EFFECTS | CF_NOVERTFONTS;
    if (ChooseFontA(&cf)) {
        st.font = font;
        st.textPen.color = cf.rgbColors;
        if (st.editor) {
            st.current.font = font;
            st.current.color = cf.rgbColors;
            SetEditorFont(hwnd,st);
        }
        for (auto &shape : st.shapes) if (shape.selected && shape.kind==WbShape::Text) {
            shape.font = font;
            shape.color = cf.rgbColors;
        }
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    if (st.editor) SetFocus(st.editor);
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
    SetDCPenColor(dc,id>SolidEllipse ? GetSysColor(COLOR_GRAYTEXT) : RGB(0,0,0));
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
    int top = rc.bottom - st.BottomBand();
    FillRect(hdc,&rc,GetSysColorBrush(COLOR_BTNFACE));
    SelectObject(hdc,GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(hdc,TRANSPARENT);
    if (st.toolsVisible) {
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
            if (HasWidth(st.activeTool) && i==st.CurrentStroke().widthIndex) DrawEdge(hdc,&r,EDGE_SUNKEN,BF_RECT);
            int y = r.top+10-kWidths[i]/2;
            RECT pen{r.left+4,y,r.right-4,y+kWidths[i]};
            FillRect(hdc,&pen,HasWidth(st.activeTool) ? static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)) : GetSysColorBrush(COLOR_GRAYTEXT));
        }
        for (int i=-1; i<28; ++i) {
            RECT r = i<0 ? RECT{2,top+3,34,top+35} : Swatch(i,top);
            HBRUSH b = CreateSolidBrush(i<0 ? (st.editor ? st.current.color : st.CurrentStroke().color) : kColors[i]);
            FillRect(hdc,&r,b);
            DeleteObject(b);
            DrawEdge(hdc,&r,EDGE_SUNKEN,BF_RECT);
        }
        RECT page{rc.right-118,top+5,rc.right-8,top+28};
        DrawEdge(hdc,&page,EDGE_SUNKEN,BF_RECT);
        DrawTextA(hdc,"Page 1 of 1",-1,&page,DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (st.statusVisible) {
        RECT status{1,rc.bottom-21,rc.right-1,rc.bottom-1};
        DrawEdge(hdc,&status,EDGE_SUNKEN,BF_RECT);
        status.left += 4;
        DrawTextA(hdc,st.status,-1,&status,DT_VCENTER | DT_SINGLELINE);
    }

    RECT paper = Paper(hwnd);
    RECT frame{paper.left-2,0,rc.right,top};
    DrawEdge(hdc,&frame,EDGE_SUNKEN,BF_RECT);
    FillRect(hdc,&paper,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    IntersectClipRect(hdc,paper.left,paper.top,paper.right,paper.bottom);
    OffsetViewportOrgEx(hdc,-DocumentX(hwnd),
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
            DrawLabel(hdc,sh,true);
        }
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    };

    for (size_t i=0;i<st.shapes.size();++i) {
        const auto &shape = st.shapes[i];
        if (static_cast<int>(i)==st.edited) continue;
        int layer = SaveDC(hdc);
        if (shape.selected && st.gesture==Gesture::Move)
            OffsetViewportOrgEx(hdc,st.end.x-st.start.x,st.end.y-st.start.y,nullptr);
        drawShape(shape);
        RestoreDC(hdc,layer);
    }
    if (st.gesture==Gesture::Draw) drawShape(st.current);
    if (st.gesture==Gesture::Select) {
        Bounds b = nm::wb::Box(st.start,st.end);
        RECT area{b.left,b.top,b.right,b.bottom};
        DrawFocusRect(hdc,&area);
    }
    if (st.gesture==Gesture::Move)
        OffsetViewportOrgEx(hdc,st.end.x-st.start.x,st.end.y-st.start.y,nullptr);
    for (const auto &shape : st.shapes) if (shape.selected) SelectionBorder(hdc,ObjectBox(hdc,shape));
    RestoreDC(hdc,saved);
}

constexpr const char *kNames[] = {"&Selector", "Er&aser", "&Text", "&Highlighter", "&Pen", "&Line",
    "Unfilled &Rectangle", "&Filled Rectangle", "&Unfilled Ellipse", "Fille&d Ellipse"};

void ToolItems(HMENU menu, int active) {
    for (int i=0;i<10;++i) AppendMenuA(menu,MF_STRING,Tool+i,kNames[i]);
    CheckMenuRadioItem(menu,Tool,Tool+9,Tool+active,MF_BYCOMMAND);
    AppendMenuA(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuA(menu,MF_GRAYED,13840,"S&elect Area");
    AppendMenuA(menu,MF_GRAYED,13841,"Select &Window");
}

void WidthItems(HMENU menu) {
    int command = Width;
    for (auto name : {"&1","&2","&3","&4"}) AppendMenuA(menu,MF_STRING,command++,name);
}

void StackItems(HMENU menu) {
    AppendMenuA(menu,MF_STRING,Front,"B&ring to Front");
    AppendMenuA(menu,MF_STRING,Back,"S&end to Back");
}

void ClipboardItems(HMENU menu) {
    AppendMenuA(menu,MF_STRING,Cut,"Cu&t\tCtrl+X");
    AppendMenuA(menu,MF_STRING,Copy,"&Copy\tCtrl+C");
    AppendMenuA(menu,MF_STRING,Paste,"&Paste\tCtrl+V");
}

HMENU BuildWbMenu() {
    HMENU menu = CreateMenu();
    auto add = [&](const char *title) {
        HMENU sub = CreatePopupMenu();
        AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),title);
        return sub;
    };
    HMENU file = add("&File");
    AppendMenuA(file,MF_GRAYED,13839,"&New...\tCtrl+N");
    AppendMenuA(file,MF_GRAYED,13835,"&Open...\tCtrl+O");
    AppendMenuA(file,MF_GRAYED,13828,"&Save\tCtrl+S");
    AppendMenuA(file,MF_GRAYED,13829,"Save &As...");
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    AppendMenuA(file,MF_GRAYED,13843,"&Print...\tCtrl+P");
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    AppendMenuA(file,MF_STRING,Exit,"E&xit\tAlt+F4");
    HMENU edit = add("&Edit");
    AppendMenuA(edit,MF_STRING,DeleteSelection,"&Delete\tDel");
    AppendMenuA(edit,MF_STRING,Undelete,"&Undelete\tCtrl+Z");
    AppendMenuA(edit,MF_SEPARATOR,0,nullptr);
    ClipboardItems(edit);
    AppendMenuA(edit,MF_STRING,SelectAll,"Select A&ll\tCtrl+A");
    AppendMenuA(edit,MF_SEPARATOR,0,nullptr);
    StackItems(edit);
    AppendMenuA(edit,MF_SEPARATOR,0,nullptr);
    AppendMenuA(edit,MF_STRING,ClearPage,"Cle&ar Page...\tCtrl+Del");
    AppendMenuA(edit,MF_GRAYED,13853,"Delete Pa&ge...\tCtrl+-");
    AppendMenuA(edit,MF_GRAYED,13852,"&Insert Page\tCtrl++");
    HMENU view = add("&View");
    AppendMenuA(view,MF_CHECKED,ToolBar,"&Tool Bar");
    AppendMenuA(view,MF_CHECKED,StatusBar,"&Status Bar");
    AppendMenuA(view,MF_SEPARATOR,0,nullptr);
    AppendMenuA(view,MF_GRAYED,13862,"&Zoom");
    AppendMenuA(view,MF_GRAYED,13854,"Re&mote Pointer");
    AppendMenuA(view,MF_GRAYED,13856,"L&ock Contents");
    AppendMenuA(view,MF_GRAYED,13855,"Sy&nchronize");
    HMENU tools = add("&Tools");
    ToolItems(tools,Pen);
    AppendMenuA(tools,MF_SEPARATOR,0,nullptr);
    AppendMenuA(tools,MF_STRING,Colors,"&Colors...");
    AppendMenuA(tools,MF_STRING,Font,"F&ont...");
    HMENU widths = CreatePopupMenu();
    WidthItems(widths);
    AppendMenuA(tools,MF_POPUP,reinterpret_cast<UINT_PTR>(widths),"L&ine Width");
    HMENU help = add("&Help");
    AppendMenuA(help,MF_GRAYED,12289,"&Help Topics");
    AppendMenuA(help,MF_SEPARATOR,0,nullptr);
    AppendMenuA(help,MF_STRING,About,"&About Whiteboard");
    return menu;
}

void SyncMenus(HWND hwnd, const WbState &st, HMENU popup=nullptr) {
    HMENU menu = popup ? popup : GetMenu(hwnd);
    if (!menu) return;
    auto enable = [&](int cmd, bool on) {
        EnableMenuItem(menu,cmd,MF_BYCOMMAND | (on ? MF_ENABLED : MF_GRAYED));
    };
    bool selection = st.HasSelection();
    bool stack = selection && std::any_of(st.shapes.begin(),st.shapes.end(),
                                          [](const WbShape &s){ return !s.selected; });
    DWORD start=0, end=0;
    if (st.editor) SendMessageA(st.editor,EM_GETSEL,reinterpret_cast<WPARAM>(&start),reinterpret_cast<LPARAM>(&end));
    enable(Cut,start!=end);
    enable(Copy,start!=end);
    enable(Paste,st.editor!=nullptr);
    enable(DeleteSelection,st.editor ? start!=end : selection);
    enable(Undelete,!st.removed.empty() && !st.editor);
    enable(SelectAll,st.editor ? GetWindowTextLengthA(st.editor)>0 : !st.shapes.empty());
    enable(Front,stack);
    enable(Back,stack);
    enable(ClearPage,!st.shapes.empty() || st.editor);
    enable(Colors,st.activeTool>=TextTool || selection);
    enable(Font,st.activeTool==TextTool || std::any_of(st.shapes.begin(),st.shapes.end(),
           [](const WbShape &s){ return s.selected && s.kind==WbShape::Text; }));
    if (!popup) {
        CheckMenuItem(menu,ToolBar,st.toolsVisible ? MF_CHECKED : MF_UNCHECKED);
        CheckMenuItem(menu,StatusBar,st.statusVisible ? MF_CHECKED : MF_UNCHECKED);
    }
    HMENU tools = popup ? popup : GetSubMenu(menu,3);
    HMENU widths = popup ? popup : GetSubMenu(tools,GetMenuItemCount(tools)-1);
    CheckMenuRadioItem(tools,Tool,Tool+9,Tool+st.activeTool,MF_BYCOMMAND);
    bool ready = HasWidth(st.activeTool);
    if (!popup) EnableMenuItem(tools,GetMenuItemCount(tools)-1,MF_BYPOSITION | (ready ? MF_ENABLED : MF_GRAYED));
    for (int i=0;i<4;++i) enable(Width+i,ready);
    CheckMenuRadioItem(widths,Width,Width+3,Width+st.CurrentStroke().widthIndex,MF_BYCOMMAND);
}

void ChooseTool(HWND hwnd, WbState &st, int tool) {
    if (tool<Selector || tool>SolidEllipse) return;
    FinishEditor(hwnd,st,true);
    FinishGesture(hwnd,st,false);
    if (tool!=Selector) st.Deselect();
    st.activeTool = tool;
    st.status = "";
    SyncMenus(hwnd,st);
    InvalidateRect(hwnd,nullptr,FALSE);
}

void ContextMenu(HWND hwnd, WbState &st, POINT screen) {
    POINT p = screen;
    ScreenToClient(hwnd,&p);
    HMENU popup = CreatePopupMenu();
    RECT paper = Paper(hwnd);
    if (PtInRect(&paper,p)) {
        p.x += DocumentX(hwnd);
        p.y += GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL);
        int hit = PickObject(hwnd,st,p);
        if (hit>=0 && !st.shapes[hit].selected) {
            ChooseTool(hwnd,st,Selector);
            st.Deselect();
            st.shapes[hit].selected = true;
        }
        ClipboardItems(popup);
        AppendMenuA(popup,MF_STRING,DeleteSelection,"&Delete");
        AppendMenuA(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuA(popup,MF_STRING,SelectAll,"Select A&ll");
        AppendMenuA(popup,MF_SEPARATOR,0,nullptr);
        StackItems(popup);
        AppendMenuA(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuA(popup,MF_STRING,Colors,"&Colors...");
        AppendMenuA(popup,MF_STRING,Font,"&Font...");
        AppendMenuA(popup,MF_SEPARATOR,0,nullptr);
        WidthItems(popup);
    } else {
        ToolItems(popup,st.activeTool);
        AppendMenuA(popup,MF_SEPARATOR,0,nullptr);
        AppendMenuA(popup,MF_GRAYED,13862,"&Zoom");
        AppendMenuA(popup,MF_GRAYED,13854,"Re&mote Pointer");
        AppendMenuA(popup,MF_GRAYED,13856,"L&ock Contents");
        AppendMenuA(popup,MF_GRAYED,13855,"Sy&nchronize");
    }
    SyncMenus(hwnd,st,popup);
    TrackPopupMenu(popup,TPM_RIGHTBUTTON,screen.x,screen.y,0,hwnd,nullptr);
    DestroyMenu(popup);
}

void CommandAction(HWND hwnd, WbState &st, int command) {
    if (st.gesture!=Gesture::None) FinishGesture(hwnd,st,false);
    switch (command) {
        case Exit: DestroyWindow(hwnd); return;
        case ApplyText:
        case CancelText:
            FinishEditor(hwnd,st,command==ApplyText);
            break;
        case ToolBar:
        case StatusBar:
            if (command==ToolBar) st.toolsVisible = !st.toolsVisible;
            else st.statusVisible = !st.statusVisible;
            SizeBoard(hwnd);
            PlaceEditor(hwnd,st);
            break;
        case Font: ChooseTypeface(hwnd,st); break;
        case Colors: ChooseInk(hwnd,st); break;
        case Cut:
        case Copy:
        case Paste:
            if (st.editor) SendMessageA(st.editor,command==Copy ? WM_COPY : command==Cut ? WM_CUT : WM_PASTE,0,0);
            break;
        case SelectAll:
            if (st.editor) SendMessageA(st.editor,EM_SETSEL,0,-1);
            else {
                ChooseTool(hwnd,st,Selector);
                for (auto &shape : st.shapes) shape.selected=true;
            }
            break;
        case DeleteSelection:
            if (st.editor) SendMessageA(st.editor,WM_CLEAR,0,0);
            else RemoveSelected(st);
            break;
        case Undelete:
            if (!st.editor) RestoreRemoved(st);
            break;
        case Front:
        case Back:
            std::stable_partition(st.shapes.begin(),st.shapes.end(),[=](const WbShape &s){
                return command==Front ? !s.selected : s.selected;
            });
            break;
        case ClearPage:
            FinishEditor(hwnd,st,true);
            if (!st.shapes.empty() &&
                MessageBoxA(hwnd,"Are you sure you want to clear the whole page?","Whiteboard",
                            MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2)==IDYES) {
                for (auto &shape : st.shapes) shape.selected = true;
                RemoveSelected(st);
            }
            break;
        case About:
            MessageBoxA(hwnd,"NetMeeting Whiteboard\nLocal drawing only.","About Whiteboard",MB_ICONINFORMATION);
            break;
        default:
            if (command>=Tool && command<=Tool+9) ChooseTool(hwnd,st,command-Tool);
            else if (command>=Width && command<=Width+3 && HasWidth(st.activeTool))
                st.CurrentStroke().widthIndex = command-Width;
            else return;
    }
    SyncMenus(hwnd,st);
    InvalidateRect(hwnd,nullptr,FALSE);
}

void PressPaper(HWND hwnd, WbState &st, POINT point, bool control) {
    FinishEditor(hwnd,st,true);
    SetFocus(hwnd);
    st.start = st.end = point;
    if (st.activeTool==TextTool) {
        StartEditor(hwnd,st,point);
    } else if (st.activeTool==Selector || st.activeTool==Eraser) {
        int hit = PickObject(hwnd,st,point);
        if (st.activeTool==Eraser) {
            st.Deselect();
            if (hit>=0) {
                st.shapes[hit].selected = true;
                RemoveSelected(st);
            }
        } else if (hit<0) {
            if (!control) st.Deselect();
            st.gesture = Gesture::Select;
        } else {
            auto &shape = st.shapes[hit];
            if (control) shape.selected = !shape.selected;
            else if (!shape.selected) {
                st.Deselect();
                shape.selected = true;
            }
            if (shape.selected) st.gesture = Gesture::Move;
        }
    } else {
        int tool = st.activeTool;
        WbShape::Kind kind = tool<=Pen ? WbShape::Freehand : tool==StraightLine ? WbShape::Line :
                             tool<=SolidRect ? WbShape::Rect : WbShape::Ellipse;
        const auto &stroke = st.CurrentStroke();
        bool filled = tool==SolidRect || tool==SolidEllipse;
        st.current = WbShape{kind,stroke.color,filled ? 1 : kWidths[stroke.widthIndex],{point,point},"",
                              filled,tool==Marker};
        st.gesture = Gesture::Draw;
    }
    if (st.gesture!=Gesture::None) SetCapture(hwnd);
    SyncMenus(hwnd,st);
    InvalidateRect(hwnd,nullptr,FALSE);
}

LRESULT CALLBACK WbWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto *st = reinterpret_cast<WbState *>(GetWindowLongPtrA(hwnd,GWLP_USERDATA));
    POINT pt{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
    POINT pos = pt;
    if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP) {
        pos.x += DocumentX(hwnd);
        pos.y += GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL);
    }
    if (!st && msg!=WM_CREATE && msg!=WM_GETMINMAXINFO)
        return DefWindowProcA(hwnd,msg,wParam,lParam);
    switch (msg) {
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize = {414,386};
            return 0;
        case WM_CREATE: {
            st = new WbState();
            SetWindowLongPtrA(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(st));
            GetObjectA(GetStockObject(DEFAULT_GUI_FONT),sizeof(st->font),&st->font);
            for (int id : {kHorizontal,kVertical}) {
                CreateWindowExA(0,"SCROLLBAR","",WS_VISIBLE | WS_CHILD | (id==kHorizontal ? SBS_HORZ : SBS_VERT),
                                0,0,0,0,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                reinterpret_cast<LPCREATESTRUCT>(lParam)->hInstance,nullptr);
            }
            ChooseTool(hwnd,*st,Pen);
            SizeBoard(hwnd);
            return 0;
        }
        case nm::ui::CallState:
            SetWindowTextA(hwnd,wParam ? "Untitled - Whiteboard - using whiteboard with 1 other(s)" :
                                         "Untitled - Whiteboard - Not in a call");
            if (lParam && !st->demoShown && st->shapes.empty()) PopulateSampleDiagram(*st);
            st->demoShown = true;
            SyncMenus(hwnd,*st);
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        case WM_SIZE:
            if (wParam!=SIZE_MINIMIZED) {
                SizeBoard(hwnd);
                PlaceEditor(hwnd,*st);
            }
            return 0;
        case WM_HSCROLL:
        case WM_VSCROLL:
            if (lParam) {
                FinishEditor(hwnd,*st,true);
                Scroll(hwnd,reinterpret_cast<HWND>(lParam),wParam);
                SyncMenus(hwnd,*st);
            }
            return 0;
        case WM_INITMENUPOPUP:
            SyncMenus(hwnd,*st);
            break;
        case WM_CONTEXTMENU:
            if (reinterpret_cast<HWND>(wParam)==hwnd) {
                if (pt.x==-1 && pt.y==-1) { pt={78,20}; ClientToScreen(hwnd,&pt); }
                FinishEditor(hwnd,*st,true);
                ContextMenu(hwnd,*st,pt);
                SyncMenus(hwnd,*st);
                return 0;
            }
            break;
        case WM_SETCURSOR:
            if (LOWORD(lParam)==HTCLIENT && reinterpret_cast<HWND>(wParam)==hwnd) {
                POINT p{};
                GetCursorPos(&p);
                ScreenToClient(hwnd,&p);
                RECT paper = Paper(hwnd);
                LPCSTR cursor = IDC_ARROW;
                if (PtInRect(&paper,p)) {
                    if (st->activeTool==TextTool) cursor = IDC_IBEAM;
                    else if (st->activeTool!=Selector) cursor = IDC_CROSS;
                    else {
                        p.x += DocumentX(hwnd);
                        p.y += GetScrollPos(GetDlgItem(hwnd,kVertical),SB_CTL);
                        if (PickObject(hwnd,*st,p)>=0) cursor = IDC_SIZEALL;
                    }
                }
                SetCursor(LoadCursorA(nullptr,cursor));
                return TRUE;
            }
            break;
        case WM_CTLCOLOREDIT:
            if (st->editor && reinterpret_cast<HWND>(lParam)==st->editor) {
                SetTextColor(reinterpret_cast<HDC>(wParam),st->current.color);
                SetBkColor(reinterpret_cast<HDC>(wParam),GetSysColor(COLOR_WINDOW));
                return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
            }
            break;
        case WM_KEYDOWN: {
            bool ctrl = GetKeyState(VK_CONTROL)<0;
            if (wParam==VK_ESCAPE) {
                if (st->gesture!=Gesture::None) FinishGesture(hwnd,*st,false);
                else st->Deselect();
                SyncMenus(hwnd,*st);
                InvalidateRect(hwnd,nullptr,FALSE);
            } else if (wParam==VK_DELETE) CommandAction(hwnd,*st,ctrl ? ClearPage : DeleteSelection);
            else if (ctrl && wParam=='Z') CommandAction(hwnd,*st,Undelete);
            else if (ctrl && wParam=='A') CommandAction(hwnd,*st,SelectAll);
            else if (wParam==VK_PRIOR || wParam==VK_NEXT)
                Scroll(hwnd,GetDlgItem(hwnd,kVertical),wParam==VK_PRIOR ? SB_PAGEUP : SB_PAGEDOWN);
            else break;
            return 0;
        }
        case WM_SYSKEYDOWN:
            if (wParam==VK_BACK && GetKeyState(VK_MENU)<0) {
                CommandAction(hwnd,*st,Undelete);
                return 0;
            }
            break;
        case WM_COMMAND:
            CommandAction(hwnd,*st,LOWORD(wParam));
            return 0;
        case WM_LBUTTONDOWN: {
            RECT rc{};
            GetClientRect(hwnd,&rc);
            int top = rc.bottom-st->BottomBand();
            st->status = "";
            RECT paper = Paper(hwnd);
            if (PtInRect(&paper,pt)) {
                PressPaper(hwnd,*st,pos,(wParam & MK_CONTROL)!=0);
                return 0;
            }
            if (!st->toolsVisible) return 0;
            for (int i=0;i<16;++i) {
                RECT r = ToolButton(i);
                if (!PtInRect(&r,pt)) continue;
                if (i>SolidEllipse) st->status = "This tool is unavailable in this build.";
                else ChooseTool(hwnd,*st,i);
            }
            for (int i=0;i<4;++i) {
                RECT r = WidthButton(i,top);
                if (PtInRect(&r,pt) && HasWidth(st->activeTool)) st->CurrentStroke().widthIndex = i;
            }
            for (int i=0;i<28;++i) {
                RECT r = Swatch(i,top);
                if (PtInRect(&r,pt) && (st->activeTool>=TextTool || st->HasSelection())) SetInk(hwnd,*st,kColors[i]);
            }
            SyncMenus(hwnd,*st);
            InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        }
        case WM_MOUSEMOVE:
        case WM_LBUTTONUP:
            if (st->gesture!=Gesture::None) {
                if (st->gesture==Gesture::Draw) {
                    pos.x = std::clamp(pos.x,LONG(kToolPanelWidth+2),LONG(kToolPanelWidth+kPaperWidth));
                    pos.y = std::clamp(pos.y,LONG(2),LONG(kPaperHeight));
                }
                UpdateGesture(hwnd,*st,pos);
                if (msg==WM_LBUTTONUP) {
                    FinishGesture(hwnd,*st,true);
                    SyncMenus(hwnd,*st);
                }
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_CAPTURECHANGED:
        case WM_CANCELMODE:
            if (st->gesture!=Gesture::None) FinishGesture(hwnd,*st,false);
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd,&ps);
            PaintWhiteboard(hwnd,dc,*st);
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_DESTROY:
            if (g_strip) { DeleteObject(g_strip); g_strip = nullptr; }
            DestroyIcon(reinterpret_cast<HICON>(SendMessageA(hwnd,WM_SETICON,ICON_SMALL,0)));
            if (st->editor) DestroyWindow(st->editor);
            if (st->editFont) DeleteObject(st->editFont);
            delete st;
            SetWindowLongPtrA(hwnd,GWLP_USERDATA,0);
            return 0;
    }
    return DefWindowProcA(hwnd,msg,wParam,lParam);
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
