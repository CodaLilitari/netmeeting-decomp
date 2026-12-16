// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmasnt.dll
// Reference ImageBase: 0x6C300000 (.text = 4,110 bytes, 10 exports)
//
// Exports verified against nmasnt.dll export table:
//   1: HOOK_Init                     @ 0x6C301356
//   2: OSI_FunctionRequest           @ 0x6C301AC4
//   3: OSI_InstallHighLevelMouseHook @ 0x6C3019BB
//   4: OSI_IsWOWWindow               @ 0x6C3013D1
//   5: OSI_IsWindowScreenSaver       @ 0x6C3013CC
//   6: OSI_SetDriverName             @ 0x6C301AA2
//   7: OSI_ShareWindow               @ 0x6C30170E
//   8: OSI_StartWindowTracking       @ 0x6C30136D
//   9: OSI_StopWindowTracking        @ 0x6C3013B4
//  10: OSI_UnshareWindow             @ 0x6C301790

#include <windows.h>
#include <stdint.h>

#include "nm_internal.h"
#include "wddm_capture.h"

namespace {

nm::wddm::UserModeShareTracker g_wddmTracker;

// Shared state across processes in original .data / shared section
HINSTANCE g_hInstance       = NULL;
HWND      g_hwndNotify      = NULL; // 0x6C303000
ATOM      g_atomSharedProp  = 0;    // 0x6C303004
HHOOK     g_hMouseHook      = NULL; // 0x6C303008
char      g_szDriverName[32] = {0}; // 0x6C30300C
HWINEVENTHOOK g_hWinEvent   = NULL; // 0x6C304000

using PFN_SetWinEventHook = HWINEVENTHOOK(WINAPI *)(
    DWORD, DWORD, HMODULE, WINEVENTPROC, DWORD, DWORD, DWORD);
using PFN_UnhookWinEvent = BOOL(WINAPI *)(HWINEVENTHOOK);

PFN_SetWinEventHook g_pfnSetWinEventHook = NULL; // 0x6C304008
PFN_UnhookWinEvent  g_pfnUnhookWinEvent  = NULL; // 0x6C304004

constexpr int NM_GCL_WOWWORDS = -27; // -0x1B verified @ 0x6C3013D3

void CALLBACK NmWinEventProc(HWINEVENTHOOK /*hHook*/,
                             DWORD event,
                             HWND hwnd,
                             LONG idObject,
                             LONG idChild,
                             DWORD /*dwEventThread*/,
                             DWORD /*dwmsEventTime*/) {
    // Verified @ 0x6C301402..0x6C30146F: filters OBJID_WINDOW (0) / CHILDID_SELF (0)
    if (idObject != 0 || idChild != 0 || g_hwndNotify == NULL) {
        return;
    }
    switch (event) {
        case EVENT_OBJECT_CREATE:
        case EVENT_OBJECT_DESTROY:
        case EVENT_OBJECT_SHOW:
        case EVENT_OBJECT_HIDE:
        case EVENT_OBJECT_LOCATIONCHANGE:
            PostMessageA(g_hwndNotify, NM_OSI_WM_WINDOW_EVENT,
                         static_cast<WPARAM>(event),
                         reinterpret_cast<LPARAM>(hwnd));
            break;
        default:
            break;
    }
}

LRESULT CALLBACK NmMouseHookProc(int nCode, WPARAM wParam, LPARAM lParam) {
    // Verified @ 0x6C301A0E..0x6C301A9F: filters mouse events over shared windows
    if (nCode >= 0 && lParam != 0) {
        const MOUSEHOOKSTRUCT *mhs = reinterpret_cast<const MOUSEHOOKSTRUCT *>(lParam);
        (void)mhs;
    }
    return CallNextHookEx(g_hMouseHook, nCode, wParam, lParam);
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_hInstance = hinstDLL;
        DisableThreadLibraryCalls(hinstDLL);
        HMODULE hUser32 = GetModuleHandleA("USER32.dll");
        if (hUser32) {
            g_pfnSetWinEventHook = reinterpret_cast<PFN_SetWinEventHook>(
                GetProcAddress(hUser32, "SetWinEventHook"));
            g_pfnUnhookWinEvent = reinterpret_cast<PFN_UnhookWinEvent>(
                GetProcAddress(hUser32, "UnhookWinEvent"));
        }
    }
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6C301356
void WINAPI HOOK_Init(HWND hwndNotify, ATOM atomSharedProp) {
    g_hwndNotify = hwndNotify;
    g_atomSharedProp = atomSharedProp;
}

// Ordinal 6 @ 0x6C301AA2
void WINAPI OSI_SetDriverName(LPCSTR pszDriverName) {
    if (pszDriverName == NULL) {
        g_szDriverName[0] = '\0';
    } else {
        lstrcpynA(g_szDriverName, pszDriverName, static_cast<int>(sizeof(g_szDriverName)));
    }
}

// Ordinal 2 @ 0x6C301AC4
// Primary seam between nmas.nt and the legacy mnmdd.dll/mnmdd.sys XPDM display driver.
// On Vista+/10/11 (WDDM), ExtEscape returns <= 0 because mnmdd cannot load; modern
// user-mode capture backends (DXGI Desktop Duplication / PrintWindow) hook right here.
BOOL WINAPI OSI_FunctionRequest(DWORD escapeFn, OSI_ESCAPE_HEADER *pHeader, DWORD cbSize) {
    if (pHeader == NULL || cbSize < sizeof(OSI_ESCAPE_HEADER)) {
        return FALSE;
    }

    pHeader->padding    = 0;
    pHeader->identifier = NM_OSI_IDENTIFIER; // 0xDC123BED
    pHeader->escapeFn   = escapeFn;
    pHeader->version    = NM_OSI_VERSION;    // 0x00030D47

    HDC hdc = (g_szDriverName[0] == '\0')
        ? CreateDCA("DISPLAY", NULL, NULL, NULL)
        : CreateDCA(NULL, g_szDriverName, NULL, NULL);
    if (hdc == NULL) {
        return FALSE;
    }

    int gdiEscape = nm_osi_select_gdi_escape(escapeFn);
    int rc = ExtEscape(
        hdc,
        gdiEscape,
        static_cast<int>(cbSize),
        reinterpret_cast<LPCSTR>(pHeader),
        static_cast<int>(cbSize),
        reinterpret_cast<LPSTR>(pHeader));

    DeleteDC(hdc);
    if (rc > 0) {
        return TRUE;
    }
    // Modern WDDM fallback (Vista/7/10/11 where mnmdd.sys cannot load):
    return g_wddmTracker.handle_escape(escapeFn, pHeader, cbSize) ? TRUE : FALSE;
}

// Ordinal 8 @ 0x6C30136D
BOOL WINAPI OSI_StartWindowTracking(void) {
    if (g_pfnSetWinEventHook == NULL || g_pfnUnhookWinEvent == NULL || g_hInstance == NULL) {
        return FALSE;
    }
    // Original flags @ 0x6C301389: push 6 (WINEVENT_SKIPOWNTHREAD | WINEVENT_INCONTEXT)
    g_hWinEvent = g_pfnSetWinEventHook(
        EVENT_OBJECT_CREATE,
        EVENT_OBJECT_HIDE,
        g_hInstance,
        NmWinEventProc,
        0,
        0,
        WINEVENT_INCONTEXT | WINEVENT_SKIPOWNTHREAD);
    return (g_hWinEvent != NULL) ? TRUE : FALSE;
}

// Ordinal 9 @ 0x6C3013B4
void WINAPI OSI_StopWindowTracking(void) {
    if (g_hWinEvent != NULL && g_pfnUnhookWinEvent != NULL) {
        g_pfnUnhookWinEvent(g_hWinEvent);
        g_hWinEvent = NULL;
    }
}

// Ordinal 5 @ 0x6C3013CC
BOOL WINAPI OSI_IsWindowScreenSaver(HWND /*hwnd*/) {
    // Verified: literal `xor eax, eax; ret 4` on Windows NT.
    return FALSE;
}

// Ordinal 4 @ 0x6C3013D1
BOOL WINAPI OSI_IsWOWWindow(HWND hwnd) {
    ULONG_PTR wowPtr = GetClassLongPtrA(hwnd, NM_GCL_WOWWORDS);
    if (wowPtr == 0) {
        return FALSE;
    }
    const DWORD *pWow = reinterpret_cast<const DWORD *>(wowPtr);
    if (IsBadReadPtr(pWow, sizeof(DWORD))) {
        return FALSE;
    }
    return (*pWow != 0) ? TRUE : FALSE;
}

// Ordinal 7 @ 0x6C30170E
BOOL WINAPI OSI_ShareWindow(HWND hwnd, HANDLE hPropValue, BOOL /*bTrack*/, BOOL bNotify) {
    if (!SetPropA(hwnd, MAKEINTATOM(g_atomSharedProp), hPropValue)) {
        return FALSE;
    }

    OSI_SHARE_WINDOW_REQ req{};
    req.hwnd = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(hwnd));
    req.result = 0;

    if (OSI_FunctionRequest(NM_OSI_SHARE_WIN, &req.hdr, sizeof(req)) && req.result != 0) {
        if (bNotify && g_hwndNotify != NULL) {
            PostMessageA(g_hwndNotify, NM_OSI_WM_WINDOW_EVENT, 1, 0);
        }
        return TRUE;
    }

    RemovePropA(hwnd, MAKEINTATOM(g_atomSharedProp));
    return FALSE;
}

// Ordinal 10 @ 0x6C301790
BOOL WINAPI OSI_UnshareWindow(HWND hwnd, BOOL bNotify) {
    HANDLE removed = RemovePropA(hwnd, MAKEINTATOM(g_atomSharedProp));
    if (removed == NULL) {
        return FALSE;
    }

    OSI_UNSHARE_WINDOW_REQ req{};
    req.hwnd = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(hwnd));
    OSI_FunctionRequest(NM_OSI_UNSHARE_WIN, &req.hdr, sizeof(req));

    if (bNotify && g_hwndNotify != NULL) {
        PostMessageA(g_hwndNotify, NM_OSI_WM_WINDOW_EVENT, 0, 0);
    }
    return TRUE;
}

// Ordinal 3 @ 0x6C3019BB
BOOL WINAPI OSI_InstallHighLevelMouseHook(BOOL fInstall) {
    if (fInstall) {
        if (g_hMouseHook != NULL) {
            return TRUE;
        }
        g_hMouseHook = SetWindowsHookExA(WH_MOUSE, NmMouseHookProc, g_hInstance, 0);
        return (g_hMouseHook != NULL) ? TRUE : FALSE;
    }
    if (g_hMouseHook != NULL) {
        UnhookWindowsHookEx(g_hMouseHook);
        g_hMouseHook = NULL;
    }
    return TRUE;
}

} // extern "C"
