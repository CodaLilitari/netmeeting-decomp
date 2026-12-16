#pragma once

#ifdef _WIN32
#include <windows.h>
#include <cstdint>
#include <set>
#include <vector>

#include "nm_internal.h"

namespace nm::wddm {

// User-mode replacement for legacy XPDM mnmdd.sys / mnmdd.dll mirror driver
// escapes on Windows Vista/7/10/11 (WDDM). Hooked cleanly inside
// nmasnt.dll!OSI_FunctionRequest whenever ExtEscape(0x1102 / 0x79C2) fails.
class UserModeShareTracker {
public:
    bool handle_escape(uint32_t escapeFn, OSI_ESCAPE_HEADER *hdr, uint32_t cbSize) {
        if (!hdr || cbSize < sizeof(OSI_ESCAPE_HEADER)) {
            return false;
        }
        if (escapeFn == NM_OSI_SHARE_WIN && cbSize >= sizeof(OSI_SHARE_WINDOW_REQ)) {
            auto *req = reinterpret_cast<OSI_SHARE_WINDOW_REQ *>(hdr);
            sharedHwnds_.insert(req->hwnd);
            req->result = 1;
            return true;
        }
        if (escapeFn == NM_OSI_UNSHARE_WIN && cbSize >= sizeof(OSI_UNSHARE_WINDOW_REQ)) {
            auto *req = reinterpret_cast<OSI_UNSHARE_WINDOW_REQ *>(hdr);
            sharedHwnds_.erase(req->hwnd);
            return true;
        }
        return false;
    }

    bool is_shared(uint32_t hwnd) const {
        return sharedHwnds_.find(hwnd) != sharedHwnds_.end();
    }

    // Capture a shared window into 32-bit BGRA pixels using user-mode PrintWindow / BitBlt.
    static bool capture_window_bgra(HWND hwnd, int &outW, int &outH, std::vector<uint8_t> &outBgra) {
        RECT rc{};
        if (!IsWindow(hwnd) || !GetWindowRect(hwnd, &rc)) {
            return false;
        }
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top;
        if (w <= 0 || h <= 0) {
            return false;
        }

        HDC hdcWnd = GetDC(hwnd);
        if (!hdcWnd) return false;
        HDC hdcMem = CreateCompatibleDC(hdcWnd);
        if (!hdcMem) {
            ReleaseDC(hwnd, hdcWnd);
            return false;
        }

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth       = w;
        bmi.bmiHeader.biHeight      = -h; // top-down BGRA
        bmi.bmiHeader.biPlanes      = 1;
        bmi.bmiHeader.biBitCount    = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void *bits = nullptr;
        HBITMAP hbmp = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        bool ok = false;
        if (hbmp && bits) {
            HGDIOBJ old = SelectObject(hdcMem, hbmp);
            // PW_RENDERFULLCONTENT (0x00000002) works on DWM/WDDM Windows 8.1+
            ok = (PrintWindow(hwnd, hdcMem, 0x00000002) != FALSE) ||
                 (BitBlt(hdcMem, 0, 0, w, h, hdcWnd, 0, 0, SRCCOPY) != FALSE);
            if (ok) {
                outW = w;
                outH = h;
                outBgra.assign(static_cast<uint8_t *>(bits),
                               static_cast<uint8_t *>(bits) + static_cast<size_t>(w) * h * 4);
            }
            SelectObject(hdcMem, old);
            DeleteObject(hbmp);
        }
        DeleteDC(hdcMem);
        ReleaseDC(hwnd, hdcWnd);
        return ok;
    }

private:
    std::set<uint32_t> sharedHwnds_;
};

} // namespace nm::wddm
#endif // _WIN32
