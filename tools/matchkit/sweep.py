"""Sweeps: try rules everywhere and keep what objdiff confirms.

Per unit: each round takes untried sites (one per function and lane; functions already at 100%
are skipped), compiles each lane's sites together once per variant, and keeps a site's best
variant when its function improved (safe rules) or now matches completely (unsafe rules). The kept
set is compiled again and must not lower any function; otherwise the sites are re-checked one at
a time. A batch that doesn't compile is split in halves until the culprit is found.

Speed: a round costs a few builds however many functions it covers, so a unit's time is set by
its function with the most sites. The planner gives such functions shards of their own (each
swept by its own worker on its own copy, then spliced together and checked with one more build)
and lanes (parallel builds in one round, each trying a different site of the same function).
Tasks run largest first. Sites that were tried and rejected are remembered (build/matchkit/cache)
as long as their function's text and their rule's version are unchanged (rule_versions), so a
later sweep only tries what is new, and an edited rule retries only its own sites (--fresh
forgets everything). Workers save their rejections every round, so a stopped sweep keeps them.
"""
import hashlib
import json
import math
import os
import shutil
import threading
import time
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor, as_completed
from typing import Dict, List

from . import build
from .learn import all_rules
from .rules import Ctx, apply_edits

EPS = 1e-4
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "log.jsonl")
CACHE = os.path.join(build.WORK, "cache")
BUILDS_PER_SITE = 2.5  # variants plus verification, measured


_slots = None  # a sweep's build slots (one per job), shared by every worker's lanes


def _init_worker(slots):
    global _slots
    _slots = slots


def _build(unit, text, wd):
    """A trial build inside one of the sweep's slots: the lanes of all workers together never
    run more builds than there are jobs, so a shard can have many lanes and still only uses
    the cores the others leave free (at the end of a sweep, all of them)."""
    if _slots is None:
        return build.score_text(unit, text, wd)
    with _slots:
        return build.score_text(unit, text, wd)


def _fsum(fns: Dict[str, build.Fn], names) -> float:
    return sum(fns[n].size * fns[n].pct for n in names if n in fns)


def _no_drop(base, new) -> bool:
    return all(new.get(n) is not None and new[n].pct + EPS >= f.pct for n, f in base.items())


def _syms_of(fns: Dict[str, build.Fn]):
    idx = {}
    for n, f in fns.items():
        short = build.short_name(f.demangled)
        short = short.split("<")[0] if "<" in short else short
        idx.setdefault(short, []).append(n)
    return idx


def _fkeys(c: Ctx):
    """(name, occurrence) of each function, in source order."""
    seen, out = {}, []
    for f in c.funcs:
        n = seen.get(f.name, 0)
        seen[f.name] = n + 1
        out.append((f.name, n))
    return out


def _cache_file(unit_name):
    return os.path.join(CACHE, unit_name.replace("/", "_") + ".json")


PARTS = os.path.join(CACHE, "parts")  # rejections written by workers as they go
_versions = None


def rule_versions() -> Dict[str, str]:
    """A hash per rule of what decides its sites and verdicts: its own code (a learned rule's
    definition), the shared helpers of rules.py, the C++ reader and the scoring method. A
    cached rejection only counts while its rule's version is unchanged, so editing one rule
    retries just that rule's sites."""
    global _versions
    if _versions is None:
        import inspect
        from . import ccode, cexpr, rules as R
        allr = all_rules()
        shared = inspect.getsource(R)
        own = {}
        for name, r in allr.items():
            if hasattr(r, "p"):  # learned
                own[name] = json.dumps(r.p.d, sort_keys=True)
            else:
                own[name] = inspect.getsource(type(r))
                shared = shared.replace(own[name], "")
        shared += inspect.getsource(ccode) + inspect.getsource(cexpr) + build.SCORING
        if any(hasattr(r, "p") for r in allr.values()):
            from . import learn
            shared += inspect.getsource(learn.Pattern) + inspect.getsource(learn.PatternRule)
        _versions = {n: hashlib.sha1((shared + o).encode("utf-8")).hexdigest()[:8] for n, o in own.items()}
    return _versions


def _parts_of(unit_name):
    pre = unit_name.replace("/", "_") + "."
    try:
        return [os.path.join(PARTS, n) for n in os.listdir(PARTS) if n.startswith(pre)]
    except OSError:
        return []


def _read_entries(unit_name) -> Dict[str, str]:
    """Rejected site key -> the version of its rule when it was rejected (the main file, then
    what stopped or running workers saved). A list is the old format, from before versions:
    its entries count as current."""
    out: Dict[str, str] = {}
    p = _cache_file(unit_name)
    if os.path.exists(p):
        try:
            d = json.load(open(p, encoding="utf-8"))
        except ValueError:
            d = {}
        if isinstance(d, list):
            vs = rule_versions()
            out = {k: vs.get(k.split("|")[0], "") for k in d}
        else:
            out = d.get("bad", {})
    for part in _parts_of(unit_name):
        try:
            for line in open(part, encoding="utf-8"):
                k, _, v = line.rstrip("\n").rpartition("\t")
                if k:
                    out[k] = v
        except OSError:
            pass
    return out


def _load_cache(unit_name):
    vs = rule_versions()
    return {k for k, v in _read_entries(unit_name).items() if v and vs.get(k.split("|")[0]) == v}


def _save_part(unit_name, shard, keys):
    """Appends a worker's new rejections, so a stopped sweep keeps them."""
    if not keys:
        return
    vs = rule_versions()
    os.makedirs(PARTS, exist_ok=True)
    p = os.path.join(PARTS, "%s.%d.%d.txt" % (unit_name.replace("/", "_"), shard, os.getpid()))
    with open(p, "a", encoding="utf-8") as f:
        f.write("".join("%s\t%s\n" % (k, vs.get(k.split("|")[0], "")) for k in keys))


def _store_cache(unit_name, new_keys):
    """Folds the parts and new rejections into the unit's file; drops entries of old versions."""
    vs = rule_versions()
    ent = {k: v for k, v in _read_entries(unit_name).items() if v and vs.get(k.split("|")[0]) == v}
    for k in new_keys:
        ent[k] = vs.get(k.split("|")[0], "")
    os.makedirs(CACHE, exist_ok=True)
    tmp = _cache_file(unit_name) + ".tmp"
    json.dump({"bad": dict(sorted(ent.items()))}, open(tmp, "w", encoding="utf-8"))
    os.replace(tmp, _cache_file(unit_name))
    for part in _parts_of(unit_name):
        try:
            os.remove(part)
        except OSError:
            pass


def _ftext_hash(c: Ctx, f):
    return hashlib.sha1(c.src[c.toks[f.a].start:c.toks[f.end].end].encode("utf-8")).hexdigest()[:10]


def _span(site):
    es = [e for v in site.variants for e in v]
    return min(e[0] for e in es), max(e[1] for e in es)


def sweep_unit(unit_name: str, rule_names: List[str], shard=0, nshards=1, funcs=None, lanes=1,
               fresh=False, max_rounds=400, time_limit=1200, save=False):
    """save: append each round's rejections to the cache as it goes (sweeps that write)."""
    t0 = time.time()
    unit = build.units()[unit_name]
    rules = all_rules()
    rules = [rules[r] for r in rule_names if r in rules]
    tag = "%s_%d_%d" % (unit_name.replace("/", "_"), shard, os.getpid())
    wds = [build.workdir("%s_%d" % (tag, j)) for j in range(lanes)]
    src = build.read_source(unit)
    res = {"unit": unit_name, "shard": shard, "nshards": nshards, "accepted": [], "tried": 0,
           "compiles": 1, "rounds": 0, "error": None, "before": None, "after": None, "rejected": []}
    mine = {tuple(k) for k in funcs} if funcs is not None else set(_fkeys(Ctx(src)))
    res["funcs"] = sorted(mine)
    base = _build(unit, src, wds[0])
    if base is None:
        res["error"] = "does not compile"
        return res
    res["before"] = build.total(base)
    known_bad = set() if fresh else _load_cache(unit_name)
    tasm = build.target_asm(unit)
    tried = set()
    lock = threading.Lock()
    pool = ThreadPoolExecutor(max_workers=lanes) if lanes > 1 else None
    for _ in range(max_rounds):
        if time.time() - t0 > time_limit:
            break
        c = Ctx(src)
        idx = _syms_of(base)
        picks = []  # (site, syms, cache key, lane)
        for key, f in zip(_fkeys(c), c.funcs):
            if key not in mine:
                continue
            syms = idx.get(f.name, [])
            if syms and all(base[s].pct >= 100.0 - EPS for s in syms):
                continue
            fh = _ftext_hash(c, f)
            asm = "".join(tasm.get(n, "") for n in syms)
            spans = []
            for r in rules:
                for s in r.sites(c, f):
                    if len(spans) >= lanes:
                        break
                    if s.key in tried:
                        continue
                    if s.key + "|" + fh in known_bad or not r.wants(s, asm):
                        tried.add(s.key)
                        continue
                    sp = _span(s)
                    if any(sp[0] < b and a < sp[1] for a, b in spans):
                        continue  # overlaps a site already taken this round: next round
                    tried.add(s.key)
                    spans.append(sp)
                    picks.append((s, syms, s.key + "|" + fh, len(spans) - 1))
                if len(spans) >= lanes:
                    break
        if not picks:
            break
        res["rounds"] += 1
        res["tried"] += len(picks)
        if res["rounds"] % 3 == 0:
            _note_rate(unit_name, time.time() - t0, res["rounds"])
        best = {}  # pick index -> (gain, variant edits)
        nvar = max(len(s.variants) for s, _, _, _ in picks)
        for vi in range(nvar):
            jobs = []
            for j in range(lanes):
                group = [k for k, (s, _, _, ln) in enumerate(picks) if ln == j and vi < len(s.variants)]
                if group:
                    jobs.append((group, wds[j]))
            if pool and len(jobs) > 1:
                list(pool.map(lambda gw: _try_group(unit, src, base, picks, gw[0], vi, best, gw[1], res, lock), jobs))
            else:
                for g, w in jobs:
                    _try_group(unit, src, base, picks, g, vi, best, w, res, lock)
        accepted = []
        if best:
            keep = sorted(best.items())
            cand = apply_edits(src, [e for _, (g, v) in keep for e in v])
            new = _build(unit, cand, wds[0])
            res["compiles"] += 1
            if new is not None and _no_drop(base, new) and build.total(new) > build.total(base) + EPS:
                accepted = [k for k, _ in keep]
            else:
                new, cand = base, src
                # last in the file first, so the earlier sites' offsets stay valid
                for k, (g, v) in sorted(keep, key=lambda kv: -min(e[0] for e in kv[1][1])):
                    trial = apply_edits(cand, v)
                    n1 = _build(unit, trial, wds[0])
                    res["compiles"] += 1
                    if n1 is not None and _no_drop(new, n1) and build.total(n1) > build.total(new) + EPS:
                        accepted.append(k)
                        cand, new = trial, n1
        new_rej = [ck for k, (_, _, ck, _) in enumerate(picks) if k not in accepted]
        res["rejected"] += new_rej
        if save:
            _save_part(unit_name, shard, new_rej)
        if not accepted:
            continue
        for k in accepted:
            s, sy, _, _ = picks[k]
            res["accepted"].append({"rule": s.rule, "func": s.func,
                                    "before": [round(base[n].pct, 2) for n in sy if n in base],
                                    "after": [round(new[n].pct, 2) for n in sy if n in new]})
        # the rewritten sites must not be undone by trying them again
        cnew = Ctx(cand)
        done = {picks[k][0].func for k in accepted}
        for f in cnew.funcs:
            if f.name in done:
                for r in rules:
                    for s in r.sites(cnew, f):
                        tried.add(s.key)
        src, base = cand, new
    if pool:
        pool.shutdown()
    res["after"] = build.total(base)
    res["seconds"] = time.time() - t0
    res["cut"] = time.time() - t0 > time_limit  # stopped early: sites left untried
    res["text"] = src if res["accepted"] else None
    for w in wds:
        shutil.rmtree(w, ignore_errors=True)
    return res


def _try_group(unit, src, base, picks, group, vi, best, wd, res, lock):
    """Builds the group's variant vi together; halves the group when it doesn't compile."""
    if not group:
        return
    edits = [e for k in group for e in picks[k][0].variants[vi]]
    new = _build(unit, apply_edits(src, edits), wd)
    with lock:
        res["compiles"] += 1
    if new is None:
        if len(group) > 1:
            h = len(group) // 2
            _try_group(unit, src, base, picks, group[:h], vi, best, wd, res, lock)
            _try_group(unit, src, base, picks, group[h:], vi, best, wd, res, lock)
        return
    for k in group:
        site, syms, _, _ = picks[k]
        if syms:
            gain = _fsum(new, syms) - _fsum(base, syms)
            whole = all(new[n].pct >= 100.0 - EPS for n in syms if n in new)
        else:
            gain = build.total(new) - build.total(base)
            whole = False
        if gain <= EPS or (not site.safe and not whole):
            continue
        with lock:
            if k not in best or gain > best[k][0]:
                best[k] = (gain, site.variants[vi])


# -- running a sweep ---------------------------------------------------------------------------

def build_seconds(unit) -> float:
    """Rough seconds per trial build (compile + score) for a unit without timing history."""
    size = os.path.getsize(unit.target_obj) if os.path.exists(unit.target_obj) else 50000
    return 0.2 + size / 250000.0


TIMING = os.path.join(CACHE, "timing")  # one file per unit: measured seconds per round


def _timing_file(unit_name):
    return os.path.join(TIMING, unit_name.replace("/", "_") + ".txt")


def _load_timing():
    t = {}
    for u in build.units():
        try:
            t[u] = float(open(_timing_file(u)).read())
        except (OSError, ValueError):
            pass
    return t


def _note_rate(unit_name, seconds, rounds):
    """Each worker writes its unit's seconds per round as it goes (its own file, so a stopped
    sweep keeps them); the slowest shard's rate wins (under load, verification included)."""
    if rounds < 3:
        return
    rate = seconds / rounds
    try:
        old = float(open(_timing_file(unit_name)).read())
    except (OSError, ValueError):
        old = 0.0
    if rate > old or rounds == 3:
        os.makedirs(TIMING, exist_ok=True)
        with open(_timing_file(unit_name), "w") as f:
            f.write("%.3f" % rate)


def plan(unit_names, rule_names, jobs, fresh):
    """Tasks (unit, shard, nshards, functions, lanes), longest first.

    A unit's rounds are set by its function with the most untried sites (a round tries one site
    per function and lane). Functions whose chain of builds is longer than the target get a shard
    of their own, with lanes to shorten it; the rest of the unit is one more shard."""
    rules = all_rules()
    rules = [rules[r] for r in rule_names if r in rules]
    timing = _load_timing()
    units = {}
    for u in unit_names:
        unit = build.units()[u]
        c = Ctx(build.read_source(unit))
        bad = set() if fresh else _load_cache(u)
        # seconds per site: measured per round in earlier sweeps, else estimated
        per_site = timing.get(u) or BUILDS_PER_SITE * build_seconds(unit)
        tasm = build.target_asm(unit)
        idx = {}
        for name in tasm:
            idx.setdefault(name.split("__")[0], []).append(name)
        chains = []
        for key, f in zip(_fkeys(c), c.funcs):
            fh = _ftext_hash(c, f)
            short = f.name.split("::")[-1]
            asm = "".join(tasm[n] for n in idx.get(short, []))
            n = sum(1 for r in rules for s in r.sites(c, f) if s.key + "|" + fh not in bad and r.wants(s, asm))
            if n:
                chains.append((n * per_site, key))
        if chains:
            units[u] = sorted(chains, reverse=True)
    if not units:
        return []
    target = max(30.0, sum(ch[0][0] for ch in units.values()) / jobs)
    tasks = []
    for u, chains in units.items():
        heavy = [ch for ch in chains if ch[0] > target][:jobs - 1]
        rest = chains[len(heavy):]
        # lanes only take a build slot while they build, so a heavy shard gets one per job:
        # it shares the cores while other tasks run and has them all once they are done
        # (started longest first by the time they'd take with their share of the cores)
        shards = [([key], jobs, min(8, math.ceil(t / target))) for t, key in heavy]
        if rest:
            shards.append(([key for _, key in rest], 1, 1))
        for i, (keys, lanes, share) in enumerate(shards):
            chain = max(t for t, k in chains if k in set(keys))
            tasks.append((chain / share, u, i, len(shards), keys, lanes))
    tasks.sort(key=lambda t: -t[0])
    return [t[1:] for t in tasks]


def splice(base_src: str, parts) -> str:
    """The base source with each part's own functions taken from that part's text."""
    cb = Ctx(base_src)
    reps = []
    keys = _fkeys(cb)
    for text, funcs in parts:
        cp = Ctx(text)
        mine = {tuple(k) for k in funcs}
        pf = dict(zip(_fkeys(cp), cp.funcs))
        for key, f in zip(keys, cb.funcs):
            if key in mine and key in pf:
                g = pf[key]
                new = cp.src[cp.toks[g.a].start:cp.toks[g.end].end]
                st, en = cb.toks[f.a].start, cb.toks[f.end].end
                if cb.src[st:en] != new:
                    reps.append((st, en, new))
    return apply_edits(base_src, reps)


def _merge(unit_name, shard_results, wd):
    """Splices the shards of a unit together; keeps the shards that don't lower anything."""
    unit = build.units()[unit_name]
    base_src = build.read_source(unit)
    good = [r for r in shard_results if r.get("text")]
    if not good:
        return None, [], None
    base = build.score_text(unit, base_src, wd)
    text = splice(base_src, [(r["text"], r["funcs"]) for r in good])
    new = build.score_text(unit, text, wd)
    if new is not None and base is not None and _no_drop(base, new):
        return text, good, new
    kept, cur, cur_s = [], base_src, base
    for r in good:
        t = splice(cur, [(r["text"], r["funcs"])])
        n1 = build.score_text(unit, t, wd)
        if n1 is not None and cur_s is not None and _no_drop(cur_s, n1) and build.total(n1) > build.total(cur_s) + EPS:
            kept.append(r)
            cur, cur_s = t, n1
    return (cur if kept else None), kept, cur_s


def run(unit_names: List[str], rule_names: List[str], jobs=None, dry=False, quiet=False, fresh=False):
    jobs = jobs or max(1, (os.cpu_count() or 4) - 2)
    stamp = time.strftime("%Y%m%d-%H%M%S")
    undo = os.path.join(build.WORK, "undo", stamp)
    tasks = plan(unit_names, rule_names, jobs, fresh)
    # one worker per job; the slots keep the builds of all workers' lanes to `jobs` at a time
    import multiprocessing
    slots = multiprocessing.Manager().BoundedSemaphore(jobs)
    procs = max(1, min(jobs, len(tasks)))
    by_unit: Dict[str, list] = {}
    results = []
    wd = build.workdir("merge_%d" % os.getpid())
    with ProcessPoolExecutor(max_workers=procs, initializer=_init_worker, initargs=(slots,)) as ex:
        futs = {ex.submit(sweep_unit, u, rule_names, i, k, keys, lanes, fresh, save=not dry): (u, i, k)
                for u, i, k, keys, lanes in tasks}
        for fu in as_completed(futs):
            u, i, k = futs[fu]
            try:
                r = fu.result()
            except Exception as e:  # keep going
                r = {"unit": u, "shard": i, "nshards": k, "error": repr(e), "accepted": [], "tried": 0,
                     "rejected": []}
            by_unit.setdefault(u, []).append(r)
            if len(by_unit[u]) < k:
                continue
            ur = _finish_unit(u, by_unit.pop(u), wd, dry, undo)
            results.append(ur)
            if not quiet and ur["accepted"]:
                print("  %-34s %6.2f -> %6.2f  %s" % (u, ur["before"], ur["after"],
                      ", ".join(sorted({a["rule"] for a in ur["accepted"]}))), flush=True)
    if not dry:
        with open(LOG, "a", encoding="utf-8") as f:
            for r in results:
                for a in r["accepted"]:
                    f.write(json.dumps(dict(a, kind="sweep", unit=r["unit"], time=stamp)) + "\n")
    shutil.rmtree(wd, ignore_errors=True)
    return results, (undo if os.path.isdir(undo) else None)


def _finish_unit(u, parts, wd, dry, undo):
    unit = build.units()[u]
    errs = [p["error"] for p in parts if p.get("error")]
    ur = {"unit": u, "accepted": [], "tried": sum(p.get("tried", 0) for p in parts),
          "compiles": sum(p.get("compiles", 0) for p in parts),
          "seconds": max((p.get("seconds", 0) for p in parts), default=0),
          "shards": len(parts), "error": errs[0] if errs else None,
          "cut": any(p.get("cut") for p in parts),
          "before": next((p["before"] for p in parts if p.get("before") is not None), None)}
    ur["after"] = ur["before"]
    if len(parts) == 1:
        p = parts[0]
        text, kept = p.get("text"), ([p] if p.get("text") else [])
        if text:
            ur["after"] = p["after"]
    else:
        text, kept, scores = _merge(u, parts, wd)
        if text and scores:
            ur["after"] = build.total(scores)
    for p in kept:
        ur["accepted"] += p["accepted"]
    if text and not dry:
        os.makedirs(os.path.join(undo, os.path.dirname(unit.src)), exist_ok=True)
        shutil.copy(os.path.join(build.ROOT, unit.src), os.path.join(undo, unit.src))
        build.write_source(unit, text)
    # remember what was rejected (keyed by the function's text, so edits invalidate it)
    rej = set()
    for p in parts:
        rej.update(p.get("rejected", []))
    if not dry:
        _store_cache(u, rej)
    return ur


def summary(results) -> str:
    acc = [a for r in results for a in r["accepted"]]
    by_rule = {}
    for a in acc:
        by_rule[a["rule"]] = by_rule.get(a["rule"], 0) + 1
    full = [a for a in acc if a["after"] and all(x >= 100.0 for x in a["after"])]
    errs = [r for r in results if r.get("error")]
    lines = ["%d units, %d sites tried, %d kept (%s), %d functions now 100%%" % (
        len(results), sum(r.get("tried", 0) for r in results), len(acc),
        ", ".join("%s %d" % kv for kv in sorted(by_rule.items())) or "-", len(full))]
    slow = sorted((r for r in results if r.get("seconds")), key=lambda r: -r["seconds"])[:3]
    if slow:
        lines.append("slowest: " + ", ".join("%s %ds (%d builds, %d shards)" % (
            r["unit"], r["seconds"], r["compiles"], r["shards"]) for r in slow))
    cut = [r["unit"] for r in results if r.get("cut")]
    if cut:
        lines.append("hit the time limit (sites left untried; the next sweep shards them by the "
                     "measured times): " + ", ".join(cut))
    if errs:
        lines.append("errors: " + ", ".join("%s (%s)" % (r["unit"], str(r["error"])[:40]) for r in errs[:8]))
    return "\n".join(lines)
