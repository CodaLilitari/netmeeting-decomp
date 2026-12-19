# NetMeeting 3.01 screen checklist

[Windows regression results](SCREENSHOTS.md#windows-regression-results) cover the per-user artwork dialog and selected NetMeeting 3.01 controls on an isolated Windows 11 desktop. The screenshots use Wine 10. Native rendering and high DPI still require comparison.

The target is the English 4.4.3399.0 client. A checked action has been exercised in the rebuilt program. Open items still require work or evidence. [Screenshots and reproduction steps](SCREENSHOTS.md) identify the source material, artwork options and Wine test commands. [Resource notes](REVERSE_ENGINEERING.md) record the original identifiers.

| Screen | Checked in the rebuild | Still open |
| --- | --- | --- |
| First launch and Help → Artwork | ☑ Select built-in art or matching files, defer, remember, reset, recover from a missing companion | ☐ Native picker and matching-file recovery on Windows. This is a project addition. |
| Idle call window | ☑ Address and applet controls, panel switching and resizing | ☐ Original artwork coverage, menus, tooltips and tab order across themes |
| Place A Call | ☑ Open by keyboard, edit the To field, select from the book, cancel without changing the main address or confirm a local call | ☐ Hosting, additional transports and remote destinations |
| Find Someone | ☑ Main book, Call menu and nested book, prefix selection, F5 refresh, double-click, resize, empty history and active-call lockout | ☐ Directory services, actual address books, separate window and server management |
| Create SpeedDial | ☑ Enter a local address, save for the session and call it through Speed Dial | ☐ Desktop shortcuts, persistent entries and directory-server connections |
| Connected window | ☑ Two participant rows, one connection, hang-up and applet caption changes | ☐ Live participants, audio, video, sharing and transfer |
| View → Data Only | ☑ Hide media controls and restore them | ☐ Confirm exact expanded geometry against the original |
| About Windows NetMeeting | ☑ Version, supported address and artwork state | ☐ Match the remaining product information where applicable |
| Meeting Properties | ☑ Active meeting name and local capabilities | ☐ Remote conference details and security states |
| Chat | ☑ Open, send locally, clear, resize and follow call state | ☐ Live delivery, save and print |
| Chat → Options | ☑ Sender fields, three message layouts, OK, Cancel and transcript retention | ☐ Cross-session preferences and exact preview metrics |
| Chat → Options → Fonts | ☑ Native dialog, draft preview and styled sent text after switching layouts | ☐ Incoming private traffic and exact original default fonts |
| About Chat | ☑ Dialog size, version and dismissal | ☐ Original text and spacing under native Windows themes |
| Whiteboard canvas | ☑ Pen, shapes, highlighter, width, palette, resizing, scroll offsets and toolbar and status bar toggles | ☐ File and page commands, zoom and shared drawing |
| Whiteboard selection and eraser | ☑ Hollow borders, Ctrl-click, drag selection and movement, individual erasure, Delete and Undelete | ☐ Original handle appearance, exact hit tolerances, copying objects and any additional selection gestures |
| Whiteboard text | ☑ Create, reopen, change and cancel drafts, multiline text, native font and color effects | ☐ Exact editor geometry and original default fonts, text interchange and international input |

## Repeat the Whiteboard checks

1. Open **Ctrl+W**. Draw a hollow rectangle. Choose **Text**, click inside it, type two lines and press **Ctrl+Enter**. Reopen that text, type a change and cancel with **Esc**. The committed text should remain.
2. Use **Selector** on the border. Ctrl-click the text and drag the border. Both objects should move. Choose **Eraser** and click only the border. The label should remain. Press **Ctrl+Z** to recover the border.
3. Select all, press **Delete** and restore with **Ctrl+Z**. Hide and show the toolbar, scroll and resize. Click the label again with **Text** to check the editing position.

## Repeat the offline directory checks

1. Press **Ctrl+N**, then click the book in **Place A Call**. Type `Dark`, press **F5**, resize **Find Someone** and double-click the highlighted row. Check **To** and **Using**, then cancel. The main address must stay unchanged.
2. Open **Call → Directory**. A prefix with no match must disable **Call**. Select **History**, then return to the offline examples and select **Darkahn**. Confirm the call and check the participant list. Reopening the directory during the call must leave **Call** disabled.
3. Hang up and use **Call → Create SpeedDial**. Accept `127.0.0.1` with **Network** selected. Reopen the directory and press Enter to use the saved shortcut.

## Repeat the font and marker checks

1. Launch with `--built-in`. Press **Ctrl+T**, then open **View → Options**. Try each font button and cancel. A cancelled dialog should leave its preview unchanged.
2. Choose **Sent Messages**. Set a bold, underlined 14-point face in navy. Accept the font and Options. Send a short message, switch the wrapping option and check that the transcript retains the chosen style. Reopen Options and cancel a change.
3. Press **Ctrl+W** from the main window. Draw a dark pen stroke. Switch to the highlighter, draw across it, select a different swatch and width and draw again. Check that the pen remains visible. Switch back to Pen to check that its earlier settings return.

The gallery uses built-in artwork. The font example uses Wine 10 on an isolated 1024 × 800 Xvfb display with a 96 DPI Wine profile and DejaVu Sans installed. The initial system dialog can substitute an available font when the default MS Shell Dlg alias is absent from its list. The system supplies the common dialog and font list. Native Windows rendering, high DPI and a pixel-by-pixel comparison remain open.
