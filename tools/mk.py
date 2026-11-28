"""matchkit: learn from matched functions and apply the same fixes everywhere.

  python tools/mk.py pick [prefix] [--big]    functions to match next (closest to done first)
  python tools/mk.py score <unit>             unit score and its worst functions
  python tools/mk.py notes <unit>             the notes on a unit (notes/units.md)
  python tools/mk.py diff <unit> <func> [--src] one function's differing instructions + diagnosis
  python tools/mk.py solve <unit> <func>      let the rules hill-climb one function (parallel)
  python tools/mk.py solve-all [prefix] -n N  solve the N functions closest to matching
  python tools/mk.py start <unit>             snapshot a unit before matching it by hand
  python tools/mk.py done <unit> [--no-sweep] record what changed since `start`: which rules explain
                                              it, a learned rule for the rest; then sweep those rules
                                              over every NonMatching unit
  python tools/mk.py sweep [--rules a,b] [--units all|u1,u2] [-j N] [--dry] [--fresh]
  python tools/mk.py greedy <regex> <repl> <unit> [--dry]
                                              try a substitution function by function, keep it
                                              where the unit's score rises
  python tools/mk.py rules                    built-in and learned rules, with how often they helped
  python tools/mk.py rule <id> --safe|--unsafe|--disable
  python tools/mk.py names [--apply]          name the original's lbl_ symbols our objects name
  python tools/mk.py sizes [--apply]          classes whose size differs from the original (pads the small ones)
  python tools/mk.py undo                     restore the files the last sweep changed

Units are named like game/unk_800F54D0 (any unique substring works). See tools/matchkit/README.md.
"""
import argparse
import json
import os
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

from matchkit import build, focus, greedy, layout, learn, markers, names, sweep  # noqa: E402
from matchkit.rules import RULES  # noqa: E402

SNAP = os.path.join(build.WORK, "snap")


def fmt_pct(fns, syms):
    return "/".join("%.1f" % fns[s].pct for s in syms if s in fns) or "?"


def cmd_score(a):
    u = build.find_unit(a.unit)
    fns = build.score_text(u, build.read_source(u), build.workdir("score"))
    if fns is None:
        sys.exit("%s does not compile" % u.name)
    print("%s: %.2f%% (%d functions, %d at 100%%)" % (u.name, build.total(fns), len(fns),
                                                     sum(1 for f in fns.values() if f.pct >= 100)))
    n = len(unit_notes(u.name))
    if n:
        print("  (%d note%s: mk notes %s)" % (n, "s" if n > 1 else "", u.name))
    worst = sorted((f for f in fns.values() if f.pct < 100), key=lambda f: -f.size * (100 - f.pct))
    for f in worst[:a.n]:
        print("  %6.1f%%  %5d  %s" % (f.pct, f.size, build.short_name(f.demangled)))


def cmd_pick(a):
    print(focus.pick(a.prefix or "", a.n, a.big, a.diag))


def cmd_diff(a):
    print(focus.diff(a.unit, a.func, a.context, a.n, a.src))


def cmd_solve(a):
    print(focus.solve(a.unit, a.func, a.jobs, a.dry, not a.safe_only))


NOTES = os.path.join(build.ROOT, "notes", "units.md")


def unit_notes(name):
    """The bullets of notes/units.md that mention the unit."""
    if not os.path.exists(NOTES):
        return []
    base = name.split("/")[-1]
    keys = [name, base + ".cpp"] + ([base] if base.startswith("unk_") else [])
    text = open(NOTES, encoding="utf-8").read()
    return [b.strip() for b in text.split("\n- ")[1:] if any(k in b for k in keys)]


def cmd_notes(a):
    u = build.find_unit(a.unit)
    notes = unit_notes(u.name)
    print("\n".join("- " + n for n in notes) if notes else "no notes on " + u.name)


def cmd_names(a):
    units = list(build.units())
    renames, skipped = names.scan(units, a.jobs)
    print("%d renames, %d skipped" % (len(renames), len(skipped)))
    for t, n in list(renames.items())[:a.n]:
        print("  %s -> %s" % (t, n))
    if a.apply and renames:
        n = names.apply(renames)
        print("renamed %d in symbols.txt; run ninja and check main.dol: OK" % n)


def cmd_markers(a):
    units = [u for u in build.units() if not a.prefix or u.startswith(a.prefix)]
    n, others = markers.run(units, a.apply, a.jobs)
    print("%d first-draft markers on matching functions%s" % (n, " removed" if a.apply else ""))
    if others:
        print("%d matching functions with other NON-MATCHING comments (read them):" % len(others))
        for un, f in others[:a.n]:
            print("  %s %s" % (un, f))


def cmd_sizes(a):
    found = layout.scan(list(build.units()), a.jobs)
    small, other = [], []
    for name, pairs in sorted(found.items()):
        if len(pairs) != 1:
            other.append("%s: several sizes %s" % (name, sorted(pairs)))
            continue
        t, o = next(iter(pairs))
        (small if o < t else other).append((name, t, o) if o < t else "%s: ours 0x%X, original 0x%X" % (name, o, t))
    print("%d classes too small, %d other mismatches" % (len(small), len(other)))
    for line in other[:a.n]:
        print("  " + line)
    for name, t, o in small:
        if a.apply:
            p = layout.pad(name, o, t)
            print("  %s 0x%X -> 0x%X%s" % (name, o, t, (" (" + os.path.relpath(p, build.ROOT) + ")") if p else ": definition not found"))
        else:
            print("  %s 0x%X -> 0x%X" % (name, o, t))


def cmd_solve_all(a):
    rows = [r for r in focus.pick_rows(a.prefix or "") if r[1] >= a.min][:a.n]
    done = 0
    for miss, pct, size, unit, fn in rows:
        msg = focus.solve(unit, fn, a.jobs, a.dry, True)
        if " -> " in msg and "no rule helps" not in msg:
            print(msg, flush=True)
            done += 1
        elif " -> " not in msg:
            print("  " + msg, flush=True)  # an error
    print("%d of %d functions improved" % (done, len(rows)))


def cmd_start(a):
    u = build.find_unit(a.unit)
    os.makedirs(SNAP, exist_ok=True)
    p = os.path.join(SNAP, u.name.replace("/", "_"))
    shutil.copy(os.path.join(build.ROOT, u.src), p + ".src")
    print("snapshot of %s taken" % u.name)


def next_learned_id():
    os.makedirs(learn.LEARNED, exist_ok=True)
    n = [int(f[1:4]) for f in os.listdir(learn.LEARNED) if f.startswith("L") and f[1:4].isdigit()]
    return "L%03d" % (max(n) + 1 if n else 1)


def cmd_done(a):
    u = build.find_unit(a.unit)
    p = os.path.join(SNAP, u.name.replace("/", "_")) + ".src"
    if not os.path.exists(p):
        sys.exit("no snapshot: run `mk start %s` before editing" % u.name)
    before = open(p, encoding="utf-8").read()
    after = build.read_source(u)
    wd = build.workdir("done")
    fb = build.score_text(u, before, wd)
    fa = build.score_text(u, after, wd)
    if fa is None:
        sys.exit("the current source does not compile")
    idx = sweep._syms_of(fa)
    rules = learn.all_rules()
    used, new_rules = set(), []
    changed = learn.changed_functions(before, after)
    stamp = time.strftime("%Y-%m-%d %H:%M")
    for name in changed:
        syms = idx.get(name, [])
        b = fmt_pct(fb, syms) if fb else "?"
        af = fmt_pct(fa, syms)
        steps, closest = learn.explain(before, after, name, rules)
        line = "%s: %s -> %s" % (name, b, af)
        if steps:
            line += "; rules: " + ", ".join(steps)
            used.update(steps)
        learned = None
        if learn.changed_functions(closest, after).count(name):
            rid = next_learned_id()
            d = learn.learn(closest, after, name, rid, "from %s %s" % (u.name, name))
            if d and not _duplicate(d, rules):
                learn.save_learned(d)
                learned = d
                new_rules.append(rid)
                used.add(rid)
                line += "; learned %s: %s" % (rid, learn.pattern_text(d)[:160])
            elif d:
                line += "; residue matches an existing learned rule"
            else:
                line += "; residue not generalizable"
        print(line)
        with open(sweep.LOG, "a", encoding="utf-8") as f:
            f.write(json.dumps({"kind": "manual", "time": stamp, "unit": u.name, "func": name,
                                "before": b, "after": af, "rules": steps,
                                "learned": learned["id"] if learned else None}) + "\n")
    os.remove(p)
    if new_rules:
        print("new rules are unsafe (kept only when a function then matches); "
              "`mk rule <id> --safe` if the rewrite keeps the meaning")
    if used and not a.no_sweep:
        _do_sweep(sorted(used), list(build.units()), a.jobs, False)


def _duplicate(d, rules):
    for r in rules.values():
        p = getattr(r, "p", None)
        if p and p.pattern == d["pattern"] and p.template == d["template"]:
            return True
    return False


def _do_sweep(rule_names, unit_names, jobs, dry, fresh=False):
    print("sweeping %s over %d units ..." % (", ".join(rule_names), len(unit_names)), flush=True)
    t = time.time()
    results, undo = sweep.run(unit_names, rule_names, jobs=jobs, dry=dry, fresh=fresh)
    print(sweep.summary(results) + " [%ds]" % (time.time() - t))
    if undo:
        print("undo with `mk undo` (%s)" % os.path.relpath(undo, build.ROOT))


def cmd_sweep(a):
    rules = learn.all_rules()
    # by default every rule except the unsafe built-ins (statement swaps), which are costly
    names = a.rules.split(",") if a.rules else [n for n, r in rules.items() if r.safe or n not in RULES]
    for n in names:
        if n not in rules:
            sys.exit("unknown rule " + n)
    if a.units == "all":
        units = list(build.units())
    else:
        units = []
        for x in a.units.split(","):
            hits = [n for n in build.units() if x in n]  # a prefix like game/ takes them all
            if not hits:
                sys.exit("no unit matches " + x)
            units += [n for n in hits if n not in units]
    _do_sweep(names, units, a.jobs, a.dry, a.fresh)


def cmd_greedy(a):
    name, start, best, tried, kept = greedy.run(a.unit, a.pattern, a.replacement, a.dry)
    print("%s: %.3f -> %.3f, %d of %d functions kept%s" % (name, start, best, len(kept), tried,
                                                       " (dry run)" if a.dry and kept else ""))
    if kept and not a.dry:
        print("undo with `mk undo`")


def cmd_rules(a):
    kept = {}
    if os.path.exists(sweep.LOG):
        for line in open(sweep.LOG, encoding="utf-8"):
            e = json.loads(line)
            for r in ([e["rule"]] if e.get("kind") == "sweep" else e.get("rules", [])):
                kept[r] = kept.get(r, 0) + 1
    for r in RULES.values():
        print("%-16s %-6s %4d  %s" % (r.name, "safe" if r.safe else "unsafe", kept.get(r.name, 0), r.doc))
    for r in learn.load_learned().values():
        print("%-16s %-6s %4d  %s" % (r.name, "safe" if r.safe else "unsafe", kept.get(r.name, 0),
                                     learn.pattern_text(r.p.d)[:150]))


def cmd_rule(a):
    p = os.path.join(learn.LEARNED, a.id + ".json")
    if not os.path.exists(p):
        sys.exit("no learned rule " + a.id)
    d = json.load(open(p, encoding="utf-8"))
    if a.safe:
        d["safe"] = True
    if a.unsafe:
        d["safe"] = False
    if a.disable:
        d["disabled"] = True
    learn.save_learned(d)
    print(a.id, "safe" if d.get("safe") else "unsafe", "(disabled)" if d.get("disabled") else "")


def cmd_undo(a):
    root = os.path.join(build.WORK, "undo")
    stamps = sorted(os.listdir(root)) if os.path.isdir(root) else []
    if not stamps:
        sys.exit("nothing to undo")
    d = os.path.join(root, stamps[-1])
    n = 0
    for dp, _, files in os.walk(d):
        for fn in files:
            rel = os.path.relpath(os.path.join(dp, fn), d)
            shutil.copy(os.path.join(dp, fn), os.path.join(build.ROOT, rel))
            n += 1
    shutil.rmtree(d)
    print("restored %d files from %s" % (n, stamps[-1]))


def main():
    ap = argparse.ArgumentParser(prog="mk", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    s = sp.add_parser("score"); s.add_argument("unit"); s.add_argument("-n", type=int, default=12)
    s.set_defaults(fn=cmd_score)
    s = sp.add_parser("start"); s.add_argument("unit"); s.set_defaults(fn=cmd_start)
    s = sp.add_parser("notes"); s.add_argument("unit"); s.set_defaults(fn=cmd_notes)
    s = sp.add_parser("sizes"); s.add_argument("--apply", action="store_true"); s.add_argument("-n", type=int, default=20)
    s.add_argument("-j", "--jobs", type=int); s.set_defaults(fn=cmd_sizes)
    s = sp.add_parser("markers"); s.add_argument("prefix", nargs="?"); s.add_argument("--apply", action="store_true")
    s.add_argument("-n", type=int, default=30); s.add_argument("-j", "--jobs", type=int); s.set_defaults(fn=cmd_markers)
    s = sp.add_parser("names"); s.add_argument("--apply", action="store_true"); s.add_argument("-n", type=int, default=10)
    s.add_argument("-j", "--jobs", type=int); s.set_defaults(fn=cmd_names)
    s = sp.add_parser("pick"); s.add_argument("prefix", nargs="?"); s.add_argument("-n", type=int, default=15)
    s.add_argument("--big", action="store_true", help="most missing bytes first")
    s.add_argument("--diag", action="store_true", help="one-line diagnosis of each"); s.set_defaults(fn=cmd_pick)
    s = sp.add_parser("diff"); s.add_argument("unit"); s.add_argument("func")
    s.add_argument("-c", "--context", type=int, default=1); s.add_argument("-n", type=int, default=60)
    s.add_argument("--src", action="store_true", help="also print the function's source"); s.set_defaults(fn=cmd_diff)
    s = sp.add_parser("solve"); s.add_argument("unit"); s.add_argument("func"); s.add_argument("-j", "--jobs", type=int)
    s.add_argument("--dry", action="store_true"); s.add_argument("--safe-only", action="store_true")
    s.set_defaults(fn=cmd_solve)
    s = sp.add_parser("solve-all"); s.add_argument("prefix", nargs="?"); s.add_argument("-n", type=int, default=50)
    s.add_argument("--min", type=float, default=0.0, help="only functions at least this close")
    s.add_argument("-j", "--jobs", type=int); s.add_argument("--dry", action="store_true")
    s.set_defaults(fn=cmd_solve_all)
    s = sp.add_parser("done"); s.add_argument("unit"); s.add_argument("--no-sweep", action="store_true")
    s.add_argument("-j", "--jobs", type=int); s.set_defaults(fn=cmd_done)
    s = sp.add_parser("sweep"); s.add_argument("--rules"); s.add_argument("--units", default="all")
    s.add_argument("-j", "--jobs", type=int, help="workers (default: cores - 2)")
    s.add_argument("--dry", action="store_true", help="don't write anything")
    s.add_argument("--fresh", action="store_true", help="retry sites earlier sweeps rejected")
    s.set_defaults(fn=cmd_sweep)
    s = sp.add_parser("greedy"); s.add_argument("pattern"); s.add_argument("replacement"); s.add_argument("unit")
    s.add_argument("--dry", action="store_true", help="don't write anything"); s.set_defaults(fn=cmd_greedy)
    s = sp.add_parser("rules"); s.set_defaults(fn=cmd_rules)
    s = sp.add_parser("rule"); s.add_argument("id"); s.add_argument("--safe", action="store_true")
    s.add_argument("--unsafe", action="store_true"); s.add_argument("--disable", action="store_true")
    s.set_defaults(fn=cmd_rule)
    s = sp.add_parser("undo"); s.set_defaults(fn=cmd_undo)
    a = ap.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
