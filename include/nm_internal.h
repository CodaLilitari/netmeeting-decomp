#pragma once

#include <stdint.h>

// ---------------------------------------------------------------------------
// NetMeeting 3.01 OSI (OS Interface) Escape Protocol for nmasnt.dll / mnmdd
// Verified from nmasnt.dll @ 0x6C301AC4 (OSI_FunctionRequest)
// ---------------------------------------------------------------------------

static constexpr uint32_t NM_OSI_IDENTIFIER   = 0xDC123BEDu; // Data Connection Ltd magic
static constexpr uint32_t NM_OSI_VERSION      = 0x00030D47u; // 200007 (NM 3.01 OSI rev)

static constexpr int NM_ESC_WNDOBJ_SETUP      = 0x1102; // Win32 WNDOBJ_SETUP (4354)
static constexpr int NM_ESC_OSI_CODE          = 0x79C2; // Custom mnmdd escape (31170)

static constexpr uint32_t NM_OSI_WNDOBJ_MIN   = 0x0500u;
static constexpr uint32_t NM_OSI_WNDOBJ_MAX   = 0x05FFu;
static constexpr uint32_t NM_OSI_SHARE_WIN    = 0x0500u; // OSI_ShareWindow @ 0x6C301737
static constexpr uint32_t NM_OSI_UNSHARE_WIN  = 0x0501u; // OSI_UnshareWindow @ 0x6C3017CA

// Window notification message posted to g_hwndNotify (WM_APP + 5)
static constexpr uint32_t NM_OSI_WM_WINDOW_EVENT = 0x8005u;

// NetMeeting X.509 certificate flags (verified in nmmkcert.dll @ 0x6C2013E2 / 0x6C201479)
static constexpr uint32_t NM_CERT_USER_STORE     = 0x00000001u;
static constexpr uint32_t NM_CERT_MACHINE_STORE  = 0x00000002u;
static constexpr uint32_t NM_CERT_CLEANUP        = 0x00000004u;

#pragma pack(push, 4)
typedef struct OSI_ESCAPE_HEADER {
    uint32_t padding;     // +0x00: zeroed by OSI_FunctionRequest
    uint32_t identifier;  // +0x04: NM_OSI_IDENTIFIER (0xDC123BED)
    uint32_t escapeFn;    // +0x08: escape sub-function (e.g. 0x500, 0x501)
    uint32_t version;     // +0x0C: NM_OSI_VERSION (0x00030D47)
} OSI_ESCAPE_HEADER;

typedef struct OSI_SHARE_WINDOW_REQ {
    OSI_ESCAPE_HEADER hdr; // +0x00 (16 bytes)
    uint32_t hwnd;         // +0x10: window handle being shared
    uint32_t result;       // +0x14: non-zero on driver success (verified @ 0x6C30174B)
} OSI_SHARE_WINDOW_REQ;    // total 0x18 (24) bytes

typedef struct OSI_UNSHARE_WINDOW_REQ {
    OSI_ESCAPE_HEADER hdr; // +0x00 (16 bytes)
    uint32_t hwnd;         // +0x10: window handle being unshared
} OSI_UNSHARE_WINDOW_REQ;  // total 0x14 (20) bytes
#pragma pack(pop)

static_assert(sizeof(OSI_ESCAPE_HEADER) == 16, "OSI_ESCAPE_HEADER must be 16 bytes");
static_assert(sizeof(OSI_SHARE_WINDOW_REQ) == 24, "OSI_SHARE_WINDOW_REQ must be 24 bytes");
static_assert(sizeof(OSI_UNSHARE_WINDOW_REQ) == 20, "OSI_UNSHARE_WINDOW_REQ must be 20 bytes");

inline int nm_osi_select_gdi_escape(uint32_t escapeFn) {
    if (escapeFn >= NM_OSI_WNDOBJ_MIN && escapeFn <= NM_OSI_WNDOBJ_MAX) {
        return NM_ESC_WNDOBJ_SETUP;
    }
    return NM_ESC_OSI_CODE;
}

#ifdef _WIN32
#include <windows.h>
#include <unknwn.h>
#include <oleauto.h>

// Internal COM interface implemented by conf.exe (CLSID_NmManager).
// Verified slots:
//   Slot 10 (+0x28): ShellCalltoProtocolHandler(BSTR bstrUrl, BOOL bStrict)  [msconf.dll @ 0x6A60290C]
//   Slot 12 (+0x30): LaunchApplet(DWORD dwAppletId, BSTR bstrCmdLine)        [cb32.exe, wb32.exe]
struct IInternalConfExe : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot03() = 0; // +0x0C
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot04() = 0; // +0x10
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot05() = 0; // +0x14
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot06() = 0; // +0x18
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot07() = 0; // +0x1C
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot08() = 0; // +0x20
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot09() = 0; // +0x24
    virtual HRESULT STDMETHODCALLTYPE ShellCalltoProtocolHandler(BSTR bstrUrl, BOOL bStrict) = 0; // +0x28
    virtual HRESULT STDMETHODCALLTYPE ReservedSlot11() = 0; // +0x2C
    virtual HRESULT STDMETHODCALLTYPE LaunchApplet(DWORD dwAppletId, BSTR bstrCmdLine) = 0; // +0x30
};
#endif // _WIN32
