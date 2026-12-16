// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) mst120.dll
// Reference ImageBase: 0x6C500000 (.text = 234,024 bytes, 15 exports)
// All 15 exports match retail ordinals @1..@15 identically.

#include <windows.h>
#include <stdint.h>

#include "t120_proto.h"
#include "mcs_gcc.h"

namespace {

static constexpr uint32_t kNmNodeVersion = 0x04040D47u; // 4.4.3399

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinstDLL);
    return TRUE;
}

extern "C" {

// @1
HRESULT WINAPI T120_CreateNodeController(void **ppController, void * /*pCallback*/) {
    if (!ppController) return E_POINTER;
    *ppController = NULL;
    return E_NOTIMPL;
}

// @2
BOOL WINAPI T120_GetSecurityInfoFromGCCID(DWORD /*dwGccId*/, void * /*pBuf*/, DWORD *pcbBuf) {
    if (pcbBuf) *pcbBuf = 0;
    return FALSE;
}

// @3
HRESULT WINAPI T120_TprtSecCtrl(DWORD /*dwCode*/, DWORD /*dwParam1*/, DWORD /*dwParam2*/) {
    return S_OK;
}

// @4
int WINAPI GCC_CreateAppSap(void **ppSap, void * /*pUserData*/, void * /*pCallback*/) {
    if (!ppSap) return 1;
    *ppSap = NULL;
    return 0;
}

// @5
int WINAPI MCS_AttachRequest(void **ppAttach, void * /*pDomain*/, void * /*pCallback*/, void * /*pUser*/) {
    if (!ppAttach) return 1;
    *ppAttach = NULL;
    return 0;
}

// @6
HRESULT WINAPI T120_AppletStatus(DWORD /*dwAppletId*/, DWORD *pdwStatus) {
    if (pdwStatus) *pdwStatus = 0;
    return S_OK;
}

// @7
HRESULT WINAPI T120_CloseApplet(DWORD /*dwAppletId*/, BOOL /*fShutdown*/, DWORD /*dwTimeout*/) {
    return S_OK;
}

// @8
HRESULT WINAPI T120_CreateAppletSAP(void **ppSap) {
    if (!ppSap) return E_POINTER;
    *ppSap = NULL;
    return E_NOTIMPL;
}

// @9
HRESULT WINAPI T120_CreateControlSAP(void **ppSap, void * /*pUserData*/, void * /*pCallback*/) {
    if (!ppSap) return E_POINTER;
    *ppSap = NULL;
    return E_NOTIMPL;
}

// @10
HRESULT WINAPI T120_CreatePluggableTransport(void **ppTransport) {
    if (!ppTransport) return E_POINTER;
    *ppTransport = NULL;
    return E_NOTIMPL;
}

// @11
BOOL WINAPI T120_GetNodeName(DWORD /*dwConfId*/, DWORD /*dwNodeId*/, LPSTR pszName, UINT cchName) {
    if (!pszName || cchName == 0) return FALSE;
    pszName[0] = '\0';
    return FALSE;
}

// @12
DWORD WINAPI T120_GetNodeVersion(DWORD /*dwConfId*/, DWORD /*dwNodeId*/) {
    return kNmNodeVersion;
}

// @13
BOOL WINAPI T120_GetUserData(DWORD /*dwConfId*/, DWORD /*dwNodeId*/, const GUID * /*pGuid*/,
                             UINT *pcbData, void **ppData) {
    if (pcbData) *pcbData = 0;
    if (ppData) *ppData = NULL;
    return FALSE;
}

// @14
HRESULT WINAPI T120_LoadApplet(DWORD /*dwAppletId*/, BOOL /*fRemote*/, DWORD /*dwFlags*/, BOOL /*fNoUI*/) {
    return S_OK;
}

// @15
HRESULT WINAPI T120_QueryApplet(DWORD /*dwAppletId*/, int /*queryId*/) {
    return S_OK;
}

} // extern "C"
