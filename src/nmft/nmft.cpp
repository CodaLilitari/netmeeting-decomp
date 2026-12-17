// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmft.dll
// Reference ImageBase: 0x6A700000 (.text = 63,908 bytes, 2 exports)
//   @1 CreateAppletLoaderInterface @ 0x6A708DFA
//   @2 FT_CreateInterface          @ 0x6A701EFE

#include <windows.h>

namespace {

struct IAppletLoader {
    virtual LONG STDMETHODCALLTYPE ReleaseInterface() = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletStartup(BOOL fNoUI) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletCleanup(DWORD dwTimeout) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletInvoke(BOOL fRemote, void *pInitData) = 0;
    virtual HRESULT STDMETHODCALLTYPE AppletQuery(int queryId) = 0;
    virtual ~IAppletLoader() = default;
};

class CFtAppletLoader final : public IAppletLoader {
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

// Ordinal 1 @ 0x6A708DFA
HRESULT WINAPI CreateAppletLoaderInterface(void **ppLoader) {
    if (!ppLoader) return E_POINTER;
    *ppLoader = new CFtAppletLoader();
    return S_OK;
}

// Ordinal 2 @ 0x6A701EFE
HRESULT WINAPI FT_CreateInterface(void **ppFtInterface) {
    if (!ppFtInterface) return E_POINTER;
    *ppFtInterface = NULL;
    return E_NOTIMPL;
}

} // extern "C"
