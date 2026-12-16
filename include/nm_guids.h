#pragma once

#ifdef _WIN32
#include <guiddef.h>
#endif

// Verified directly from NetMeeting 3.01 (4.4.3399.0) conf.exe RGS resources,
// msconf.dll RGS resources (200..203), cb32.exe, and wb32.exe.

#ifdef _WIN32

// AppID: {5CE55CD8-5179-11D2-931D-0000F875AE17} ('NetMeeting')
static const GUID APPID_NetMeeting =
    {0x5CE55CD8, 0x5179, 0x11D2, {0x93, 0x1D, 0x00, 0x00, 0xF8, 0x75, 0xAE, 0x17}};

// CLSID: {068B0700-718C-11D0-8B1A-00A0C91BC90E} ('Microsoft NetMeeting Manager Object')
static const GUID CLSID_NmManager =
    {0x068B0700, 0x718C, 0x11D0, {0x8B, 0x1A, 0x00, 0xA0, 0xC9, 0x1B, 0xC9, 0x0E}};

// CLSID: {3E9BAF2D-7A79-11D2-9334-0000F875AE17} ('NetMeeting.App.1' / 'NetMeeting Application')
static const GUID CLSID_NetMeetingApp =
    {0x3E9BAF2D, 0x7A79, 0x11D2, {0x93, 0x34, 0x00, 0x00, 0xF8, 0x75, 0xAE, 0x17}};

// CLSID: {8C3ADF99-CCFE-11D2-AD10-00C04F72DD47} ('Microsoft NetMeeting Applet Object')
static const GUID CLSID_NmApplet =
    {0x8C3ADF99, 0xCCFE, 0x11D2, {0xAD, 0x10, 0x00, 0xC0, 0x4F, 0x72, 0xDD, 0x47}};

// CLSID: {507708CC-A74A-11D2-9351-0000F875AE17} ('NetMeeting NmSysInfo object', msconf.dll RGS #202)
static const GUID CLSID_NmSysInfo =
    {0x507708CC, 0xA74A, 0x11D2, {0x93, 0x51, 0x00, 0x00, 0xF8, 0x75, 0xAE, 0x17}};

// CLSID: {466D66FA-9616-11D2-9342-0000F875AE17} ('Mslablti.MarshalableTI.1', msconf.dll RGS #203)
static const GUID CLSID_MarshalableTI =
    {0x466D66FA, 0x9616, 0x11D2, {0x93, 0x42, 0x00, 0x00, 0xF8, 0x75, 0xAE, 0x17}};

// LIBID: {466D66ED-9616-11D2-9342-0000F875AE17} (msconf.dll RGS #203)
static const GUID LIBID_MarshalableTI =
    {0x466D66ED, 0x9616, 0x11D2, {0x93, 0x42, 0x00, 0x00, 0xF8, 0x75, 0xAE, 0x17}};

// IID: {97799F9C-A969-11D2-9355-0000F875AE17} (IInternalConfExe)
static const GUID IID_IInternalConfExe =
    {0x97799F9C, 0xA969, 0x11D2, {0x93, 0x55, 0x00, 0x00, 0xF8, 0x75, 0xAE, 0x17}};

#endif // _WIN32

// Applet identifiers passed to IInternalConfExe::LaunchApplet (vtable slot 12 / +0x30)
// Verified from cb32.exe (push 1) and wb32.exe (bl=1 -> 2, bl=0 -> 3).
enum NM_APPID : unsigned int {
    NM_APPID_NONE            = 0,
    NM_APPID_CHAT            = 1, // nmchat.dll (cb32.exe)
    NM_APPID_T126_WHITEBOARD = 2, // nmwb.dll   (wb32.exe <file.nmw>)
    NM_APPID_OLD_WHITEBOARD  = 3, // nmoldwb.dll (wb32.exe - <file.wht>)
    NM_APPID_FILE_TRANSFER   = 4, // nmft.dll
    NM_APPID_APP_SHARING     = 5, // nmas.dll
};
