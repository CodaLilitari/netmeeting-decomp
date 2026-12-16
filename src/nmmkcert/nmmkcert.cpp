// Decompiled & modernized from Microsoft NetMeeting 3.01 (4.4.3399.0) nmmkcert.dll
// Reference ImageBase: 0x6C200000 (.text = 6,630 bytes, 2 exports)
//   @1 NmMakeCert        @ 0x6C2012CD (ret 0x18 -> 6 args)
//   @2 NmMakeCertCleanup @ 0x6C201479 (ret 0x10 -> 4 args, rundll32-compatible)
//
// Original 1999 binary embedded a hardcoded "Root Signature" RSA PVK/CER resource
// (#101/#102) to sign local NetMeeting user certificates. For modern security and
// clean-room preservation, this modernized build uses CryptoAPI CertCreateSelfSignCertificate
// while preserving exact DN formatting, container naming, store selection, and ABI.

#include <windows.h>
#include <wincrypt.h>

#include <string>

#include "nm_internal.h"
#include "nmmkcert_dn.h"

namespace {

constexpr LPCWSTR kUserContainer    = L"_NmMkUsrCert";
constexpr LPCWSTR kMachineContainer = L"_NmMkMchCert"; // verified @ 0x6C2013F7
constexpr LPCWSTR kStoreName        = L"NetMeeting";

BOOL CreateOrCleanupCert(const char *szSubjectDn, DWORD dwFlags) {
    const bool isMachine = (dwFlags & NM_CERT_MACHINE_STORE) != 0;
    const bool isCleanup = (dwFlags & NM_CERT_CLEANUP) != 0;
    const DWORD storeFlag = isMachine ? CERT_SYSTEM_STORE_LOCAL_MACHINE
                                      : CERT_SYSTEM_STORE_CURRENT_USER;
    const LPCWSTR container = isMachine ? kMachineContainer : kUserContainer;
    const DWORD cryptFlags = isMachine ? CRYPT_MACHINE_KEYSET : 0;

    if (isCleanup) {
        HCRYPTPROV hProv = 0;
        CryptAcquireContextW(&hProv, container, MS_ENHANCED_PROV_W, PROV_RSA_FULL,
                             cryptFlags | CRYPT_DELETEKEYSET);
        HCERTSTORE hStore = CertOpenStore(CERT_STORE_PROV_SYSTEM_W, 0, 0, storeFlag, kStoreName);
        if (hStore) {
            PCCERT_CONTEXT pCtx = NULL;
            while ((pCtx = CertEnumCertificatesInStore(hStore, pCtx)) != NULL) {
                PCCERT_CONTEXT pDup = CertDuplicateCertificateContext(pCtx);
                if (pDup) {
                    CertDeleteCertificateFromStore(pDup);
                }
            }
            CertCloseStore(hStore, 0);
        }
        return TRUE;
    }

    if (!szSubjectDn || szSubjectDn[0] == '\0') {
        return FALSE;
    }

    DWORD cbName = 0;
    if (!CertStrToNameA(X509_ASN_ENCODING, szSubjectDn, CERT_X500_NAME_STR,
                        NULL, NULL, &cbName, NULL) || cbName == 0) {
        return FALSE;
    }

    BYTE *pbName = static_cast<BYTE *>(LocalAlloc(LPTR, cbName));
    if (!pbName) {
        return FALSE;
    }

    BOOL ok = FALSE;
    if (CertStrToNameA(X509_ASN_ENCODING, szSubjectDn, CERT_X500_NAME_STR,
                       NULL, pbName, &cbName, NULL)) {
        CERT_NAME_BLOB subjectBlob{cbName, pbName};

        HCRYPTPROV hProv = 0;
        if (!CryptAcquireContextW(&hProv, container, MS_ENHANCED_PROV_W, PROV_RSA_FULL, cryptFlags)) {
            CryptAcquireContextW(&hProv, container, MS_ENHANCED_PROV_W, PROV_RSA_FULL,
                                 cryptFlags | CRYPT_NEWKEYSET);
        }

        if (hProv) {
            HCRYPTKEY hKey = 0;
            if (CryptGenKey(hProv, AT_KEYEXCHANGE, (2048u << 16) | CRYPT_EXPORTABLE, &hKey)) {
                CryptDestroyKey(hKey);

                CRYPT_KEY_PROV_INFO kpi{};
                kpi.pwszContainerName = const_cast<LPWSTR>(container);
                kpi.pwszProvName      = const_cast<LPWSTR>(MS_ENHANCED_PROV_W);
                kpi.dwProvType        = PROV_RSA_FULL;
                kpi.dwFlags           = cryptFlags;
                kpi.dwKeySpec         = AT_KEYEXCHANGE;

                PCCERT_CONTEXT pCert = CertCreateSelfSignCertificate(
                    hProv, &subjectBlob, 0, &kpi, NULL, NULL, NULL, NULL);
                if (pCert) {
                    HCERTSTORE hStore = CertOpenStore(
                        CERT_STORE_PROV_SYSTEM_W, 0, 0, storeFlag, kStoreName);
                    if (hStore) {
                        ok = CertAddCertificateContextToStore(
                            hStore, pCert, CERT_STORE_ADD_REPLACE_EXISTING, NULL);
                        CertCloseStore(hStore, 0);
                    }
                    CertFreeCertificateContext(pCert);
                }
            }
            CryptReleaseContext(hProv, 0);
        }
    }

    LocalFree(pbName);
    return ok;
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID /*lpvReserved*/) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
    }
    return TRUE;
}

extern "C" {

// Ordinal 1 @ 0x6C2012CD: returns 1 on success, -1 (0xFFFFFFFF) on failure.
DWORD WINAPI NmMakeCert(LPCSTR szFirstName,
                        LPCSTR szLastName,
                        LPCSTR szEmail,
                        LPCSTR szState,
                        LPCSTR szCountry,
                        DWORD dwFlags) {
    std::string dn = nm_format_cert_subject_dn(
        szFirstName, szLastName, szEmail, szState, szCountry);
    return CreateOrCleanupCert(dn.c_str(), dwFlags) ? 1u : 0xFFFFFFFFu;
}

// Ordinal 2 @ 0x6C201479: cleans up current-user (4) and local-machine (6) cert stores.
void WINAPI NmMakeCertCleanup(HWND /*hwnd*/,
                              HINSTANCE /*hinst*/,
                              LPSTR /*lpszCmdLine*/,
                              int /*nCmdShow*/) {
    CreateOrCleanupCert(NULL, NM_CERT_CLEANUP);
    CreateOrCleanupCert(NULL, NM_CERT_CLEANUP | NM_CERT_MACHINE_STORE);
}

} // extern "C"
