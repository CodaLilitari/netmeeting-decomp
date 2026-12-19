# NetMeeting 3.01 windows

These images show the rebuilt x86 Win32 program and DLLs running on an isolated Wine 10 desktop under Xvfb. All three use the built-in GDI drawings. The original files and their artwork stay outside this repository.

## Call window

![Rebuilt idle call window](screenshots/netmeeting-main.png)

The blank address box and participant list are intentional. The phone button opens **Place A Call** when no address is set. **Call → New Call** or **Ctrl+N** opens it directly. The book buttons offer local addresses. The previous always-visible protocol output is available under **View → Activity Log**. The audio button switches between people and the microphone and speaker checkboxes. **View → Status Bar** and **Always on Top** work independently.

![Place A Call with the Call button disabled until an address is entered](screenshots/netmeeting-call.png)

Use `127.0.0.1`, `localhost` or `callto:127.0.0.1+type=ip` for the existing WinSock loopback handshake. The demo exchanges TPKT, X.224 and MCS/GCC frames with a local peer. The two participant names are examples. Hang Up clears the list and updates all three captions. No external destination is dialed. The connection count represents the demo state after the handshake.

## Chat and Whiteboard

![Typed Chat message and two shapes drawn with Whiteboard](screenshots/netmeeting-chat-whiteboard.png)

- **Ctrl+T** opens Chat. The message editor supports Enter to send and Shift+Enter for a new line. Message display uses the local T.120 PDU encode/decode path. With the demo inactive, typed messages appear as local previews.
- **Ctrl+W** opens Whiteboard. The two-column toolbox supports pen, highlighter, line, hollow and filled rectangles and ellipses. The palette, four pen widths, scroll bars, Undo and Clear Page work locally. The highlighter draws an opaque yellow stroke.
- `conf.exe --applets` opens both applets at startup. Add `--demo` to run the loopback handshake and show sample content. Ordinary launches start with an empty document and transcript.

## Reference points and limits

The main window follows [Prentice Hall, 2001, figures 2.15–2.16](https://kahedu.edu.in/naac/C-3/Additional%20documents/E-content/2949.pdf#page=62). The 250 × 474 screenshot informed a 244 × 433 client area at 96 DPI. The title bar, borders, fonts and menu height follow the system theme. Measurements of the local 4.4.3399.0 dialog resource 1400 confirmed a 204 × 106 dialog-unit template. The [UNIKOM NetMeeting examples, pages 38–41](https://repository.unikom.ac.id/35282/1/1-Konsep%20Dasar%20Jaringan%20Komputer-Materi.pdf#page=41) show a 326 × 314 Chat and a 563 × 408 Whiteboard. The application uses those initial outer dimensions and resizes the controls.

This is a partial reconstruction. Full directory lookup, hosting, secure or remote calls, media capture, program sharing, file transfer and multi-user delivery remain unavailable. Audio checkboxes store UI state only. Some menu items, drawing tools, file operations and page controls remain unavailable. The additional Activity Log and explicit loopback indications are project-specific. Native Windows themes and high-DPI settings have not been tested.

## Optional original artwork

To use an existing local English 3.01 build, set `NETMEETING_ARTWORK_DIR` to the **directory of the originals** on a local fixed drive. Keep the rebuilt binaries in a separate directory. For example, from the rebuilt program's directory in PowerShell use

```powershell
$env:NETMEETING_ARTWORK_DIR = 'C:\LocalReferences\NetMeeting301'
.\conf.exe --applets
```

The host and each applet independently check the file name and SHA-256 on launch. Matching files are mapped as image resources and data only. The loader reads icons and bitmap strips in memory, with no installer, extraction cache or download. Unset the variable to return to the independent GDI drawings. Missing and mismatched files also fall back independently. **View → Activity Log** indicates which artwork the main window used.

| Original file | Resource use | Accepted SHA-256 |
| --- | --- | --- |
| `conf.exe` | Splash, main toolbar and icon | `56394e6f1598a92f392819dbf59386b0549d24ef8e08dcc6a42de59dd68e82e4` |
| `nmchat.dll` | Send button and icon | `3f808d069a6430d2b57538b7d414685ccc01b6b590c08a9539bc9c25ff5e2057` |
| `nmwb.dll` | Toolbox strip and icon | `bf7415a4943a15c4827514934bb001d86001dec47081181c360894ec48b345ea` |

## Verification

Build outside the checkout. On Linux with MinGW, CMake, Wine and Xvfb available, run

```bash
work=$(mktemp -d)
cmake -S . -B "$work/win" -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build "$work/win" -j2
cmake --build "$work/win" --target test_netmeeting_gui -j2
cmake -S . -B "$work/native" -GNinja
cmake --build "$work/native" -j2
ctest --test-dir "$work/native" --output-on-failure

export WINEPREFIX="$work/wine" WINEDEBUG=-all
unset NETMEETING_ARTWORK_DIR
timeout 90s xvfb-run -a wine64 "$work/win/test_netmeeting_gui.exe"
```

The GUI test starts its sibling rebuilt `conf.exe`, checks the idle state, panel switching, resize geometry, dialog cancellation, loopback call, participant count, Chat round trip and hang-up transitions. With a matching original host configured, add `--expect-artwork` to the test command. With mismatched files, run without that argument to check fallback.

On Wine 10 these checks passed with no configured artwork, with matching files, and with same-named mismatched files. A separate in-memory comparison found matching colored pixels on the splash, the Whiteboard launch button, the Chat send button and the pen icon with originals enabled. These samples do not establish full pixel parity.

## Module overview

![Architecture graph](screenshots/architecture-graph.png)

The architecture diagram is generated from [diagrams/architecture.dot](diagrams/architecture.dot) with Graphviz.
