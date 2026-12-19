#pragma once

// Small, independently drawn Win32 glyphs shared by conf and its applets.
// All coordinates are on a 20 by 20 canvas with a one-pixel outline.
#include <windows.h>
#include <initializer_list>

namespace nm::ui {
// Sent to the host's own applets, never across a process or protocol boundary.
constexpr UINT CallState = WM_APP + 82;

enum class Symbol { Phone, HangUp, Book, Play, Inset, Sound, Share, Chat, Board, Files, Send, Person, Computers, Remove, Refresh, Help };

inline void Glyph(HDC dc, Symbol symbol, int x, int y) {
    int saved = SaveDC(dc);
    OffsetViewportOrgEx(dc, x, y, nullptr);
    SelectObject(dc, GetStockObject(DC_PEN));
    SelectObject(dc, GetStockObject(DC_BRUSH));
    constexpr COLORREF black = RGB(0,0,0), white = RGB(255,255,255), blue = RGB(0,0,212),
                       gold = RGB(255,213,0), red = RGB(220,0,0), aqua = RGB(0,208,210);
    SetDCPenColor(dc, black);
    auto line = [&](int a, int b, int c, int d, COLORREF color = RGB(0,0,0)) {
        SetDCPenColor(dc, color);
        MoveToEx(dc, a, b, nullptr);
        LineTo(dc, c, d);
        SetDCPenColor(dc, black);
    };
    auto box = [&](int l, int t, int r, int b, COLORREF fill) {
        SetDCBrushColor(dc, fill);
        Rectangle(dc, l,t,r,b);
    };
    auto oval = [&](int l, int t, int r, int b, COLORREF fill) {
        SetDCBrushColor(dc, fill);
        Ellipse(dc, l,t,r,b);
    };
    switch (symbol) {
        case Symbol::Phone:
        case Symbol::HangUp: {
            if (symbol == Symbol::Phone) {
                box(4,7,16,17,gold);
                for (int a : {7,10,13})
                    for (int b : {9,11,13}) line(a,b,a+1,b+1);
            } else {
                line(9,8,9,16,red); line(10,8,10,16,red);
                line(6,13,10,17,red); line(13,13,9,17,red);
            }
            POINT hook[] = {{1,6},{5,3},{14,3},{18,6},{18,9},{14,9},{13,6},{6,6},{5,9},{1,9}};
            SetDCBrushColor(dc,gold);
            Polygon(dc,hook,10);
            line(5,4,14,4,white);
            break;
        }
        case Symbol::Book:
            box(2,3,18,17,white);
            line(9,3,9,17);
            for (int b=6; b<15; b+=3) line(11,b,16,b);
            oval(4,6,8,10,white);
            oval(3,10,9,14,aqua);
            break;
        case Symbol::Play: {
            POINT triangle[] = {{2,3},{8,10},{2,16}};
            SetDCBrushColor(dc,aqua);
            Polygon(dc,triangle,3);
            line(7,17,13,3); box(14,4,16,16,black); box(17,4,19,16,black);
            break;
        }
        case Symbol::Inset:
            SetDCPenColor(dc,GetSysColor(COLOR_BTNSHADOW));
            box(1,3,19,17,GetSysColor(COLOR_BTNHIGHLIGHT));
            box(9,9,17,15,GetSysColor(COLOR_BTNFACE));
            break;
        case Symbol::Sound: {
            POINT speaker[] = {{1,8},{4,8},{8,4},{8,16},{4,12},{1,12}};
            SetDCBrushColor(dc,gold);
            Polygon(dc,speaker,6);
            line(10,15,16,6); line(11,15,17,6,aqua); line(12,15,18,6);
            oval(13,3,19,9,white); line(10,15,17,17);
            break;
        }
        case Symbol::Share: {
            box(3,3,19,17,white); line(4,4,18,4,blue);
            POINT hand[] = {{4,12},{10,12},{13,16},{9,16},{7,15},{4,15}};
            SetDCBrushColor(dc,RGB(252,204,130));
            Polygon(dc,hand,6);
            box(0,11,5,17,blue);
            break;
        }
        case Symbol::Chat:
        case Symbol::Send: {
            int left = symbol == Symbol::Send ? 5 : 1;
            if (left == 5)
                for (int b=6; b<=12; b+=3) line(0,b,6,b,red);
            oval(left,3,19,16,white);
            line(10,15,13,18); line(13,18,13,15);
            for (int b=7; b<=12; b+=2) line(left+4,b,15,b,blue);
            break;
        }
        case Symbol::Board:
            box(1,5,18,19,white); line(2,17,17,17,blue);
            line(4,14,17,1); line(5,14,18,1,aqua); line(6,14,19,1,blue);
            break;
        case Symbol::Files:
            box(6,2,18,18,white); line(12,3,17,8); line(12,3,12,8); line(12,7,17,7);
            for (int b=9; b<=14; b+=2) { line(8,b,16,b,blue); line(1,b-1,6,b-1,red); }
            break;
        case Symbol::Person:
            oval(4,11,15,19,blue); oval(6,2,15,13,white); line(7,5,14,5);
            break;
        case Symbol::Remove:
            for (int i=-1;i<=1;++i) {
                line(4,4+i,16,16+i,red);
                line(4,16+i,16,4+i,red);
            }
            break;
        case Symbol::Refresh:
            box(4,2,16,18,white);
            for (int i=0;i<2;++i) {
                line(6,7+i,14,7+i,blue);
                line(6,12+i,14,12+i,blue);
            }
            line(10,4,14,8,blue); line(6,12,10,16,blue);
            break;
        case Symbol::Help:
            oval(2,2,18,18,blue);
            line(7,8,7,6,white); line(7,6,13,6,white); line(13,6,13,9,white);
            line(13,9,9,11,white); line(9,11,9,13,white); line(9,14,11,14,white);
            break;
        case Symbol::Computers:
            box(1,3,14,14,white); box(3,5,12,12,blue);
            box(7,8,20,19,white); box(9,10,18,17,aqua);
            break;
    }
    RestoreDC(dc,saved);
}

inline void Button(const DRAWITEMSTRUCT &item, Symbol icon, bool rim = true, bool checked = false) {
    HDC dc = item.hDC;
    RECT r = item.rcItem;
    FillRect(dc,&r,GetSysColorBrush(COLOR_BTNFACE));
    if (rim) {
        DrawEdge(dc,&r,EDGE_SUNKEN,BF_RECT | BF_ADJUST);
        InflateRect(&r,-2,-2);
    }
    const bool pressed = checked || (item.itemState & ODS_SELECTED);
    DrawEdge(dc,&r,pressed ? EDGE_SUNKEN : EDGE_RAISED,BF_RECT);
    Glyph(dc,icon,(r.left+r.right)/2-10+pressed,(r.top+r.bottom)/2-10+pressed);
    if (item.itemState & ODS_FOCUS) {
        InflateRect(&r,-3,-3);
        DrawFocusRect(dc,&r);
    }
}

inline HICON SmallIcon(Symbol symbol) {
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = info.bmiHeader.biHeight = 20;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 24;
    void *pixels = nullptr;
    HBITMAP color = CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    HBITMAP mask = CreateBitmap(20,20,1,1,nullptr);
    HGDIOBJ old = SelectObject(dc,color);
    PatBlt(dc,0,0,20,20,WHITENESS);
    Glyph(dc,symbol,0,0);
    SelectObject(dc,mask);
    PatBlt(dc,0,0,20,20,BLACKNESS);
    SelectObject(dc,old);
    DeleteDC(dc);
    ICONINFO ii{TRUE,0,0,mask,color};
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(color);
    return icon;
}
} // namespace nm::ui
