"""NON-MATCHING markers on functions that match now: removes the plain first-draft marker
(`// NON-MATCHING: first draft`) and lists the others (they give reasons that need reading)."""
import os
import re
from concurrent.futures import ProcessPoolExecutor

from . import build, ccode

PLAIN = re.compile(r"^[ \t]*// NON-MATCHING: first draft[ \t]*\r?\n", re.M)
ANY = re.compile(r"^[ \t]*// NON-MATCHING", re.M)


def scan_unit(un, apply=False):
    unit = build.units()[un]
    text = build.read_source(unit)
    if "NON-MATCHING" not in text:
        return un, 0, []
    wd = build.workdir("mk_%s_%d" % (un.replace("/", "_"), os.getpid()))
    fns = build.score_text(unit, text, wd)
    if not fns:
        return un, 0, []
    by = build.by_source_name(fns)
    toks, partner, funcs = ccode.parse(text)
    counts = {}
    for f in funcs:
        counts[f.name] = counts.get(f.name, 0) + 1
    edits, others = [], []
    for f in funcs:
        hits = by.get(f.name, [])
        if counts[f.name] != 1 or len(hits) != 1 or hits[0].pct < 100.0:
            continue
        a, b = toks[f.body].end, toks[f.end].start
        body = text[a:b]
        m = PLAIN.search(body)
        if m:
            edits.append((a + m.start(), a + m.end()))
        elif ANY.search(body):
            others.append(f.name)
    if apply and edits:
        for s, e in sorted(edits, reverse=True):
            text = text[:s] + text[e:]
        build.write_source(unit, text)
    return un, len(edits), others


def _scan(args):
    return scan_unit(*args)


def run(unit_names, apply=False, jobs=None):
    jobs = jobs or max(1, (os.cpu_count() or 4) - 2)
    total, others = 0, []
    with ProcessPoolExecutor(max_workers=jobs) as ex:
        for un, n, oth in ex.map(_scan, [(u, apply) for u in unit_names]):
            total += n
            others += [(un, o) for o in oth]
    return total, others
