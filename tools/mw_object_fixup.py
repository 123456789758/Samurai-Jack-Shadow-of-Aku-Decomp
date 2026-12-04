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
#    Empty .sbss2 sections are removed.
#
# 4. SN's linker merged .ctors and .dtors into one DOL section, which this project calls
#    .ctorsdtors. A GCC object's .ctors is renamed to it so that its entries land at the
#    unit's slot. An object that also has .dtors entries can't own both slots (one unit owns one
#    range per section), so its .dtors table is dropped and its _GLOBAL_.I/.D functions are made
#    global: the entry stays in the generated assembly and references them by name (give the
#    functions their names in symbols.txt). If its unit has no .ctorsdtors range in splits.txt,
#    the .ctors table is dropped the same way (disk.cpp).
#
# 5. GCC puts vtables and template/inline copies in COMDAT sections (.gnu.linkonce.*). SN's
#    linker kept every copy, right after the object's own section of the same kind, so these
#    sections are renamed to that section (see LINKONCE_TARGETS); mwld then places them in
#    section order after it. Template static data was merged instead, and isn't handled yet.
#
# 6. With -fno-weak, GCC makes its copies of template functions file-local, but in the original
#    the calls go to the first copy in the link (SN's linker resolved them by name). A local
#    function whose name symbols.txt gives to a global symbol outside the object's unit (that
#    first copy) keeps its definition, renamed with a "$local" suffix (mwld crashes on a local
#    and an undefined global of the same name), and the object's references to it are redirected
#    to an undefined global of the original name. The same goes for local data objects that
#    symbols.txt names as a global object elsewhere (STLport's file-static prime list): there
#    every reference into the object is redirected, keeping its offset.
#
# 4. and 6. read the unit's entries in splits.txt and symbols.txt, which aren't dependencies of
# the compile: rebuild the object after changing them.
#
# Usage:
#   python3 tools/mw_object_fixup.py build/GAMEID/src/file.o
###

import argparse
import os
import re
import struct
import sys
from functools import lru_cache
from typing import Dict, List, Optional, Set, Tuple

SHT_NULL = 0
SHT_SYMTAB = 2
SHT_RELA = 4
STB_LOCAL = 0
STB_GLOBAL = 1
STB_WEAK = 2
STT_OBJECT = 1
STT_FUNC = 2
STT_SECTION = 3
SHN_UNDEF = 0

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


def has_dtors(sections) -> bool:
    return any(s[0] == ".dtors" and s[3] > 0 for s in sections)


def drop_ctors_dtors(path: str, data: bytearray, sections) -> bool:
    """For a GCC object with both .ctors and .dtors entries: drops the .dtors table (and the .ctors
    one if the unit has no .ctorsdtors range) and makes the _GLOBAL_.I.* / _GLOBAL_.D.* functions
    they point to global. The table entries then stay in the generated assembly of .ctorsdtors,
    which references them by name (symbols.txt)."""
    if not has_dtors(sections):
        return False
    symtab = next(s for s in sections if s[1] == SHT_SYMTAB)
    _, _, offset, size, header, _ = symtab
    first_global = struct.unpack_from(">I", data, header + 0x1C)[0]  # sh_info
    entries = [bytes(data[p : p + SYM_SIZE]) for p in range(offset, offset + size, SYM_SIZE)]
    strtab_offset = sections[struct.unpack_from(">I", data, header + 0x18)[0]][2]

    def name_of(entry: bytes) -> bytes:
        start = strtab_offset + struct.unpack_from(">I", entry, 0)[0]
        return bytes(data[start : data.index(b"\0", start)])

    is_ctor = [
        i for i in range(1, len(entries))
        if entries[i][12] >> 4 == STB_LOCAL and name_of(entries[i]).startswith(b"_GLOBAL_.")
    ]
    # ProDG's assembler also puts local symbols after sh_info; those just change binding
    for i in is_ctor:
        if i >= first_global:
            entry = bytearray(entries[i])
            entry[12] = (STB_GLOBAL << 4) | (entry[12] & 0xF)
            data[offset + i * SYM_SIZE : offset + (i + 1) * SYM_SIZE] = entry
            entries[i] = bytes(entry)
    to_global = [i for i in is_ctor if i < first_global]
    order = (
        [i for i in range(first_global) if i not in to_global]
        + to_global
        + list(range(first_global, len(entries)))
    )
    new_index = {old: new for new, old in enumerate(order)}
    for new, old in enumerate(order):
        entry = bytearray(entries[old])
        if old in to_global:
            entry[12] = (STB_GLOBAL << 4) | (entry[12] & 0xF)
        data[offset + new * SYM_SIZE : offset + (new + 1) * SYM_SIZE] = entry
    struct.pack_into(">I", data, header + 0x1C, first_global - len(to_global))

    dropped = {".dtors", ".rela.dtors"}
    if ".ctorsdtors" not in unit_ranges(path):
        dropped |= {".ctors", ".rela.ctors"}
    for name, sh_type, rel_offset, rel_size, sh_header, _ in sections:
        if name in dropped:
            continue
        if sh_type == SHT_RELA:
            for p in range(rel_offset + 4, rel_offset + rel_size, RELA_SIZE):
                r_info = struct.unpack_from(">I", data, p)[0]
                struct.pack_into(">I", data, p, (new_index[r_info >> 8] << 8) | (r_info & 0xFF))
    for name, _, _, _, sh_header, _ in sections:
        if name in dropped:
            # mwld goes by name, so the name is cleared too
            struct.pack_into(">III", data, sh_header, 0, SHT_NULL, 0)  # sh_name, sh_type, sh_flags
    return True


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
            # mwld goes by name, so the name is cleared too (remove_null_sections drops it)
            struct.pack_into(">III", data, header, 0, SHT_NULL, 0)  # sh_name, sh_type, sh_flags


def remove_null_sections(data: bytearray) -> bytearray:
    """Removes the sections the steps above turned into SHT_NULL (mwld warns about each
    unnamed section), renumbering section indices in the headers and the symbol table."""
    e_shoff = struct.unpack_from(">I", data, 0x20)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from(">HHH", data, 0x2E)
    headers = [bytes(data[e_shoff + i * e_shentsize : e_shoff + (i + 1) * e_shentsize]) for i in range(e_shnum)]
    keep = [i for i, h in enumerate(headers) if i == 0 or struct.unpack_from(">I", h, 4)[0] != SHT_NULL]
    if len(keep) == e_shnum:
        return data
    new_index = {old: new for new, old in enumerate(keep)}
    table = bytearray()
    for old in keep:
        h = bytearray(headers[old])
        sh_type, _, _, sh_offset, sh_size, sh_link, sh_info = struct.unpack_from(">IIIIIII", h, 4)
        if sh_link:
            struct.pack_into(">I", h, 0x18, new_index[sh_link])
        if sh_type == SHT_RELA:
            struct.pack_into(">I", h, 0x1C, new_index[sh_info])
        if sh_type == SHT_SYMTAB:
            for p in range(sh_offset, sh_offset + sh_size, SYM_SIZE):
                shndx = struct.unpack_from(">H", data, p + 14)[0]
                if 0 < shndx < 0xFF00:
                    if shndx in new_index:
                        struct.pack_into(">H", data, p + 14, new_index[shndx])
                    else:
                        # a removed section's own section symbol: an unnamed local absolute
                        struct.pack_into(">IIIBBH", data, p, 0, 0, 0, 0, 0, 0xFFF1)
        table += h
    data += bytes(-len(data) % 4)
    struct.pack_into(">I", data, 0x20, len(data))
    struct.pack_into(">HH", data, 0x30, len(keep), new_index[e_shstrndx])
    data += table
    return data


# Where SN's linker put each kind of COMDAT section (it kept every copy, right after the
# object's own section). Vtables are .gnu.linkonce.d but ended up in .rodata. Other
# .gnu.linkonce.d sections (template static data members such as STLport's __node_alloc free
# lists) were merged into a single copy in .data, which renaming can't reproduce yet.
LINKONCE_TARGETS = {
    ".gnu.linkonce.t.": ".text",
    ".gnu.linkonce.d._vt.": ".rodata",
    ".gnu.linkonce.r.": ".rodata",
}


def section_target(path: str, name: str, names) -> str:
    """The section a section is placed into (its own name if it isn't renamed)."""
    if name == ".ctors":
        if has_dtors(names.values()) and ".ctorsdtors" not in unit_ranges(path):
            return name  # dropped by drop_ctors_dtors
        return ".ctorsdtors"
    if name.startswith(".gnu.linkonce."):
        for prefix, target in LINKONCE_TARGETS.items():
            if name.startswith(prefix):
                return target
        sys.exit(f"{path}: no placement known for {name} (see LINKONCE_TARGETS; SN's linker "
                 "merged template static data into one copy in .data)")
    return name


def rename_sections(path: str, data: bytearray, sections) -> bytearray:
    names = {s[0]: s for s in sections}
    renames = {}
    for name, _, _, _, header, _ in sections:
        base = name[len(".rela") :] if name.startswith(".rela.") else name
        target = section_target(path, base, names)
        if target != base:
            renames[header] = (".rela" + target) if name.startswith(".rela.") else target
    if not renames:
        return data
    e_shstrndx = struct.unpack_from(">H", data, 0x32)[0]
    strtab = sections[e_shstrndx]
    # New name table at the end of the file: the old one plus the new names
    table = bytearray(data[strtab[2] : strtab[2] + strtab[3]])
    offsets = {}
    for new_name in sorted(set(renames.values())):
        offsets[new_name] = len(table)
        table += new_name.encode() + b"\0"
    new_offset = len(data)
    data += table
    struct.pack_into(">II", data, strtab[4] + 0x10, new_offset, len(table))
    for header, new_name in renames.items():
        struct.pack_into(">I", data, header, offsets[new_name])
    return data


LOCAL_COPY_SUFFIX = b"$local"


def unit_config(path: str) -> Optional[Tuple[str, str]]:
    """The config directory and unit name of an object built as build/<version>/src/<unit>.o.

    MW_FIXUP_AS names that path for an object built elsewhere (tools/matchkit's trial builds).
    """
    path = os.environ.get("MW_FIXUP_AS", path)
    parts = os.path.normpath(os.path.abspath(path)).split(os.sep)
    if "build" not in parts:
        return None
    i = len(parts) - 1 - parts[::-1].index("build")
    if parts[i + 2 : i + 3] != ["src"]:
        return None
    config = os.path.join(os.sep.join(parts[:i]), "config", parts[i + 1])
    if not os.path.exists(os.path.join(config, "splits.txt")):
        return None
    return config, os.path.splitext("/".join(parts[i + 3 :]))[0]


@lru_cache(maxsize=None)
def unit_ranges(path: str) -> Dict[str, List[Tuple[int, int]]]:
    """The object's unit's ranges in splits.txt, by section."""
    found = unit_config(path)
    if found is None:
        return {}
    config, unit = found
    ranges: Dict[str, List[Tuple[int, int]]] = {}
    current = None
    with open(os.path.join(config, "splits.txt")) as f:
        for line in f:
            m = re.match(r"(\S+):$", line)
            if m:
                current = os.path.splitext(m.group(1))[0]
                continue
            m = re.match(r"\s+(\.\w+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)", line)
            if m and current == unit:
                ranges.setdefault(m.group(1), []).append((int(m.group(2), 16), int(m.group(3), 16)))
    return ranges


def global_functions(path: str, kind: str = "function") -> Set[bytes]:
    """Names of the global functions (or objects) in symbols.txt that are outside the object's
    own unit."""
    found = unit_config(path)
    if found is None or not os.path.exists(os.path.join(found[0], "symbols.txt")):
        return set()
    own = [r for rs in unit_ranges(path).values() for r in rs]
    names = set()
    with open(os.path.join(found[0], "symbols.txt")) as f:
        for line in f:
            m = re.match(r"(\S+) = \.\w+:0x([0-9A-Fa-f]+); // (.*)", line)
            if m and ("type:" + kind) in m.group(3) and "scope:local" not in m.group(3):
                addr = int(m.group(2), 16)
                if not any(start <= addr < end for start, end in own):
                    names.add(m.group(1).encode())
    return names


def redirect_shared_copies(path: str, data: bytearray) -> bytearray:
    """Redirects the references to local functions that are global elsewhere (see 6. above)."""
    sections = read_sections(data)
    symtab = next(s for s in sections if s[1] == SHT_SYMTAB)
    _, _, offset, size, header, _ = symtab
    entries = [bytes(data[p : p + SYM_SIZE]) for p in range(offset, offset + size, SYM_SIZE)]
    strtab_offset = sections[struct.unpack_from(">I", data, header + 0x18)[0]][2]

    def name_of(entry: bytes) -> bytes:
        start = strtab_offset + struct.unpack_from(">I", entry, 0)[0]
        return bytes(data[start : data.index(b"\0", start)])

    local_funcs = [
        i for i in range(1, len(entries))
        if entries[i][12] >> 4 == STB_LOCAL and entries[i][12] & 0xF in (STT_FUNC, STT_OBJECT)
        and struct.unpack_from(">H", entries[i], 14)[0] != SHN_UNDEF
    ]
    if not local_funcs:
        return data
    shared_funcs = global_functions(path)
    shared_objects = global_functions(path, "object")
    strtab_index = struct.unpack_from(">I", data, header + 0x18)[0]
    strtab = sections[strtab_index]
    names = bytearray(data[strtab[2] : strtab[2] + strtab[3]])
    redirect = {}
    for i in local_funcs:
        name = name_of(entries[i])
        if name in (shared_funcs if entries[i][12] & 0xF == STT_FUNC else shared_objects):
            redirect[i] = len(entries)
            # The name goes to an undefined global; mwld crashes on a local of the same name, so
            # the copy is renamed
            entries.append(entries[i][:4] + struct.pack(">IIBBH", 0, 0, STB_GLOBAL << 4, 0, SHN_UNDEF))
            entries[i] = struct.pack(">I", len(names)) + entries[i][4:]
            names += name + LOCAL_COPY_SUFFIX + b"\0"
    if not redirect:
        return data
    data += bytes(-len(data) % 4)
    struct.pack_into(">II", data, strtab[4] + 0x10, len(data), len(names))
    data += names
    # ProDG's assembler makes most references to local symbols section-relative
    section_symbol = {
        struct.unpack_from(">H", entries[i], 14)[0]: i
        for i in range(1, len(entries))
        if entries[i][12] == (STB_LOCAL << 4) | STT_SECTION
    }
    by_offset = {}
    in_object = {}  # section symbol -> (start, end, new symbol) of the redirected data objects
    for old, new in redirect.items():
        value, size, info, _, shndx = struct.unpack_from(">IIBBH", entries[old], 4)
        if shndx in section_symbol:
            if info & 0xF == STT_OBJECT:
                in_object.setdefault(section_symbol[shndx], []).append((value, value + size, new))
            else:
                by_offset[(section_symbol[shndx], value)] = new
    for _, sh_type, rel_offset, rel_size, _, _ in sections:
        if sh_type != SHT_RELA:
            continue
        for p in range(rel_offset, rel_offset + rel_size, RELA_SIZE):
            r_info, r_addend = struct.unpack_from(">Ii", data, p + 4)
            if r_info >> 8 in redirect:
                struct.pack_into(">I", data, p + 4, (redirect[r_info >> 8] << 8) | (r_info & 0xFF))
            elif (r_info >> 8, r_addend) in by_offset:
                new = by_offset[(r_info >> 8, r_addend)]
                struct.pack_into(">Ii", data, p + 4, (new << 8) | (r_info & 0xFF), 0)
            else:
                for start, end, new in in_object.get(r_info >> 8, ()):
                    if start <= r_addend <= end:
                        struct.pack_into(">Ii", data, p + 4, (new << 8) | (r_info & 0xFF), r_addend - start)
                        break
    # The grown symbol table goes to the end of the file
    table = b"".join(entries)
    data += bytes(-len(data) % 4)
    new_offset = len(data)
    data += table
    struct.pack_into(">II", data, header + 0x10, new_offset, len(table))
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
    drop_ctors_dtors(path, data, sections)
    # Without a .comment section, mwld does not dead-strip inside the object anyway
    if comment is not None:
        force_active(data, comment)
    data = rename_sections(path, data, sections)
    # ProDG objects only (an mwcc object's .comment would need an entry per new symbol)
    if comment is None:
        data = redirect_shared_copies(path, data)
        trim_overlapping_functions(data)
    data = remove_null_sections(data)

    with open(path, "wb") as f:
        f.write(data)


def trim_overlapping_functions(data: bytearray) -> None:
    """Ends a function symbol where the next function symbol in its section starts.

    A function whose asm() returns by itself and then defines a label for the compiler's own
    `blr` (elem/unk_8016AD5C.cpp's GQR setters) gets a `.size` from GCC that covers the label's
    function too; the original's symbols (from the DOL) end at the label. Sizes only: no bytes
    change."""
    sections = read_sections(data)
    symtab = next((s for s in sections if s[1] == SHT_SYMTAB), None)
    if symtab is None:
        return
    _, _, offset, size, _, _ = symtab
    funcs = []
    for p in range(offset + SYM_SIZE, offset + size, SYM_SIZE):
        value, sz, info, _, shndx = struct.unpack_from(">IIBBH", data, p + 4)
        if info & 0xF == STT_FUNC and shndx != SHN_UNDEF:
            funcs.append((shndx, value, sz, p))
    starts: Dict[int, List[int]] = {}
    for shndx, value, _, _ in funcs:
        starts.setdefault(shndx, []).append(value)
    for shndx, value, sz, p in funcs:
        inside = [v for v in starts[shndx] if value < v < value + sz]
        if inside:
            struct.pack_into(">I", data, p + 8, min(inside) - value)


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
