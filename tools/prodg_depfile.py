#!/usr/bin/env python3

###
# Fixes the dependency file that ProDG writes with -Wp,-MD,<file>: GCC 2.95 names the target
# after the source's basename (circular.o), but ninja needs the real output path. Writes an empty
# one when there is none (ProDG 3.5's preprocessor can't write it).
#
# Usage:
#   python3 tools/prodg_depfile.py build/GAMEID/src/file.o.d build/GAMEID/src/file.o
###

import sys


def main() -> None:
    depfile, target = sys.argv[1], sys.argv[2]
    try:
        with open(depfile, "r", encoding="utf-8") as f:
            text = f.read()
    except FileNotFoundError:
        text = ":\n"  # not written (ProDG 3.5): no header dependencies
    _, sep, rest = text.partition(":")
    if not sep:
        sys.exit(f"{depfile}: no target found")
    with open(depfile, "w", encoding="utf-8") as f:
        f.write(target.replace("\\", "/") + ":" + rest)


if __name__ == "__main__":
    main()
