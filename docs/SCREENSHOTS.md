# NetMeeting 3.01 windows

These captures show the rebuilt x86 Win32 program and DLLs running on an isolated Wine 10 desktop under Xvfb. They use the built-in GDI drawings. The original files and their artwork stay outside this repository.

## First launch

![First-launch artwork selection with the built-in option focused](screenshots/netmeeting-setup.png)

Start the rebuilt `conf.exe` without arguments. The first launch offers three choices.

1. **Use built-in artwork** (Alt+I) starts immediately with the independent drawings.
2. For original art, click **Browse** or paste the full path to the **original** English 3.01 `conf.exe` on a local fixed drive. Choose **Use selected artwork** (Alt+U). The same directory must contain matching `nmchat.dll` and `nmwb.dll`. The client checks all three files before saving the choice.
3. **Decide later** starts with the built-in drawings and asks again next time.

**Remember my choice on this PC** saves a path or a built-in preference in the current Windows user profile. **Help → Artwork** changes it for the next ordinary launch. Choose **Reset and ask on next launch** to bring the question back next time. Missing or changed originals prompt for another choice. Keep your originals available while using the program because Chat and Whiteboard read their own files when they open.

## Call window

![Rebuilt idle call window](screenshots/netmeeting-main.png)

The blank address box and participant list are intentional. The phone button opens **Place A Call** when no address is set. **Call → New Call** or **Ctrl+N** opens it directly. The book buttons open **Find Someone**. The previous always-visible protocol output is available under **View → Activity Log**. The audio button switches between people and the microphone and speaker checkboxes. **View → Status Bar** and **Always on Top** work independently.

![Place A Call with the Call button disabled until an address is entered](screenshots/netmeeting-call.png)

Use `127.0.0.1`, `localhost` or `callto:127.0.0.1+type=ip` for the existing WinSock loopback handshake. The demo exchanges TPKT, X.224 and MCS/GCC frames with a local peer. The two participant names are examples. Hang Up clears the list and updates all three captions. No external destination is dialed. The connection count represents the demo state after the handshake.

### Find Someone and Create SpeedDial

![Find Someone with an offline contact selected](screenshots/netmeeting-directory.png)

Click the book beside the main address bar or choose **Call → Directory**. Type a name prefix, choose a row and click **Call**, press **Enter** or double-click the row. **F5** refreshes the local list. An unmatched prefix disables **Call**. While connected, you can browse without starting another call.

| Selected from Place A Call | After confirming the call | Create SpeedDial |
| --- | --- | --- |
| ![To and Using set after a directory choice](screenshots/netmeeting-call-from-directory.png) | ![Local participants and connection count](screenshots/netmeeting-directory-call.png) | ![A session shortcut for the local address](screenshots/netmeeting-speeddial.png) |

From **Ctrl+N → Place A Call**, the book returns a draft address and selects **Network**. Confirm with **Call** or press **Esc** to leave the main address unchanged. The two example rows are aliases for the same local demonstration. The participant names remain the demo names.

**Call → Create SpeedDial** adds a local address to **Speed Dial** for this session. Reopen the book to use it. **History** stays empty because this client accepts no incoming calls. There is no operating-system address book access, online search, desktop shortcut or file storage. The directory uses a modal window. The [resource notes](REVERSE_ENGINEERING.md#directory-and-call-controls-in-english-4433990) identify original controls and implementation choices.

### Additional views

| View → Data Only | Help → About Windows NetMeeting | Call → Meeting Properties |
| --- | --- | --- |
| ![Participant list in place of the media pane](screenshots/netmeeting-data.png) | ![About dialog with the loopback address](screenshots/netmeeting-about.png) | ![Active RetroLAN meeting and available local tools](screenshots/netmeeting-properties.png) |

**Data Only** hides audio and video controls and expands the list or log into that space. The command toggles back to the full view. It does not change the security of a call. **About** identifies the main window artwork and displays the only supported address, 127.0.0.1. **Meeting Properties** becomes available during a call and reports the decoded conference name.

## Chat and Whiteboard

![Typed Chat message and two shapes drawn with Whiteboard](screenshots/netmeeting-chat-whiteboard.png)

- **Ctrl+T** opens Chat. The message editor supports Enter to send and Shift+Enter for a new line. Message display uses the local T.120 PDU encode/decode path. With the demo inactive, typed messages appear as local previews.
- **Ctrl+W** opens Whiteboard. The two-column toolbox supports pen, highlighter, line, hollow and filled rectangles and ellipses. The palette, four pen widths, scroll bars, Undelete and Clear Page work locally. The highlighter starts in yellow. The width buttons and color swatches change the selected tool. Switching between marker and pen restores each tool’s settings. A GDI mask preserves dark pen strokes under a highlight.
- `conf.exe --applets` opens both applets at startup. Add `--demo` to run the loopback handshake and show sample content. Ordinary launches start with an empty document and transcript.

![Two marker colors and widths crossing dark pen strokes](screenshots/netmeeting-whiteboard-highlight.png)

### Whiteboard object editing

Press **Ctrl+W** in NetMeeting. Choose a drawing tool from the two-column toolbox or the **Tools** menu. Draw a rectangle around a label to try these controls.

| Move a group | Erase one object |
| --- | --- |
| ![Selected text, line and frame after moving together](screenshots/netmeeting-whiteboard-selected.png) | ![Only the line removed with the eraser](screenshots/netmeeting-whiteboard-erased.png) |

- **Selector** moves drawings and text. Click the border of a hollow shape. Hold **Ctrl** and click to add or remove an object from the selection. Drag from empty paper to enclose several objects, or press **Ctrl+A** to select all. Drag a selected object to move the group. Press **Esc** to cancel a drag.
- **Eraser** removes the object you click. **Delete** removes the selection. **Edit → Undelete** or **Ctrl+Z** restores the last deletion. This build restores a group or cleared page in one step.
- **Edit → Bring to Front** and **Send to Back** change which object is on top. The right-click menu also offers these commands. **View → Tool Bar** and **Status Bar** independently change the space available for the page.

| Change a label | Finish editing |
| --- | --- |
| ![Reopening an existing text object for editing](screenshots/netmeeting-whiteboard-editing.png) | ![Updated text after restoring the line](screenshots/netmeeting-whiteboard-edited.png) |

Choose **Text**, then click blank paper to type or click existing text to edit it. **Enter** adds a line. **Ctrl+Enter**, another click on the paper or selecting a new tool commits the block. **Esc** cancels the draft. **Tools → Font** sets the face, size, style and color for the block. Text uses a native Windows edit control. Clipboard commands apply inside that editor. Copying shapes, grabbing the desktop, file operations, multiple pages and remote drawing remain unavailable.

The pictures use built-in artwork and 16-point bold DejaVu Sans. See [the 3.01 menu and help evidence](REVERSE_ENGINEERING.md#whiteboard-objects-in-english-4433990) for the original commands and reconstruction choices.

### Chat display controls

| Chat → View → Options | Chat → Help → About Chat |
| --- | --- |
| ![Information display and three message formats](screenshots/netmeeting-chat-options.png) | ![Chat version and local preview information](screenshots/netmeeting-chat-about.png) |

**Options** controls the sender name, local date and time shown on new messages. Pick a single line with horizontal scrolling, wrapping next to the information, or wrapping below it. **OK** keeps the transcript and applies the new choices for this Chat window. **Cancel** leaves the current settings alone. The four font buttons open the system Font dialog. Each preview shows the chosen face, size and effects. Large faces shrink to fit the preview field.

| Chat → Options → Sent Messages | After accepting both dialogs |
| --- | --- |
| ![Selecting a bold navy underlined font](screenshots/netmeeting-chat-font.png) | ![Local sent message with its selected font](screenshots/netmeeting-chat-font-sample.png) |

Font changes apply to existing and new messages of the same category. Name, date and time changes affect new messages. The local applet has sent and private sent previews and an optional demo greeting. There is no incoming private chat stream. If Windows Rich Edit is unavailable, Chat uses plain text and disables the font buttons. See [resource evidence](REVERSE_ENGINEERING.md#chat-and-whiteboard-controls-in-english-4433990) and the [screen checklist](GUI_PARITY.md).

The 3.01 `nmchat.dll` resource table identifies **Options** as dialog 108 (274 × 279 dialog units) and **About Chat** as dialog 103 (210 × 81). The original format previews reference icon groups 237, 236 and 235 in order. **About Chat** references icon 105. The original `nmchat.chm` topics `conf_chat_info_display_option.htm` and `conf_chat_msg_format_option.htm` describe the settings and the horizontal scroll bar. Native edit controls and a local clock provide this implementation's display behavior.

## Reference points and limits

The main window follows [Prentice Hall, 2001, figures 2.15–2.16](https://kahedu.edu.in/naac/C-3/Additional%20documents/E-content/2949.pdf#page=62). The 250 × 474 screenshot informed a 244 × 433 client area at 96 DPI. The title bar, borders, fonts and menu height follow the system theme. Measurements of the local 4.4.3399.0 dialog resource 1400 confirmed a 204 × 106 dialog-unit template. The [UNIKOM NetMeeting examples, pages 38–41](https://repository.unikom.ac.id/35282/1/1-Konsep%20Dasar%20Jaringan%20Komputer-Materi.pdf#page=41) show a 326 × 314 Chat and a 563 × 408 Whiteboard. The application uses those initial outer dimensions and resizes the controls.

The original 3.01 `conf.exe` dialogs 152 and 143 establish the About and Meeting Properties layouts at 236 × 158 and 228 × 211 dialog units. About uses icon group 2 and endpoint control 1018. Meeting Properties uses group 90 and meeting-name control 1177. Their wording reflects this implementation's local-only behavior. The bundled `conf.chm` topics `conf_call_find_ip.htm` and `conf_change_securitysett.htm` describe the address display and the Data Only command. The precise layout after switching to Data Only is inferred.

This is a partial reconstruction. Remote directory lookup, hosting, secure or remote calls, media capture, program sharing, file transfer and multi-user delivery remain unavailable. Audio checkboxes store UI state only. Some menu items, drawing tools, file operations and page controls remain unavailable. The additional artwork chooser, Activity Log and explicit loopback indications are project-specific. Native Windows themes and high-DPI settings have not been tested.

## Launch overrides and original files

Launch with `--built-in` to force independent drawings once without changing saved settings. Command-line launches including `--demo`, `--applets` and COM activation skip interactive setup and saved settings. **Help → Artwork** remains available.

For explicit control, set `NETMEETING_ARTWORK_DIR` to the **directory of the originals** on a local fixed drive. Keep the rebuilt binaries in a separate directory. For example, from the rebuilt program's directory in PowerShell use

```powershell
$env:NETMEETING_ARTWORK_DIR = 'C:\LocalReferences\NetMeeting301'
.\conf.exe --applets
```

The host and each applet independently check the file name and SHA-256 on launch. Matching files are mapped as image resources and data only. The loader reads icons and bitmap strips in memory, with no installer, extraction cache or download. The variable takes priority over the saved choice. Unset it for ordinary startup. Missing and mismatched files fall back independently when using this override. **View → Activity Log** indicates which artwork the main window used.

| Original file | Resource use | Accepted SHA-256 |
| --- | --- | --- |
| `conf.exe` | Splash, main toolbar, dialog icons and Find Someone toolbar | `56394e6f1598a92f392819dbf59386b0549d24ef8e08dcc6a42de59dd68e82e4` |
| `nmchat.dll` | Send button, Chat icon and message-format previews | `3f808d069a6430d2b57538b7d414685ccc01b6b590c08a9539bc9c25ff5e2057` |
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

The portable `test_wb_geometry` checks line endpoints, zero-length segments, filled and hollow shapes, reversed drawing direction and selection bounds. The Win32 fixture also enters and revises Whiteboard text, resizes the window, moves multiple objects, erases and restores an outline, and checks text positions after scrolling with the toolbar hidden. These additions were exercised under Wine 10 on an isolated 1024 × 800 desktop at 96 DPI.

The GUI test starts its sibling rebuilt `conf.exe`, checks the idle state, panel switching, resize geometry, Data Only, About, nested directory selection and cancellation, search, refresh, directory resizing, session SpeedDial, in-call lockout, Meeting Properties, loopback call, participant count, Chat round trip, Chat Options, opening and cancelling all four system font dialogs when available, transcript retention, cancellation, About Chat and hang-up transitions. With a matching original host configured, add `--expect-artwork` to the test command. With mismatched files, run without that argument to check fallback.

In a separate Wine 10 run with built-in art (1024 x 800, 96 DPI), Ctrl+N opened the call form. A name prefix, F5, mouse resizing and a double-click selected a local entry. Enter confirmed the form. After hanging up, Alt+C then S created a SpeedDial and Alt+C then D opened the list. Enter started the second local call. Both the call form and the shortcut editor rejected an example.invalid address and returned to idle after cancellation.

On Wine 10 these checks passed with no configured artwork, with matching files, and with same-named mismatched files. A separate Wine run tested direct file-path entry, mismatched and matching originals, saved choices across launches, the built-in override, menu changes and Decide later. Removing only the test copy of nmwb.dll reopened setup and named the missing file on retry. Restoring it allowed the same dialog to accept the selection. The recovered choice persisted across restart. Reset returned to a blank first launch. These runs used direct path entry. An in-memory comparison found matching colored pixels on the splash, the Whiteboard launch button, the Chat send button and the pen icon with originals enabled. These samples do not establish full pixel parity.

## Module overview

![Architecture graph](screenshots/architecture-graph.png)

The architecture diagram is generated from [diagrams/architecture.dot](diagrams/architecture.dot) with Graphviz.

### Artwork setup regression test

Build the optional Win32 target `test_art_setup` and run `test_art_setup.exe` on an isolated desktop. It uses a temporary test preference and a simulated source to exercise the real dialog, including deferred setup, one-session use, mismatch handling, saved choices, default focus, cancellation, missing files and reset. It does not open the system picker or verify original image decoding.

## Windows regression results

The MinGW-w64 x86 tests passed on isolated desktops in Windows 11 Pro build 26300 and Wine 10. Windows reported 96 logical DPI. Run the optional `test_art_setup` target's executable there to check the per-user dialog with simulated files. On Windows the original test binary returned error 740 before launch. Its new MinGW manifest requests the caller's existing privileges (`asInvoker`), and the test passed without elevation.

**NetMeeting 3.01**

The [NetMeeting GUI fixture](../tests/test_netmeeting_gui.cpp) ran the rebuilt host, Chat and Whiteboard with built-in drawings. It verified panel changes, window resizing, directory selection, draft cancellation, local calls, participant counts, applet captions, Meeting Properties, hang-up and a session SpeedDial. No system address book or remote host was involved.

Build `test_netmeeting_gui` and run `test_netmeeting_gui.exe` beside the rebuilt host and applets with `NETMEETING_ARTWORK_DIR` unset. The test starts the host on the same desktop as the fixture.

The expanded `test_netmeeting_gui.exe` also passed on Windows 11 with built-in artwork. Whiteboard checks included resizing, editing text, moving selected objects, erasing one outline while preserving the other object, Undelete and hit testing after hiding the toolbar and scrolling.

These checks drive controls with window messages. The gallery still shows Wine. A native visual comparison, physical keyboard and mouse tests, the system file picker and high DPI remain open.
