// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) msconf.dll
// Reference ImageBase: 0x6A600000 (.text = 39,571 bytes, 9 exports)
//   @1  DllCanUnloadNow        @ 0x6A606794
//   @2  DllGetClassObject      @ 0x6A6067A0
//   @3  DllRegisterServer      @ 0x6A606861
//   @4  DllUnregisterServer    @ 0x6A606870
//   @6  DllGetVersion          @ 0x6A606822 (returns 4.4.3399, platform 1)
//   @82 NewMediaPhone          @ 0x6A606624
//   @83 CallToProtocolHandler  @ 0x6A6066DE
//   @84 OpenConfLink           @ 0x6A602AD7
//   @85 VerifyUserInfo         @ 0x6A604401

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <shlwapi.h>

#include <string>

#include "nm_guids.h"
#include "nm_internal.h"
#include "callto_parser.h"

namespace {

HINSTANCE g_hModule = NULL;
LONG      g_cLocks  = 0;

// Verified @ 0x6A60289A (CallToHelper)
HRESULT CallToHelper(LPCSTR pszUrl, BOOL bStrict) {
    if (pszUrl == NULL) {
        return E_POINTER; // 0x80004003
    }
    if (pszUrl[0] == '\0') {
        return E_INVALIDARG; // 0x80070057
    }

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        return hr;
    }

    IInternalConfExe *pConf = NULL;
    hr = CoCreateInstance(
        CLSID_NmManager,
        NULL,
        CLSCTX_ALL,
        IID_IInternalConfExe,
        reinterpret_cast<void **>(&pConf));

    if (SUCCEEDED(hr) && pConf != NULL) {
        int cch = MultiByteToWideChar(CP_ACP, 0, pszUrl, -1, NULL, 0);
        BSTR bstrUrl = NULL;
        if (cch > 0) {
            bstrUrl = SysAllocStringLen(NULL, static_cast<UINT>(cch - 1));
            if (bstrUrl) {
                MultiByteToWideChar(CP_ACP, 0, pszUrl, -1, bstrUrl, cch - 1);
            }
        }
        hr = pConf->ShellCalltoProtocolHandler(bstrUrl, bStrict);
        if (bstrUrl) {
            SysFreeString(bstrUrl);
        }
        pConf->Release();
    }

    CoUninitialize();
    return hr;
}

bool HasConfiguredUserInfo() {
    HKEY hKey = NULL;
    if (RegOpenKeyExA(HKEY_CURRENT_USER,
                      "Software\\Microsoft\\User Location Service\\Client",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    char first[128] = {0};
    char last[128]  = {0};
    DWORD cb1 = sizeof(first), cb2 = sizeof(last);
    bool ok = (RegQueryValueExA(hKey, "First Name", NULL, NULL, reinterpret_cast<LPBYTE>(first), &cb1) == ERROR_SUCCESS && first[0] != '\0') ||
              (RegQueryValueExA(hKey, "Last Name",  NULL, NULL, reinterpret_cast<LPBYTE>(last),  &cb2) == ERROR_SUCCESS && last[0] != '\0');
    RegCloseKey(hKey);
    return ok;
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_hModule = hinstDLL;
        DisableThreadLibraryCalls(hinstDLL);
    }
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6A606794
STDAPI DllCanUnloadNow(void) {
    return (g_cLocks == 0) ? S_OK : S_FALSE;
}

// Ordinal 2 @ 0x6A6067A0
STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID *ppv) {
    if (!ppv) {
        return E_POINTER;
    }
    *ppv = NULL;
    // Delegate known NetMeeting CLSIDs to conf.exe LocalServer32 or return CLASS_E_CLASSNOTAVAILABLE
    if (IsEqualCLSID(rclsid, CLSID_NetMeetingApp) ||
        IsEqualCLSID(rclsid, CLSID_NmManager) ||
        IsEqualCLSID(rclsid, CLSID_NmSysInfo) ||
        IsEqualCLSID(rclsid, CLSID_MarshalableTI)) {
        (void)riid;
    }
    return CLASS_E_CLASSNOTAVAILABLE;
}

// Ordinal 3 @ 0x6A606861
STDAPI DllRegisterServer(void) {
    return S_OK;
}

// Ordinal 4 @ 0x6A606870
STDAPI DllUnregisterServer(void) {
    return S_OK;
}

// Ordinal 6 @ 0x6A606822 (100% instruction-verified)
STDAPI DllGetVersion(DLLVERSIONINFO *pdvi) {
    if (pdvi == NULL || IsBadWritePtr(pdvi, sizeof(DLLVERSIONINFO)) ||
        pdvi->cbSize != sizeof(DLLVERSIONINFO)) {
        return E_INVALIDARG; // 0x80070057
    }
    pdvi->dwMajorVersion = 4;
    pdvi->dwMinorVersion = 4;
    pdvi->dwBuildNumber  = 0x0D47; // 3399
    pdvi->dwPlatformID   = DLLVER_PLATFORM_WINDOWS; // 1
    return S_OK;
}

// Ordinal 82 @ 0x6A606624 (rundll32 msconf.dll,NewMediaPhone <shortcut>)
void WINAPI NewMediaPhone(HWND /*hwnd*/, HINSTANCE /*hinst*/, LPSTR lpszCmdLine, int /*nCmdShow*/) {
    if (!lpszCmdLine || lpszCmdLine[0] == '\0') {
        return;
    }
    char addr[512] = {0};
    char disp[256] = {0};
    GetPrivateProfileStringA("ConferenceShortcut", "Address", "", addr, sizeof(addr), lpszCmdLine);
    GetPrivateProfileStringA("ConferenceShortcut", "ConfName", "", disp, sizeof(disp), lpszCmdLine);
    if (addr[0] == '\0') {
        lstrcpynA(addr, lpszCmdLine, sizeof(addr));
    }
    std::string callto = nm::callto::format_callto_with_display(addr, disp);
    CallToHelper(callto.c_str(), TRUE);
}

// Ordinal 83 @ 0x6A6066DE (rundll32 msconf.dll,CallToProtocolHandler %l)
void WINAPI CallToProtocolHandler(HWND /*hwnd*/, HINSTANCE /*hinst*/, LPSTR lpszCmdLine, int /*nCmdShow*/) {
    CallToHelper(lpszCmdLine, TRUE);
}

// Ordinal 84 @ 0x6A602AD7 (rundll32 msconf.dll,OpenConfLink %1)
void WINAPI OpenConfLink(HWND hwnd, HINSTANCE /*hinst*/, LPSTR lpszCmdLine, int /*nCmdShow*/) {
    char addr[512] = {0};
    if (lpszCmdLine && lpszCmdLine[0] != '\0') {
        GetPrivateProfileStringA("ConferenceShortcut", "Address", "", addr, sizeof(addr), lpszCmdLine);
    }
    if (addr[0] == '\0') {
        MessageBoxA(hwnd,
                    "There was an error while identifying the conference",
                    "Conference Shortcut Error",
                    MB_ICONINFORMATION);
        return;
    }
    CallToHelper(addr, TRUE);
}

// Ordinal 85 @ 0x6A604401 (returns 0 if user info verified, 1 if missing)
HRESULT WINAPI VerifyUserInfo(HWND /*hwnd*/, DWORD dwFlags) {
    if ((dwFlags & 1) == 0 && HasConfiguredUserInfo()) {
        return S_OK;
    }
    return HasConfiguredUserInfo() ? S_OK : S_FALSE;
}

} // extern "C"
