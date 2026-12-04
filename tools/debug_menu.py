#!/usr/bin/env python3

###
# Writes a copy of the DOL that can open the debug menu and fly the debug camera, and in which the
# cheat codes can be entered (configure.py --debug-menu), or prints the same as three Gecko codes
# (--gecko).
#
# Not from the original: the release has no way to open its debug menu or to create its debug
# camera (see CheatWatcher::checkMenuButton in src/jackmain/debugmenu.cpp). This assembles
# tools/debug_menu.s and tools/debug_camera.s and writes them over unreferenced data in the DOL;
# the empty CheatWatcher::checkMenuButton branches to the menu routine, CheatWatcher::update's call
# of it goes through the camera routine first, and the debug camera's update starts with a check
# that keeps it still while the menu is open. Nothing else moves, so the rest of the DOL stays the
# release's.
#
# The cheat codes are the original's, but two bugs keep them from being entered (see
# Game::runFrame in src/jackmain/game.cpp and padMatchesStep in src/jackmain/debugmenu.cpp); the
# fix is two words, CHEAT_FIXES.
#
# Linking jackmain/debugmenu.cpp from source with DEBUG defined would be the cleaner way,
# but the file doesn't match yet, so the code after it would move, and the startup code sets the
# small-data bases from literal addresses (config.yml's block_relocations).
#
# Usage:
#   python3 tools/debug_menu.py --as "<assembler command>" main.dol main_debugmenu.dol
#   python3 tools/debug_menu.py --as "<assembler command>" --gecko
###

import argparse
import os
import shlex
import struct
import subprocess
import sys
import tempfile
from typing import Dict, List, Tuple

TOOLS = os.path.dirname(os.path.abspath(__file__))
MENU_HOOK = 0x80064494  # CheatWatcher::checkMenuButton: a blr in the release
CAMERA_HOOK = 0x80062C08  # CheatWatcher::update: bl CheatWatcher::checkMenuButton
GUARD_HOOK = 0x8006F964  # DebugCamera::fn_8006F964 (its update): stwu r1, -0x100(r1)
STWU = 0x9421FF00
# Where the routines go: unreferenced binary data in jackmain/debugmenu.cpp's .data (0x16578
# bytes, lbl_8024BC28: no code or data points into it)
TARGET = 0x8024BC28
TARGET_SIZE = 0x16578
BLR = 0x4E800020

# The cheat code fix: (address, the release's word, the fixed word)
CHEAT_FIXES = [
    # g_cheatStepTime, how long a cheat sequence waits for its next step: Game::runFrame passes the
    # cheat watcher 1.0 a frame, so 1.0 is one frame; 60.0 is the second it was meant to be
    (0x803BE584, 0x3F800000, 0x42700000),
    # padMatchesStep's button loop: cmplwi r9, 0x800 (12 buttons, the last 3 read the previous
    # frame's A, B and X) becomes cmplwi r9, 0x100 (the pad's 9)
    (0x800629C8, 0x28090800, 0x28090100),
]

R_PPC_REL24 = 10
R_PPC_REL14 = 11


def assemble(assembler: str, source: str) -> Tuple[bytes, Dict[str, int]]:
    """The .text of the assembled source, with its local branches resolved, and the offsets of
    its global symbols."""
    with tempfile.TemporaryDirectory() as tmp:
        obj = os.path.join(tmp, "out.o")
        cmd = [os.path.abspath(c) if os.path.isfile(c) else c
               for c in shlex.split(assembler, posix=os.name != "nt")]
        cmd += [source, "-o", obj]
        env = dict(os.environ, SN_NGC_PATH=os.path.dirname(cmd[-4]))
        result = subprocess.run(cmd, env=env, capture_output=True, text=True)
        if result.returncode != 0 or not os.path.exists(obj):
            sys.exit(f"assembling {source} failed:\n{result.stdout}{result.stderr}")
        with open(obj, "rb") as f:
            data = f.read()

    shoff = struct.unpack_from(">I", data, 0x20)[0]
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 0x2E)
    sections = [struct.unpack_from(">10I", data, shoff + i * shentsize) for i in range(shnum)]
    shstr = sections[shstrndx][4]

    def name(table: int, offset: int) -> str:
        return data[table + offset : data.index(b"\0", table + offset)].decode()

    names = [name(shstr, s[0]) for s in sections]
    text_index = names.index(".text")
    text = bytearray(data[sections[text_index][4] : sections[text_index][4] + sections[text_index][5]])
    symtab = next(s for s in sections if s[1] == 2)
    symbols = [
        struct.unpack_from(">IIIBBH", data, symtab[4] + k * 16) for k in range(symtab[5] // 16)
    ]
    # SN's assembler leaves relocations on branches to local labels
    for s in sections:
        if s[1] != 4 or s[7] != text_index:
            continue
        for k in range(s[5] // 12):
            offset, info, addend = struct.unpack_from(">IIi", data, s[4] + k * 12)
            _, value, _, _, _, shndx = symbols[info >> 8]
            if shndx != text_index:
                sys.exit(f"{source}: unexpected relocation at +{offset:#x}")
            disp = value + addend - offset
            word = struct.unpack_from(">I", text, offset)[0]
            if info & 0xFF == R_PPC_REL14:
                word = (word & ~0xFFFC) | (disp & 0xFFFC)
            elif info & 0xFF == R_PPC_REL24:
                word = (word & ~0x3FFFFFC) | (disp & 0x3FFFFFC)
            else:
                sys.exit(f"{source}: unexpected relocation type {info & 0xFF}")
            struct.pack_into(">I", text, offset, word)
    strtab = sections[symtab[6]][4]
    globals_ = {
        name(strtab, n): value for n, value, _, info, _, shndx in symbols
        if shndx == text_index and info >> 4 == 1
    }
    return bytes(text), globals_


def file_offset(dol: bytes, address: int, size: int) -> int:
    """The DOL file offset of [address, address + size), which must be inside one section."""
    offsets = struct.unpack_from(">18I", dol, 0x00)
    addresses = struct.unpack_from(">18I", dol, 0x48)
    sizes = struct.unpack_from(">18I", dol, 0x90)
    for offset, start, length in zip(offsets, addresses, sizes):
        if length and start <= address and address + size <= start + length:
            return offset + address - start
    sys.exit(f"{address:#x}..{address + size:#x} is not inside one DOL section")


def branch(source: int, target: int, link: bool) -> int:
    return 0x48000000 | ((target - source) & 0x3FFFFFC) | int(link)


def gecko_c2(address: int, code: bytes) -> List[str]:
    """A Gecko C2 code inserting the code at the address (the code returns by itself)."""
    words = [struct.unpack_from(">I", code, i)[0] for i in range(0, len(code), 4)]
    if len(words) % 2 == 0:
        words.append(0x60000000)  # nop
    words.append(0)
    lines = ["C2%06X %08X" % (address & 0x1FFFFFF, len(words) // 2)]
    lines += ["%08X %08X" % (words[i], words[i + 1]) for i in range(0, len(words), 2)]
    return lines


def main() -> None:
    parser = argparse.ArgumentParser(description="Write a copy of the DOL that can open the debug menu")
    parser.add_argument("--as", dest="assembler", required=True, help="assembler command (NgcAs)")
    parser.add_argument("--gecko", action="store_true", help="print the three Gecko codes instead")
    parser.add_argument("dol", nargs="?", help="the release DOL (main.dol)")
    parser.add_argument("out", nargs="?", help="the DOL to write")
    args = parser.parse_args()

    menu, _ = assemble(args.assembler, os.path.join(TOOLS, "debug_menu.s"))
    camera, camera_symbols = assemble(args.assembler, os.path.join(TOOLS, "debug_camera.s"))
    guard = camera_symbols["camera_guard"]  # the rest of the file: kept apart for Gecko

    if args.gecko:
        # The camera code replaces a bl: it first sets LR to where that call returns to
        return_to = CAMERA_HOOK + 4
        prefix = struct.pack(">3I", 0x3D800000 | (return_to >> 16),  # lis r12, hi
                             0x618C0000 | (return_to & 0xFFFF),  # ori r12, r12, lo
                             0x7D8803A6)  # mtlr r12
        print("$Debug menu (hold A+B+L+R)")
        print("\n".join(gecko_c2(MENU_HOOK, menu)))
        print()
        print("$Debug camera (hold X+Y+L+R; START leaves it)")
        print("\n".join(gecko_c2(CAMERA_HOOK, prefix + camera[:guard])))
        print("\n".join(gecko_c2(GUARD_HOOK, camera[guard:])))
        print()
        print("$Cheat codes can be entered (fixes the original's step timing and button check)")
        for address, _, fixed in CHEAT_FIXES:
            print("%08X %08X" % (0x04000000 | (address & 0x1FFFFFF), fixed))
        return

    if not args.dol or not args.out:
        parser.error("the DOL and the output are needed")
    menu_at = TARGET
    camera_at = TARGET + len(menu)
    if camera_at + len(camera) > TARGET + TARGET_SIZE:
        sys.exit("the routines don't fit")
    with open(args.dol, "rb") as f:
        dol = bytearray(f.read())

    menu_hook = file_offset(dol, MENU_HOOK, 4)
    if struct.unpack_from(">I", dol, menu_hook)[0] != BLR:
        sys.exit(f"{MENU_HOOK:#x} isn't the empty CheatWatcher::checkMenuButton (a blr): not the release DOL?")
    guard_hook = file_offset(dol, GUARD_HOOK, 4)
    if struct.unpack_from(">I", dol, guard_hook)[0] != STWU:
        sys.exit(f"{GUARD_HOOK:#x} isn't the start of DebugCamera::fn_8006F964: not the release DOL?")
    camera_hook = file_offset(dol, CAMERA_HOOK, 4)
    if struct.unpack_from(">I", dol, camera_hook)[0] != branch(CAMERA_HOOK, MENU_HOOK, True):
        sys.exit(f"{CAMERA_HOOK:#x} isn't CheatWatcher::update's call of checkMenuButton: not the release DOL?")
    fixes = []
    for address, release, fixed in CHEAT_FIXES:
        at = file_offset(dol, address, 4)
        if struct.unpack_from(">I", dol, at)[0] != release:
            sys.exit(f"{address:#x} isn't {release:#010x}: not the release DOL?")
        fixes.append((at, fixed))
    offset = file_offset(dol, menu_at, len(menu))
    dol[offset : offset + len(menu)] = menu
    offset = file_offset(dol, camera_at, len(camera))
    dol[offset : offset + len(camera)] = camera
    # b debug_menu (no link: it returns to checkMenuButton's caller itself)
    struct.pack_into(">I", dol, menu_hook, branch(MENU_HOOK, menu_at, False))
    # bl debug_camera (which goes on to checkMenuButton)
    struct.pack_into(">I", dol, camera_hook, branch(CAMERA_HOOK, camera_at, True))
    # b camera_guard (which does the stwu itself and goes on)
    struct.pack_into(">I", dol, guard_hook, branch(GUARD_HOOK, camera_at + guard, False))
    for at, fixed in fixes:
        struct.pack_into(">I", dol, at, fixed)

    with open(args.out, "wb") as f:
        f.write(dol)


if __name__ == "__main__":
    main()
