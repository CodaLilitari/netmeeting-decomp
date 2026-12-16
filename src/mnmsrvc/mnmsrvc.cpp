// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) mnmsrvc.exe
// Reference: NT Service dispatcher @ 0x0040198F ("mnmsrvc", "-install", "-remove"),
//            ServiceMain @ 0x00401A71, hidden window "MnmSrvcHiddenWindow",
//            events "CONF:Init" and "RDS:Stop".

#include <windows.h>
#include <cstring>

namespace {

constexpr const char *kServiceName        = "mnmsrvc";
constexpr const char *kServiceDisplayName = "NetMeeting Remote Desktop Sharing";
constexpr const char *kHiddenWndClass     = "MnmSrvcHiddenWindow";
constexpr const char *kEventConfInit      = "CONF:Init";
constexpr const char *kEventRdsStop       = "RDS:Stop";

SERVICE_STATUS        g_svcStatus{};
SERVICE_STATUS_HANDLE g_svcStatusHandle = NULL;
HANDLE                g_hStopEvent      = NULL;
HWND                  g_hwndHidden      = NULL;

void ReportSvcStatus(DWORD currentState, DWORD win32ExitCode, DWORD waitHint) {
    static DWORD s_checkPoint = 1;
    g_svcStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS | SERVICE_INTERACTIVE_PROCESS;
    g_svcStatus.dwCurrentState = currentState;
    g_svcStatus.dwWin32ExitCode = win32ExitCode;
    g_svcStatus.dwWaitHint = waitHint;
    g_svcStatus.dwControlsAccepted = (currentState == SERVICE_START_PENDING) ? 0
                                   : (SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN);
    g_svcStatus.dwCheckPoint = (currentState == SERVICE_RUNNING || currentState == SERVICE_STOPPED)
                               ? 0 : s_checkPoint++;
    if (g_svcStatusHandle) {
        SetServiceStatus(g_svcStatusHandle, &g_svcStatus);
    }
}

void WINAPI ServiceCtrlHandler(DWORD dwCtrl) {
    switch (dwCtrl) {
        case SERVICE_CONTROL_STOP:
        case SERVICE_CONTROL_SHUTDOWN:
            ReportSvcStatus(SERVICE_STOP_PENDING, NO_ERROR, 3000);
            if (g_hStopEvent) {
                SetEvent(g_hStopEvent);
            }
            if (g_hwndHidden) {
                PostMessageA(g_hwndHidden, WM_CLOSE, 0, 0);
            }
            break;
        case SERVICE_CONTROL_INTERROGATE:
            ReportSvcStatus(g_svcStatus.dwCurrentState, NO_ERROR, 0);
            break;
        default:
            break;
    }
}

LRESULT CALLBACK HiddenWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void WINAPI ServiceMain(DWORD /*dwArgc*/, LPSTR * /*lpszArgv*/) {
    g_svcStatusHandle = RegisterServiceCtrlHandlerA(kServiceName, ServiceCtrlHandler);
    if (!g_svcStatusHandle) {
        return;
    }

    ReportSvcStatus(SERVICE_START_PENDING, NO_ERROR, 3000);

    g_hStopEvent = CreateEventA(NULL, TRUE, FALSE, kEventRdsStop);
    HANDLE hConfInit = CreateEventA(NULL, TRUE, FALSE, kEventConfInit);

    WNDCLASSA wc{};
    wc.lpfnWndProc   = HiddenWndProc;
    wc.hInstance     = GetModuleHandleA(NULL);
    wc.lpszClassName = kHiddenWndClass;
    RegisterClassA(&wc);

    g_hwndHidden = CreateWindowExA(0, kHiddenWndClass, kServiceDisplayName,
                                   0, 0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);

    ReportSvcStatus(SERVICE_RUNNING, NO_ERROR, 0);

    // Pump messages until RDS:Stop is signaled
    MSG msg{};
    while (g_hStopEvent) {
        DWORD wait = MsgWaitForMultipleObjects(1, &g_hStopEvent, FALSE, INFINITE, QS_ALLINPUT);
        if (wait == WAIT_OBJECT_0) {
            break;
        }
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                goto done;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

done:
    if (g_hwndHidden) {
        DestroyWindow(g_hwndHidden);
        g_hwndHidden = NULL;
    }
    if (hConfInit) {
        CloseHandle(hConfInit);
    }
    if (g_hStopEvent) {
        CloseHandle(g_hStopEvent);
        g_hStopEvent = NULL;
    }
    ReportSvcStatus(SERVICE_STOPPED, NO_ERROR, 0);
}

int CmdInstallService() {
    char szPath[MAX_PATH] = {0};
    if (!GetModuleFileNameA(NULL, szPath, MAX_PATH)) {
        return 1;
    }
    SC_HANDLE hSCM = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!hSCM) return 1;

    SC_HANDLE hSvc = CreateServiceA(
        hSCM, kServiceName, kServiceDisplayName,
        SERVICE_ALL_ACCESS,
        SERVICE_WIN32_OWN_PROCESS | SERVICE_INTERACTIVE_PROCESS,
        SERVICE_DEMAND_START,
        SERVICE_ERROR_NORMAL,
        szPath, NULL, NULL, NULL, NULL, NULL);

    int rc = hSvc ? 0 : 1;
    if (hSvc) CloseServiceHandle(hSvc);
    CloseServiceHandle(hSCM);
    return rc;
}

int CmdRemoveService() {
    SC_HANDLE hSCM = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!hSCM) return 1;

    SC_HANDLE hSvc = OpenServiceA(hSCM, kServiceName, SERVICE_STOP | SERVICE_QUERY_STATUS | DELETE);
    int rc = 1;
    if (hSvc) {
        SERVICE_STATUS ss{};
        ControlService(hSvc, SERVICE_CONTROL_STOP, &ss);
        rc = DeleteService(hSvc) ? 0 : 1;
        CloseServiceHandle(hSvc);
    }
    CloseServiceHandle(hSCM);
    return rc;
}

} // namespace

int main(int argc, char **argv) {
    if (argc > 1 && (argv[1][0] == '-' || argv[1][0] == '/')) {
        const char *flag = argv[1] + 1;
        if (lstrcmpiA(flag, "install") == 0) {
            return CmdInstallService();
        }
        if (lstrcmpiA(flag, "remove") == 0) {
            return CmdRemoveService();
        }
    }

    SERVICE_TABLE_ENTRYA dispatchTable[] = {
        {const_cast<LPSTR>(kServiceName), ServiceMain},
        {NULL, NULL},
    };
    return StartServiceCtrlDispatcherA(dispatchTable) ? 0 : 1;
}
