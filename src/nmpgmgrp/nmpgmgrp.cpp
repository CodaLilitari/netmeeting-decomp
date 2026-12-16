// Decompiled from Microsoft NetMeeting 3.01 (4.4.3399.0) nmpgmgrp.exe
// Reference EntryPoint: 0x00401C3E, CmdLine parser: 0x00401380

#include <windows.h>
#include <objbase.h>
#include <shlobj.h>

#include <cstring>
#include <string>

namespace {

enum class Action : int {
    None    = 0,
    Add     = 1, // /a
    Delete  = 2, // /d
    Install = 3, // /i
};

struct PgmGrpArgs {
    Action action = Action::None;
    bool commonGroup = false; // /c
    std::string group;        // /g:"..."
    std::string linkName;     // /n:"..."
    std::string targetPath;   // /p:"..."
    std::string targetArgs;   // /f:"..."
};

bool ParseQuotedSwitchValue(const char *&p, std::string &out) {
    // Original expects `/x:"value"` (advances 3 chars past x:")
    if (p[0] != ':' || p[1] != '"') {
        return false;
    }
    p += 2;
    const char *end = std::strchr(p, '"');
    if (!end) {
        return false;
    }
    out.assign(p, static_cast<size_t>(end - p));
    p = end + 1;
    return true;
}

bool ParseCommandLine(const char *cmdLine, PgmGrpArgs &args) {
    const char *p = std::strchr(cmdLine, '/');
    while (p && p[1] != '\0') {
        char sw = p[1];
        p += 2;
        switch (sw) {
            case 'a': case 'A': args.action = Action::Add; break;
            case 'd': case 'D': args.action = Action::Delete; break;
            case 'i': case 'I': args.action = Action::Install; break;
            case 'c': case 'C': args.commonGroup = true; break;
            case 'g': case 'G':
                if (!ParseQuotedSwitchValue(p, args.group)) return false;
                break;
            case 'n': case 'N':
                if (!ParseQuotedSwitchValue(p, args.linkName)) return false;
                break;
            case 'p': case 'P':
                if (!ParseQuotedSwitchValue(p, args.targetPath)) return false;
                break;
            case 'f': case 'F':
                if (!ParseQuotedSwitchValue(p, args.targetArgs)) return false;
                break;
            default:
                return false;
        }
        p = std::strchr(p, '/');
    }
    return args.action != Action::None;
}

std::string ResolveProgramsFolder(bool commonGroup) {
    int csidl = commonGroup ? CSIDL_COMMON_PROGRAMS : CSIDL_PROGRAMS;
    LPITEMIDLIST pidl = NULL;
    char path[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetSpecialFolderLocation(NULL, csidl, &pidl)) && pidl) {
        SHGetPathFromIDListA(pidl, path);
        IMalloc *pMalloc = NULL;
        if (SUCCEEDED(CoGetMalloc(1, &pMalloc)) && pMalloc) {
            pMalloc->Free(pidl);
            pMalloc->Release();
        }
    }
    return std::string(path);
}

HRESULT CreateShortcut(const std::string &lnkPath, const std::string &target, const std::string &arguments) {
    IShellLinkA *psl = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER,
                                  IID_IShellLinkA, reinterpret_cast<void **>(&psl));
    if (FAILED(hr) || !psl) return hr;

    psl->SetPath(target.c_str());
    if (!arguments.empty()) {
        psl->SetArguments(arguments.c_str());
    }

    IPersistFile *ppf = NULL;
    hr = psl->QueryInterface(IID_IPersistFile, reinterpret_cast<void **>(&ppf));
    if (SUCCEEDED(hr) && ppf) {
        WCHAR wpath[MAX_PATH] = {0};
        MultiByteToWideChar(CP_ACP, 0, lnkPath.c_str(), -1, wpath, MAX_PATH);
        hr = ppf->Save(wpath, TRUE);
        ppf->Release();
    }
    psl->Release();
    return hr;
}

} // namespace

int WINAPI WinMain(HINSTANCE /*hInstance*/, HINSTANCE /*hPrev*/, LPSTR /*lpCmdLine*/, int /*nShow*/) {
    HRESULT hr = CoInitialize(NULL);
    if (FAILED(hr)) {
        return 1;
    }

    PgmGrpArgs args;
    if (ParseCommandLine(GetCommandLineA(), args)) {
        std::string base = ResolveProgramsFolder(args.commonGroup);
        if (!base.empty() && !args.linkName.empty()) {
            std::string dir = args.group.empty() ? base : (base + "\\" + args.group);
            if (args.action == Action::Add) {
                CreateDirectoryA(dir.c_str(), NULL);
                std::string lnk = dir + "\\" + args.linkName + ".lnk";
                hr = CreateShortcut(lnk, args.targetPath, args.targetArgs);
            } else if (args.action == Action::Delete) {
                std::string lnk = dir + "\\" + args.linkName + ".lnk";
                DeleteFileA(lnk.c_str());
                hr = S_OK;
            }
        }
    }

    CoUninitialize();
    ExitProcess(SUCCEEDED(hr) ? 0 : 1);
    return 0;
}
