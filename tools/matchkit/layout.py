"""Class sizes: `new T` compiles to `li r3, sizeof(T)` + `bl __builtin_new`, followed by T's
constructor call or vtable store. Where the original's size differs from ours, T's definition is
wrong; when ours is smaller, padding at the end of T fixes the size (the fields stay unknown).
"""
import json
import os
import re
from concurrent.futures import ProcessPoolExecutor

from . import build
from .focus import _fmt

VT = re.compile(r"_vt\.(\d+)")
CTOR = re.compile(r"\bbl __(\d+)")


def _mangled_class(line, m):
    """The class name after a mangled length prefix (GCC 2.95: 14Class_8011127C...)."""
    n = int(m.group(1))
    name = line[m.end():m.end() + n]
    return name if re.match(r"(Class|Struct)_", name) else None
LI = re.compile(r"^li r3, (0x[0-9a-f]+|\d+)$")


def scan_unit(unit_name):
    unit = build.units()[unit_name]
    wd = build.workdir("sizes_%s_%d" % (unit_name.replace("/", "_"), os.getpid()))
    obj = build.compile_text(unit, build.read_source(unit), wd)
    if not obj:
        return {}
    build.score_obj(unit, obj, wd, force=True)
    d = json.load(open(os.path.join(wd, "diff.json"), encoding="utf-8"))
    found = {}
    rs = d["right"]["symbols"]
    for L in d["left"]["symbols"]:
        if "instructions" not in L:
            continue
        R = next((s for s in rs if s["name"] == L["name"] and "instructions" in s), None)
        if not R:
            continue
        la, ra = [_fmt(x) for x in L["instructions"]], [_fmt(x) for x in R["instructions"]]
        for j in range(1, min(len(la), len(ra))):
            if "__builtin_new" not in ra[j] or "__builtin_new" not in la[j]:
                continue
            # the size is the last `li r3` before the call (other argument setup can come between)
            mt = mo = None
            for i in range(j - 1, max(-1, j - 5), -1):
                mt, mo = LI.match(la[i]), LI.match(ra[i])
                if mt or mo:
                    break
            if not mt or not mo:
                continue
            st, so = int(mt.group(1), 0), int(mo.group(1), 0)
            if st == so:
                continue
            name, tname = _new_class(ra, j + 1), _new_class(la, j + 1)
            # the original must build the same class (a draft can construct the wrong one)
            if name and (tname is None or tname == name):
                found.setdefault(name, set()).add((st, so))
    return found


def _new_class(lines, start):
    """The most derived class built after a `new`: the last vtable stored before the next new, else
    the constructor called."""
    name, ctor = None, None
    for line in lines[start:start + 22]:
        if "__builtin_new" in line:
            break
        m = VT.search(line)
        if m:
            name = _mangled_class(line, m) or name
        m = CTOR.search(line)
        if m and ctor is None:
            ctor = _mangled_class(line, m)
    return name or ctor


def scan(unit_names, jobs=None):
    jobs = jobs or max(1, (os.cpu_count() or 4) - 2)
    found = {}
    with ProcessPoolExecutor(max_workers=jobs) as ex:
        for f in ex.map(scan_unit, unit_names):
            for k, v in f.items():
                found.setdefault(k, set()).update(v)
    return found


def class_def(name):
    """(path, index of the closing brace) of `class name ... { ... };` in src, if unique."""
    hits = []
    pat = re.compile(r"\b(class|struct)\s+%s\b[^;{]*\{" % re.escape(name))
    for dp, _, files in os.walk(os.path.join(build.ROOT, "src")):
        for fn in files:
            if not fn.endswith((".h", ".cpp")):
                continue
            p = os.path.join(dp, fn)
            text = open(p, encoding="utf-8", errors="replace").read()
            for m in pat.finditer(text):
                depth, i = 0, m.end() - 1
                while i < len(text):
                    if text[i] == "{":
                        depth += 1
                    elif text[i] == "}":
                        depth -= 1
                        if depth == 0:
                            break
                    i += 1
                hits.append((p, i))
    return hits[0] if len(hits) == 1 else None


def pad(name, ours, target):
    """Adds `char unkXX[n];` at the end of the class; returns the file changed, or None."""
    d = class_def(name)
    if not d:
        return None
    p, close = d
    raw = open(p, "rb").read().decode("utf-8")
    nl = "\r\n" if "\r\n" in raw else "\n"
    text = raw.replace("\r\n", "\n")
    # the closing brace's offset was found in text read with universal newlines
    line_start = text.rfind("\n", 0, close) + 1
    indent = "    "
    ins = "%schar unk%X[0x%X];  // the size is 0x%X (new in the original)\n" % (indent, ours, target - ours, target)
    text = text[:line_start] + ins + text[line_start:]
    with open(p, "w", encoding="utf-8", newline=nl) as f:
        f.write(text)
    return p
