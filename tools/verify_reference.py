#!/usr/bin/env python3
"""Verify unmodified NetMeeting 3.01 (NM30.EXE) reference archive and extracted files."""
import hashlib
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NM30 = os.path.join(ROOT, "reference", "downloads", "NM30.EXE")
EXTRACTED = os.path.join(ROOT, "reference", "extracted", "nm30")

EXPECTED_SHA1 = "ede6210a5eb75432c7623288e367e4e02468dc14"
EXPECTED_SHA256 = "d8bfd9f1f8d7be6130848fb8a162838bfc5d0cf43c7013e4ef129aaf2051ad0c"

REQUIRED_MODULES = [
    "conf.exe", "cb32.exe", "wb32.exe", "mnmsrvc.exe", "nmpgmgrp.exe",
    "nmcom.dll", "confmrsl.dll", "msconf.dll", "mst120.dll", "mst123.dll",
    "nmchat.dll", "nmwb.dll", "nmoldwb.dll", "nmft.dll", "nmas.nt",
    "nmasnt.dll", "mnmdd.dll", "mnmdd.sys", "callcont.dll", "h323cc.dll",
    "nac.dll", "rrcm.dll", "ils.dll", "nmmkcert.dll", "dcap32.nt",
]

def main() -> int:
    if not os.path.isfile(NM30):
        print(f"MISSING: {NM30}")
        print("Place unmodified NM30.EXE (NetMeeting 3.01, 4.4.3399.0) there and extract with cabextract.")
        return 1
    data = open(NM30, "rb").read()
    sha1 = hashlib.sha1(data).hexdigest()
    sha256 = hashlib.sha256(data).hexdigest()
    ok = (sha1 == EXPECTED_SHA1 and sha256 == EXPECTED_SHA256)
    print(f"NM30.EXE: bytes={len(data)} sha1={sha1} sha256={sha256} match={ok}")
    if not ok:
        return 2
    missing = [m for m in REQUIRED_MODULES if not os.path.isfile(os.path.join(EXTRACTED, m))]
    if missing:
        print(f"Missing extracted modules ({len(missing)}): {', '.join(missing)}")
        return 3
    print(f"All {len(REQUIRED_MODULES)} core NetMeeting 3.01 reference modules verified.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
