#!/usr/bin/env python3
"""PE + Capstone x86 disassembly helper for NetMeeting 3.01 reverse engineering."""
import argparse
import os
import re
import struct
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

def inspect(path: str, va_start: int | None, count: int) -> None:
    pe = pefile.PE(path, fast_load=False)
    base = pe.OPTIONAL_HEADER.ImageBase
    imp_map = {}
    for d in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        dll = d.dll.decode("ascii", "replace")
        for imp in d.imports:
            name = imp.name.decode("ascii", "replace") if imp.name else f"ord_{imp.ordinal}"
            imp_map[imp.address] = f"{dll}!{name}"
    exp_map = {}
    if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
        for s in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            exp_map[base + s.address] = s.name.decode("ascii", "replace") if s.name else f"ord_{s.ordinal}"

    img = pe.get_memory_mapped_image()
    start = va_start if va_start is not None else (base + pe.OPTIONAL_HEADER.AddressOfEntryPoint)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    print(f"; {os.path.basename(path)} base=0x{base:08X} start=0x{start:08X}")
    n = 0
    for insn in md.disasm(img[start - base : start - base + count * 10], start):
        if insn.address in exp_map:
            print(f"; >>> EXPORT {exp_map[insn.address]} <<<")
        notes = []
        for m in re.finditer(r"0x([0-9a-fA-F]+)", insn.op_str):
            addr = int(m.group(1), 16)
            if addr in imp_map:
                notes.append(imp_map[addr])
            elif base <= addr < base + len(img):
                off = addr - base
                end = off
                while end < len(img) and 0x20 <= img[end] < 0x7F and end - off < 80:
                    end += 1
                if end - off >= 4 and end < len(img) and img[end] == 0:
                    notes.append('"' + img[off:end].decode("ascii") + '"')
                elif insn.mnemonic in ("push", "mov", "lea") and off + 16 <= len(img):
                    d1, d2, d3 = struct.unpack_from("<IHH", img, off)
                    d4 = img[off + 8 : off + 16]
                    notes.append(
                        f"GUID?={{{d1:08X}-{d2:04X}-{d3:04X}-{d4[0]:02X}{d4[1]:02X}-"
                        + "".join(f"{b:02X}" for b in d4[2:]) + "}"
                    )
        cmt = f" ; {' | '.join(notes)}" if notes else ""
        print(f"  0x{insn.address:08X}: {insn.mnemonic:8s} {insn.op_str:32s}{cmt}")
        n += 1
        if n >= count:
            break

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("pe_path")
    ap.add_argument("--va", type=lambda x: int(x, 0), default=None)
    ap.add_argument("--count", type=int, default=80)
    args = ap.parse_args()
    inspect(args.pe_path, args.va, args.count)
