#!/usr/bin/env python3
"""Verify exact ordinal + name PE export-table parity for all rebuilt NetMeeting 3.01 DLLs."""
import os
import sys
import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REF_DIR = os.path.join(ROOT, "reference", "extracted", "nm30")
BUILD_DIR = os.path.join(ROOT, "build-win32")

DLLS = [
    "nmasnt.dll",
    "nmmkcert.dll",
    "msconf.dll",
    "nmcom.dll",
    "nmchat.dll",
    "nmwb.dll",
    "nmft.dll",
    "nmoldwb.dll",
    "mst120.dll",
    "mst123.dll",
    "ils.dll",
]

def main() -> int:
    total = 0
    for dll in DLLS:
        ref = pefile.PE(os.path.join(REF_DIR, dll), fast_load=False)
        our = pefile.PE(os.path.join(BUILD_DIR, dll), fast_load=False)
        ref_exp = sorted((s.ordinal, s.name.decode()) for s in ref.DIRECTORY_ENTRY_EXPORT.symbols)
        our_exp = sorted((s.ordinal, s.name.decode()) for s in our.DIRECTORY_ENTRY_EXPORT.symbols)
        if ref_exp != our_exp:
            print(f"[FAIL] {dll}:\n  REF={ref_exp}\n  OUR={our_exp}")
            return 1
        print(f"[PASS] {dll:15s}: {len(our_exp):2d}/{len(ref_exp):2d} exact ordinal+name exports")
        total += len(our_exp)
    print(f"ALL {len(DLLS)} NetMeeting DLLs verified ({total}/{total} exports match 100%).")
    return 0

if __name__ == "__main__":
    sys.exit(main())
