"""Working on one function with as little output as possible.

- diff: one function's mismatching instructions (aligned by objdiff, equal runs collapsed), with a
  one-line diagnosis, and optionally its source. Replaces reading asm files.
- solve: hill-climbs one function through every rule (unsafe ones too) in parallel builds and
  keeps the best result; unsafe steps are kept only if the function ends up matching.
- pick: which functions to match next, from the last progress report.
"""
import json
import os
import re
import shutil
import time
from concurrent.futures import ProcessPoolExecutor
from typing import Dict, List

from . import build
from .learn import all_rules
from .rules import Ctx, apply_edits

KIND = {"DIFF_REPLACE": "!", "DIFF_ARG_MISMATCH": "~", "DIFF_INSERT": "+", "DIFF_DELETE": "-",
        "DIFF_OP_MISMATCH": "!"}
REG = re.compile(r"^(r|f|cr)\d+$")


def _json(unit, text, wd):
    obj = build.compile_text(unit, text, wd)
    if not obj:
        return None
    build.score_obj(unit, obj, wd, force=True)
    return json.load(open(os.path.join(wd, "diff.json"), encoding="utf-8"))


def find_symbol(d, key):
    """The target function whose demangled or mangled name matches key (exact short name first).

    Returns (symbol, None), or (None, candidate names) when nothing or several match."""
    funcs = [s for s in d["left"]["symbols"] if "instructions" in s]
    tests = (lambda s: build.short_name(s.get("demangled_name", s["name"])) == key,
             lambda s: s["name"] == key,
             lambda s: key in s.get("demangled_name", s["name"]) or key in s["name"])
    ambiguous = []
    for test in tests:
        hits = [s for s in funcs if test(s)]
        if len(hits) == 1:
            return hits[0], None
        if hits and not ambiguous:
            ambiguous = hits
    return None, [build.short_name(s.get("demangled_name", s["name"])) for s in ambiguous][:10]


def _fmt(ins):
    i = ins.get("instruction")
    return i["formatted"] if i else ""


def _args(ins):
    i = ins.get("instruction")
    if not i:
        return []
    return [p["arg"].get("opaque", p["arg"].get("signed", p["arg"].get("unsigned", "")))
            for p in i.get("parts", []) if "arg" in p]


_STWU = re.compile(r"^stwu r1, -(0x[0-9a-f]+|\d+)\(r1\)")
_STMW = re.compile(r"^stmw r(\d+),")
_STW_SAVE = re.compile(r"^stw r(1[3-9]|2\d|3[01]), (0x[0-9a-f]+|\d+)\(r1\)")
_STFD = re.compile(r"^stfd f(\d+),")


def _prologue(lines):
    """(frame size, saved GPRs, saved FPRs) from a function's first instructions."""
    frame, gprs, fprs = 0, set(), set()
    for l in lines[:40]:
        m = _STWU.match(l)
        if m:
            frame = int(m.group(1), 0)
            continue
        m = _STMW.match(l)
        if m:
            gprs |= set(range(int(m.group(1)), 32))
        m = _STW_SAVE.match(l)
        if m and frame:
            gprs.add(int(m.group(1)))
        m = _STFD.match(l)
        if m and int(m.group(1)) >= 14:
            fprs.add(int(m.group(1)))
    return frame, len(gprs), len(fprs)


def _frame_detail(la, ra):
    """What a frame-size difference consists of (GCC 2.95: locals start at 8 and grow upward;
    memory locals and inlined functions' frames keep their slots until their block ends; BLKmode
    slots such as a Vec are 8-aligned, so a Vec takes 16 bytes)."""
    t, o = _prologue(la), _prologue(ra)
    parts = []
    if t[1] != o[1]:
        parts.append("saved GPRs %d vs %d" % (t[1], o[1]))
    if t[2] != o[2]:
        parts.append("saved FPRs %d vs %d" % (t[2], o[2]))
    rest = (t[0] - o[0]) - (t[1] - o[1]) * 4 - (t[2] - o[2]) * 8
    if abs(rest) >= 8:
        parts.append("locals %+#x in the original (%s)" % (rest, "more memory locals/temporaries: a local initialized "
                     "from a by-value return, an inline's frame, an outer-scope variable" if rest > 0 else
                     "fewer: narrower scopes let slots be reused, or fewer by-value temporaries"))
    return "frame: " + ("; ".join(parts) if parts else "alignment only")


def diagnose(left, right) -> List[str]:
    """Short hints about what kind of difference this is."""
    L, R = left["instructions"], right["instructions"]
    kinds = {}
    for a in L + R:
        k = a.get("diff_kind")
        if k:
            kinds[k] = kinds.get(k, 0) + 1
    hints = []
    nl = sum(1 for a in L if a.get("instruction"))
    nr = sum(1 for a in R if a.get("instruction"))
    if nl != nr:
        hints.append("ours has %d %s instructions" % (abs(nr - nl), "more" if nr > nl else "fewer"))
    fl = next((_fmt(a) for a in L if _fmt(a).startswith("stwu r1")), None)
    fr = next((_fmt(a) for a in R if _fmt(a).startswith("stwu r1")), None)
    if fl and fr and fl != fr:
        hints.append("frame size: %s vs %s" % (fl.split(",")[1].split("(")[0].strip(), fr.split(",")[1].split("(")[0].strip()))
        hints.append(_frame_detail([_fmt(a) for a in L if a.get("instruction")],
                                   [_fmt(a) for a in R if a.get("instruction")]))
    rows = [(a, b) for a, b in zip(L, R) if a.get("diff_kind") or b.get("diff_kind")]
    if rows and all(a.get("diff_kind") == "DIFF_ARG_MISMATCH" for a, _ in rows):
        regs_only = all(all(REG.match(str(x)) or x == y for x, y in zip(_args(a), _args(b))) for a, b in rows)
        hints.append("register allocation only" if regs_only else "operands only (offsets/constants)")
    elif rows:
        ml = sorted(_norm(_fmt(a)) for a in L if a.get("instruction"))
        mr = sorted(_norm(_fmt(b)) for b in R if b.get("instruction"))
        if ml == mr:
            hints.append("same instructions, different order (statement order / scheduling)")
        fw = sum(1 for a, b in rows if _fmt(a)[:3] in ("lfs", "stf") and _fmt(b)[:3] in ("lwz", "stw"))
        wf = sum(1 for a, b in rows if _fmt(a)[:3] in ("lwz", "stw") and _fmt(b)[:3] in ("lfs", "stf"))
        if fw > 1:
            hints.append("target copies floats (lfs/stfs) where ours copies words: assign the fields")
        if wf > 1:
            hints.append("target copies words where ours copies floats: assign the whole struct")
        inv = sum(1 for a, b in rows if _fmt(a).split(" ")[0] in INVERSE and
                  INVERSE[_fmt(a).split(" ")[0]] == _fmt(b).split(" ")[0])
        if inv:
            hints.append("%d inverted branch%s (if/else order or condition)" % (inv, "es" if inv > 1 else ""))
    return hints


INVERSE = {"beq": "bne", "bne": "beq", "blt": "bge", "bge": "blt", "bgt": "ble", "ble": "bgt",
           "bns": "bso", "bso": "bns"}


def _norm(t):
    return re.sub(r"\b(r|f)\d+\b", "R", t)


def render(left, right, context=1, max_rows=60) -> List[str]:
    L, R = left["instructions"], right["instructions"]
    diff = [bool(a.get("diff_kind") or b.get("diff_kind")) for a, b in zip(L, R)]
    show = [False] * len(diff)
    for i, d in enumerate(diff):
        if d:
            for j in range(max(0, i - context), min(len(diff), i + context + 1)):
                show[j] = True
    out, skipped, shown = [], 0, 0
    for i, (a, b) in enumerate(zip(L, R)):
        if not show[i]:
            skipped += 1
            continue
        if skipped:
            out.append("      ... %d same" % skipped)
            skipped = 0
        if shown >= max_rows:
            out.append("      ... (more differences; -n to show more)")
            return out
        k = KIND.get(a.get("diff_kind") or b.get("diff_kind"), " ")
        out.append("%4d %s %-36s %s" % (i, k, _fmt(a), _fmt(b) if (k != " ") else ""))
        shown += 1
    if skipped:
        out.append("      ... %d same" % skipped)
    return out


def func_source(src, name) -> str:
    c = Ctx(src)
    for f in c.funcs:
        if f.name == name or f.name.split("::")[-1] == name.split("::")[-1] and name.endswith(f.name):
            return src[c.toks[f.a].start:c.toks[f.end].end]
    return ""


def diff(unit_key, func_key, context=1, max_rows=60, show_src=False) -> str:
    unit = build.find_unit(unit_key)
    src = build.read_source(unit)
    d = _json(unit, src, build.workdir("diff"))
    if d is None:
        return "%s does not compile" % unit.name
    left, cands = find_symbol(d, func_key)
    if not left:
        return "no single function matches %r%s" % (func_key, (": " + ", ".join(cands)) if cands else "")
    right = next((s for s in d["right"]["symbols"] if s["name"] == left["name"]), None)
    name = build.short_name(left.get("demangled_name", left["name"]))
    if not right:
        return "%s: not in our object (missing or differently named)" % name
    nl = sum(1 for a in left["instructions"] if a.get("instruction"))
    nr = sum(1 for a in right["instructions"] if a.get("instruction"))
    lines = ["%s  %.1f%%  (target %d / ours %d instructions)" % (name, left.get("match_percent", 0), nl, nr)]
    h = diagnose(left, right)
    if h:
        lines.append("  " + "; ".join(h))
    if left.get("match_percent", 0) < 100:
        lines.append("  row  target                               ours  (! differs, ~ operands, - target only, + ours only)")
        lines += render(left, right, context, max_rows)
    if show_src:
        lines.append(func_source(src, name) or "(source not found)")
    return "\n".join(lines)


# -- solve ---------------------------------------------------------------------------------------

def _eval(unit_name, text, tag):
    unit = build.units()[unit_name]
    wd = build.workdir(tag)
    s = build.score_text(unit, text, wd)
    return None if s is None else {n: (f.size, f.pct, f.demangled) for n, f in s.items()}


def _fscore(sc, syms):
    return sum(sc[n][0] * sc[n][1] for n in syms if n in sc) / max(1, sum(sc[n][0] for n in syms if n in sc))


def _ok_others(base, new, syms):
    return all(n in new and new[n][1] + 1e-4 >= base[n][1] for n in base if n not in syms)


def _climb(unit, src, fname, syms, rules, base, ex, max_steps=20):
    steps, unsafe = [], False
    cur, cur_s = src, base
    tried = set()
    for _ in range(max_steps):
        if _fscore(cur_s, syms) >= 100.0 - 1e-4:
            break
        c = Ctx(cur)
        f = next((x for x in c.funcs if x.name == fname), None)
        if not f:
            break
        cands = []
        for r in rules:
            for s in r.sites(c, f):
                for vi, v in enumerate(s.variants):
                    t = apply_edits(cur, v)
                    if t not in tried:
                        tried.add(t)
                        cands.append((s, t))
        if not cands:
            break
        futs = [ex.submit(_eval, unit.name, t, "solve_%d" % (i % 64)) for i, (_, t) in enumerate(cands)]
        best = None
        for (s, t), fu in zip(cands, futs):
            sc = fu.result()
            if sc is None or not _ok_others(cur_s, sc, syms):
                continue
            g = _fscore(sc, syms) - _fscore(cur_s, syms)
            if g > 1e-4 and (best is None or g > best[0]):
                best = (g, s, t, sc)
        if not best:
            break
        _, s, cur, cur_s = best
        steps.append(s.rule)
        unsafe |= not s.safe
    return steps, cur, cur_s, unsafe


def solve(unit_key, func_key, jobs=None, dry=False, unsafe=True) -> str:
    unit = build.find_unit(unit_key)
    src = build.read_source(unit)
    jobs = jobs or max(1, (os.cpu_count() or 4) - 2)
    d = _json(unit, src, build.workdir("solve_base"))
    if d is None:
        return "%s does not compile" % unit.name
    base = _eval(unit.name, src, "solve_base")
    left, cands = find_symbol(d, func_key)
    if not left:
        return "no single function matches %r%s" % (func_key, (": " + ", ".join(cands)) if cands else "")
    fname = build.short_name(left.get("demangled_name", left["name"]))
    syms = [n for n, v in base.items() if build.short_name(v[2]) == fname]
    rules = list(all_rules().values())
    safe_rules = [r for r in rules if r.safe]
    t0 = time.time()
    with ProcessPoolExecutor(max_workers=jobs) as ex:
        steps, text, sc, used_unsafe = _climb(unit, src, fname, syms, rules if unsafe else safe_rules, base, ex)
        if used_unsafe and _fscore(sc, syms) < 100.0 - 1e-4:
            # an unsafe rewrite is only proven by a full match: redo with safe rules alone
            steps, text, sc, _ = _climb(unit, src, fname, syms, safe_rules, base, ex)
    before, after = _fscore(base, syms), _fscore(sc, syms)
    msg = "%s: %.1f%% -> %.1f%%" % (fname, before, after)
    if steps:
        msg += "  (%s)" % ", ".join(steps)
    else:
        msg += "  (no rule helps)"
    msg += " [%ds]" % (time.time() - t0)
    if steps and not dry:
        undo = os.path.join(build.WORK, "undo", time.strftime("%Y%m%d-%H%M%S"))
        os.makedirs(os.path.join(undo, os.path.dirname(unit.src)), exist_ok=True)
        shutil.copy(os.path.join(build.ROOT, unit.src), os.path.join(undo, unit.src))
        build.write_source(unit, text)
        from .sweep import LOG
        with open(LOG, "a", encoding="utf-8") as f:
            f.write(json.dumps({"kind": "solve", "time": time.strftime("%Y%m%d-%H%M%S"), "unit": unit.name,
                                "func": fname, "before": round(before, 2), "after": round(after, 2),
                                "rules": steps}) + "\n")
    return msg


# -- pick ----------------------------------------------------------------------------------------

def pick(prefix="", n=15, big=False, diag=False) -> str:
    rows = pick_rows(prefix, big)
    if diag:
        return _pick_diag(rows[:n])
    out = ["%-30s %7s %5s  %s" % ("unit", "match", "size", "function (missing bytes %s)" % ("largest first" if big else "smallest first"))]
    for miss, pct, size, name, fn in rows[:n]:
        out.append("%-30s %6.2f%% %5d  %s" % (name, pct, size, fn))
    out.append("(from the last build's report.json; run ninja to refresh)")
    return chr(10).join(out)


def pick_rows(prefix="", big=False):
    """(missing bytes, match, size, unit, function) of every unfinished function, sorted."""
    rep = os.path.join(build.ROOT, "build", build.VERSION, "report.json")
    r = json.load(open(rep, encoding="utf-8"))
    units = build.units()
    rows = []
    for u in r["units"]:
        name = u["name"].split("/", 1)[1] if "/" in u["name"] else u["name"]
        if name not in units or not name.startswith(prefix):
            continue
        for f in u.get("functions", []):
            pct = f.get("fuzzy_match_percent", 0.0)
            size = int(f.get("size", 0))
            if pct < 100.0 and size:
                rows.append(((100.0 - pct) * size / 100.0, pct, size, name, f["name"]))
    rows.sort(reverse=big)
    return rows


def _pick_diag(rows) -> str:
    """One line per function: match, size, name, diagnosis and the first differing row."""
    by_unit = {}
    for row in rows:
        by_unit.setdefault(row[3], []).append(row)
    out = []
    for uname, rs in by_unit.items():
        unit = build.units()[uname]
        d = _json(unit, build.read_source(unit), build.workdir("pickdiag"))
        if d is None:
            out.append("%s: does not compile" % uname)
            continue
        for miss, pct, size, name, fn in rs:
            left = next((x for x in d["left"]["symbols"] if x["name"] == fn), None)
            right = next((x for x in d["right"]["symbols"] if x["name"] == fn), None)
            short = build.short_name(left.get("demangled_name", fn)) if left else fn
            if not left or not right:
                out.append("%5.1f%% %4d %s: no counterpart" % (pct, size, short))
                continue
            h = "; ".join(diagnose(left, right)) or "?"
            first = next(("%s | %s" % (_fmt(a), _fmt(b)) for a, b in zip(left["instructions"], right["instructions"])
                          if a.get("diff_kind") or b.get("diff_kind")), "")
            out.append("%5.1f%% %4d %s [%s]: %s  {%s}" % (left.get("match_percent", 0), size, short, uname, h, first))
    return chr(10).join(out)
