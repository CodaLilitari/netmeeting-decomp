// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmoldwb.dll
// Reference ImageBase: 0x6A800000 (.text = 95,430 bytes, 3 exports)
//   @1 InitWB @ 0x6A80C5C2
//   @2 RunWB  @ 0x6A80C68F
//   @3 TermWB @ 0x6A80C643

#include <windows.h>

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinstDLL);
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6A80C5C2
BOOL WINAPI InitWB(void) { return TRUE; }

// Ordinal 2 @ 0x6A80C68F
BOOL WINAPI RunWB(LPCSTR /*szFileName*/) { return TRUE; }

// Ordinal 3 @ 0x6A80C643
void WINAPI TermWB(void) {}

} // extern "C"
