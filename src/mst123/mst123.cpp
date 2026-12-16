// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) mst123.dll
// Reference ImageBase: 0x6CA00000 (.text = 34,651 bytes, 1 export)
//   @1 T123_CreateTransportInterface @ 0x6CA012BD

#include <windows.h>

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinstDLL);
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6CA012BD
int WINAPI T123_CreateTransportInterface(void **ppTransport, void * /*pCallback*/) {
    if (!ppTransport) return 1;
    *ppTransport = NULL;
    return 0;
}

} // extern "C"
