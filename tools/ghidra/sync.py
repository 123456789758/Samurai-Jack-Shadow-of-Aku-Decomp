#!/usr/bin/env python3

###
# Copies the decomp's knowledge of the DOL into a Ghidra project:
#
# - functions with dtk's exact bounds and the names from symbols.txt
# - labels and data types (float/double/string/int) for objects
# - r13/r2 small-data base registers, so SDA accesses resolve to addresses
# - "Source: <unit>" function comments and a "Source files" program tree from splits.txt
# - SDK/libc/Lua types and prototypes from the headers listed in tools/ghidra/types.c
#
# The program must already be imported (e.g. with the GameCubeLoader extension) and the
# project must not be open in Ghidra. Re-running is safe: placeholder names (fn_/lbl_) and
# anything edited in Ghidra by hand are left alone. Back up the project first.
#
# Needs `ninja` to have run once (ProDG's ngccc preprocesses the headers).
#
# Usage:
#   python tools/ghidra/sync.py --ghidra <ghidra install dir> <path/to/Project.gpr>
#   (add --analyze to also run Ghidra's auto-analysis between the import passes;
#    useful on a freshly imported program)
###

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path
from typing import List

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = Path(__file__).resolve().parent


def preprocess_headers(out_dir: Path) -> Path:
    compiler_dir = ROOT / "build" / "compilers" / "ProDG" / "3.9.3"
    ngccc = compiler_dir / "ngccc.exe"
    if not ngccc.exists():
        sys.exit(f"{ngccc} not found; run ninja once to download the compilers")
    cmd: List[str] = [str(ngccc)]
    if os.name != "nt":
        cmd.insert(0, str(ROOT / "build" / "tools" / "wibo"))
    preprocessed = out_dir / "types.i"
    cmd += [
        "-E", "-nostdinc",
        "-I", "include", "-I", "include/libc", "-I", "include/dolphin", "-I", "src/lua",
        "-include", "src/lua/luauser.h",
        str(SCRIPTS / "types.c"), "-o", str(preprocessed),
    ]  # fmt: skip
    env = dict(os.environ, SN_NGC_PATH=str(compiler_dir))
    subprocess.run(cmd, cwd=ROOT, env=env, check=True)

    header = out_dir / "types.h"
    header.write_text(sanitize(preprocessed.read_text()))
    return header


def strip_parens_after(text: str, keyword: str) -> str:
    out = []
    i = 0
    while True:
        j = text.find(keyword, i)
        if j < 0:
            out.append(text[i:])
            return "".join(out)
        out.append(text[i:j])
        k = text.index("(", j)
        depth = 0
        while True:
            if text[k] == "(":
                depth += 1
            elif text[k] == ")":
                depth -= 1
                if depth == 0:
                    break
            k += 1
        i = k + 1


# Makes preprocessed headers digestible for Ghidra's C parser: drops line markers,
# __declspec/__attribute__ and inline function definitions, and spells out va_list.
def sanitize(src: str) -> str:
    src = re.sub(r"^#.*$", "", src, flags=re.M)
    src = re.sub(r"__declspec\s*\(\s*\w+\s*\)", "", src)
    # PowerPC EABI va_list (the MWCC branch of include/libc/stdarg.h)
    src = src.replace(
        "typedef __builtin_va_list va_list;",
        "typedef struct { char gpr; char fpr; char reserved[2]; char *input_arg_area;"
        " char *reg_save_area; } __va_list[1];\ntypedef __va_list va_list;",
        1,
    )
    src = src.replace("__builtin_va_list", "va_list")
    src = strip_parens_after(src, "__attribute__")

    # A top-level '{' right after ')' starts a function body: drop the whole definition.
    out: List[str] = []
    i = 0
    depth = 0
    stmt_start = 0
    while i < len(src):
        c = src[i]
        if c == "{" and depth == 0:
            head = src[stmt_start:i]
            if re.search(r"\)\s*$", head) and not re.search(
                r"\b(struct|union|enum)\b[^;]*$", head
            ):
                d = 0
                while i < len(src):
                    if src[i] == "{":
                        d += 1
                    elif src[i] == "}":
                        d -= 1
                        if d == 0:
                            break
                    i += 1
                del out[len(out) - len(head) :]
                i += 1
                stmt_start = i
                continue
            depth += 1
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
        out.append(c)
        if depth == 0 and c in ";}":
            stmt_start = i + 1
        i += 1
    return re.sub(r"\n\s*\n+", "\n", "".join(out))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path, help="Ghidra project (.gpr)")
    parser.add_argument(
        "--ghidra",
        type=Path,
        default=os.environ.get("GHIDRA_INSTALL_DIR"),
        help="Ghidra install directory (default: $GHIDRA_INSTALL_DIR)",
    )
    parser.add_argument("--program", default="main.dol", help="program name in the project")
    parser.add_argument("--version", default="GJCE8P", help="game version")
    parser.add_argument(
        "--analyze",
        action="store_true",
        help="run Ghidra's auto-analysis after importing the symbols",
    )
    args = parser.parse_args()
    if args.ghidra is None:
        sys.exit("pass --ghidra or set GHIDRA_INSTALL_DIR")

    out_dir = ROOT / "build" / "ghidra"
    out_dir.mkdir(parents=True, exist_ok=True)
    header = preprocess_headers(out_dir)

    config = ROOT / "config" / args.version
    symbols, splits = str(config / "symbols.txt"), str(config / "splits.txt")
    headless = args.ghidra / "support" / (
        "analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless"
    )
    project = args.project.resolve()
    base = [
        str(headless),
        str(project.parent),
        project.stem,
        "-process",
        args.program,
        "-scriptPath",
        str(SCRIPTS),
    ]

    def report(name: str) -> str:
        return str(out_dir / name)

    import_pre = ["-preScript" if args.analyze else "-postScript", "ImportDecompSymbols.py",
                  symbols, splits, report("import_pre.txt"), "pre"]  # fmt: skip
    # Analysis re-creates functions inside a few dtk functions (see ImportDecompSymbols.py), so
    # the post pass always runs once more without analysis.
    import_post = ["-postScript", "ImportDecompSymbols.py",
                   symbols, splits, report("import_post.txt"), "post"]  # fmt: skip
    types = ["-postScript", "ApplyHeaderTypes.py", str(header), report("types.txt")]

    runs = []
    if args.analyze:
        runs.append(base + import_pre + import_post)
        runs.append(base + ["-noanalysis"] + import_post + types)
    else:
        runs.append(base + ["-noanalysis"] + import_pre + import_post + types)

    for cmd in runs:
        log = out_dir / "headless.log"
        with open(log, "w") as f:
            result = subprocess.run(cmd, stdout=f, stderr=subprocess.STDOUT)
        text = log.read_text(errors="replace")
        if result.returncode != 0 or "Traceback" in text or "Save succeeded" not in text:
            sys.exit(f"Ghidra headless run failed; see {log}")

    for name in ("import_pre.txt", "import_post.txt", "types.txt"):
        print(f"--- {name}")
        print(Path(report(name)).read_text(), end="")


if __name__ == "__main__":
    main()
