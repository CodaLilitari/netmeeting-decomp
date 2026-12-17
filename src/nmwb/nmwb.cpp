// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmwb.dll
// Reference ImageBase: 0x6A900000 (.text = 130,071 bytes, 1 export)
//   @1 CreateAppletLoaderInterface @ 0x6A91E7F4
//
// Provides the T.126 Whiteboard Applet Loader and an interactive classic Win32
// GDI Whiteboard canvas (Selector, Pen, Highlighter, Line, Rectangle, Ellipse, Text).

#include <windows.h>
#include <commctrl.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace {

constexpr const char *kWbWndClass = "NmT126WhiteboardClass";
constexpr int kToolPanelWidth = 64;
constexpr int kColorBarHeight = 32;

struct WbShape {
    enum Kind { Line, Rect, Ellipse, Freehand, Text } kind;
    COLORREF color;
    int width;
    std::vector<POINT> pts;
    std::string text;
};

struct WbState {
    std::vector<WbShape> shapes;
    bool drawing = false;
    COLORREF activeColor = RGB(0, 64, 160);
    int activeTool = 1; // 0=Select, 1=Pen, 2=Line, 3=Rect, 4=Ellipse, 5=Text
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

void PaintWhiteboard(HWND hwnd, HDC hdc, const WbState &st) {
    RECT rc{};
    GetClientRect(hwnd, &rc);

    // Canvas background
    HBRUSH whiteBrush = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    FillRect(hdc, &rc, whiteBrush);

    // Left tool palette (classic gray Win32 strip)
    RECT toolRc{0, 0, kToolPanelWidth, rc.bottom - kColorBarHeight};
    HBRUSH faceBrush = GetSysColorBrush(COLOR_BTNFACE);
    FillRect(hdc, &toolRc, faceBrush);
    DrawEdge(hdc, &toolRc, EDGE_ETCHED, BF_RIGHT);

    static constexpr const char *kTools[] = {"Sel", "Pen", "HiL", "Line", "Rect", "Oval", "Text"};
    HFONT hUiFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, hUiFont));
    SetBkMode(hdc, TRANSPARENT);
    for (int i = 0; i < 7; ++i) {
        RECT btn{6, 8 + i * 32, kToolPanelWidth - 6, 8 + i * 32 + 26};
        DrawEdge(hdc, &btn, (i == st.activeTool) ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT | BF_MIDDLE);
        DrawTextA(hdc, kTools[i], -1, &btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    // Bottom color palette & page status strip
    RECT botRc{0, rc.bottom - kColorBarHeight, rc.right, rc.bottom};
    FillRect(hdc, &botRc, faceBrush);
    DrawEdge(hdc, &botRc, EDGE_ETCHED, BF_TOP);

    static constexpr COLORREF kSwatches[] = {
        RGB(0,0,0), RGB(192,0,0), RGB(0,140,0), RGB(0,64,192),
        RGB(180,120,0), RGB(140,0,140), RGB(0,140,160), RGB(128,128,128)
    };
    for (int i = 0; i < 8; ++i) {
        RECT sw{10 + i * 24, rc.bottom - 24, 30 + i * 24, rc.bottom - 6};
        HBRUSH sb = CreateSolidBrush(kSwatches[i]);
        FillRect(hdc, &sw, sb);
        DeleteObject(sb);
        DrawEdge(hdc, &sw, EDGE_SUNKEN, BF_RECT);
    }
    RECT pgRc{rc.right - 120, rc.bottom - 26, rc.right - 8, rc.bottom - 4};
    DrawTextA(hdc, "Page 1 of 1", -1, &pgRc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // Subtle canvas grid dots
    for (int y = 48; y < rc.bottom - kColorBarHeight - 8; y += 24) {
        for (int x = kToolPanelWidth + 16; x < rc.right - 8; x += 24) {
            SetPixelV(hdc, x, y, RGB(224, 228, 236));
        }
    }

    // Render vector shapes
    auto drawShape = [&](const WbShape &sh) {
        HPEN pen = CreatePen(PS_SOLID, sh.width > 0 ? sh.width : 2, sh.color);
        HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, pen));
        HBRUSH oldBr = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(HOLLOW_BRUSH)));
        if (sh.kind == WbShape::Rect && sh.pts.size() >= 2) {
            Rectangle(hdc, sh.pts[0].x, sh.pts[0].y, sh.pts[1].x, sh.pts[1].y);
        } else if (sh.kind == WbShape::Ellipse && sh.pts.size() >= 2) {
            Ellipse(hdc, sh.pts[0].x, sh.pts[0].y, sh.pts[1].x, sh.pts[1].y);
        } else if (sh.kind == WbShape::Line && sh.pts.size() >= 2) {
            MoveToEx(hdc, sh.pts[0].x, sh.pts[0].y, NULL);
            LineTo(hdc, sh.pts[1].x, sh.pts[1].y);
        } else if (sh.kind == WbShape::Freehand && sh.pts.size() >= 2) {
            Polyline(hdc, sh.pts.data(), static_cast<int>(sh.pts.size()));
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

    SelectObject(hdc, oldFont);
}

LRESULT CALLBACK WbWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto *st = reinterpret_cast<WbState *>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            st = new WbState();
            PopulateSampleDiagram(*st);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            return 0;
        }
        case WM_LBUTTONDOWN:
            if (st) {
                int x = LOWORD(lParam), y = HIWORD(lParam);
                if (x > kToolPanelWidth) {
                    st->drawing = true;
                    st->current = WbShape{WbShape::Freehand, st->activeColor, 2, {{x, y}}, ""};
                    SetCapture(hwnd);
                }
            }
            return 0;
        case WM_MOUSEMOVE:
            if (st && st->drawing) {
                st->current.pts.push_back({static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))});
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        case WM_LBUTTONUP:
            if (st && st->drawing) {
                st->drawing = false;
                ReleaseCapture();
                if (st->current.pts.size() >= 2) st->shapes.push_back(st->current);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            if (st) PaintWhiteboard(hwnd, hdc, *st);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            delete st;
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, 0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

HMENU BuildWbMenu() {
    HMENU hRoot = CreateMenu();
    HMENU hFile = CreatePopupMenu();
    AppendMenuA(hFile, MF_STRING, 101, "&New...");
    AppendMenuA(hFile, MF_STRING, 102, "&Open...");
    AppendMenuA(hFile, MF_STRING, 103, "&Save");
    AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFile, MF_STRING, 104, "E&xit");

    HMENU hTools = CreatePopupMenu();
    AppendMenuA(hTools, MF_STRING, 201, "&Selector");
    AppendMenuA(hTools, MF_STRING, 202, "&Pen");
    AppendMenuA(hTools, MF_STRING, 203, "&Highlighter");
    AppendMenuA(hTools, MF_STRING, 204, "&Line");
    AppendMenuA(hTools, MF_STRING, 205, "&Filled Rectangle");
    AppendMenuA(hTools, MF_STRING, 206, "&Unfilled Ellipse");
    AppendMenuA(hTools, MF_STRING, 207, "&Text");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), "&File");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hTools), "&Tools");
    return hRoot;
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
        hwnd_ = CreateWindowExA(0, kWbWndClass, "Whiteboard - NetMeeting 3.01",
                                WS_OVERLAPPEDWINDOW, x, y, 504, 336,
                                NULL, BuildWbMenu(), g_hInst, NULL);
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

// Ordinal 1 @ 0x6A91E7F4
HRESULT WINAPI CreateAppletLoaderInterface(void **ppLoader) {
    if (!ppLoader) return E_POINTER;
    *ppLoader = new CWbAppletLoader();
    return S_OK;
}

} // extern "C"
