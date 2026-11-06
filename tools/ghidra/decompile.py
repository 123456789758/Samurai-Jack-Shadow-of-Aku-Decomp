#!/usr/bin/env python3

###
# Exports Ghidra's decompilation of a unit's functions (or of address ranges) from a Ghidra
# project synced with sync.py, as a reference while decompiling. Opens the project read-only;
# it must not be open in Ghidra.
#
# Usage:
#   python tools/ghidra/decompile.py --ghidra <install dir> <Project.gpr> elem/bent/foo.cpp ...
#   python tools/ghidra/decompile.py --ghidra <install dir> <Project.gpr> 80191A1C-80191CA8
#
# Writes build/ghidra/decomp/<unit path>.c (or <start>-<end>.c) and prints the paths.
###

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Tuple

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = Path(__file__).resolve().parent


def unit_text_ranges(splits: Path) -> Dict[str, List[Tuple[int, int]]]:
    units: Dict[str, List[Tuple[int, int]]] = {}
    unit = None
    for line in splits.read_text().splitlines():
        if line and not line[0].isspace() and line.rstrip().endswith(":"):
            unit = line.rstrip()[:-1]
            continue
        m = re.match(r"\s+\.text\s+start:0x([0-9A-Fa-f]+)\s+end:0x([0-9A-Fa-f]+)", line)
        if m and unit is not None:
            units.setdefault(unit, []).append((int(m.group(1), 16), int(m.group(2), 16)))
    return units


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path, help="Ghidra project (.gpr)")
    parser.add_argument("targets", nargs="+", help="units (as in splits.txt) or START-END ranges")
    parser.add_argument(
        "--ghidra",
        type=Path,
        default=os.environ.get("GHIDRA_INSTALL_DIR"),
        help="Ghidra install directory (default: $GHIDRA_INSTALL_DIR)",
    )
    parser.add_argument("--program", default="main.dol", help="program name in the project")
    parser.add_argument("--version", default="GJCE8P", help="game version")
    args = parser.parse_args()
    if args.ghidra is None:
        sys.exit("pass --ghidra or set GHIDRA_INSTALL_DIR")

    units = unit_text_ranges(ROOT / "config" / args.version / "splits.txt")
    out_dir = ROOT / "build" / "ghidra" / "decomp"
    project = args.project.resolve()
    headless = args.ghidra / "support" / (
        "analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless"
    )

    outputs = []
    for target in args.targets:
        m = re.fullmatch(r"([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8})", target)
        if m:
            ranges = [(int(m.group(1), 16), int(m.group(2), 16))]
            out = out_dir / f"{target}.c"
        elif target in units:
            ranges = units[target]
            out = out_dir / (target + ".c")
        else:
            sys.exit(f"{target}: not a unit with .text in splits.txt or a START-END range")
        out.parent.mkdir(parents=True, exist_ok=True)
        cmd = [
            str(headless), str(project.parent), project.stem,
            "-process", args.program, "-readOnly", "-noanalysis",
            "-scriptPath", str(SCRIPTS),
            "-postScript", "ExportDecompiled.py", str(out),
        ] + [f"{s:08X}-{e:08X}" for s, e in ranges]  # fmt: skip
        log = ROOT / "build" / "ghidra" / "decompile.log"
        with open(log, "w") as f:
            result = subprocess.run(cmd, stdout=f, stderr=subprocess.STDOUT)
        text = log.read_text(errors="replace")
        if result.returncode != 0 or "Traceback" in text or not out.exists():
            sys.exit(f"Ghidra headless run failed; see {log}")
        outputs.append(out)

    for out in outputs:
        print(out)


if __name__ == "__main__":
    main()
