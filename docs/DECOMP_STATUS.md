# NetMeeting 3.01 Decompilation Status Ledger

Baseline: `NM30.EXE` (`4.4.3399.0`, SHA-256 `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`).

| Module | `.text` Bytes | Exports | Status | Notes |
|---|---:|---:|---|---|
| `cb32.exe` | 1,148 | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401378..0x004013CA`) |
| `wb32.exe` | 1,482 | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401398..0x00401485`) |
| `nmasnt.dll` | 4,110 | 10 | **Decompiled & Building** | All 10 exports + `OSI_FunctionRequest` (`0xDC123BED` / `0x30D47`); WDDM fallback hook ready |
| `nmpgmgrp.exe` | 5,518 | 0 | Inventoried | Phase 1 next |
| `nmmkcert.dll` | 6,630 | 2 | Disassembled (Partial) | `NmMakeCert` + `NmMakeCertCleanup` analyzed; Phase 1 next |
| `mnmsrvc.exe` | 13,272 | 0 | Inventoried | Remote Desktop Sharing service |
| `dcap32.nt` | 17,184 | 22 | Inventoried | Video capture wrapper |
| `confmrsl.dll` | 20,303 | 5 | Inventoried | COM proxy/stub |
| `mst123.dll` | 34,651 | 1 | Inventoried | T.123 transport |
| `h323cc.dll` | 34,666 | 1 | Inventoried | H.323 call control adapter |
| `nmchat.dll` | 34,713 | 1 | Inventoried | T.120 Chat applet |
| `rrcm.dll` | 38,386 | 6 | Inventoried | RTP/RTCP |
| `msconf.dll` | 39,571 | 9 | Inventoried | `callto:` protocol handler & shell integration |
| `nmcom.dll` | 53,448 | 2 | Inventoried | NetMeeting COM SDK |
| `ils.dll` | 55,728 | 4 | Inventoried | ILS LDAP client |
| `nmft.dll` | 63,908 | 2 | Inventoried | T.127 File Transfer |
| `nmoldwb.dll` | 95,430 | 3 | Inventoried | Legacy 2.x Whiteboard |
| `nmwb.dll` | 130,071 | 1 | Inventoried | T.126 Whiteboard |
| `nac.dll` | 136,531 | 7 | Inventoried | Network Audio/Video Controller |
| `nmas.nt` | 189,188 | 4 | Inventoried | T.128 Application Sharing |
| `mst120.dll` | 234,024 | 15 | **TPKT/X.224 Core Started** | Portable T.120 framing lib in `src/t120/` + host tests |
| `conf.exe` | 311,990 | 0 | Inventoried | RGS + TypeLib + 441 strings extracted |
| `callcont.dll` | 365,454 | 42 | Inventoried | H.323 Q.931/H.245 |
