#pragma once

// Optional in-memory artwork from an explicitly selected, known retail build.
// No directory search, executable load, installation, cache or network fetch.
#include <windows.h>
#include <wincrypt.h>
#include <string>
#include <cstring>

namespace nm::art {

struct Source {
    const wchar_t *name;
    const char *sha256;
};

constexpr Source host{L"conf.exe","56394e6f1598a92f392819dbf59386b0549d24ef8e08dcc6a42de59dd68e82e4"};
constexpr Source chat{L"nmchat.dll","3f808d069a6430d2b57538b7d414685ccc01b6b590c08a9539bc9c25ff5e2057"};
constexpr Source board{L"nmwb.dll","bf7415a4943a15c4827514934bb001d86001dec47081181c360894ec48b345ea"};

inline bool Matches(HANDLE file, const char *expected) {
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file,&size) || size.QuadPart<=0 || size.QuadPart>8*1024*1024) return false;
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    if (!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)) return false;
    bool ok = CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) != FALSE;
    BYTE buf[16384];
    DWORD n = 0;
    while (ok) {
        ok = ReadFile(file,buf,sizeof(buf),&n,nullptr) != FALSE;
        if (!ok || !n) break;
        ok = CryptHashData(hash,buf,n,0) != FALSE;
    }
    BYTE digest[32]{};
    DWORD length = sizeof(digest);
    ok = ok && CryptGetHashParam(hash,HP_HASHVAL,digest,&length,0) && length==sizeof(digest);
    if (hash) CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    constexpr char hex[] = "0123456789abcdef";
    for (size_t i=0; ok && i<sizeof(digest); ++i)
        ok = hex[digest[i] >> 4]==expected[2*i] && hex[digest[i] & 15]==expected[2*i+1];
    return ok;
}

class Resources {
public:
    explicit Resources(const Source &source) {
        wchar_t dir[MAX_PATH]{};
        DWORD n = GetEnvironmentVariableW(L"NETMEETING_ARTWORK_DIR",dir,MAX_PATH);
        if (n<3 || n>=MAX_PATH || dir[1]!=L':' || (dir[2]!=L'\\' && dir[2]!=L'/')) return;
        wchar_t root[] = {dir[0],L':',L'\\',0};
        if (GetDriveTypeW(root)!=DRIVE_FIXED) return;
        std::wstring path(dir);
        if (dir[n-1]!=L'\\' && dir[n-1]!=L'/') path += L'\\';
        path += source.name;
        HANDLE file = CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL,nullptr);
        if (file==INVALID_HANDLE_VALUE) return;
        if (Matches(file,source.sha256)) {
            // Resource-only mapping while the verified file is still locked against writes.
            module_ = LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE |
                                                          LOAD_LIBRARY_AS_IMAGE_RESOURCE);
            if (module_ && !(reinterpret_cast<ULONG_PTR>(module_) & 3)) {
                FreeLibrary(module_);
                module_ = nullptr;
            }
        }
        CloseHandle(file);
    }
    Resources(const Resources &) = delete;
    Resources &operator=(const Resources &) = delete;
    ~Resources() { if (module_) FreeLibrary(module_); }

    HICON Icon(int id) const {
        if (!module_) return nullptr;
        return static_cast<HICON>(LoadImageW(module_,MAKEINTRESOURCEW(id),IMAGE_ICON,16,16,0));
    }

    HBITMAP Bitmap(int id) const {
        if (!module_) return nullptr;
        return static_cast<HBITMAP>(LoadImageW(module_,MAKEINTRESOURCEW(id),IMAGE_BITMAP,0,0,LR_CREATEDIBSECTION));
    }
private:
    HMODULE module_{};
};

inline void Paint(HDC dc, HBITMAP bmp, int x, int y, int w, int h, int sx, int sy, bool mask) {
    HDC memory = CreateCompatibleDC(dc);
    auto old = SelectObject(memory,bmp);
    if (mask)
        TransparentBlt(dc,x,y,w,h,memory,sx,sy,w,h,RGB(255,0,255));
    else
        BitBlt(dc,x,y,w,h,memory,sx,sy,SRCCOPY);
    SelectObject(memory,old);
    DeleteDC(memory);
}

inline void DrawButton(const DRAWITEMSTRUCT &item, HBITMAP bmp, int column=0, int last=3) {
    int state = item.itemState & ODS_DISABLED ? last :
                item.itemState & ODS_SELECTED ? 1 :
                item.itemState & ODS_FOCUS ? 2 : 0;
    int w = item.rcItem.right-item.rcItem.left;
    int h = item.rcItem.bottom-item.rcItem.top;
    FillRect(item.hDC,&item.rcItem,GetSysColorBrush(COLOR_BTNFACE));
    Paint(item.hDC,bmp,item.rcItem.left,item.rcItem.top,w,h,column*w,state*h,true);
}
} // namespace nm::art
