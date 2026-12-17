# NetMeeting 3.01 Screenshots & Visual Gallery

All screenshots below are **live captures of our clean-room rebuilt Win32 x86 binaries** compiled with `i686-w64-mingw32-g++` (statically linked with `-static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic`) and executed natively under Wine 10 (`wine64 explorer /desktop=...`) on a headless Xvfb display. No original Microsoft icons, bitmaps, sounds, or binaries are used.

---

## 1. Main Call Window (`conf.exe --demo`)

![NetMeeting 3.01 Main Call Window](screenshots/netmeeting-main.png)

**What is running live in this screenshot:**
- `conf.exe` registers `CLSID_NmManager` (`{068B0700-718C-11D0-8B1A-00A0C91BC90E}`) as a COM `LocalServer32` exposing `IInternalConfExe`.
- `--demo` spawns a real localhost WinSock2 TCP server and executes an end-to-end **ITU-T T.120 conference join**:
  1. RFC 1006 TPKT framing (`version=3`)
  2. ISO 8073 X.224 `CR` -> `CC` connection handshake
  3. T.125 MCS `Connect-Initial` -> `Connect-Response` carrying T.124 GCC (`{0.0.20.124.0.1}`) `ConferenceCreateRequest` for room `RetroLAN`
- Populates the remote video panel (GDI H.263 QCIF placeholder + audio VU meter), Participants `ListView`, protocol log (`[T.120]` + `[ILS]` `rtPerson` filter), and status bar.

---

## 2. Live T.120 Chat (`nmchat.dll`) & T.126 Whiteboard (`nmwb.dll`) Applets

![NetMeeting 3.01 with Live Chat and T.126 Whiteboard Applets](screenshots/netmeeting-chat-whiteboard.png)

**What is running live in this screenshot:**
- `conf.exe --demo --applets` dynamically loads our rebuilt **`nmchat.dll`** (`@1 CreateAppletLoaderInterface`) and **`nmwb.dll`** (`@1 CreateAppletLoaderInterface`) via `LoadLibraryA` / `GetProcAddress` and invokes `IAppletLoader::AppletInvoke`.
- **`Chat - NetMeeting 3.01` (`nmchat.dll`):** Seeds its transcript by encoding and decoding genuine UTF-16LE NetMeeting T.120 Chat PDUs (`encode_nm_chat_pdu` / `decode_nm_chat_pdu`), complete with `&File` / `&Edit` / `&View` menus, `Message:` input, `Send to:` recipient selector, and MCS Channel status bar.
- **`Whiteboard - NetMeeting 3.01` (`nmwb.dll`):** Interactive classic Win32 GDI vector whiteboard with 7 left-rail tools (`Sel`, `Pen`, `HiL`, `Line`, `Rect`, `Oval`, `Text`), 8 color swatches, freehand mouse drawing, `Page 1 of 1` footer, and an original architectural vector diagram.

---

## 3. Clean-Room Module & Export Parity Architecture

![NetMeeting 3.01 Clean-Room Architecture Graph](screenshots/architecture-graph.png)

Generated reproducibly from [diagrams/architecture.dot](diagrams/architecture.dot) via Graphviz (`dot -Tpng -Gdpi=150`), showing all **16 standalone Win32 binaries** (5 EXEs + 11 DLLs, **50/50 exact ordinal+name export parity**) and the WDDM user-mode `nmasnt.dll` modernization seam replacing legacy ring-0 `mnmdd.sys`.

---

## Reproducing Captures Locally (Linux + Wine + Xvfb)

```bash
# 1. Cross-compile standalone Win32 binaries
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32

# 2. Capture live Win32 windows under headless Xvfb + Wine 10
Xvfb :97 -screen 0 1070x668x24 -ac -noreset &
(cd build-win32 && DISPLAY=:97 WINEDEBUG=-all wine64 explorer /desktop=Win32,1070x668 conf.exe --demo --applets) &
sleep 5
ffmpeg -y -f x11grab -draw_mouse 0 -video_size 1070x668 -i :97 -vframes 1 docs/screenshots/netmeeting-chat-whiteboard.png

# 3. Regenerate the architecture graph
dot -Tpng -Gdpi=150 docs/diagrams/architecture.dot -o docs/screenshots/architecture-graph.png
```
