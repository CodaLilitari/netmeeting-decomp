# NetMeeting 3.01 Decompilation Status Ledger

Baseline: `NM30.EXE` (`4.4.3399.0`, SHA-256 `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`).

| Module | `.text` Bytes | Exports | Status | Notes |
|---|---:|---:|---|---|
| `cb32.exe` | 1,148 | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401378..0x004013CA`) |
| `wb32.exe` | 1,482 | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401398..0x00401485`) + host tests |
| `nmasnt.dll` | 4,110 | 10 | **Decompiled & Building** | 10/10 exact ordinal export parity + WDDM user-mode `PrintWindow` fallback |
| `nmpgmgrp.exe` | 5,518 | 0 | **Decompiled & Building** | `/a`, `/d`, `/i`, `/c`, `/g:`, `/n:`, `/p:`, `/f:` ShellLink helper |
| `nmmkcert.dll` | 6,630 | 2 | **Decompiled & Building** | 2/2 exact ordinal export parity (`NmMakeCert`, `NmMakeCertCleanup`) + DN parity tests |
| `mnmsrvc.exe` | 13,272 | 0 | **Decompiled & Building** | Win32 SCM service (`mnmsrvc`, `-install`/`-remove`, `CONF:Init`, `RDS:Stop`) |
| `msconf.dll` | 39,571 | 9 | **Decompiled & Building** | 9/9 exact ordinal export parity + `callto:` / `.cnf` parser + `DllGetVersion` (`4.4.3399`) |
| `conf.exe` | 311,990 | 0 | **LocalServer32 Shell Building** | Hosts `CLSID_NmManager` + `IInternalConfExe` slots 10 & 12 (`ShellCalltoProtocolHandler`, `LaunchApplet`) |
| `mst120.dll` | 234,024 | 15 | **T.120 Wire Core Tested** | TPKT + X.224 + MCS Connect-Initial/Response BER + GCC + SendData PER + live loopback TCP test |
| `nmchat.dll` | 34,713 | 1 | **Wire PDU Tested** | UTF-16LE T.120 Chat PDU codec verified in loopback conference test |
| `ils.dll` | 55,728 | 4 | **LDAP Schema Implemented** | `rtPerson` / `ms-netmeeting` / `h323` attributes & search filters tested |
| `dcap32.nt` | 17,184 | 22 | Inventoried | Phase 4 (Media Foundation replacement) |
| `confmrsl.dll` | 20,303 | 5 | Inventoried | Phase 3 (MIDL proxy/stub) |
| `mst123.dll` | 34,651 | 1 | Inventoried | Phase 2 |
| `h323cc.dll` | 34,666 | 1 | Inventoried | Phase 4 |
| `rrcm.dll` | 38,386 | 6 | Inventoried | Phase 4 |
| `nmcom.dll` | 53,448 | 2 | Inventoried | Phase 3 |
| `nmft.dll` | 63,908 | 2 | Inventoried | Phase 2 (T.127 File Transfer) |
| `nmoldwb.dll` | 95,430 | 3 | Inventoried | Legacy 2.x Whiteboard |
| `nmwb.dll` | 130,071 | 1 | Inventoried | Phase 2 (T.126 Whiteboard) |
| `nac.dll` | 136,531 | 7 | Inventoried | Phase 4 |
| `nmas.nt` | 189,188 | 4 | Inventoried | Phase 4 (connects to our WDDM `nmasnt.dll`) |
| `callcont.dll` | 365,454 | 42 | Inventoried | Phase 4 |
