# NetMeeting 3.01 Reverse Engineering Receipts (`4.4.3399.0`)

Every decompiled module in this repository is grounded in direct PE / Capstone x86 disassembly of unmodified `NM30.EXE` (SHA-256 `d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c`). Public `.dbg` symbols for build `4.4.3399.0` were probed against `msdl.microsoft.com/download/symbols` and confirmed unavailable (HTTP 404); all names, GUIDs, ordinals, and vtable layouts below were extracted directly from the binaries.

## Tooling
- `tools/verify_reference.py` — Verifies `NM30.EXE` SHA-1/SHA-256 and presence of all 25 core extracted modules.
- `tools/re_inspect.py <pe_path> --va <addr> --count <n>` — Disassembles x86 functions with inline IAT, string, and GUID resolution.
- `tools/check_export_parity.py` — Automated PE export table diff against retail DLLs (currently **50/50 exports across 11 DLLs**).

---

## Desktop resource references

The 3.01 `conf.exe` dialog directory identifies Place A Call (1400, 204 × 106 dialog units), About (152, icon 2 and IP control 1018) and Meeting Properties (143, icon 90 and name control 1177). The rebuild uses its own control IDs and can load the corresponding verified original dialog icons. These dialogs describe the local implementation and preserve only the supported fields. The artwork chooser is an addition to the rebuild.

The nmchat.dll dialog directory contains Options (108, 274 x 279 dialog units) and About Chat (103, 210 x 81). Their format previews use icon groups 237, 236 and 235. About Chat uses icon group 105.

Optional bitmap sources are `conf.exe` 202 (splash), `nmchat.dll` 270 (send) and `nmwb.dll` 118 (toolbox). See the [desktop notes](SCREENSHOTS.md) for version checks and remaining limitations.

## Verified Binary Findings by Module

### `cb32.exe` (Base `0x00400000`, `.text` `1,148` B)
- **Entry (`0x00401378..0x004013CA`):** Calls `CoInitialize(NULL)`, `CoCreateInstance(CLSID_NmManager @ 0x00401248, NULL, CLSCTX_LOCAL_SERVER /*4*/, IID_IInternalConfExe @ 0x00401308, &pConf)`, invokes vtable slot 12 (`call [ecx + 0x30]` = `LaunchApplet(1, NULL)`), calls `Release()`, `CoUninitialize()`, `ExitProcess(0)`.

### `wb32.exe` (Base `0x00400000`, `.text` `1,482` B)
- **Entry (`0x00401398..0x00401485`):** Parses `GetCommandLineA()` with `CharNextA` skipping two `"` quote characters and one trailing space. If remaining text begins with `"- "` (`0x2D 0x20`), sets `bNewWhiteboard = FALSE` and advances past `"- "`. Converts remaining argument to `BSTR` via `MultiByteToWideChar` + `SysAllocStringLen`. Computes applet ID via `neg bl; sbb ebx, ebx; add ebx, 3` (`2` for T.126 `nmwb.dll`, `3` for legacy 2.x `nmoldwb.dll`), calls `IInternalConfExe::LaunchApplet` (`+0x30`), frees `BSTR`, exits.

### `nmasnt.dll` (Base `0x6C300000`, `.text` `4,110` B, 10 exports)
| Ordinal | Export | Retail VA | Verified Behavior |
|---:|---|---|---|
| `@1` | `HOOK_Init` | `0x6C301356` | Stores `g_hwndNotify` (`0x6C303000`) and `g_atomSharedProp` (`0x6C303004`) |
| `@2` | `OSI_FunctionRequest` | `0x6C301AC4` | Populates `OSI_ESCAPE_HEADER` (`0xDC123BED` / `0x00030D47`), dispatches `ExtEscape` `0x1102` (`[0x500..0x5FF]`) or `0x79C2` |
| `@3` | `OSI_InstallHighLevelMouseHook` | `0x6C3019BB` | Installs/removes `WH_MOUSE` (`7`) hook |
| `@4` | `OSI_IsWOWWindow` | `0x6C3013D1` | Checks `GetClassLongA(hwnd, -27)` (`GCL_WOWWORDS`), `!IsBadReadPtr(p, 4)`, `*p != 0` |
| `@5` | `OSI_IsWindowScreenSaver` | `0x6C3013CC` | Literal `xor eax, eax; ret 4` (`FALSE` on NT) |
| `@6` | `OSI_SetDriverName` | `0x6C301AA2` | Copies driver name to `0x6C30300C` (or clears byte 0 if `NULL`) |
| `@7` | `OSI_ShareWindow` | `0x6C30170E` | `SetPropA`, invokes `OSI_FunctionRequest(0x500, req, 0x18)`, posts `WM_APP+5` (`0x8005`) |
| `@8` | `OSI_StartWindowTracking` | `0x6C30136D` | `SetWinEventHook(0x8000, 0x8003, hInst, proc, 0, 0, 6)` |
| `@9` | `OSI_StopWindowTracking` | `0x6C3013B4` | `UnhookWinEvent` |
| `@10` | `OSI_UnshareWindow` | `0x6C301790` | `RemovePropA`, invokes `OSI_FunctionRequest(0x501, req, 0x14)`, posts `0x8005` |

### `nmmkcert.dll` (Base `0x6C200000`, `.text` `6,630` B, 2 exports)
- `@1 NmMakeCert` (`0x6C2012CD`, `ret 0x18`): 6 stdcall args `(first, last, email, state, country, flags)`. Formats `CN="%s %s"`, optionally appends `, E="%s"`, `, S="%s"`, `, C="%s"`. Bit `0x2` switches to `CERT_SYSTEM_STORE_LOCAL_MACHINE` (`0x20000`) and container `L"_NmMkMchCert"`. Returns `1` on success, `-1` on error.
- `@2 NmMakeCertCleanup` (`0x6C201479`, `ret 0x10`): `rundll32`-compatible 4-arg stdcall calling cleanup with flags `4` (current user) and `6` (local machine).

### `nmpgmgrp.exe` (Base `0x00400000`, `.text` `5,518` B)
- Entry (`0x00401C3E`) initializes COM and invokes command-line parser (`0x00401380`), which accepts case-insensitive `/a` (Add), `/d` (Delete), `/i` (Install), `/c` (Common Start Menu), `/g:"..."`, `/n:"..."`, `/p:"..."`, `/f:"..."`.

### `mnmsrvc.exe` (Base `0x00400000`, `.text` `13,272` B)
- NT dispatcher (`0x0040198F`): Registers `SERVICE_TABLE_ENTRYA` `"mnmsrvc"` / `"NetMeeting Remote Desktop Sharing"`; supports `-install`/`/install` (`0x00401BA2`) and `-remove`/`/remove` (`0x00401CA1`); synchronizes with `conf.exe` via named events `"CONF:Init"` and `"RDS:Stop"` and hidden window class `"MnmSrvcHiddenWindow"`.

### `msconf.dll` (Base `0x6A600000`, `.text` `39,571` B, 9 exports)
- `@6 DllGetVersion` (`0x6A606822`): Validates `cbSize == 20`, sets `4.4.3399` (`0x0D47`), `dwPlatformID = 1`.
- `@82 NewMediaPhone` (`0x6A606624`), `@83 CallToProtocolHandler` (`0x6A6066DE`): Route to `CallToHelper` (`0x6A60289A`), which activates `CLSID_NmManager` (`0x6A601558`) for `IID_IInternalConfExe` (`0x6A601318`) and calls vtable slot 10 (`+0x28`).
- `@84 OpenConfLink` (`0x6A602AD7`): Parses `[ConferenceShortcut]` INI; displays `"Conference Shortcut Error"` on invalid link.
- RGS resources `#200..#203` confirm `CLSID_NetMeetingApp`, `CLSID_NmManager`, `CLSID_NmSysInfo` (`{507708CC-A74A-11D2-9351-0000F875AE17}`), and `CLSID_MarshalableTI` (`{466D66FA-9616-11D2-9342-0000F875AE17}`).

### `nmcom.dll`, `nmchat.dll`, `nmwb.dll`, `nmft.dll`, `nmoldwb.dll`, `mst120.dll`, `mst123.dll`, `ils.dll`
- Exact ordinals and entry virtual addresses verified directly from retail PE export directories:
  - `nmcom.dll`: `@2 DllGetClassObject`, `@3 DllCanUnloadNow`
  - `ils.dll`: `@2 DllGetClassObject`, `@3 DllCanUnloadNow`, `@4 DllRegisterServer`, `@5 DllUnregisterServer`
  - `mst120.dll`: `@1..@15` (`T120_CreateNodeController` through `T120_QueryApplet`)
  - `mst123.dll`: `@1 T123_CreateTransportInterface`
  - `nmchat.dll` (`0x6AA00000`): `@1 CreateAppletLoaderInterface` (`0x6AA01D20`); retail menu resources confirm `&File`, `&Edit`, `&View`, `&Save`, `Save &As...`, `C&lear All`, `&Status Bar`, `&Options...`, `S&end Message`
  - `nmwb.dll` (`0x6A900000`): `@1 CreateAppletLoaderInterface` (`0x6A91E7F4`); retail menu resources confirm `&File`, `&Edit`, `&View`, `&Tools`, `&Selector`, `&Pen`, `&Highlighter`, `&Line`, `&Filled Rectangle`, `&Unfilled Ellipse`, `&Text`
  - `nmft.dll` (`0x6A700000`): `@1 CreateAppletLoaderInterface` (`0x6A708DFA`), `@2 FT_CreateInterface` (`0x6A701EFE`)
  - `nmoldwb.dll` (`0x6A800000`): `@1 InitWB` (`0x6A80C5C2`), `@2 RunWB` (`0x6A80C68F`), `@3 TermWB` (`0x6A80C643`)

### Chat and Whiteboard controls in English 4.4.3399.0

- In `nmchat.dll`, menu 115 is at VA `0x6AA10760`, About Chat dialog 103 at `0x6AA10A00` and Options dialog 108 at `0x6AA10BC8`. The received, received private, sent and sent private buttons are 1017, 1019, 1016 and 1018 respectively. Their readouts are 1021 through 1024.
- The instruction at `0x6AA05E89` sets flags `0x10141` for `ChooseFontA` at `0x6AA05EA0` via thunk `0x6AA0894C`. These flags request screen fonts, an initial LOGFONT, effects and an existing face. The class name `RichEdit20A` occurs at file offset `0x948`. See also `conf_chat_font_option.htm` in `nmchat.chm`.
- `nmwhiteb.chm` describes the highlighter color box in `conf_wb_highlight.htm` and width and color in `conf_wb_line.htm`. The four width names in `nmwb.dll` and the description of their use for both pen and highlighter support the shared controls. The exact stroke widths, separate remembered settings and GDI `R2_MASKPEN` compositing are reconstruction choices.

### Directory and call controls in English 4.4.3399.0

The following are static observations from the original `conf.exe`, using virtual addresses from that file. The original was not run.

- Menu 103 at `0x48C888` assigns **Directory** to 40119 and **Create SpeedDial** to 40136. Dialog 163 at `0x48E040` measures 211 × 153 dialog units. Address and Call using are 1060 and 1059. The list and desktop radio buttons are 1037 and 1035.
- Dialog 1400 at `0x494A08` measures 204 × 106 dialog units. **To** uses ComboBoxEx32 (1402), **Using** is 1403, the security checkbox is 2000 and the book is 1406.
- **Find Someone** is assembled at runtime. The title string is 9010. Code at `0x41EABE` requests an 800 × 600 initial rectangle when there is no saved placement. The original calls `LoadIconA` with group 190 at `0x41EAF8`. Its icon toolbar at `0x41EC04` through `0x41EC53` pairs delete, open, refresh and help with groups 196, 195, 192 and 191. The layout routine near `0x41F132` spaces 24-pixel buttons on 30-pixel centers and places the list 18 pixels from each side.
- The source, query and first report list use 1011, 1021 and 1001. Strings 9002 and 9003 name the columns. Strings 9005, 9006 and 9009 identify History, Windows Address Book and Speed Dial. Strings 9011 through 9017 cover labels, buttons, tooltips and the secure-call checkbox. `conf.chm` topics `conf_call_uls.htm`, `def_directories.htm`, `conf_call.htm` and `conf_add_speeddial_bytyping.htm` describe directory selection, incoming history, direct calling and shortcuts.
- The rebuild centers a resizable modal dialog and derives control heights from the current font. An offline sample list replaces system lookups. Selecting from the nested book returns to the call form for confirmation. SpeedDials remain in memory until exit. Server management, desktop saving and secure calls are disabled. These differences and the inferred transitions still need comparison with the original running client.

### Whiteboard objects in English 4.4.3399.0

The original `nmwb.dll` loads at `0x6A900000`. The following virtual addresses come from its resources and imports. They were read without starting the vendor applet.

| Evidence | Behavior used in the rebuild |
| --- | --- |
| Menu 900 at `0x6A924130` and popups 138 and 139 at `0x6A9246D0` and `0x6A9248B0` | Edit, View and Tools order and mnemonics, tool commands 12544–12553, line widths 13313–13316, stacking 13844/13845, toolbar 13830 and status bar 13832 |
| Accelerator table 140 at `0x6A9249D0` | Delete (13847), Ctrl+Z and Alt+Backspace (13848), Ctrl+A (40025), Ctrl+Delete (13825) |
| Strings 13847 and 13848 at `0x6A92878C` and `0x6A9287C8` | Delete the selected graphic and restore the last deletion. The earlier rebuild’s Undo menu item removed the newest drawing. |
| Calls at `0x6A915C25` and `0x6A90E5BF` | System font and color dialogs. The original sets `0x01000141` at `0x6A915BF8` for ChooseFontA and `CC_RGBINIT` at `0x6A90E5A6` for ChooseColorA. |

The matching `nmwhiteb.chm` topics provide the interaction evidence. `conf_wb_move.htm` describes Ctrl-click to select multiple objects and border hits on unfilled shapes. `conf_wb_eraser.htm` distinguishes erasing a whole object from deleting characters with the Text tool. `conf_wb_text.htm` describes clicking to enter text and using Tools → Font. `conf_wb_toolbox.htm` gives the toolbox order.

The selection frames, marquee behavior, hit tolerances, inline editor dimensions, Ctrl+Enter and Escape handling are local implementation choices. The rebuild treats a multi-object deletion or confirmed page clear as one recoverable batch. The exact original treatment of those cases remains unverified. Command IDs 412 through 414 identify the local editor and its accept and cancel actions. The original applet's file format, clipboard object format and network synchronization remain outside this pass.
