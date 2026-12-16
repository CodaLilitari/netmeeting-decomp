// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) cb32.exe
// Reference entry point: 0x00401378..0x004013CA (100% instruction-verified)

#include <windows.h>
#include <objbase.h>

#include "nm_guids.h"
#include "nm_internal.h"

int WINAPI WinMain(HINSTANCE /*hInstance*/,
                   HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/,
                   int /*nCmdShow*/) {
    CoInitialize(NULL);

    IInternalConfExe *pConf = NULL;
    HRESULT hr = CoCreateInstance(
        CLSID_NmManager,
        NULL,
        CLSCTX_LOCAL_SERVER,
        IID_IInternalConfExe,
        reinterpret_cast<void **>(&pConf));

    if (SUCCEEDED(hr) && pConf != NULL) {
        pConf->LaunchApplet(NM_APPID_CHAT, NULL);
        pConf->Release();
    }

    CoUninitialize();
    ExitProcess(0);
    return 0;
}
