#!/usr/bin/env python3

###
# Makes an mwcc object link under mwld the way it did under SN Systems' linker,
# which Samurai Jack was linked with. The code and data are unchanged.
#
# 1. SN's linker never dead-strips: unused SDK functions, and static helpers that
#    mwcc inlined everywhere but still emitted, are all present in the original
#    DOL. This sets the "force active" flag on every symbol in the .comment
#    section, which is equivalent to compiling with `#pragma force_active on`.
#    Setting the flag on section symbols keeps whole sections.
#    See docs/comment_section.md for the .comment format.
#
# 2. SN's linker does not merge the statics of inline functions: e.g. the
#    constants of the inline sqrtf() in math.h (`_half$localstatic0$sqrtf__Ff`)
#    exist once per object that uses it. mwld keeps only the first definition of
#    these weak symbols, so they are made local. Other weak symbols are left alone.
#
# 3. ProDG 3.5 objects (Bink) contain every standard section even when empty,
#    including .sbss2, which mwld rejects without an output section for it.
#    Empty .sbss2 sections are turned into unnamed SHT_NULL sections, which mwld ignores.
#
# 4. SN's linker merged .ctors and .dtors into one DOL section, which this project calls
#    .ctorsdtors. A GCC object's .ctors is renamed to it so that its entries land at the
#    unit's slot. (.dtors entries can't be placed this way yet: one unit can only own one
#    range of the section.)
#
# Usage:
#   python3 tools/mw_object_fixup.py build/GAMEID/src/file.o
###

import argparse
import struct
import sys
from typing import List, Tuple

SHT_NULL = 0
SHT_SYMTAB = 2
SHT_RELA = 4
STB_LOCAL = 0
STB_WEAK = 2
STT_OBJECT = 1

COMMENT_MAGIC = b"CodeWarrior"
COMMENT_HEADER_SIZE = 0x2C
COMMENT_ENTRY_SIZE = 8
FLAG_FORCE_ACTIVE = 0x08

SYM_SIZE = 16
RELA_SIZE = 12


def read_sections(data: bytes) -> List[Tuple[str, int, int, int, int, int]]:
    e_shoff = struct.unpack_from(">I", data, 0x20)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from(">HHH", data, 0x2E)
    headers = [e_shoff + i * e_shentsize for i in range(e_shnum)]
    shstrtab_offset = struct.unpack_from(">I", data, headers[e_shstrndx] + 0x10)[0]
    sections = []
    for header in headers:
        sh_name, sh_type = struct.unpack_from(">II", data, header)
        sh_offset, sh_size = struct.unpack_from(">II", data, header + 0x10)
        name_start = shstrtab_offset + sh_name
        name = data[name_start : data.index(b"\0", name_start)].decode()
        sections.append((name, sh_type, sh_offset, sh_size, header, e_shentsize))
    return sections


def localize_weak_data(data: bytearray, sections, comment) -> None:
    symtab = next(s for s in sections if s[1] == SHT_SYMTAB)
    _, _, offset, size, header, _ = symtab
    first_global = struct.unpack_from(">I", data, header + 0x1C)[0]  # sh_info
    entries = [bytes(data[p : p + SYM_SIZE]) for p in range(offset, offset + size, SYM_SIZE)]
    strtab_index = struct.unpack_from(">I", data, header + 0x18)[0]  # sh_link
    strtab_offset = sections[strtab_index][2]

    def is_weak_data(entry: bytes) -> bool:
        if entry[12] >> 4 != STB_WEAK or entry[12] & 0xF != STT_OBJECT:
            return False
        # Only statics of inline functions; other weak data (e.g. __OSIsGcam) is
        # referenced from other objects and must stay global
        name_start = strtab_offset + struct.unpack_from(">I", entry, 0)[0]
        return b"$localstatic" in data[name_start : data.index(b"\0", name_start)]

    to_local = [i for i in range(first_global, len(entries)) if is_weak_data(entries[i])]
    if not to_local:
        return
    order = (
        list(range(first_global))
        + to_local
        + [i for i in range(first_global, len(entries)) if i not in to_local]
    )
    new_index = {old: new for new, old in enumerate(order)}

    for new, old in enumerate(order):
        entry = bytearray(entries[old])
        if old in to_local:
            entry[12] = (STB_LOCAL << 4) | (entry[12] & 0xF)
        data[offset + new * SYM_SIZE : offset + (new + 1) * SYM_SIZE] = entry
    struct.pack_into(">I", data, header + 0x1C, first_global + len(to_local))

    for _, sh_type, rel_offset, rel_size, _, _ in sections:
        if sh_type != SHT_RELA:
            continue
        for p in range(rel_offset + 4, rel_offset + rel_size, RELA_SIZE):
            r_info = struct.unpack_from(">I", data, p)[0]
            struct.pack_into(">I", data, p, (new_index[r_info >> 8] << 8) | (r_info & 0xFF))

    if comment is not None:
        base = comment[2] + COMMENT_HEADER_SIZE
        old_entries = [
            bytes(data[base + i * COMMENT_ENTRY_SIZE : base + (i + 1) * COMMENT_ENTRY_SIZE])
            for i in range(len(entries))
        ]
        for new, old in enumerate(order):
            data[base + new * COMMENT_ENTRY_SIZE : base + (new + 1) * COMMENT_ENTRY_SIZE] = (
                old_entries[old]
            )


def force_active(data: bytearray, comment) -> None:
    _, _, offset, size, _, _ = comment
    # Entry 0 is the null symbol
    for entry in range(
        offset + COMMENT_HEADER_SIZE + COMMENT_ENTRY_SIZE, offset + size, COMMENT_ENTRY_SIZE
    ):
        data[entry + 5] |= FLAG_FORCE_ACTIVE


def drop_empty_sbss2(data: bytearray, sections) -> None:
    for name, _, _, size, header, _ in sections:
        if name == ".sbss2" and size == 0:
            # mwld goes by name, so the name is cleared too
            struct.pack_into(">III", data, header, 0, SHT_NULL, 0)  # sh_name, sh_type, sh_flags


def rename_ctors(path: str, data: bytearray, sections) -> bytearray:
    names = {s[0]: s for s in sections}
    if ".ctors" not in names:
        return data
    if ".dtors" in names and names[".dtors"][3] > 0:
        sys.exit(f"{path}: .dtors entries are not supported yet (see rename_ctors)")
    e_shstrndx = struct.unpack_from(">H", data, 0x32)[0]
    strtab = sections[e_shstrndx]
    # New name table at the end of the file: the old one plus ".rela.ctorsdtors"
    new_offset = len(data)
    table = bytes(data[strtab[2] : strtab[2] + strtab[3]]) + b".rela.ctorsdtors\0"
    rela_name = strtab[3]
    data += table
    struct.pack_into(">II", data, strtab[4] + 0x10, new_offset, len(table))
    for name, sh_type, _, _, header, _ in sections:
        if name == ".ctors":
            struct.pack_into(">I", data, header, rela_name + len(".rela"))
        elif name == ".rela.ctors":
            struct.pack_into(">I", data, header, rela_name)
    return data


def fixup(path: str) -> None:
    with open(path, "rb") as f:
        data = bytearray(f.read())

    if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 2:
        sys.exit(f"{path}: not a 32-bit big-endian ELF")

    sections = read_sections(data)
    comment = next((s for s in sections if s[0] == ".comment"), None)
    if comment is not None and data[comment[2] : comment[2] + len(COMMENT_MAGIC)] != COMMENT_MAGIC:
        sys.exit(f"{path}: unrecognized .comment section")

    localize_weak_data(data, sections, comment)
    drop_empty_sbss2(data, sections)
    # Without a .comment section, mwld does not dead-strip inside the object anyway
    if comment is not None:
        force_active(data, comment)
    data = rename_ctors(path, data, sections)

    with open(path, "wb") as f:
        f.write(data)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="""Make an mwcc object link the way it did under SN's linker"""
    )
    parser.add_argument(
        "object",
        help="""Object file (modified in place)""",
    )
    args = parser.parse_args()

    fixup(args.object)


if __name__ == "__main__":
    main()
