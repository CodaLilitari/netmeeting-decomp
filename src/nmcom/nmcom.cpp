// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmcom.dll
// Reference ImageBase: 0x6C800000 (.text = 53,448 bytes, 2 exports)
//   @2 DllGetClassObject @ 0x6C8020B0
//   @3 DllCanUnloadNow   @ 0x6C802143

#include <windows.h>
#include <objbase.h>

#include "nm_guids.h"

namespace {

LONG g_cLocks = 0;

class CNmComClassFactory final : public IClassFactory {
public:
    explicit CNmComClassFactory(REFCLSID clsid) : clsid_(clsid) { InterlockedIncrement(&g_cLocks); }
    ~CNmComClassFactory() { InterlockedDecrement(&g_cLocks); }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *ppv = static_cast<IClassFactory *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = NULL;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&ref_)); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG r = static_cast<ULONG>(InterlockedDecrement(&ref_));
        if (r == 0) delete this;
        return r;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppv) override {
        if (!ppv) return E_POINTER;
        *ppv = NULL;
        if (pUnkOuter) return CLASS_E_NOAGGREGATION;
        return CoCreateInstance(clsid_, NULL, CLSCTX_LOCAL_SERVER, riid, ppv);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL fLock) override {
        if (fLock) InterlockedIncrement(&g_cLocks);
        else       InterlockedDecrement(&g_cLocks);
        return S_OK;
    }

private:
    CLSID clsid_;
    LONG ref_ = 1;
};

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(hinstDLL);
    return TRUE;
}

extern "C" {

// Ordinal 2 @ 0x6C8020B0
STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID *ppv) {
    if (!ppv) return E_POINTER;
    *ppv = NULL;
    if (!IsEqualIID(riid, IID_IUnknown) && !IsEqualIID(riid, IID_IClassFactory)) {
        return E_NOINTERFACE;
    }
    if (!IsEqualCLSID(rclsid, CLSID_NmManager) && !IsEqualCLSID(rclsid, CLSID_NmApplet)) {
        return CLASS_E_CLASSNOTAVAILABLE;
    }
    auto *f = new CNmComClassFactory(rclsid);
    HRESULT hr = f->QueryInterface(riid, ppv);
    f->Release();
    return hr;
}

// Ordinal 3 @ 0x6C802143
STDAPI DllCanUnloadNow(void) {
    return (g_cLocks == 0) ? S_OK : S_FALSE;
}

} // extern "C"
