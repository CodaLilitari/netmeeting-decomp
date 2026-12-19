# Microsoft NetMeeting 3.01 Decompilation & Modernization

[![CI](https://github.com/CodaLilitari/netmeeting-decomp/actions/workflows/ci.yml/badge.svg)](https://github.com/CodaLilitari/netmeeting-decomp/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Binary-verified hybrid reverse engineering, decompilation, and modernized C/C++ restoration of **Microsoft NetMeeting 3.01** (`4.4.3399.0`), inspired by historical preservation releases such as `microsoft/comic-chat`.

NetMeeting 3.01 (1999–2001) was the blueprint for modern desktop conferencing and screen sharing — its ITU T.120 / T.128 application-sharing engine is the direct architectural ancestor of Windows Terminal Services and Remote Desktop Protocol (RDP), and late-90s/early-2000s Microsoft apps (including Comic Chat's `nmproto` and MSN Messenger 5.0's `CSBControlT120`) integrated directly with it via COM and T.120.

## First launch

Open the rebuilt desktop client. Choose **Browse** and **Use selected artwork** to read matching files from your own copy, **Use built-in artwork** to continue without them, or **Decide later**. Revisit **Help → Artwork** to change the next launch or reset the saved choice. No script is required. [See supported files and screenshots](docs/SCREENSHOTS.md).

**For contributors** — [Release-specific GUI parity](AGENTS.md) is a standing requirement. Document the original screen, verify the running client and identify remaining differences. See the [per-screen parity checklist](docs/GUI_PARITY.md).

## Highlights
- **16 standalone Win32 x86 binaries cross-compiling cleanly** (`cb32.exe`, `wb32.exe`, `nmpgmgrp.exe`, `mnmsrvc.exe`, `conf.exe`, `nmasnt.dll`, `nmmkcert.dll`, `msconf.dll`, `nmcom.dll`, `nmchat.dll`, `nmwb.dll`, `nmft.dll`, `nmoldwb.dll`, `mst120.dll`, `mst123.dll`, `ils.dll`) via `i686-w64-mingw32-g++` (statically linked runtime) and MSVC/CMake.
- **50/50 exact ordinal + name PE export parity** across all 11 rebuilt DLLs, continuously audited against retail `NM30.EXE` via `tools/check_export_parity.py`.
- **Interactive Win32 UI + live DLL applet loading:** `conf.exe` renders the classic call/video/participants interface, runs a real localhost WinSock2 T.120 handshake (`--demo`), and dynamically loads `nmchat.dll` and `nmwb.dll` via `CreateAppletLoaderInterface` (`--applets`).
- **Modern WDDM screen-sharing seam:** `nmasnt.dll!OSI_FunctionRequest` intercepts legacy `mnmdd.sys` `ExtEscape` (`0x1102` / `0x79C2`) calls and falls back cleanly to user-mode `PrintWindow` / GDI capture on Windows Vista/7/10/11 where XPDM kernel mirror drivers cannot load.
- **Portable T.120 & ILS wire core:** RFC 1006 TPKT, ISO 8073 X.224, T.125 MCS BER/PER, T.124 GCC (`{0.0.20.124.0.1}`), UTF-16LE NetMeeting Chat PDU, `callto:` URI parser, and Site Server ILS / [VintageHive](https://github.com/FoxCouncil/VintageHive) LDAP `rtPerson` schema — verified by a live localhost TCP loopback conference test.

## Screenshots

Live captures of our clean-room rebuilt Win32 binaries running under Wine 10 + Xvfb (see [docs/SCREENSHOTS.md](docs/SCREENSHOTS.md) for visual references and verification).

| Main Call Window (`conf.exe`) | Local call with Chat and Whiteboard |
|---|---|
| ![NetMeeting 3.01 Main Window](docs/screenshots/netmeeting-main.png) | ![NetMeeting 3.01 Chat and Whiteboard Applets](docs/screenshots/netmeeting-chat-whiteboard.png) |

The rebuilt main window follows the 3.01 call bar, video pane, participant list and applet strip. Choose **Call → Directory** to find a local example, or press **Ctrl+N** and enter `127.0.0.1`. **Call → Create SpeedDial** adds a shortcut for this session. [Follow the offline call walkthrough](docs/SCREENSHOTS.md#find-someone-and-create-speeddial). **Ctrl+T** opens Chat and **Ctrl+W** opens Whiteboard. [Edit text, move objects together and restore a deletion](docs/SCREENSHOTS.md#whiteboard-object-editing). See [visual references, optional local artwork and verification](docs/SCREENSHOTS.md) for the original file requirements and remaining gaps.

![NetMeeting 3.01 Clean-Room Architecture](docs/screenshots/architecture-graph.png)

## Clean-Room & Legal Policy
- **Zero original Microsoft binaries, installers, `.chm`/`.hlp` help files, `.wav` sounds, or copyrighted art assets are committed to this repository.**
- Reference installers live strictly under `reference/` (gitignored) and are verified locally using `tools/verify_reference.py`.
- Target unmodified baseline:
  - Archive: `NM30.EXE` (Microsoft NetMeeting 3.01, file version `4.4.3399.0`, `1,662,248` bytes, 52 extracted files)
  - SHA-1: `ede6210a5eb75432c7623288e367e4e02468dc14`
  - SHA-256: `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`

## Documentation Index
| Document | Contents |
|---|---|
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | 25-module PE inventory, layered architecture diagram, COM GUID/vtable map, WDDM seam, and phased roadmap |
| [docs/PROTOCOLS.md](docs/PROTOCOLS.md) | Wire-level specifications for `OSI_FunctionRequest` escapes, `callto:` / `.cnf`, TPKT, X.224, T.125 MCS, T.124 GCC, Chat PDU, and ILS LDAP |
| [docs/REVERSE_ENGINEERING.md](docs/REVERSE_ENGINEERING.md) | Reproducible binary receipts (virtual addresses, exact instruction notes, disassembly workflow, and parity verification) |
| [docs/SCREENSHOTS.md](docs/SCREENSHOTS.md) | Live Wine 10 + Xvfb Win32 captures, applet walkthroughs, and reproducible capture commands |
| [docs/DECOMP_STATUS.md](docs/DECOMP_STATUS.md) | Module-by-module decompilation progress and export parity ledger (50/50 across 11 DLLs) |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Clean-room rules, RE workflow, adding modules, and test/CI expectations |

## Quick Start

### 1. Build & Run Host Unit + Live Loopback T.120 Tests (Linux / macOS)
```bash
cmake -S . -B build-host -GNinja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

### 2. Cross-Compile All 16 Win32 x86 Binaries (Linux via MinGW-w64)
```bash
sudo apt-get install -y cmake ninja-build g++-mingw-w64-i686
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32
```

### 3. Native Windows Build (MSVC / Visual Studio 2022+)
```powershell
cmake -S . -B build-msvc -A Win32
cmake --build build-msvc --config Release
```

### 4. Local Reference & PE Export Parity Verification (Optional — Requires Local `NM30.EXE`)
Place unmodified `NM30.EXE` at `reference/downloads/NM30.EXE`, extract it with `cabextract -d reference/extracted/nm30 reference/downloads/NM30.EXE`, and run:
```bash
python3 tools/verify_reference.py
python3 tools/check_export_parity.py
```

## Repository Layout
```
netmeeting-decomp/
├── cmake/mingw-i686.cmake       # MinGW-w64 32-bit Windows cross-compile toolchain
├── docs/                        # Architecture, wire protocols, RE receipts, status ledger
├── include/                     # Verified COM GUIDs, IInternalConfExe, OSI escape headers
├── src/
│   ├── cb32/                    # 100% decompiled cb32.exe (Chat launcher)
│   ├── wb32/                    # 100% decompiled wb32.exe (Whiteboard launcher + cmdline parser)
│   ├── nmpgmgrp/                # Decompiled nmpgmgrp.exe (Start Menu ShellLink helper)
│   ├── mnmsrvc/                 # Decompiled mnmsrvc.exe (Remote Desktop Sharing SCM service)
│   ├── conf/                    # Modernized conf.exe LocalServer32 (CLSID_NmManager)
│   ├── nmasnt/                  # Decompiled nmasnt.dll (10/10 exports) + WDDM capture fallback
│   ├── nmmkcert/                # Decompiled nmmkcert.dll (2/2 exports) + X.500 DN builder
│   ├── msconf/                  # Decompiled msconf.dll (9/9 exports) + callto: / .cnf parser
│   ├── nmcom/                   # Rebuilt nmcom.dll (2/2 exports @2/@3)
│   ├── nmchat/                  # Rebuilt nmchat.dll (1/1 export @1) + interactive T.120 Chat UI
│   ├── nmwb/                    # Rebuilt nmwb.dll (1/1 export @1) + interactive T.126 GDI Whiteboard
│   ├── nmft/                    # Rebuilt nmft.dll (2/2 exports @1..@2, T.127 File Transfer)
│   ├── nmoldwb/                 # Rebuilt nmoldwb.dll (3/3 exports @1..@3, legacy 2.x WB shim)
│   ├── mst120/                  # Rebuilt mst120.dll (15/15 exports @1..@15)
│   ├── mst123/                  # Rebuilt mst123.dll (1/1 export @1)
│   ├── ils/                     # Rebuilt ils.dll (4/4 exports @2..@5)
│   └── t120/                    # Portable TPKT/X.224/MCS/GCC/Chat/ILS wire library
├── tests/                       # Host unit + live localhost TCP T.120 loopback tests
└── tools/                       # PE/Capstone inspector, hash verifier, export parity checker
```

## Related Sister Project
- **[CodaLilitari/msn-messenger-decomp](https://github.com/CodaLilitari/msn-messenger-decomp)** — Decompilation & modernization of MSN Messenger 5.0 (`5.0.0540`), whose `CSBControlT120` / `CTLEWhiteboard` / `CTLEAppSharing` classes bridge directly into NetMeeting's T.120 stack.

## Provenance
Initiated by Richard Andrei Pemberton (`Coda Lilitari`) with binary reverse-engineering, decompilation, and verification tooling by `Vespera (Antigravity, Google DeepMind)`.
