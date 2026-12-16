# Microsoft NetMeeting 3.01 Decompilation & Modernization

Clean-room-verified hybrid reverse engineering, decompilation, and modernized C/C++ restoration of **Microsoft NetMeeting 3.01** (`4.4.3399.0`), inspired by historical software preservation releases such as `microsoft/comic-chat`.

## Goals
1. **Binary-grounded decompilation** of NetMeeting 3.01's core Win32 executables and modular DLLs (`cb32.exe`, `wb32.exe`, `nmasnt.dll`, `nmmkcert.dll`, `nmchat.dll`, `nmcom.dll`, `msconf.dll`, `ils.dll`, `nmft.dll`, `nmwb.dll`, `mst120.dll`, `conf.exe`, `mnmsrvc.exe`, `h323cc.dll`, `callcont.dll`, `nac.dll`, `rrcm.dll`).
2. **Modern buildability** with `i686-w64-mingw32-g++` (Linux cross-compile) and MSVC / CMake on modern Windows 10/11.
3. **Modern OS & protocol preservation**, including:
   - Replacing the legacy XPDM kernel mirror driver (`mnmdd.sys` / `mnmdd.dll`) at the cleanly reverse-engineered `nmasnt.dll` / `OSI_FunctionRequest` seam with user-mode DXGI Desktop Duplication / GDI capture.
   - Interoperating over LAN/VPN with unmodified Windows 98/2000/XP NetMeeting 3.01 installations and retro infrastructure such as [VintageHive](https://github.com/FoxCouncil/VintageHive) (ILS + H.323 + T.120).

## Clean-Room & Legal Policy
- **No original Microsoft binaries, installers, help files, or artwork are committed to this repository.**
- Reference installers live strictly under `reference/` (gitignored) and are verified locally via `tools/verify_reference.py`.
- Target reference archive: `NM30.EXE` (NetMeeting 3.01, file version `4.4.3399.0`, SHA-1 `ede6210a5eb75432c7623288e367e4e02468dc14`, SHA-256 `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`).

## Repository Layout
- `include/` — Reconstructed COM GUIDs, internal interfaces (`IInternalConfExe`, `INetMeeting`, `OSI_ESCAPE_HEADER`), and T.120/H.323 protocol headers.
- `src/cb32/` & `src/wb32/` — 100% instruction-verified `cb32.exe` and `wb32.exe` applet launchers.
- `src/nmpgmgrp/` & `src/mnmsrvc/` — Decompiled `nmpgmgrp.exe` (Start Menu ShellLink helper) and `mnmsrvc.exe` (Remote Desktop Sharing SCM service).
- `src/nmasnt/` — Decompiled `nmasnt.dll` (10/10 exact export parity + modern WDDM `PrintWindow` user-mode fallback for `mnmdd.sys`).
- `src/nmmkcert/` & `src/msconf/` — Decompiled `nmmkcert.dll` (2/2 exports) and `msconf.dll` (9/9 exports + `callto:` / `.cnf` parser).
- `src/nmcom/`, `src/nmchat/`, `src/mst120/`, `src/mst123/`, `src/ils/` — Rebuilt modular DLLs (`44/44` total exact ordinal+name export parity across all 8 DLLs, verified by `tools/check_export_parity.py`).
- `src/conf/` — Modernized `conf.exe` LocalServer32 host implementing `CLSID_NmManager` / `IInternalConfExe`.
- `src/t120/` — Portable TPKT (RFC 1006) + X.224 + MCS (T.125) + GCC (T.124) + NetMeeting Chat PDU + ILS LDAP framing library.
- `tests/` — Host unit tests + live localhost TCP T.120 conference handshake & Chat PDU loopback test.
- `docs/` — [ARCHITECTURE.md](docs/ARCHITECTURE.md) and [DECOMP_STATUS.md](docs/DECOMP_STATUS.md).
- `tools/` — Python PE/Capstone disassembly, reference verifier (`verify_reference.py`), and PE export parity audit (`check_export_parity.py`).

## Building

### Host Unit Tests (Linux / macOS / Windows)
```bash
cmake -S . -B build-host -GNinja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

### Win32 x86 Binaries (Cross-compile on Linux via MinGW-w64)
```bash
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32
```

## Provenance
Initiated by Richard Andrei Pemberton (`Coda Lilitari`) with analysis and decompilation tooling by `Vespera (Antigravity, Google DeepMind)`.
