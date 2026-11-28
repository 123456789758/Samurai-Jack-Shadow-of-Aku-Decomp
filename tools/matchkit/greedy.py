"""`mk greedy`: try one regex substitution function by function and keep it where the unit improves.

All matches inside one function body (and its initializer list) are replaced together and scored
in memory; the substitution stays in that function when the unit's total rises. Use it for a
one-off rewrite that isn't worth a rule (an accessor written instead of a member, a cast form).
It keeps any improvement, so it can fit noise: look at what it kept before trusting it.
"""
import json
import os
import re
import shutil
import time

from . import build, ccode
from .sweep import EPS, LOG


def run(unit_key: str, pattern: str, replacement: str, dry=False, quiet=False):
    unit = build.find_unit(unit_key)
    pat = re.compile(pattern)
    text = build.read_source(unit).replace("\r\n", "\n")
    wd = build.workdir("greedy_%d" % os.getpid())
    fns = build.score_text(unit, text, wd)
    if fns is None:
        raise SystemExit("%s does not compile" % unit.name)
    best = start = build.total(fns)
    kept, tried = [], 0
    toks, _, funcs = ccode.parse(text)
    done = 0  # functions handled so far (reparsed after each change: later ones shift)
    while done < len(funcs):
        f = funcs[done]
        done += 1
        # the body, and a constructor's initializer list
        a, b = toks[f.init[0] if f.init else f.body].start, toks[f.end].end
        part, n = pat.subn(replacement, text[a:b])
        if not n or part == text[a:b]:
            continue
        tried += 1
        new = text[:a] + part + text[b:]
        r = build.score_text(unit, new, wd)
        if r is not None and build.total(r) > best + EPS:
            best, text = build.total(r), new
            toks, _, funcs = ccode.parse(text)
            kept.append(f.name)
            if not quiet:
                print("  keep %s (%d subs) -> %.3f" % (f.name, n, best), flush=True)
    if kept and not dry:
        stamp = time.strftime("%Y%m%d-%H%M%S")
        undo = os.path.join(build.WORK, "undo", stamp)
        os.makedirs(os.path.join(undo, os.path.dirname(unit.src)), exist_ok=True)
        shutil.copy(os.path.join(build.ROOT, unit.src), os.path.join(undo, unit.src))
        build.write_source(unit, text)
        with open(LOG, "a", encoding="utf-8") as fh:
            fh.write(json.dumps({"kind": "greedy", "unit": unit.name, "pattern": pattern,
                                 "replacement": replacement, "functions": kept, "time": stamp}) + "\n")
    return unit.name, start, best, tried, kept
