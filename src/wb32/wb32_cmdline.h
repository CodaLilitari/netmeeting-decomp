#pragma once

#include "nm_guids.h"

// Pure command-line parser extracted from wb32.exe @ 0x004013A1..0x00401454.
// Exact original algorithm:
//   1. Scan GetCommandLineA() skipping up to 2 '"' characters (the quoted exe path),
//      then advance 1 character past the delimiter space.
//   2. Default applet is NM_APPID_T126_WHITEBOARD (2).
//   3. If the remaining argument starts with "- " (0x2D, 0x20), switch to
//      NM_APPID_OLD_WHITEBOARD (3) and advance past "- ".
//   4. The remaining string (if non-empty) is passed as the BSTR filename.

struct Wb32ParsedArgs {
    NM_APPID appletId;
    const char *fileArg; // points into cmdLine, or "" if no file argument
};

inline Wb32ParsedArgs wb32_parse_cmdline(const char *cmdLine) {
    Wb32ParsedArgs out{NM_APPID_T126_WHITEBOARD, ""};
    if (!cmdLine) {
        return out;
    }

    const char *p = cmdLine;
    int quotes = 0;
    while (*p != '\0') {
        if (*p == '"') {
            ++quotes;
        }
        ++p;
        if (quotes == 2) {
            break;
        }
    }
    // Original unconditionally calls CharNextA(eax) once more (skips trailing space
    // after closing quote, or stays on '\0' if string ended).
    if (*p != '\0') {
        ++p;
    }

    if (*p != '\0') {
        if (p[0] == '-' && p[1] == ' ') {
            out.appletId = NM_APPID_OLD_WHITEBOARD;
            p += 2;
        }
        out.fileArg = p;
    }
    return out;
}
