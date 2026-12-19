# NetMeeting 3.01 Decompilation Status Ledger

Baseline: `NM30.EXE` (`4.4.3399.0`, SHA-256 `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`).
Automated parity checker: `tools/check_export_parity.py` (**50/50 exact ordinal+name exports across 11 rebuilt DLLs**; 16 standalone Win32 binaries built cleanly).

| Module | `.text` Bytes | Exports | Status | Notes |
|---|---:|---:|---|---|
| `cb32.exe` | 1,148 | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401378..0x004013CA`) |
| `wb32.exe` | 1,482 | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401398..0x00401485`) + host tests |
| `nmasnt.dll` | 4,110 | 10 | **Decompiled & Building** | 10/10 exact ordinal export parity + WDDM user-mode `PrintWindow` fallback |
| `nmpgmgrp.exe` | 5,518 | 0 | **Decompiled & Building** | `/a`, `/d`, `/i`, `/c`, `/g:`, `/n:`, `/p:`, `/f:` ShellLink helper |
| `nmmkcert.dll` | 6,630 | 2 | **Decompiled & Building** | 2/2 exact ordinal export parity (`NmMakeCert`, `NmMakeCertCleanup`) + DN tests |
| `mnmsrvc.exe` | 13,272 | 0 | **Decompiled & Building** | Win32 SCM service (`mnmsrvc`, `-install`/`-remove`, `CONF:Init`, `RDS:Stop`) |
| `msconf.dll` | 39,571 | 9 | **Decompiled & Building** | 9/9 exact ordinal export parity + `callto:` / `.cnf` parser + `DllGetVersion` (`4.4.3399`) |
| `nmcom.dll` | 53,448 | 2 | **Decompiled & Building** | 2/2 exact ordinal export parity (`@2 DllGetClassObject`, `@3 DllCanUnloadNow`) |
| `nmchat.dll` | 34,713 | 1 | **Decompiled & Building** | 1/1 exact export parity (`@1 CreateAppletLoaderInterface`) + Win32 Chat with message layouts, category fonts and local UTF-16LE PDU |
| `nmwb.dll` | 130,071 | 1 | **Decompiled & Building** | 1/1 exact export parity (`@1 CreateAppletLoaderInterface`) + local GDI Whiteboard with selection, layer ordering, editable text, eraser, Undelete and separate pen and marker settings |
| `nmft.dll` | 63,908 | 2 | **Decompiled & Building** | 2/2 exact export parity (`@1 CreateAppletLoaderInterface`, `@2 FT_CreateInterface`) |
| `nmoldwb.dll` | 95,430 | 3 | **Decompiled & Building** | 3/3 exact export parity (`@1 InitWB`, `@2 RunWB`, `@3 TermWB`) |
| `mst123.dll` | 34,651 | 1 | **Decompiled & Building** | 1/1 exact export parity (`@1 T123_CreateTransportInterface`) |
| `ils.dll` | 55,728 | 4 | **Decompiled & Building** | 4/4 exact export parity (`@2..@5`) + `rtPerson` LDAP attribute/filter schema |
| `mst120.dll` | 234,024 | 15 | **Building + Wire Core Tested** | 15/15 exact ordinal export parity (`@1..@15`) + TPKT/X.224/MCS/GCC loopback TCP test |
| `conf.exe` | 311,990 | 0 | **Interactive LocalServer32 Building** | Registers `CLSID_NmManager`, implements `IInternalConfExe` slots 10 & 12, Win32 call panel, local Find Someone, session SpeedDial, live `--demo`/`--applets` |
| `dcap32.nt` | 17,184 | 22 | Inventoried | Phase 4 (Media Foundation replacement) |
| `confmrsl.dll` | 20,303 | 5 | Inventoried | Phase 3 (MIDL proxy/stub) |
| `h323cc.dll` | 34,666 | 1 | Inventoried | Phase 4 |
| `rrcm.dll` | 38,386 | 6 | Inventoried | Phase 4 |
| `nac.dll` | 136,531 | 7 | Inventoried | Phase 4 |
| `nmas.nt` | 189,188 | 4 | Inventoried | Phase 4 (connects to WDDM `nmasnt.dll`) |
| `callcont.dll` | 365,454 | 42 | Inventoried | Phase 4 |
