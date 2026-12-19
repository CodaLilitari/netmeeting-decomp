# NetMeeting 3.01 screen checklist

The target is the English 4.4.3399.0 client. A checked action has been exercised in the rebuilt program. Open items still require work or evidence. [Screenshots and reproduction steps](SCREENSHOTS.md) identify the source material, artwork options and Wine test commands. [Resource notes](REVERSE_ENGINEERING.md) record the original identifiers.

| Screen | Checked in the rebuild | Still open |
| --- | --- | --- |
| First launch and Help → Artwork | ☑ Select built-in art or matching files, defer, remember, reset, recover from a missing companion | ☐ Native Windows verification. This is a project addition. |
| Idle call window | ☑ Address and applet controls, panel switching and resizing | ☐ Original artwork coverage, menus, tooltips and tab order across themes |
| Place A Call | ☑ Open by keyboard, cancel, place a local demo call | ☐ Directory, hosting and remote destinations |
| Connected window | ☑ Two participant rows, one connection, hang-up and applet caption changes | ☐ Live participants, audio, video, sharing and transfer |
| View → Data Only | ☑ Hide media controls and restore them | ☐ Confirm exact expanded geometry against the original |
| About Windows NetMeeting | ☑ Version, supported address and artwork state | ☐ Match the remaining product information where applicable |
| Meeting Properties | ☑ Active meeting name and local capabilities | ☐ Remote conference details and security states |
| Chat | ☑ Open, send locally, clear, resize and follow call state | ☐ Live delivery, save and print |
| Chat → Options | ☑ Sender fields, three message layouts, OK, Cancel and transcript retention | ☐ Cross-session preferences and exact preview metrics |
| Chat → Options → Fonts | ☑ Native dialog, draft preview and styled sent text after switching layouts | ☐ Incoming private traffic and exact original default fonts |
| About Chat | ☑ Dialog size, version and dismissal | ☐ Original text and spacing under native Windows themes |
| Whiteboard | ☑ Pen, geometric shapes, marker, swatches and width | ☐ Selection, eraser, editable text, file and page commands, multi-user drawing |

## Repeat the font and marker checks

1. Launch with `--built-in`. Press **Ctrl+T**, then open **View → Options**. Try each font button and cancel. A cancelled dialog should leave its preview unchanged.
2. Choose **Sent Messages**. Set a bold, underlined 14-point face in navy. Accept the font and Options. Send a short message, switch the wrapping option and check that the transcript retains the chosen style. Reopen Options and cancel a change.
3. Press **Ctrl+W** from the main window. Draw a dark pen stroke. Switch to the highlighter, draw across it, select a different swatch and width and draw again. Check that the pen remains visible. Switch back to Pen to check that its earlier settings return.

The gallery uses built-in artwork. The font example uses Wine 10 on an isolated 1024 × 800 Xvfb display with a 96 DPI Wine profile and DejaVu Sans installed. The initial system dialog can substitute an available font when the default MS Shell Dlg alias is absent from its list. The system supplies the common dialog and font list. Native Windows, high DPI and a pixel-by-pixel comparison remain open.
