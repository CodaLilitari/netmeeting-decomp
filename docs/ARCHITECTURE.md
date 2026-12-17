# NetMeeting 3.01 Architecture Map (`4.4.3399.0`)

Measured directly from unmodified `NM30.EXE` (`1,662,248` bytes, SHA-256 `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`, 52 extracted files, MSVC 6.0 linker).

## 1. Binary Inventory & Module Boundaries

| Module | File Size | `.text` Size | ImageBase | Exports | Role |
|---|---:|---:|---|---:|---|
| `cb32.exe` | 11,320 | 1,148 | `0x00400000` | 0 | Chat launcher (`IInternalConfExe::LaunchApplet(1, NULL)`) |
| `wb32.exe` | 11,320 | 1,482 | `0x00400000` | 0 | Whiteboard launcher (`LaunchApplet(2|3, bstrFile)`) |
| `nmasnt.dll` | 15,416 | 4,110 | `0x6C300000` | 10 | NT App Sharing hooks + `OSI_FunctionRequest` escape bridge |
| `nmpgmgrp.exe` | 16,448 | 5,518 | `0x00400000` | 0 | Program Group shortcut helper |
| `nmmkcert.dll` | 18,496 | 6,630 | `0x6C200000` | 2 | X.509 self-signed cert helper (`NmMakeCert`, `NmMakeCertCleanup`) |
| `mnmsrvc.exe` | 27,704 | 13,272 | `0x00400000` | 0 | Remote Desktop Sharing Win32 service |
| `dcap32.nt` | 34,872 | 17,184 | — | 22 | Video for Windows capture wrapper (NT) |
| `confmrsl.dll` | 37,952 | 20,303 | `0x6C100000` | 5 | MIDL COM proxy/stub marshaller |
| `mnmdd.dll` | 38,712 | 24,926 | — | 0 | XPDM kernel-mode display mirror driver (user-facing GDI Drv) |
| `mnmdd.sys` | 3,760 | 36 | — | 0 | XPDM display mirror video miniport (stub) |
| `mst123.dll` | 45,624 | 34,651 | `0x6CA00000` | 1 | T.123 transport (`T123_CreateTransportInterface`) |
| `h323cc.dll` | 47,160 | 34,666 | `0x6C000000` | 1 | H.323 Call Control adapter (`CreateH323CC`) |
| `nmchat.dll` | 71,736 | 34,713 | `0x6AA00000` | 1 | T.120 Chat applet (`CreateAppletLoaderInterface`) |
| `rrcm.dll` | 52,280 | 38,386 | — | 6 | RTP / RTCP media session engine |
| `msconf.dll` | 58,936 | 39,571 | `0x6A600000` | 9 | `callto:` handler, `OpenConfLink`, `NewMediaPhone`, `VerifyUserInfo` |
| `nmcom.dll` | 67,128 | 53,448 | `0x6C800000` | 2 | NetMeeting COM SDK (`INmManager`, `INmConference`, ...) |
| `ils.dll` | 69,168 | 55,728 | — | 4 | Internet Locator Service LDAP client (COM) |
| `nmft.dll` | 142,904 | 63,908 | — | 2 | T.127 File Transfer (`CreateAppletLoaderInterface`, `FT_CreateInterface`) |
| `nmoldwb.dll` | 157,752 | 95,430 | — | 3 | Legacy 2.x Whiteboard (`InitWB`, `RunWB`, `TermWB`) |
| `nmwb.dll` | 183,352 | 130,071 | `0x6A900000` | 1 | T.126 Whiteboard (`CreateAppletLoaderInterface`) |
| `nac.dll` | 207,920 | 136,531 | — | 7 | Network Audio/Video Controller (`CreateMediaCapability`, `CreateQoS`, `CreateStreamProvider`) |
| `nmas.nt` | 216,632 | 189,188 | — | 4 | T.128 Application Sharing engine (`CreateASObject`, `CreateWBObject`, `CMS_GetStatus`, `StartStopOldWB`) |
| `mst120.dll` | 254,520 | 234,024 | `0x6C500000` | 15 | ITU T.120 multipoint stack (MCS T.125 + GCC T.124 + Applet SAPs) |
| `conf.exe` | 673,336 | 311,990 | `0x00400000` | 0 | Main NetMeeting UI, LocalServer32 COM host, 45 dialogs, 441 strings |
| `callcont.dll` | 397,376 | 365,454 | — | 42 | H.323 Call Control (`CC_*` Q.931 / H.245 state machine) |

*Auxiliary codecs/legacy Win16 modules also in `NM30.EXE` (not primary decomp targets): `msasn1.dll`, `wldap32.dll`, `msg711.acm`, `msg723.acm`, `lhacm.acm`, `msh261.drv`, `msh263.drv`, `dcap16.dll`, `dcapvxd.vxd`, `nmaswin.dll`, `nmmigrat.dll`, `nmevtmsg.dll`.*

## 2. Layered Architecture

![NetMeeting 3.01 Clean-Room Module Architecture](screenshots/architecture-graph.png)

```
                     +------------------------------------------+
                     |  Shell / Launchers                       |
                     |  cb32.exe  wb32.exe  msconf.dll (callto) |
                     +--------------------+---------------------+
                                          | COM (CLSID_NmManager / IInternalConfExe)
                     +--------------------v---------------------+
                     |  conf.exe (311 KB .text)                 |
                     |  Main UI + LocalServer32 + NetMeetingLib |
                     |  mnmsrvc.exe (Remote Desktop Sharing)    |
                     +------+--------------+--------------+-----+
                            |              |              |
          +-----------------+   +----------+----------+   +-----------------+
          | COM SDK             | T.120 Data Stack    |   | H.323 A/V Stack |
          | nmcom.dll           | mst120.dll (15 exp) |   | h323cc.dll      |
          | confmrsl.dll        | mst123.dll (T.123)  |   | callcont.dll    |
          +---------------------+----+-----+-----+----+   | nac.dll/rrcm.dll|
                                     |     |     |        | ils.dll (LDAP)  |
             +-----------------------+     |     +----+   | dcap32.nt       |
             |               +-------------+          |   +-----------------+
             v               v                        v
        nmchat.dll       nmwb.dll / nmoldwb.dll   nmft.dll    nmas.nt (T.128)
        (Chat)           (T.126 / 2.x WB)         (T.127 FT)        |
                                                                    v
                                                              nmasnt.dll (10 exp)
                                                                    | ExtEscape (0x1102 / 0x79C2)
                                                                    v
                                                              mnmdd.dll / mnmdd.sys
                                                         [Modern Seam -> DXGI / GDI]
```

## 3. Verified COM Identifiers (Extracted from `conf.exe`, `cb32.exe`, `wb32.exe`)

| Symbol | GUID | Source |
|---|---|---|
| `APPID_NetMeeting` | `{5CE55CD8-5179-11D2-931D-0000F875AE17}` | `conf.exe` RGS #92 |
| `CLSID_NmManager` | `{068B0700-718C-11D0-8B1A-00A0C91BC90E}` | `conf.exe` RGS #95, `msconf.dll` RGS #201, `cb32.exe`, `wb32.exe` |
| `CLSID_NetMeetingApp` | `{3E9BAF2D-7A79-11D2-9334-0000F875AE17}` | `conf.exe` RGS #96 (`NetMeeting.App.1`), `msconf.dll` RGS #200 |
| `CLSID_NmApplet` | `{8C3ADF99-CCFE-11D2-AD10-00C04F72DD47}` | `conf.exe` RGS #97 |
| `CLSID_NmSysInfo` | `{507708CC-A74A-11D2-9351-0000F875AE17}` | `msconf.dll` RGS #202 |
| `CLSID_MarshalableTI` | `{466D66FA-9616-11D2-9342-0000F875AE17}` | `msconf.dll` RGS #203 (`Mslablti.MarshalableTI.1`) |
| `IID_IInternalConfExe` | `{97799F9C-A969-11D2-9355-0000F875AE17}` | `cb32.exe` (`0x00401308`), `wb32.exe` (`0x00401328`), `msconf.dll` (`0x6A601318`) |

Verified `IInternalConfExe` vtable slots:
- Slot 10 (`+0x28`): `ShellCalltoProtocolHandler(BSTR bstrUrl, BOOL bStrict)` (called by `msconf.dll!CallToHelper` @ `0x6A60290C`)
- Slot 12 (`+0x30`): `LaunchApplet(DWORD dwAppletId, BSTR bstrCmdLine)`:
  - `LaunchApplet(1, NULL)` -> T.120 Chat (`nmchat.dll`)
  - `LaunchApplet(2, bstrFile)` -> T.126 Whiteboard (`nmwb.dll`)
  - `LaunchApplet(3, bstrFile)` -> Legacy 2.x Whiteboard (`nmoldwb.dll`, triggered via `wb32.exe - <file>`)

## 4. The `mnmdd.sys` Modernization Seam (`nmasnt.dll`)

Disassembly of `nmasnt.dll` (`0x6C301AC4`) revealed the exact user-to-driver boundary used by T.128 Application Sharing (`nmas.nt`):
- `OSI_FunctionRequest(DWORD escapeFn, OSI_ESCAPE_HEADER *pHeader, DWORD cbSize)` populates:
  - `padding = 0` (`+0x00`)
  - `identifier = 0xDC123BED` (`+0x04` — Data Connection Ltd magic)
  - `escapeFn = escapeFn` (`+0x08`, e.g., `0x500` ShareWindow, `0x501` UnshareWindow)
  - `version = 0x00030D47` (`+0x0C`)
- Escapes in `[0x500, 0x5FF]` dispatch via `ExtEscape(hdc, 0x1102 /* WNDOBJ_SETUP */, ...)`; all others dispatch via `ExtEscape(hdc, 0x79C2 /* OSI_ESC_CODE */, ...)`.
- **Modernization strategy:** On Windows Vista+/10/11 (WDDM), `mnmdd.sys` cannot load. Intercepting `OSI_FunctionRequest` inside our rebuilt `nmasnt.dll` lets us service window tracking and dirty-rect capture in user mode (via DXGI Desktop Duplication / `PrintWindow` / GDI `BitBlt`) while remaining ABI-compatible with `nmas.nt` and T.128 wire streams.

## 5. Phased Decompilation Roadmap

- **Phase 1 (Foundations & Leaf Binaries — COMPLETE):**
  - `cb32.exe`, `wb32.exe`, `nmasnt.dll` (10/10 + WDDM fallback), `nmmkcert.dll` (2/2), `nmpgmgrp.exe`, `mnmsrvc.exe`, `msconf.dll` (9/9 + `callto:` parser).
- **Phase 2 (T.120 Multipoint & Applets — IN PROGRESS):**
  - `mst123.dll` (1/1), `mst120.dll` (15/15 + portable TPKT/X.224/MCS/GCC loopback-tested wire core), `nmchat.dll` (1/1 + interactive T.120 Chat UI & UTF-16LE PDU), `nmwb.dll` (1/1 + interactive T.126 GDI Whiteboard), `nmft.dll` (2/2), `nmoldwb.dll` (3/3), `ils.dll` (4/4 + LDAP schema).
  - Next: full stateful MCS domain provider inside `mst120.dll`, T.127 wire transfer loop in `nmft.dll`, T.126 network sync in `nmwb.dll`, and live interop tests against VintageHive and Win98/XP NetMeeting 3.01.
- **Phase 3 (COM SDK & Main UI — IN PROGRESS):**
  - `nmcom.dll` (2/2 `@2`/`@3`) + interactive `conf.exe` LocalServer32 (`CLSID_NmManager` / `IInternalConfExe` slots 10 & 12, classic Call/Video/Participants Win32 UI, dynamic `nmchat.dll`/`nmwb.dll` loading, `--demo` & `--applets` modes).
  - Next: `confmrsl.dll`, `INetMeeting` dual interface (`NetMeetingLib` TypeLib), and remaining secondary dialogs.
- **Phase 4 (H.323, Audio/Video, and User-Mode App Sharing):**
  - `h323cc.dll`, `callcont.dll`, `nac.dll` / `rrcm.dll`, `nmas.nt` wired into our WDDM `nmasnt.dll`.
