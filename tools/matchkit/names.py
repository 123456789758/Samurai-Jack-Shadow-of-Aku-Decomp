"""Symbol names: where the original refers to an unnamed lbl_XXXXXXXX and our object refers to a
named symbol at the same instruction (a vtable, a static, a string table), the name belongs in
symbols.txt. objdiff's row pairing is not proof that both refer to the same object (a draft can load
a different one), so a rename needs all of:

- the rows differ only in their arguments (same mnemonic), inside the unit's own address ranges;
- the two symbols have the same size, and the section fits the name (a guard `_.tmp_N` is never
  in .rodata, a vtable always is);
- for a vtable, the original's destructor entry names the same class;
- every reference agrees, both ways (one label, one name).
"""
import glob
import json
import os
import re
from concurrent.futures import ProcessPoolExecutor

from . import build

SYMBOLS = os.path.join(build.ROOT, "config", build.VERSION, "symbols.txt")
SPLITS = os.path.join(build.ROOT, "config", build.VERSION, "splits.txt")
ASM = os.path.join(build.ROOT, "build", build.VERSION, "asm")
LBL = re.compile(r"^lbl_([0-9A-F]{8})$")
VTNAME = re.compile(r"^_vt\.(\d+)(\w+)$")
DTOR = re.compile(r"\.4byte _\._(\d+)(\w+)")


def unit_ranges(unit_name):
    out, cur = [], None
    for line in open(SPLITS, encoding="utf-8"):
        line = line.rstrip()
        if line and not line[0].isspace() and line.endswith(":"):
            cur = line[:-1]
            continue
        m = re.match(r"\s+\S+\s+start:0x([0-9A-F]+) end:0x([0-9A-F]+)", line)
        if m and cur and os.path.splitext(cur)[0] == unit_name:
            out.append((int(m.group(1), 16), int(m.group(2), 16)))
    return out


def _mnemonic(ins):
    for p in (ins.get("instruction") or {}).get("parts", []):
        if "opcode" in p:
            return p["opcode"].get("mnemonic")
    return None


def scan_unit(unit_name):
    """{lbl name: set of (our name, our size)} for one unit, and the target sizes."""
    unit = build.units()[unit_name]
    wd = build.workdir("names_%s_%d" % (unit_name.replace("/", "_"), os.getpid()))
    obj = build.compile_text(unit, build.read_source(unit), wd)
    if not obj:
        return unit_name, {}
    build.score_obj(unit, obj, wd, force=True)
    d = json.load(open(os.path.join(wd, "diff.json"), encoding="utf-8"))
    ls, rs = d["left"]["symbols"], d["right"]["symbols"]
    ranges = unit_ranges(unit_name)
    pairs = {}
    for L in ls:
        if "instructions" not in L:
            continue
        R = next((s for s in rs if s["name"] == L["name"] and "instructions" in s), None)
        if not R:
            continue
        for a, b in zip(L["instructions"], R["instructions"]):
            if a.get("diff_kind") not in (None, "DIFF_ARG_MISMATCH"):
                continue
            ra = (a.get("instruction") or {}).get("relocation")
            rb = (b.get("instruction") or {}).get("relocation")
            if not ra or not rb or _mnemonic(a) != _mnemonic(b):
                continue
            if ra["target_symbol"] >= len(ls) or rb["target_symbol"] >= len(rs):
                continue
            T, O = ls[ra["target_symbol"]], rs[rb["target_symbol"]]
            tn, on = T["name"], O["name"]
            if tn == on:
                continue
            m = LBL.match(tn)
            if not m or on.startswith(("lbl_", ".", "@", "$", "[")) or on.startswith("fn_") and "__" not in on:
                continue
            if T.get("size") and O.get("size") and T["size"] != O["size"]:
                continue
            addr = int(m.group(1), 16)
            if not any(a0 <= addr < a1 for a0, a1 in ranges):
                continue
            pairs.setdefault(tn, set()).add(on)
    return unit_name, pairs


def _sections():
    """{lbl name: section} from symbols.txt."""
    out = {}
    for line in open(SYMBOLS, encoding="utf-8"):
        m = re.match(r"^(lbl_[0-9A-F]{8}) = (\.\w+):", line)
        if m:
            out[m.group(1)] = m.group(2)
    return out


def _vtable_classes():
    """{lbl name: class of the destructor entry} for the original's vtable-like objects."""
    out = {}
    for p in glob.glob(os.path.join(ASM, "**", "*.s"), recursive=True):
        lines = open(p, encoding="utf-8", errors="replace").read().split("\n")
        for i, l in enumerate(lines):
            m = re.match(r"^\.obj (lbl_[0-9A-F]{8}), ", l)
            if not m:
                continue
            for l2 in lines[i + 1:i + 8]:
                if l2.startswith(".endobj"):
                    break
                d = DTOR.search(l2)
                if d:
                    out[m.group(1)] = d.group(2)[:int(d.group(1))]
                    break
    return out


def _fits(tn, on, sections, vtables):
    sec = sections.get(tn, "")
    v = VTNAME.match(on)
    if v or on.startswith("_vt."):
        if sec != ".rodata" or not v:
            return "not a vtable in .rodata"
        cls = v.group(2)[:int(v.group(1))]
        if vtables.get(tn) != cls:
            return "the vtable's destructor is %s's" % vtables.get(tn)
    if on.startswith("_.tmp_") and sec not in (".sbss", ".bss", ".sdata", ".data"):
        return "a guard in " + sec
    return None


def scan(unit_names, jobs=None):
    jobs = jobs or max(1, (os.cpu_count() or 4) - 2)
    found = {}
    with ProcessPoolExecutor(max_workers=jobs) as ex:
        for u, pairs in ex.map(scan_unit, unit_names):
            for t, ons in pairs.items():
                found.setdefault(t, set()).update(ons)
    text = open(SYMBOLS, encoding="utf-8").read()
    defined = set(re.findall(r"^(\S+) = ", text, re.M))
    sections, vtables = _sections(), _vtable_classes()
    by_name = {}
    for t, ons in found.items():
        for on in ons:
            by_name.setdefault(on, set()).add(t)
    renames, skipped = {}, []
    for t, ons in sorted(found.items()):
        if len(ons) != 1:
            skipped.append((t, "several names: " + ", ".join(sorted(ons))[:80]))
            continue
        on = next(iter(ons))
        if len(by_name[on]) != 1:
            skipped.append((t, on + " is also paired with " + ", ".join(sorted(by_name[on] - {t}))[:60]))
            continue
        if on in defined:
            skipped.append((t, on + " is already a symbol"))
            continue
        why = _fits(t, on, sections, vtables)
        if why:
            skipped.append((t, on + ": " + why))
            continue
        renames[t] = on
    return renames, skipped


def apply(renames):
    lines = open(SYMBOLS, encoding="utf-8").read().split("\n")
    n = 0
    for i, line in enumerate(lines):
        name = line.split(" = ", 1)[0]
        if name in renames:
            lines[i] = renames[name] + line[len(name):]
            n += 1
    with open(SYMBOLS, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    return n
