// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) wb32.exe
// Reference entry point: 0x00401398..0x00401485 (100% instruction-verified)

#include <windows.h>
#include <objbase.h>
#include <oleauto.h>

#include "nm_guids.h"
#include "nm_internal.h"
#include "wb32_cmdline.h"

int WINAPI WinMain(HINSTANCE /*hInstance*/,
                   HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/,
                   int /*nCmdShow*/) {
    // Preserve exact GetCommandLineA + CharNextA quoted-exe parsing semantics.
    LPCSTR pszCmd = GetCommandLineA();
    int quotes = 0;
    while (*pszCmd != '\0') {
        if (*pszCmd == '"') {
            ++quotes;
        }
        pszCmd = CharNextA(pszCmd);
        if (quotes == 2) {
            break;
        }
    }
    pszCmd = CharNextA(pszCmd);

    CoInitialize(NULL);

    IInternalConfExe *pConf = NULL;
    HRESULT hr = CoCreateInstance(
        CLSID_NmManager,
        NULL,
        CLSCTX_LOCAL_SERVER,
        IID_IInternalConfExe,
        reinterpret_cast<void **>(&pConf));

    if (SUCCEEDED(hr) && pConf != NULL) {
        BSTR bstrFile = NULL;
        BOOL bNewWhiteboard = TRUE;

        if (*pszCmd != '\0') {
            if (pszCmd[0] == '-' && pszCmd[1] == ' ') {
                bNewWhiteboard = FALSE;
                pszCmd = CharNextA(pszCmd);
                pszCmd = CharNextA(pszCmd);
            }

            int cch = MultiByteToWideChar(CP_ACP, 0, pszCmd, -1, NULL, 0);
            if (cch > 0) {
                int len = cch - 1;
                bstrFile = SysAllocStringLen(NULL, static_cast<UINT>(len));
                if (bstrFile != NULL) {
                    MultiByteToWideChar(CP_ACP, 0, pszCmd, -1, bstrFile, len);
                }
            }
        }

        DWORD dwAppletId = bNewWhiteboard ? NM_APPID_T126_WHITEBOARD : NM_APPID_OLD_WHITEBOARD;
        pConf->LaunchApplet(dwAppletId, bstrFile);
        pConf->Release();

        if (bstrFile != NULL) {
            SysFreeString(bstrFile);
        }
    }

    CoUninitialize();
    ExitProcess(0);
    return 0;
}
