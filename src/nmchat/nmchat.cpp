// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmchat.dll
// Reference ImageBase: 0x6AA00000 (.text = 34,713 bytes, 1 export)
//   @1 CreateAppletLoaderInterface @ 0x6AA01D20

#include <windows.h>
#include <stdint.h>

#include "mcs_gcc.h"

namespace {

struct IAppletLoader {
    virtual LONG STDMETHODCALLTYPE ReleaseInterface() = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletStartup(BOOL fNoUI) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD dwTimeout) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL fRemote, void *pInitData) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletQuery(int queryId) = 0;
    virtual ~IAppletLoader() = default;
};

class CChatAppletLoader final : public IAppletLoader {
public:
    LONG STDMETHODCALLTYPE ReleaseInterface() override {
        LONG r = InterlockedDecrement(&ref_);
        if (r <= 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE AppletStartup(BOOL /*fNoUI*/) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD /*dwTimeout*/) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL /*fRemote*/, void * /*pInitData*/) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE AppletQuery(int /*queryId*/) override { return S_OK; }

private:
    LONG ref_ = 1;
};

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinstDLL);
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6AA01D20
HRESULT WINAPI CreateAppletLoaderInterface(void **ppLoader) {
    if (!ppLoader) return E_POINTER;
    *ppLoader = new CChatAppletLoader();
    return S_OK;
}

} // extern "C"
