// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) ils.dll
// Reference ImageBase: 0x6F000000 (.text = 55,728 bytes, 4 exports)
//   @2 DllGetClassObject   @ 0x6F002B34
//   @3 DllCanUnloadNow     @ 0x6F0055D4
//   @4 DllRegisterServer   @ 0x6F0055E0
//   @5 DllUnregisterServer @ 0x6F0055FE

#include <windows.h>
#include <objbase.h>

#include "mcs_gcc.h"

namespace {
LONG g_cLocks = 0;
} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinstDLL);
    return TRUE;
}

extern "C" {

// @2
STDAPI DllGetClassObject(REFCLSID /*rclsid*/, REFIID /*riid*/, LPVOID *ppv) {
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    return CLASS_E_CLASSNOTAVAILABLE;
}

// @3
STDAPI DllCanUnloadNow(void) {
    return (g_cLocks == 0) ? S_OK : S_FALSE;
}

// @4
STDAPI DllRegisterServer(void) { return S_OK; }

// @5
STDAPI DllUnregisterServer(void) { return S_OK; }

} // extern "C"
