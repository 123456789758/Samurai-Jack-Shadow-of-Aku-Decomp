"""Learning from a hand fix.

When a function was matched by hand, `explain` first tries to reproduce the change with the known
rules (built-in and learned). Whatever is left becomes a new pattern rule: the changed statements
before and after, with the code they share (expressions, blocks) replaced by placeholders, so the
same rewrite can be tried wherever the "before" shape appears.

Learned rules are stored as JSON in tools/matchkit/learned/. They are unsafe by default (kept
by a sweep only when a function then matches completely); `mk rule <id> --safe` marks a rule
whose rewrite keeps the meaning of the code, so that any improvement is kept.
"""
import difflib
import json
import os
import time
from typing import Dict, List, Optional, Tuple

from . import ccode
from .rules import Ctx, Rule, Site, RULES, apply_edits, _key

HERE = os.path.dirname(os.path.abspath(__file__))
LEARNED = os.path.join(HERE, "learned")

class Pattern:
    """A learned rewrite: before/after token templates with placeholders."""

    def __init__(self, d: dict):
        self.d = d
        self.id = d["id"]
        self.pattern = d["pattern"]        # list of {"t": text} or {"v": n}
        self.kinds = {int(k): v for k, v in d["kinds"].items()}  # placeholder -> expr|block
        self.template = d["template"]      # replacement text with \x00n\x00 placeholders
        self.safe = d.get("safe", False)

    # -- matching ----------------------------------------------------------------------------
    def matches(self, c: Ctx, lo: int, hi: int):
        toks, partner = c.toks, c.partner
        P = self.pattern
        out = []
        i = lo
        while i <= hi:
            r = self._m(c, 0, i, hi, {})
            if r:
                end, binds = r
                out.append((i, end - 1, binds))
                i = end
            else:
                i += 1
        return out

    def _m(self, c, pi, ti, hi, binds):
        P = self.pattern
        if pi == len(P):
            return ti, binds
        if ti > hi:
            return None
        item = P[pi]
        toks = c.toks
        if "t" in item:
            if toks[ti].text != item["t"]:
                return None
            return self._m(c, pi + 1, ti + 1, hi, binds)
        k = item["v"]
        if k in binds:
            a, b = binds[k]
            n = b - a + 1
            if ti + n - 1 > hi:
                return None
            if [t.text for t in toks[ti:ti + n]] != [t.text for t in toks[a:b + 1]]:
                return None
            return self._m(c, pi + 1, ti + n, hi, binds)
        if self.kinds[k] == "block":
            if toks[ti].text != "{" or c.partner[ti] < ti or c.partner[ti] > hi:
                return None
            nb = dict(binds)
            nb[k] = (ti, c.partner[ti])
            return self._m(c, pi + 1, c.partner[ti] + 1, hi, nb)
        for e in c.spans[1].get(ti, ()):
            if e > hi:
                break
            nb = dict(binds)
            nb[k] = (ti, e)
            r = self._m(c, pi + 1, e + 1, hi, nb)
            if r:
                return r
        return None

    def instantiate(self, c: Ctx, binds) -> str:
        out = self.template
        for k, (a, b) in binds.items():
            out = out.replace("\x00%d\x00" % k, c.text(a, b))
        return out


class PatternRule(Rule):
    def __init__(self, p: Pattern):
        self.p = p
        self.name = p.id
        self.safe = p.safe
        self.doc = p.d.get("doc", "")

    def sites(self, c, f):
        out, seen = [], {}
        for a, b, binds in self.p.matches(c, f.body + 1, f.end - 1):
            st, en = c.span(a, b)
            rep = self.p.instantiate(c, binds)
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(a, b), seen),
                            [[(st, en, rep)]], safe=self.safe))
        return out


def load_learned() -> Dict[str, PatternRule]:
    out = {}
    if os.path.isdir(LEARNED):
        for fn in sorted(os.listdir(LEARNED)):
            if fn.endswith(".json"):
                d = json.load(open(os.path.join(LEARNED, fn), encoding="utf-8"))
                if not d.get("disabled"):
                    out[d["id"]] = PatternRule(Pattern(d))
    return out


def all_rules() -> Dict[str, Rule]:
    r = dict(RULES)
    r.update(load_learned())
    return r


def save_learned(d: dict):
    os.makedirs(LEARNED, exist_ok=True)
    with open(os.path.join(LEARNED, d["id"] + ".json"), "w", encoding="utf-8") as f:
        json.dump(d, f, indent=1)


# -- explaining a change ------------------------------------------------------------------------

def _func(c: Ctx, name: str):
    for f in c.funcs:
        if f.name == name:
            return f
    return None


def _body_tokens(c: Ctx, f) -> List[str]:
    return [t.text for t in c.toks[f.a:f.end + 1]]


def tok_dist(a: List[str], b: List[str]) -> int:
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    m = sum(x.size for x in sm.get_matching_blocks())
    return len(a) + len(b) - 2 * m


def changed_functions(before: str, after: str) -> List[str]:
    cb, ca = Ctx(before), Ctx(after)
    bf = {f.name: _body_tokens(cb, f) for f in cb.funcs}
    out = []
    for f in ca.funcs:
        if f.name in bf and bf[f.name] != _body_tokens(ca, f):
            out.append(f.name)
        elif f.name not in bf:
            out.append(f.name)
    return out


def explain(before: str, after: str, fname: str, rules: Dict[str, Rule], max_steps=8):
    """Greedily applies rules inside fname to bring `before` closer to `after`.

    Returns (steps, text) where steps are the rule names used and text the closest version.
    """
    ca = Ctx(after)
    fa = _func(ca, fname)
    if not fa:
        return [], before
    target = _body_tokens(ca, fa)
    cur = before
    steps = []
    for _ in range(max_steps):
        c = Ctx(cur)
        f = _func(c, fname)
        if not f:
            break
        d0 = tok_dist(_body_tokens(c, f), target)
        if d0 == 0:
            break
        best = None
        for r in rules.values():
            for s in r.sites(c, f):
                for v in s.variants:
                    new = apply_edits(cur, v)
                    cn = Ctx(new)
                    fn = _func(cn, fname)
                    if not fn:
                        continue
                    d = tok_dist(_body_tokens(cn, fn), target)
                    if d < d0 and (best is None or d < best[0]):
                        best = (d, r.name, new)
        if not best:
            break
        steps.append(best[1])
        cur = best[2]
    return steps, cur


def _changed_range(ca: Ctx, fa, cb: Ctx, fb):
    """Token ranges (in ca and cb) of the smallest run of sibling statements holding the change."""
    ta = [t.text for t in ca.toks[fa.body:fa.end + 1]]
    tb = [t.text for t in cb.toks[fb.body:fb.end + 1]]
    p = 0
    while p < min(len(ta), len(tb)) and ta[p] == tb[p]:
        p += 1
    s = 0
    while s < min(len(ta), len(tb)) - p and ta[-1 - s] == tb[-1 - s]:
        s += 1
    lo_a, hi_a = fa.body + p, fa.end - s
    if hi_a < lo_a:
        hi_a = lo_a
    # expand to whole statements of one block in the 'before' version
    blk = _enclosing_block(fa.root, lo_a, hi_a)
    if blk is None:
        return None
    kids = [k for k in blk.kids if k.b >= lo_a and k.a <= hi_a]
    if not kids:
        return None
    a0, a1 = kids[0].a, kids[-1].b
    pre = a0 - fa.body
    post = fa.end - a1
    b0 = fb.body + pre
    b1 = fb.end - post
    if b1 < b0:
        return None
    return (a0, a1), (b0, b1)


def _enclosing_block(s, lo, hi, best=None):
    if s.kind == "block" and s.a < lo and hi < s.b:
        best = s
    for k in ([*s.kids] + ([s.then] if s.then else []) + ([s.other] if s.other else [])):
        if k.a <= lo and hi <= k.b:
            return _enclosing_block(k, lo, hi, best)
    return best


def generalize(cb: Ctx, rb, ca: Ctx, ra, rid: str, doc: str) -> Optional[dict]:
    """Builds a pattern rule from the before (cb, rb) and after (ca, ra) token ranges."""
    (b0, b1), (a0, a1) = rb, ra
    if b1 - b0 > 400:
        return None
    btx = [t.text for t in cb.toks]
    atx = [t.text for t in ca.toks]
    # candidate chunks of the 'before' range: whole subexpressions and blocks, longest first
    cands = []
    for i, j in cb.spans[0]:
        if b0 <= i and j <= b1:
            cands.append((j - i + 1, i, j, "expr"))
    for i in range(b0, b1 + 1):
        if cb.toks[i].text == "{" and i < cb.partner[i] <= b1:
            cands.append((cb.partner[i] - i + 1, i, cb.partner[i], "block"))
    cands.sort(key=lambda x: (-x[0], x[1]))
    used_b = [False] * len(btx)
    used_a = [False] * len(atx)
    chunks = []  # (n, b-range, kind, [a-ranges])
    for n, i, j, kind in cands:
        if any(used_b[i:j + 1]):
            continue
        seq = btx[i:j + 1]
        occ = []
        k = a0
        while k + n - 1 <= a1:
            if atx[k:k + n] == seq and not any(used_a[k:k + n]):
                occ.append((k, k + n - 1))
                k += n
            else:
                k += 1
        if not occ:
            continue
        if kind == "expr" and n == 1 and cb.toks[i].kind not in ("id", "num", "str"):
            continue
        idx = len(chunks)
        chunks.append((idx, (i, j), kind, occ))
        for x in range(i, j + 1):
            used_b[x] = True
        for (p, q) in occ:
            for x in range(p, q + 1):
                used_a[x] = True
    # the pattern
    pattern = []
    i = b0
    starts = {ch[1][0]: ch for ch in chunks}
    while i <= b1:
        if i in starts:
            ch = starts[i]
            pattern.append({"v": ch[0]})
            i = ch[1][1] + 1
        else:
            pattern.append({"t": btx[i]})
            i += 1
    if all("v" in p for p in pattern):
        return None  # no anchor at all: too general
    # the replacement text, keeping the example's layout
    st, en = ca.toks[a0].start, ca.toks[a1].end
    repl = []
    pos = st
    occs = sorted((p, q, ch[0]) for ch in chunks for (p, q) in ch[3])
    for p, q, k in occs:
        repl.append(ca.src[pos:ca.toks[p].start])
        repl.append("\x00%d\x00" % k)
        pos = ca.toks[q].end
    repl.append(ca.src[pos:en])
    return {
        "id": rid,
        "doc": doc,
        "pattern": pattern,
        "kinds": {str(ch[0]): ch[2] for ch in chunks},
        "template": "".join(repl),
        "safe": False,
        "created": time.strftime("%Y-%m-%d %H:%M"),
        "before": cb.text(b0, b1),
        "after": ca.text(a0, a1),
    }


def learn(before: str, after: str, fname: str, rid: str, doc: str) -> Optional[dict]:
    cb, ca = Ctx(before), Ctx(after)
    fb, fa = _func(cb, fname), _func(ca, fname)
    if not fb or not fa:
        return None
    r = _changed_range(cb, fb, ca, fa)
    if not r:
        return None
    rb, ra = r
    return generalize(cb, rb, ca, ra, rid, doc)


def pattern_text(d: dict) -> str:
    """A one-line rendering of a learned rule: before => after."""
    names = "abcdefghijklmnopqrstuvwxyz"
    pat = " ".join(("$" + names[p["v"] % 26]) if "v" in p else p["t"] for p in d["pattern"])
    t = d["template"]
    for k in d["kinds"]:
        t = t.replace("\x00%s\x00" % k, "$" + names[int(k) % 26])
    return pat + "  =>  " + " ".join(t.split())
