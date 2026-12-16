# NetMeeting 3.01 Wire & Internal Protocol Specifications

All structures, magic constants, and framing rules below are verified directly against NetMeeting 3.01 (`4.4.3399.0`) retail binaries and tested in `tests/test_netmeeting_core.cpp`.

---

## 1. `nmasnt.dll` -> `mnmdd.dll` OSI Escape Protocol (`OSI_FunctionRequest`)

Verified in `nmasnt.dll` @ `0x6C301AC4`. Used by T.128 Application Sharing (`nmas.nt`) to coordinate window tracking and dirty-region capture with the XPDM display mirror driver (`mnmdd.dll` / `mnmdd.sys`).

### Header Layout (`OSI_ESCAPE_HEADER`, 16 bytes, 4-byte packed)
| Offset | Size | Field | Value / Description |
|---|---:|---|---|
| `+0x00` | 4 | `padding` | Zeroed (`0`) by `OSI_FunctionRequest` |
| `+0x04` | 4 | `identifier` | `0xDC123BED` (Data Connection Ltd magic) |
| `+0x08` | 4 | `escapeFn` | Escape sub-function code (`0x500` ShareWindow, `0x501` UnshareWindow, ...) |
| `+0x0C` | 4 | `version` | `0x00030D47` (`200007`, NetMeeting 3.01 OSI revision) |

### GDI `ExtEscape` Dispatch Rule
- Driver DC selection: `CreateDCA("DISPLAY", NULL, NULL, NULL)` when `g_szDriverName` is empty, otherwise `CreateDCA(NULL, g_szDriverName, NULL, NULL)`.
- If `0x0500 <= escapeFn <= 0x05FF`: invokes `ExtEscape(hdc, 0x1102 /* WNDOBJ_SETUP */, cbSize, pHeader, cbSize, pHeader)`.
- Otherwise: invokes `ExtEscape(hdc, 0x79C2 /* OSI_ESC_CODE */, cbSize, pHeader, cbSize, pHeader)`.
- **Window share payload (`0x500`, `OSI_SHARE_WINDOW_REQ`, 24 bytes):** `OSI_ESCAPE_HEADER` + `uint32_t hwnd` (`+0x10`) + `uint32_t result` (`+0x14`, non-zero on driver acceptance).
- **Window unshare payload (`0x501`, `OSI_UNSHARE_WINDOW_REQ`, 20 bytes):** `OSI_ESCAPE_HEADER` + `uint32_t hwnd` (`+0x10`).
- **Modern WDDM Fallback (`src/nmasnt/wddm_capture.h`):** When `ExtEscape` returns `<= 0` on Vista/7/10/11 (WDDM), `UserModeShareTracker::handle_escape()` services `0x500`/`0x501` in user mode and captures shared windows via `PrintWindow(..., PW_RENDERFULLCONTENT)` / `BitBlt`.

---

## 2. `callto:` URI & `.cnf` Conference Shortcut Format (`msconf.dll`)

### `callto:` Grammar
```
callto:[//]<address>[+<key>=<value>...]
```
Recognized parameters (`src/msconf/callto_parser.h`):
- `type` — `ip` | `directory` | `phone` | `host` (case-insensitive)
- `displayName` — caller-friendly display name (appended as `+displayName=<name>` by `msconf.dll!NewMediaPhone` @ `0x6A606663`)
- `security` — `required` | `optional` | `none`

### `.cnf` INI Format (`OpenConfLink` / `NewMediaPhone`)
```ini
[ConferenceShortcut]
Address=192.168.1.42
ConfName=RetroLAN
RemoteConfName=RetroLAN
CallFlags=0
```

---

## 3. T.120 Multipoint Stack (TCP Port `1503`)

Implemented in `src/t120/t120_proto.cpp` and `src/t120/mcs_gcc.cpp`.

### Layer 1: RFC 1006 TPKT (4-byte framing)
| Byte | Field | Value |
|---:|---|---|
| 0 | Version | `0x03` |
| 1 | Reserved | `0x00` |
| 2–3 | Total Length | Big-endian `uint16` (includes 4-byte header) |

### Layer 2: ISO 8073 X.224 Class 0 TPDU
- **Connection Request (`CR`, `0xE0`):** `[LI=0x06][0xE0][DST-REF:2][SRC-REF:2][Class=0x00]`
- **Connection Confirm (`CC`, `0xD0`):** `[LI=0x06][0xD0][DST-REF:2][SRC-REF:2][Class=0x00]`
- **Data (`DT`, `0xF0`):** `[LI=0x02][0xF0][TPDU-NR/EOT (0x80=EOT)]` followed by MCS payload

### Layer 3: ITU T.125 MCS + T.124 GCC
- **Connect-Initial (`0x7F 0x65`, BER):** `callingDomainSelector`, `calledDomainSelector`, `upwardFlag`, `targetParameters`, `minimumParameters`, `maximumParameters`, and `userData` (carrying T.124 GCC ConnectData with object key `00 14 7C 00 01` = `{0.0.20.124.0.1}`).
- **Connect-Response (`0x7F 0x66`, BER):** `result` (`0` = `rt-successful`), `calledConnectId`, `domainParameters`, `userData`.
- **DomainMCSPDU `SendDataRequest` (`0x64`) / `SendDataIndication` (`0x68`, PER):**
  `[opcode:1][initiator - 1001 : uint16 BE][channelId : uint16 BE][priority(2b)<<6 | 0x30][length: 1 or 2 bytes][payload]`

### Layer 4: NetMeeting Chat PDU (`nmchat.dll`)
Carried inside MCS `SendDataRequest` / `SendDataIndication` on the joined Chat channel:
- `+0x00`: `uint32_t senderNodeId` (little-endian)
- `+0x04`: `uint32_t flags` (little-endian)
- `+0x08`: Null-terminated UTF-16LE message text

---

## 4. Internet Locator Service (ILS / LDAP, Port `1002` / `389`)

Compatible with Microsoft Site Server ILS and [FoxCouncil/VintageHive](https://github.com/FoxCouncil/VintageHive):
- Standard search filter: `(&(objectClass=rtPerson)(sappid=ms-netmeeting)(sprotid=h323))`
- Published attributes (`nm::t120::build_ils_ldap_attributes`): `objectClass=rtPerson`, `cn`, `rfc822Mailbox`, `givenName`, `surname`, `ipAddress`, `comment`, `sappid=ms-netmeeting`, `sprotid=h323`, `sprotmimetype=text/h323`, `smimetype=text/iuls`, `ilsa32833566` (in-call), `ilsa26214430` (audio), `ilsa26279966` (video).
