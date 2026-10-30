#!/usr/bin/env python3

###
# Rewrites r2-relative small data accesses in a linked ELF to be r13-relative.
#
# Samurai Jack was linked with SN Systems' linker, which places .sdata2 inside
# the r13 small data window and never uses r2 as a base register. mwld always
# addresses .sdata2 through r2 (_SDA2_BASE_), so after linking, every D-form
# load/store/addi whose base register is r2 is rewritten to use r13 with the
# displacement adjusted by (_SDA2_BASE_ - _SDA_BASE_).
#
# The original DOL contains no r2-based accesses at all, so this rewrite cannot
# touch an instruction that was meant to use r2.
#
# Relocatable files (e.g. partially linked REL modules) are left untouched.
#
# Usage:
#   python3 tools/sda_fixup.py build/GAMEID/main.elf
###

import argparse
import struct
import sys
from typing import List, Tuple

ET_EXEC = 2
SHT_PROGBITS = 1
SHF_EXECINSTR = 0x4

# addi, then lwz through stfdu (all D-form with rA in bits 11-15)
D_FORM_OPCODES = {14, *range(32, 56)}

R2 = 2
R13 = 13


def read_string(data: bytes, offset: int) -> str:
    return data[offset : data.index(b"\0", offset)].decode()


def read_sections(data: bytes) -> List[Tuple[str, int, int, int, int, int]]:
    e_shoff = struct.unpack_from(">I", data, 0x20)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from(">HHH", data, 0x2E)
    headers = [
        struct.unpack_from(">6I", data, e_shoff + i * e_shentsize)
        for i in range(e_shnum)
    ]
    shstrtab_offset = headers[e_shstrndx][4]
    return [
        (read_string(data, shstrtab_offset + sh_name), *rest)
        for sh_name, *rest in headers
    ]


def sda_base(sections, name: str) -> int:
    # mwld places _SDA_BASE_/_SDA2_BASE_ 0x8000 past the start of .sdata/.sdata2,
    # but does not emit either symbol into the linked ELF.
    for sh_name, _, _, sh_addr, _, _ in sections:
        if sh_name == name:
            return sh_addr + 0x8000
    sys.exit(f"missing section {name}")


def fixup(path: str) -> int:
    with open(path, "rb") as f:
        data = bytearray(f.read())

    if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 2:
        sys.exit(f"{path}: not a 32-bit big-endian ELF")
    if struct.unpack_from(">H", data, 0x10)[0] != ET_EXEC:
        return 0

    sections = read_sections(data)
    delta = sda_base(sections, ".sdata2") - sda_base(sections, ".sdata")

    count = 0
    for _, sh_type, sh_flags, sh_addr, sh_offset, sh_size in sections:
        if sh_type != SHT_PROGBITS or not sh_flags & SHF_EXECINSTR:
            continue
        for pos in range(sh_offset, sh_offset + sh_size, 4):
            ins = struct.unpack_from(">I", data, pos)[0]
            if ins >> 26 not in D_FORM_OPCODES or (ins >> 16) & 0x1F != R2:
                continue
            disp = (ins & 0xFFFF) - ((ins & 0x8000) << 1) + delta
            if not -0x8000 <= disp < 0x8000:
                addr = sh_addr + pos - sh_offset
                sys.exit(f"{path}: {addr:#010X}: displacement {disp:#x} out of range")
            ins = (ins & 0xFFE00000) | (R13 << 16) | (disp & 0xFFFF)
            struct.pack_into(">I", data, pos, ins)
            count += 1

    with open(path, "wb") as f:
        f.write(data)
    return count


def main() -> None:
    parser = argparse.ArgumentParser(
        description="""Rewrite r2-relative small data accesses to be r13-relative"""
    )
    parser.add_argument(
        "elf_file",
        help="""Linked ELF file (modified in place)""",
    )
    args = parser.parse_args()

    fixup(args.elf_file)


if __name__ == "__main__":
    main()
