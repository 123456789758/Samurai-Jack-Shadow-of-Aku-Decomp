"""Rewrite rules: each finds sites in a function and offers one or more rewrites (variants).

A rule never decides whether a rewrite is right; the sweep compiles each variant and keeps it only
when objdiff says the function got closer to the original. "safe" rules preserve the meaning of
the code, so any improvement is kept. Unsafe ones (e.g. reordering statements) are kept only
when they make the function match completely.

To add a rule: subclass Rule, implement sites(), and add it to RULES. Keep each variant a list
of (start, end, replacement) character edits on the source.
"""
import hashlib
import re
from dataclasses import dataclass, field
from typing import Dict, List, Tuple

from . import ccode

Edit = Tuple[int, int, str]

CMP_FLIP = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}
CMP_SWAP = {"==": "==", "!=": "!=", "<": ">", ">": "<", "<=": ">=", ">=": "<="}


@dataclass
class Site:
    rule: str
    func: str            # qualified name of the function it's in
    key: str             # stable identity (rule, function, text)
    variants: List[List[Edit]] = field(default_factory=list)
    safe: bool = True


class Ctx:
    """A parsed source with helpers for rules."""

    def __init__(self, src: str):
        self.src = src
        self.toks, self.partner, self.funcs = ccode.parse(src)

    def text(self, a, b):
        return ccode.text_of(self.src, self.toks, a, b)

    def fexpr(self, f):
        """(subexpression spans, binary operators, casts) of one function."""
        if not hasattr(self, "_fexpr"):
            self._fexpr = {}
        if f.body not in self._fexpr:
            from .cexpr import expr_spans
            bins, casts = [], []
            sp = expr_spans(self.toks, self.partner, f.root, bins, casts)
            self._fexpr[f.body] = (sp, bins, casts)
        return self._fexpr[f.body]

    @property
    def spans(self):
        """Subexpression spans of all functions, and their ends by start token."""
        if not hasattr(self, "_spans"):
            from .cexpr import expr_spans
            sp = set()
            for f in self.funcs:
                sp |= expr_spans(self.toks, self.partner, f.root)
            ends = {}
            for a, b in sp:
                ends.setdefault(a, []).append(b)
            for v in ends.values():
                v.sort()
            self._spans = (sp, ends)
        return self._spans

    def span(self, a, b):
        return self.toks[a].start, self.toks[b].end

    def tx(self, i):
        return self.toks[i].text if 0 <= i < len(self.toks) else ""

    def indent_of(self, i):
        s = self.src.rfind("\n", 0, self.toks[i].start) + 1
        m = re.match(r"[ \t]*", self.src[s:])
        return m.group()

    def top_level(self, a, b, ops):
        """Indices of tokens in ops at bracket depth 0 within a..b."""
        out = []
        i = a
        while i <= b:
            t = self.toks[i]
            if t.text in ccode.OPEN and self.partner[i] > i:
                i = self.partner[i] + 1
                continue
            if t.kind == "punct" and t.text in ops:
                out.append(i)
            i += 1
        return out

    def is_primary(self, a, b):
        """a..b is one operand: a name, number or parenthesized group with postfixes."""
        if a > b:
            return False
        i = a
        t = self.toks[i]
        if t.text == "(":
            i = self.partner[i] + 1
        elif t.kind in ("id", "num", "str") and t.text not in ("sizeof", "new", "delete"):
            i += 1
        else:
            return False
        while i <= b:
            x = self.tx(i)
            if x in ("(", "[") and self.partner[i] > i:
                i = self.partner[i] + 1
            elif x in (".", "->", "::") and i + 1 <= b and self.toks[i + 1].kind == "id":
                i += 2
            else:
                return False
        return i == b + 1


def _key(rule, func, text, seen: Dict[str, int]):
    h = hashlib.sha1(text.encode("utf-8")).hexdigest()[:10]
    k = "%s|%s|%s" % (rule, func, h)
    n = seen.get(k, 0)
    seen[k] = n + 1
    return "%s|%d" % (k, n)


def negations(c: Ctx, a, b) -> List[str]:
    """Ways to write the negation of the condition tokens a..b."""
    out = []
    text = c.text(a, b)
    ors = c.top_level(a, b, ("||",))
    ands = c.top_level(a, b, ("&&",))
    q = c.top_level(a, b, ("?", "=", ","))
    if not q and not ors and not ands:
        cmps = c.top_level(a, b, tuple(CMP_FLIP))
        if len(cmps) == 1:
            i = cmps[0]
            op = c.tx(i)
            out.append(c.text(a, i - 1) + " " + CMP_FLIP[op] + " " + c.text(i + 1, b))
        if c.tx(a) == "!" and c.is_primary(a + 1, b):
            inner = c.text(a + 1, b)
            if c.tx(a + 1) == "(" and c.partner[a + 1] == b:
                inner = c.text(a + 2, b - 1)
            out.append(inner)
    elif (ors or ands) and not q and not (ors and ands):
        ops = ors or ands
        parts, s = [], a
        for i in ops + [b + 1]:
            parts.append((s, i - 1))
            s = i + 1
        negs = []
        for pa, pb in parts:
            n = negations(c, pa, pb)
            negs.append(n[0])
        joiner = " && " if ors else " || "
        out.append(joiner.join("(%s)" % n if c.top_level(pa, pb, ("&&", "||")) else n
                               for n, (pa, pb) in zip(negs, parts)))
    if c.is_primary(a, b):
        out.append("!" + text)
    else:
        out.append("!(" + text + ")")
    seen, res = set(), []
    for x in out:
        if x not in seen:
            seen.add(x)
            res.append(x)
    return res


def braced(c: Ctx, s: ccode.Stmt, indent: str) -> str:
    """A statement's text, braced when it must not take a following 'else'."""
    t = c.text(s.a, s.b)
    if s.kind in ("if", "for", "while", "switch"):
        return "{\n" + indent + "    " + t + "\n" + indent + "}"
    return t


class Rule:
    name = ""
    safe = True
    doc = ""

    def sites(self, c: Ctx, f: ccode.Func) -> List[Site]:
        raise NotImplementedError

    def wants(self, site: Site, asm: str) -> bool:
        """Whether the site is worth a build, given the original function's instructions."""
        return True


class IfSwap(Rule):
    name = "if-swap"
    doc = "if (c) A else B  ->  if (!c) B else A (several ways of writing !c)"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "if" or not s.other:
                continue  # (an else-if chain swaps its first pair; the rest moves into braces)
            ca, cb = s.cond
            if ca > cb:
                continue
            ind = c.indent_of(s.a)
            st, en = c.span(s.a, s.b)
            new_then = braced(c, s.other, ind)
            then_block = new_then.startswith("{")
            text = (" " if then_block else "\n" + ind + "    ") + new_then
            text += " else" if then_block else "\n" + ind + "else"
            old_then = c.text(s.then.a, s.then.b)
            text += (" " if s.then.kind in ("block", "if") else "\n" + ind + "    ") + old_then
            vs = [[(st, en, "if (" + n + ")" + text)] for n in negations(c, ca, cb)]
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen), vs))
        return out


class CondNegate(Rule):
    name = "cond-form"
    doc = "rewrites a condition into an equivalent form: x <-> x != 0, !x <-> x == 0, a < b <-> b > a"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind == "if" or s.kind == "while":
                rng = s.cond if s.kind == "if" else s.head
            elif s.kind == "do":
                rng = s.head
            else:
                continue
            ca, cb = rng
            if ca > cb:
                continue
            ors = c.top_level(ca, cb, ("||", "&&"))
            parts, st = [], ca
            for i in ors + [cb + 1]:
                parts.append((st, i - 1))
                st = i + 1
            for pa, pb in parts:
                for v in self.forms(c, pa, pb):
                    sa, se = c.span(pa, pb)
                    out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(pa, pb) + "|" + v, seen),
                                    [[(sa, se, v)]]))
        return out

    def forms(self, c, a, b):
        res = []
        if c.top_level(a, b, ("?", "=", ",")):
            return res
        cmps = c.top_level(a, b, tuple(CMP_SWAP))
        if len(cmps) == 1:
            i = cmps[0]
            op, l, r = c.tx(i), c.text(a, i - 1), c.text(i + 1, b)
            res.append(r + " " + CMP_SWAP[op] + " " + l)
            if r == "0" and op == "!=":
                res.append(l if c.is_primary(a, i - 1) else "(" + l + ")")
            if r == "0" and op == "==":
                res.append("!" + l if c.is_primary(a, i - 1) else "!(" + l + ")")
        elif not cmps:
            if c.tx(a) == "!" and c.is_primary(a + 1, b):
                res.append(c.text(a + 1, b) + " == 0")
            elif c.is_primary(a, b):
                res.append(c.text(a, b) + " != 0")
        return res


class LoopDecl(Rule):
    name = "for-decl"
    doc = "for (T i = x; ...) <-> T i; for (i = x; ...)"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "for":
                continue
            ha, hb = s.head
            semis = c.top_level(ha, hb, (";",))
            if not semis:
                continue
            ia, ib = ha, semis[0] - 1
            eq = c.top_level(ia, ib, ("=",))
            if not eq or ib < ia:
                continue
            e = eq[0]
            decl = c.text(ia, e - 1)
            names = [t for t in c.toks[ia:e] if t.kind == "id"]
            if len(names) >= 2 or (len(names) == 1 and c.toks[ia].kind == "id" and c.toks[ia].text in ccode.KEYWORDS):
                # a declaration: hoist it
                var = c.toks[e - 1].text
                ind = c.indent_of(s.a)
                st, en = c.span(ia, ib)
                fst, _ = c.span(s.a, s.a)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                [[(fst, fst, decl + ";\n" + ind), (st, en, var + " " + c.text(e, ib))]]))
        return out


class Ternary(Rule):
    name = "ternary-if"
    doc = "x = c ? a : b;  <->  if (c) { x = a; } else { x = b; }  (and return c ? a : b;)"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind not in ("expr", "return"):
                continue
            a, b = s.a, s.b - 1  # without ';'
            if s.kind == "return":
                a += 1
                lhs = None
            else:
                eqs = c.top_level(a, b, ("=",))
                if len(eqs) != 1:
                    continue
                lhs = c.text(a, eqs[0] - 1)
                a = eqs[0] + 1
            qs = c.top_level(a, b, ("?",))
            cs = c.top_level(a, b, (":",))
            if len(qs) != 1 or len(cs) != 1 or cs[0] < qs[0] or a > b:
                continue
            cond, x, y = c.text(a, qs[0] - 1), c.text(qs[0] + 1, cs[0] - 1), c.text(cs[0] + 1, b)
            ind = c.indent_of(s.a)
            st, en = c.span(s.a, s.b)
            if lhs is None:
                v = ["if (%s) {\n%s    return %s;\n%s}\n%sreturn %s;" % (cond, ind, x, ind, ind, y),
                     "if (%s) {\n%s    return %s;\n%s} else {\n%s    return %s;\n%s}" % (cond, ind, x, ind, ind, y, ind)]
            else:
                v = ["if (%s) {\n%s    %s = %s;\n%s} else {\n%s    %s = %s;\n%s}" % (cond, ind, lhs, x, ind, ind, lhs, y, ind)]
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                            [[(st, en, t)] for t in v]))
        return out


class Compound(Rule):
    name = "compound-assign"
    doc = "x = x op y;  <->  x op= y;"
    OPS = ("+", "-", "*", "/", "|", "&", "^", "<<", ">>", "%")

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "expr":
                continue
            a, b = s.a, s.b - 1
            eqs = c.top_level(a, b, ("=",))
            if len(eqs) == 1:
                e = eqs[0]
                lhs = c.text(a, e - 1)
                rhs_a = e + 1
                n = e - a
                if b - rhs_a + 1 > n + 1 and [t.text for t in c.toks[rhs_a:rhs_a + n]] == [t.text for t in c.toks[a:e]]:
                    op = c.tx(rhs_a + n)
                    rest = (rhs_a + n + 1, b)
                    if op in self.OPS and not c.top_level(rest[0], rest[1], ("+", "-", "*", "/", "|", "&", "^", "<<", ">>", "%", "?", "&&", "||")) or \
                            op in self.OPS and c.is_primary(*rest):
                        st, en = c.span(s.a, s.b)
                        out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                        [[(st, en, "%s %s= %s;" % (lhs, op, c.text(*rest)))]]))
                continue
            ce = c.top_level(a, b, tuple(o + "=" for o in self.OPS))
            if len(ce) == 1:
                e = ce[0]
                lhs = c.text(a, e - 1)
                op = c.tx(e)[:-1]
                rhs = c.text(e + 1, b)
                if not c.is_primary(e + 1, b):
                    rhs = "(" + rhs + ")"
                st, en = c.span(s.a, s.b)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                [[(st, en, "%s = %s %s %s;" % (lhs, lhs, op, rhs))]]))
        return out


class InitList(Rule):
    name = "init-list"
    doc = "constructor member initializers <-> assignments at the start of the body"

    def sites(self, c, f):
        out, seen = [], {}
        if f.init:
            ia, ib = f.init  # ':' .. last ')'
            items, i = [], ia + 1
            while i <= ib:
                name = c.tx(i)
                po = i + 1
                pc = c.partner[po]
                items.append((i, pc, name, c.text(po + 1, pc - 1)))
                i = pc + 2
            movable = [it for it in items if not re.match(r"(Class|Struct)_", it[2]) and "," not in it[3]]
            if movable:
                keep = [it for it in items if it not in movable]
                st, _ = c.span(ia, ia)
                _, en = c.span(ib, ib)
                body = c.toks[f.body]
                ind = c.indent_of(f.body) + "    "
                head = (" : " + ", ".join(c.text(it[0], it[1]) for it in keep)) if keep else ""
                stmts = "".join("\n%s%s = %s;" % (ind, it[2], it[3]) for it in movable)
                out.append(Site(self.name, f.name, _key(self.name, f.name, "to-body", seen),
                                [[(c.toks[ia - 1].end, st, ""), (st, en, head.lstrip()), (body.end, body.end, stmts)]]))
        else:
            kids = f.root.kids
            lead = []
            for s in kids:
                if s.kind != "expr":
                    break
                eqs = c.top_level(s.a, s.b - 1, ("=",))
                if len(eqs) != 1 or eqs[0] != s.a + 1 or c.toks[s.a].kind != "id":
                    break
                lead.append(s)
            if lead and "::" in f.name and f.name.split("::")[-1] == f.name.split("::")[-2]:
                pa, pb = f.params
                items = ", ".join("%s(%s)" % (c.tx(s.a), c.text(s.a + 2, s.b - 1)) for s in lead)
                _, pend = c.span(pb, pb)
                st, _ = c.span(lead[0].a, lead[0].a)
                _, en = c.span(lead[-1].b, lead[-1].b)
                out.append(Site(self.name, f.name, _key(self.name, f.name, "to-init", seen),
                                [[(pend, pend, " : " + items), (st, en, "")]]))
        return out


class SwapStmts(Rule):
    name = "swap-stmts"
    safe = False
    doc = "swaps two adjacent expression statements (kept only when the function then matches)"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "block":
                continue
            for x, y in zip(s.kids, s.kids[1:]):
                if x.kind == "expr" and y.kind == "expr":
                    xa, xe = c.span(x.a, x.b)
                    ya, ye = c.span(y.a, y.b)
                    out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(x.a, y.b), seen),
                                    [[(xa, xe, c.text(y.a, y.b)), (ya, ye, c.text(x.a, x.b))]], safe=False))
        return out


class StoreRotate(Rule):
    name = "store-rotate"
    doc = ("a run of stores a; b; c;  ->  b; c; a; (or c; a; b;): GCC's scheduler moves the last store "
           "of a run to the top, so a draft written in output order has the original's last store first")
    ASSIGN = re.compile(r"^([^=;]*[^=!<>+\-*/%&|^])=(?!=)([^;]*);$", re.S)

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "block":
                continue
            run = []
            for k in s.kids + [None]:
                m = k is not None and k.kind == "expr" and self.ASSIGN.match(c.text(k.a, k.b).strip())
                if m:
                    run.append((k, m.group(1).strip(), m.group(2).strip()))
                    continue
                # pairs only when both store constants (a list link's `unk4 = 0; unk0 = 0;`)
                if len(run) >= 3 or len(run) == 2 and all(self.CONST.match(r[2]) for r in run):
                    out.extend(self._site(c, f, run, seen))
                run = []
        return out

    CONST = re.compile(r"^-?(0x[0-9A-Fa-f]+|\d+(\.\d*)?f?)$")

    def _site(self, c, f, run, seen):
        lhs = [r[1] for r in run]
        texts = [c.text(r[0].a, r[0].b) for r in run]
        safe = (len(set(lhs)) == len(lhs) and not any("(" in t for t in texts)
                and not any(re.search(r"(?<![\w.>])%s(?!\w)" % re.escape(l), r[2]) for r in run for l in lhs))
        spans = [c.span(r[0].a, r[0].b) for r in run]
        out = []
        orders = [texts[1:] + texts[:1], texts[-1:] + texts[:-1]]
        # the same inside a sub-run of stores of one value (`a = 1; b = 0; c = 0; d = 0;`)
        i = 0
        while i < len(run):
            j = i
            while j + 1 < len(run) and run[j + 1][2] == run[i][2]:
                j += 1
            if j - i >= 1 and (i > 0 or j < len(run) - 1):
                sub = texts[i:j + 1]
                orders.append(texts[:i] + sub[1:] + sub[:1] + texts[j + 1:])
            i = j + 1
        for order in orders:
            out.append([(spans[i][0], spans[i][1], order[i]) for i in range(len(run))])
        key = _key(self.name, f.name, "".join(texts), seen)
        return [Site(self.name, f.name, key, out, safe=safe)]


class ConstLocal(Rule):
    name = "const-local"
    doc = "T x = e;  ->  const T x = e;  (changes register allocation)"
    TYPES = {"int", "unsigned", "char", "short", "long", "float", "double", "bool", "signed"}

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "expr" or c.tx(s.a) in ("const", "static", "return"):
                continue
            eqs = c.top_level(s.a, s.b - 1, ("=",))
            if not eqs:
                continue
            e = eqs[0]
            pre = c.toks[s.a:e]
            if len(pre) < 2 or pre[-1].kind != "id":
                continue
            if not (pre[0].text in self.TYPES or (pre[0].kind == "id" and pre[0].text not in ccode.KEYWORDS
                                                 and all(t.kind == "id" or t.text in ("*", "&", "::") for t in pre))):
                continue
            if any(t.text in (".", "->", "[", "(") for t in pre):
                continue
            stars = [i for i in range(s.a, e) if c.tx(i) == "*"]
            if self.modified(c, pre[-1].text, s.b + 1, f.end, bool(stars)):
                continue  # const would not compile
            if stars:  # T* const p: the pointer, not what it points to
                _, at = c.span(stars[-1], stars[-1])
                edit = (at, at, " const")
            else:
                st, _ = c.span(s.a, s.a)
                edit = (st, st, "const ")
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen), [[edit]]))
        return out

    ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--"}

    def modified(self, c, name, a, b, pointer):
        """Whether the variable (or, for a value, one of its members) is changed in a..b."""
        for i in range(a, b + 1):
            if c.toks[i].text != name or c.tx(i - 1) in (".", "->", "::"):
                continue
            if c.tx(i + 1) in self.ASSIGN or c.tx(i - 1) in ("++", "--", "&"):
                return True
            if not pointer:
                j = i + 1
                while c.tx(j) in (".", "[") :
                    j = c.partner[j] + 1 if c.tx(j) == "[" else j + 2
                if j > i + 1 and (c.tx(j) in self.ASSIGN or c.tx(j) == "("):
                    return True  # a member assigned, or a method that may not be const
        return False


class EarlyReturn(Rule):
    name = "early-return"
    doc = "if (c) { A }  (last in a void function)  <->  if (!c) return; A"

    def sites(self, c, f):
        out, seen = [], {}
        kids = f.root.kids
        if not kids:
            return out
        last = kids[-1]
        ind = c.indent_of(last.a)
        if last.kind == "if" and not last.other and last.then.kind == "block" and last.cond[0] <= last.cond[1]:
            inner = last.then.kids
            if inner and not any(k.kind == "return" and k.b > k.a + 1 for k in ccode.walk(last.then)):
                st, en = c.span(last.a, last.b)
                body = "\n".join(ind + c.text(k.a, k.b) for k in inner).lstrip()
                vs = [[(st, en, "if (%s) {\n%s    return;\n%s}\n%s%s" % (n, ind, ind, ind, body))]
                      for n in negations(c, *last.cond)]
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(last.a, last.b), seen), vs))
        for i, s in enumerate(kids[:-1]):
            if s.kind == "if" and not s.other and s.cond[0] <= s.cond[1]:
                t = s.then
                ret = t if t.kind == "return" else (t.kids[0] if t.kind == "block" and len(t.kids) == 1 and t.kids[0].kind == "return" else None)
                if ret is None or ret.b != ret.a + 1:
                    continue
                rest = kids[i + 1:]
                if any(k.kind == "label" for k in rest):
                    continue
                st, _ = c.span(s.a, s.a)
                _, en = c.span(rest[-1].b, rest[-1].b)
                body = "\n".join(ind + "    " + c.text(k.a, k.b) for k in rest)
                vs = [[(st, en, "if (%s) {\n%s\n%s}" % (n, body, ind))] for n in negations(c, *s.cond)]
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b) + "|nest", seen), vs))
                break
        return out


class ReturnFlip(Rule):
    name = "return-flip"
    doc = ("if (c) { A; return x; } B; return y;  ->  if (!c) { B; return y; } A; return x;  (GCC lays "
           "out the then-block first, so this decides which path falls through)")

    def sites(self, c, f):
        out, seen = [], {}
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            kids = blk.kids
            for i, s in enumerate(kids):
                if s.kind != "if" or s.other or s.cond[0] > s.cond[1]:
                    continue
                t = s.then
                if t.kind == "block":
                    if not t.kids or t.kids[-1].kind != "return":
                        continue
                elif t.kind != "return":
                    continue
                # the rest of the block (or of the case) after the if, ending in a return
                rest = []
                for k in kids[i + 1:]:
                    if k.kind == "label":
                        break
                    rest.append(k)
                if len(rest) < 2 or rest[-1].kind != "return":
                    continue
                vs = [[self._edit(c, s, rest, n)] for n in negations(c, *s.cond)]
                out.append(Site(self.name, f.name,
                                _key(self.name, f.name, c.text(s.a, rest[-1].b), seen), vs))
        return out

    @staticmethod
    def _edit(c, s, rest, cond):
        src, toks, t = c.src, c.toks, s.then
        ind = c.indent_of(s.a)
        # B (with any comments before it), one level deeper
        b = src[toks[t.b].end:toks[rest[-1].b].end]
        b = "\n".join(("    " + x) if x.strip() else x for x in b.split("\n"))
        # A, one level out of its braces
        if t.kind == "block":
            a = src[toks[t.a].end:toks[t.b].start].rstrip()
            a = "\n".join(x[4:] if x.startswith(ind + "    ") else x for x in a.split("\n"))
        else:
            a = "\n" + ind + c.text(t.a, t.b)
        return (toks[s.a].start, toks[rest[-1].b].end, "if (%s) {%s\n%s}%s" % (cond, b, ind, a))


class LoopForm(Rule):
    name = "loop-form"
    doc = "while (c) S  <->  for (; c; ) S  <->  for (;;) { if (!c) break; S }"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind == "while":
                ha, hb = s.head
                body = s.kids[0]
                st, en = c.span(s.a, s.b)
                ind = c.indent_of(s.a)
                btxt = c.text(body.a, body.b)
                inner = btxt[1:-1].rstrip() if body.kind == "block" else "\n" + ind + "    " + btxt
                vs = [[(st, en, "for (; %s; ) %s" % (c.text(ha, hb), btxt))]]
                for n in negations(c, ha, hb)[:1]:
                    vs.append([(st, en, "for (;;) {\n%s    if (%s) {\n%s        break;\n%s    }%s\n%s}" % (
                        ind, n, ind, ind, inner, ind))])
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen), vs))
            elif s.kind == "for":
                ha, hb = s.head
                semis = c.top_level(ha, hb, (";",))
                body = s.kids[0]
                if len(semis) != 2 or semis[0] != ha:
                    continue
                cond = (semis[0] + 1, semis[1] - 1)
                step = (semis[1] + 1, hb)
                if step[0] <= step[1]:
                    continue
                st, en = c.span(s.a, s.b)
                if cond[0] <= cond[1]:
                    out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                    [[(st, en, "while (%s) %s" % (c.text(*cond), c.text(body.a, body.b)))]]))
                elif body.kind == "block" and body.kids and body.kids[0].kind == "if" and not body.kids[0].other:
                    first = body.kids[0]
                    t = first.then
                    brk = t if t.kind == "jump" else (t.kids[0] if t.kind == "block" and len(t.kids) == 1 else None)
                    if brk is None or c.tx(brk.a) != "break":
                        continue
                    rest = body.kids[1:]
                    ind = c.indent_of(s.a)
                    rtxt = "\n".join(ind + "    " + c.text(k.a, k.b).strip() for k in rest)
                    vs = [[(st, en, "while (%s) {\n%s\n%s}" % (n, rtxt, ind))] for n in negations(c, *first.cond)]
                    out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen), vs))
        return out


FLOAT_RE = re.compile(r"^(?:\d+\.\d*|\.\d+|\d+(?:\.\d*)?[eE][-+]?\d+)$")
FLOAT_F_RE = re.compile(r"^(?:\d+\.\d*|\.\d+|\d+(?:\.\d*)?(?:[eE][-+]?\d+)?)[fF]$")
ARITH = {"int", "unsigned", "signed", "short", "long", "char", "float", "double", "bool"}


class FloatSuffix(Rule):
    name = "float-suffix"
    doc = "0.5 <-> 0.5f (a double constant makes float code convert)"

    def sites(self, c, f):
        out, seen = [], {}
        for i in range(f.body + 1, f.end):
            t = c.toks[i]
            if t.kind != "num" or t.text.lower().startswith("0x"):
                continue
            if FLOAT_RE.match(t.text):
                rep = t.text + "f"
            elif FLOAT_F_RE.match(t.text):
                rep = t.text[:-1]
            else:
                continue
            out.append(Site(self.name, f.name, _key(self.name, f.name, t.text, seen), [[(t.start, t.end, rep)]]))
        # the missing suffixes first: the usual decompiler mistake
        out.sort(key=lambda s: s.variants[0][0][2].endswith(("f", "F")) is False)
        return out

    DOUBLE = re.compile(r"\b(frsp|fmul|fadd|fsub|fdiv|fmadd|fmsub|fnmadd|fnmsub|fctiwz)\b")

    def wants(self, site, asm):
        # dropping an 'f' only helps where the original computes in double precision
        return site.variants[0][0][2].endswith(("f", "F")) or bool(self.DOUBLE.search(asm))


class DropCast(Rule):
    name = "drop-cast"
    doc = "(int)x -> x: removes a cast to an arithmetic type (decompilers add many)"

    def sites(self, c, f):
        out, seen = [], {}
        _, _, casts = c.fexpr(f)
        for i, cl, e in casts:
            if not all(t.text in ARITH for t in c.toks[i + 1:cl]):
                continue
            st, en = c.toks[i].start, c.toks[cl + 1].start
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(i, e), seen), [[(st, en, "")]]))
        return out


class Signedness(Rule):
    name = "signedness"
    doc = "int x <-> unsigned int x for a local (decompilers often get signedness wrong)"
    INTS = ("int", "short", "char", "long")

    def sites(self, c, f):
        from .cexpr import decl_init
        out, seen = [], {}
        heads = []
        for s in ccode.walk(f.root):
            if s.kind == "expr" and s.a < s.b:
                if decl_init(c.toks, c.partner, s.a, s.b - 1) is not None:
                    heads.append(s.a)
            elif s.kind == "for":
                ha, hb = s.head
                if ha <= hb and decl_init(c.toks, c.partner, ha, hb) is not None:
                    heads.append(ha)
        for a in heads:
            j = a
            while c.tx(j) in ("const", "volatile", "static", "register"):
                j += 1
            if c.tx(j) == "unsigned":
                nxt = c.tx(j + 1)
                rep = "" if nxt in self.INTS else "int "
                st, en = c.toks[j].start, c.toks[j + 1].start
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(a, a + 3), seen), [[(st, en, rep)]]))
            elif c.tx(j) == "signed":
                continue
            elif c.tx(j) in self.INTS:
                k = j
                while k < len(c.toks) and c.tx(k) not in ("=", ";", "(", "[", ","):
                    k += 1
                if any(c.tx(x) in ("*", "&") for x in range(j, k)) or c.tx(k) == "[":
                    continue  # a pointer, reference or array: the element type would change
                var = c.tx(k - 1)
                if any(c.tx(x) == var and c.tx(x - 1) == "&" for x in range(k, f.end)):
                    continue  # its address is passed on as an int*
                st = c.toks[j].start
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(a, a + 3), seen), [[(st, st, "unsigned ")]]))
        return out


class IndexForm(Rule):
    name = "index-form"
    doc = "p[i] <-> *(p + i), &a[i] <-> a + i (changes address arithmetic and operand order)"

    def sites(self, c, f):
        out, seen = [], {}
        spans, bins, _ = c.fexpr(f)
        for k in range(f.body + 1, f.end):
            if c.tx(k) != "[" or c.partner[k] <= k:
                continue
            m = c.partner[k]
            starts = [x for (x, y) in spans if y == m and (x, k - 1) in spans]
            if not starts:
                continue
            s0 = min(starts)
            base, idx = c.text(s0, k - 1), c.text(k + 1, m - 1)
            if c.tx(s0 - 1) == "&" and (s0 - 1, m) in spans:
                st, en = c.span(s0 - 1, m)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s0 - 1, m), seen),
                                [[(st, en, "(%s + %s)" % (base, idx))]]))
            else:
                st, en = c.span(s0, m)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s0, m), seen),
                                [[(st, en, "(*(%s + %s))" % (base, idx))]]))
        for j, (la, lb), (ra, rb) in bins:
            if c.tx(j) != "+" or c.tx(la - 1) != "(" or c.partner[la - 1] != rb + 1 or c.tx(la - 2) != "*":
                continue
            if (la - 2, rb + 1) not in spans:
                continue
            left = c.text(la, lb) if c.is_primary(la, lb) else "(" + c.text(la, lb) + ")"
            st, en = c.span(la - 2, rb + 1)
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(la - 2, rb + 1), seen),
                            [[(st, en, "%s[%s]" % (left, c.text(ra, rb)))]]))
        return out


class ShiftMul(Rule):
    name = "shift-mul"
    doc = "x * 4 <-> x << 2, x / 2 <-> x >> 1 (signed division differs from a shift)"

    @staticmethod
    def _int(t):
        try:
            return int(t.rstrip("uUlL"), 0)
        except ValueError:
            return None

    def sites(self, c, f):
        out, seen = [], {}
        _, bins, _ = c.fexpr(f)
        for j, (la, lb), (ra, rb) in bins:
            op = c.tx(j)
            if ra != rb or c.toks[ra].kind != "num":
                continue
            v = self._int(c.tx(ra))
            if v is None or v < 1:
                continue
            left = c.text(la, lb) if c.is_primary(la, lb) else "(" + c.text(la, lb) + ")"
            if op in ("*", "/") and v >= 2 and v & (v - 1) == 0:
                rep = "(%s %s %d)" % (left, "<<" if op == "*" else ">>", v.bit_length() - 1)
            elif op in ("<<", ">>") and v < 31:
                rep = "(%s %s %d)" % (left, "*" if op == "<<" else "/", 1 << v)
            else:
                continue
            st, en = c.span(la, rb)
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(la, rb), seen), [[(st, en, rep)]]))
        return out



def _decl_name(c, a, b):
    """The variable a declaration a..b (without ';') declares, or None."""
    from .cexpr import decl_init
    if decl_init(c.toks, c.partner, a, b) is None:
        return None
    k = a
    while k <= b and c.tx(k) not in ("=", "(", "[", ";"):
        k += 1
    return c.tx(k - 1)


def _side_effects(c, a, b):
    return any(c.tx(i) in ("=", "++", "--", "+=", "-=", "*=", "/=", "|=", "&=", "^=", "<<=", ">>=")
               or (c.tx(i) == "(" and c.toks[i - 1].kind == "id" and c.tx(i - 1) not in ARITH)
               for i in range(a, b + 1))


def _uses(c, name, a, b):
    return [i for i in range(a, b + 1) if c.tx(i) == name and c.tx(i - 1) not in (".", "->", "::")]


class AssignChain(Rule):
    name = "assign-chain"
    doc = "c = v; b = v; a = v;  <->  a = b = c = v;  (the store order)"

    def _simple(self, c, s):
        if s.kind != "expr":
            return None
        eqs = c.top_level(s.a, s.b - 1, ("=",))
        if len(eqs) != 1 or _decl_name(c, s.a, s.b - 1) or _side_effects(c, eqs[0] + 1, s.b - 1):
            return None
        return c.text(s.a, eqs[0] - 1), c.text(eqs[0] + 1, s.b - 1)

    def sites(self, c, f):
        out, seen = [], {}
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            kids = blk.kids
            i = 0
            while i < len(kids):
                first = self._simple(c, kids[i])
                j = i + 1
                while first and j < len(kids):
                    nx = self._simple(c, kids[j])
                    if not nx or nx[1] != first[1]:
                        break
                    j += 1
                if first and j - i >= 2:
                    run = kids[i:j]
                    lhs = [self._simple(c, k)[0] for k in run]
                    st, en = c.span(run[0].a, run[-1].b)
                    out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(run[0].a, run[-1].b), seen),
                                    [[(st, en, " = ".join(reversed(lhs)) + " = " + first[1] + ";")]]))
                    i = j
                    continue
                s = kids[i]
                if s.kind == "expr":
                    eqs = c.top_level(s.a, s.b - 1, ("=",))
                    if len(eqs) >= 2 and not _decl_name(c, s.a, s.b - 1) and not _side_effects(c, eqs[-1] + 1, s.b - 1):
                        parts = [c.text(a, b) for a, b in zip([s.a] + [e + 1 for e in eqs[:-1]], [e - 1 for e in eqs])]
                        v = c.text(eqs[-1] + 1, s.b - 1)
                        ind = c.indent_of(s.a)
                        st, en = c.span(s.a, s.b)
                        # separate stores, or the chain with its targets reversed (the scheduler moves
                        # the last store of the chain, its leftmost target, to the top)
                        out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                        [[(st, en, ("\n" + ind).join("%s = %s;" % (x, v) for x in reversed(parts)))],
                                         [(st, en, " = ".join(reversed(parts)) + " = " + v + ";")]]))
                i += 1
        return out


class DeclOrder(Rule):
    name = "decl-order"
    doc = "swaps two adjacent local declarations (their stack slots)"

    def sites(self, c, f):
        out, seen = [], {}
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            for x, y in zip(blk.kids, blk.kids[1:]):
                if x.kind != "expr" or y.kind != "expr":
                    continue
                nx, ny = _decl_name(c, x.a, x.b - 1), _decl_name(c, y.a, y.b - 1)
                if not nx or not ny or _uses(c, nx, y.a, y.b):
                    continue
                if _side_effects(c, x.a, x.b - 1) and _side_effects(c, y.a, y.b - 1):
                    continue
                xa, xe = c.span(x.a, x.b)
                ya, ye = c.span(y.a, y.b)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(x.a, y.b), seen),
                                [[(xa, xe, c.text(y.a, y.b)), (ya, ye, c.text(x.a, x.b))]]))
        return out


class Commute(Rule):
    name = "commute"
    doc = "a + b -> b + a (also * & | ^ == !=), a < b -> b > a (and <= > >=): operand order in the output"
    OPS = ("+", "*", "&", "|", "^", "==", "!=", "<", ">", "<=", ">=")
    FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}

    def sites(self, c, f):
        out, seen = [], {}
        _, bins, _ = c.fexpr(f)
        for j, (la, lb), (ra, rb) in bins:
            if c.tx(j) not in self.OPS:
                continue
            if _side_effects(c, la, lb) and _side_effects(c, ra, rb):
                continue
            l = c.text(la, lb) if c.is_primary(la, lb) else "(" + c.text(la, lb) + ")"
            r = c.text(ra, rb) if c.is_primary(ra, rb) else "(" + c.text(ra, rb) + ")"
            st, en = c.span(la, rb)
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(la, rb), seen),
                            [[(st, en, "%s %s %s" % (r, self.FLIP.get(c.tx(j), c.tx(j)), l))]]))
        return out


class InlineTemp(Rule):
    name = "inline-temp"
    doc = "T x = e; use(x);  ->  use((T)(e));  for a local used once, in the next statement"

    def sites(self, c, f):
        out, seen = [], {}
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            for i, (x, y) in enumerate(zip(blk.kids, blk.kids[1:])):
                if x.kind != "expr":
                    continue
                name = _decl_name(c, x.a, x.b - 1)
                if not name:
                    continue
                eqs = c.top_level(x.a, x.b - 1, ("=",))
                if len(eqs) != 1:
                    continue
                head = c.toks[x.a:eqs[0] - 1]
                if not head or not all(t.text in ARITH or t.text in ("*", "const") or
                                       (t.kind == "id" and t.text not in ccode.KEYWORDS) for t in head):
                    continue
                if not any(t.text in ARITH or t.text == "*" for t in head):
                    continue  # a class type: inlining would drop a copy constructor call
                if len(_uses(c, name, y.a, y.b)) != 1 or len(_uses(c, name, y.b + 1, f.end)) != 0:
                    continue
                u = _uses(c, name, y.a, y.b)[0]
                if c.tx(u + 1) in ("=", "++", "--") or c.tx(u - 1) in ("&", "++", "--"):
                    continue
                typ = c.text(x.a, eqs[0] - 2)
                e = c.text(eqs[0] + 1, x.b - 1)
                ys, ye = c.span(y.a, y.b)
                us, ue = c.span(u, u)
                xs, _ = c.span(x.a, x.a)
                key = _key(self.name, f.name, c.text(x.a, y.b), seen)
                for cast, safe in (("(%s)(%s)" % (typ, e), True), ("(%s)" % e, False)):
                    new_y = c.src[ys:us] + cast + c.src[ue:ye]
                    out.append(Site(self.name, f.name, key + ("" if safe else "|nocast"),
                                    [[(xs, ye, new_y)]], safe=safe))
        return out



VEC_TYPES = {"Vec": ("fn_80194800_inline4", 3), "Class_80194800_Vec": ("fn_80194800_inline4", 3),
             "Quat": ("fn_8018DD74_inline3", 4), "Class_8018D71C": ("fn_8018DD74_inline3", 4)}
FIELDS = ("unk0", "unk4", "unk8", "unkC")


def _split_args(c, a, b):
    """Top-level comma-separated argument ranges of a..b."""
    out, st = [], a
    for k in c.top_level(a, b, (",",)) + [b + 1]:
        out.append((st, k - 1))
        st = k + 1
    return out


class TernarySwap(Rule):
    name = "ternary-swap"
    doc = "!c ? a : b  <->  c ? b : a  (the branch order of a conditional expression)"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind not in ("expr", "return"):
                continue
            a, b = s.a, s.b - 1
            qs = [i for i in range(a, b + 1) if c.tx(i) == "?"]
            for q in qs:
                # the condition starts after the nearest '=', '(', ',' or 'return' at this depth
                st = q - 1
                depth = 0
                while st >= a:
                    t = c.tx(st)
                    if t in (")", "]"):
                        depth += 1
                    elif t in ("(", "["):
                        if depth == 0:
                            break
                        depth -= 1
                    elif depth == 0 and t in ("=", ",", "return", "&&", "||"):
                        break
                    st -= 1
                cs = st + 1
                colon = next((i for i in range(q + 1, b + 1) if c.tx(i) == ":" and
                              not any(c.tx(k) == "?" for k in range(q + 1, i))), None)
                if colon is None:
                    continue
                en = colon + 1
                depth = 0
                while en <= b:
                    t = c.tx(en)
                    if t in ("(", "["):
                        depth += 1
                    elif t in (")", "]"):
                        if depth == 0:
                            break
                        depth -= 1
                    elif depth == 0 and t in (",", ";"):
                        break
                    en += 1
                cond, x, y = c.text(cs, q - 1).strip(), c.text(q + 1, colon - 1).strip(), c.text(colon + 1, en - 1).strip()
                if not cond or not x or not y:
                    continue
                if cond.startswith("!") and c.is_primary(cs + 1, q - 1):
                    ncond = cond[1:].strip()
                elif c.is_primary(cs, q - 1):
                    ncond = "!" + cond
                else:
                    ncond = "!(" + cond + ")"
                s0, e0 = c.span(cs, en - 1)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(cs, en - 1), seen),
                                [[(s0, e0, "%s ? %s : %s" % (ncond, y, x))]]))
        return out


class IntBound(Rule):
    name = "int-bound"
    doc = ("x >= K  <->  x > K-1 (and < <= >): the constant in the original's cmpwi says which "
           "(only proposed where the original compares with the new constant; wrong for floats)")
    STEP = {">=": (">", -1), ">": (">=", 1), "<": ("<=", -1), "<=": ("<", 1)}

    def sites(self, c, f):
        out, seen = [], {}
        _, bins, _ = c.fexpr(f)
        for j, (la, lb), (ra, rb) in bins:
            op = c.tx(j)
            if op not in self.STEP or not (ra == rb or (rb == ra + 1 and c.tx(ra) == "-")):
                continue
            lit = c.text(ra, rb).replace(" ", "")
            if not re.match(r"^-?(0x[0-9A-Fa-f]+|\d+)$", lit):
                continue
            k = int(lit, 0)
            nop, d = self.STEP[op]
            st, en = c.span(j, rb)
            s = Site(self.name, f.name, _key(self.name, f.name, c.text(la, rb), seen),
                     [[(st, en, "%s %d" % (nop, k + d))]])
            s.const = k + d
            out.append(s)
        return out

    def wants(self, site, asm):
        k = getattr(site, "const", None)
        if k is None:
            return True
        h = ("-0x%x" % -k) if k < 0 else ("0x%x" % k)
        return re.search(r"cmpl?wi (cr\d, )?r\d+, (%s|%d)\b" % (re.escape(h), k), asm) is not None


class BoolReturn(Rule):
    name = "bool-return"
    doc = ("return E != 0;  ->  if (!E) { return 0; } return 1;  (and == 0): the early return sets "
           "the 0 first and skips the 1 (li r3,0; beq; li r3,1), the comparison gives the reverse")
    RET = re.compile(r"^return\s+(.+?)\s*(!=|==)\s*0\s*;$", re.S)
    # one comparison of two operands without other comparisons, shifts or arrows
    CMP = re.compile(r"^return\s+([^<>=!;]+?)\s*(<=|>=|==|!=|<|>)\s*([^<>=!;]+?)\s*;$", re.S)
    OPS = re.compile(r"<|>|==|!=")
    NEG = {"<": ">=", ">": "<=", "<=": ">", ">=": "<", "==": "!=", "!=": "=="}

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "return":
                continue
            txt = c.text(s.a, s.b).strip()
            m = self.RET.match(txt)
            if c.top_level(s.a + 1, s.b - 1, ("&&", "||", "?")):
                continue
            if not m and not self.CMP.match(txt):
                continue
            ind = c.indent_of(s.a)
            if m:
                e, op = m.group(1), m.group(2)
                cond = "!(%s)" % e if op == "!=" else e
                if op == "!=" and re.match(r"^[\w:.\->]+\(.*\)$|^[\w.\->]+$", e, re.S):
                    cond = "!" + e
            else:
                # return a < b;  ->  if (a >= b) { return 0; } return 1;
                m = self.CMP.match(txt)
                if not m or len(self.OPS.findall(m.group(1) + " " + m.group(3))):
                    continue
                cond = "%s %s %s" % (m.group(1), self.NEG[m.group(2)], m.group(3))
            rep = "if (%s) {\n%s    return 0;\n%s}\n%sreturn 1;" % (cond, ind, ind, ind)
            st, en = c.span(s.a, s.b)
            out.append(Site(self.name, f.name, _key(self.name, f.name, txt, seen), [[(st, en, rep)]]))
        return out


class LoopBound(Rule):
    name = "loop-bound"
    doc = ("for (...; i < p->unkC; ...)  ->  int n = p->unkC; for (...; i < n; ...): a bound read "
           "from memory is reloaded every iteration when the body stores through a pointer (it might "
           "alias); held in a local it is invariant, and loop.c can reverse the loop into a counted "
           "bdnz (mtctr) loop")
    # i < E, i <= E, i != E, E > i, E >= i, with E a field chain, optionally cast
    FIELD = r"(?:\(\s*(?:unsigned\s+|signed\s+)?\w+\s*\)\s*)?\(?\s*\w+(?:\s*(?:->|\.)\s*\w+|\s*\[\s*\w+\s*\])+\s*\)?"
    LEFT = re.compile(r"^\s*(\w+)\s*(<|<=|!=)\s*(%s)\s*$" % FIELD, re.S)
    RIGHT = re.compile(r"^\s*(%s)\s*(>|>=|!=)\s*(\w+)\s*$" % FIELD, re.S)

    def sites(self, c, f):
        out, seen = [], {}
        ftext = c.text(f.body, f.end)
        name = next((n for n in ("n", "count", "num") if not re.search(r"\b%s\b" % n, ftext)), None)
        if not name:
            return out
        for s in ccode.walk(f.root):
            # only a for statement directly in a block (not an unbraced if/else body)
            if s.kind != "for" or not s.head or c.tx(s.a - 1) not in (";", "{", "}"):
                continue
            a, b = s.head
            semis = c.top_level(a, b, (";",))
            if len(semis) != 2 or semis[1] - semis[0] < 4:
                continue
            ca, cb = semis[0] + 1, semis[1] - 1
            st, en = c.span(ca, cb)
            cond = c.src[st:en]
            m = self.LEFT.match(cond)
            if m:
                e, es = m.group(3), m.start(3)
            else:
                m = self.RIGHT.match(cond)
                if not m:
                    continue
                e, es = m.group(1), m.start(1)
            if "->" not in e and "." not in e:
                continue
            ind = c.indent_of(s.a)
            fs = c.toks[s.a].start
            edits = [(fs, fs, "int %s = %s;\n%s" % (name, e.strip(), ind)),
                     (st + es, st + es + len(e), name)]
            out.append(Site(self.name, f.name, _key(self.name, f.name, cond, seen), [edits]))
        return out


class MemberRef(Rule):
    name = "member-ref"
    doc = ("unkA.x = ..; unkA.y = ..; unkA.z = ..;  ->  T& r = unkA; r.x = ..; ...: stores into a "
           "member struct through a reference keep its address in a register (addi rN, this, A; "
           "stfs 0x4(rN)) where field-by-field member stores fold the offsets. The rule writes "
           "__typeof__(unkA): put in the real type when a site is kept")
    LINE = re.compile(r"^([ \t]+)((?:\w+(?:->|\.))?unk[0-9A-F]+)\.(\w+(?:\[\w+\])?) = ([^;]+);[ \t]*$", re.M)

    def sites(self, c, f):
        out, seen = [], {}
        a, b = c.span(f.body, f.end)
        body = c.src[a:b]
        name = next((n for n in ("r", "ref", "q") if not re.search(r"\b%s\b" % n, body)), None)
        if not name:
            return out
        ms = list(self.LINE.finditer(body))
        i = 0
        while i < len(ms):
            j = i
            while (j + 1 < len(ms) and ms[j + 1].group(2) == ms[i].group(2) and ms[j + 1].group(1) == ms[i].group(1)
                   and ms[j + 1].start() == ms[j].end() + 1):
                j += 1
            run = ms[i:j + 1]
            i = j + 1
            if len(run) < 3:
                continue
            ind, x = run[0].group(1), run[0].group(2)
            # the right-hand sides must not read the member itself
            if any(re.search(r"\b%s\b" % re.escape(x), m.group(4)) for m in run):
                continue
            lines = ["%s__typeof__(%s)& %s = %s;" % (ind, x, name, x)]
            lines += ["%s%s.%s = %s;" % (ind, name, m.group(3), m.group(4)) for m in run]
            st, en = a + run[0].start(), a + run[-1].end()
            out.append(Site(self.name, f.name, _key(self.name, f.name, c.src[st:en], seen),
                            [[(st, en, "\n".join(lines))]]))
        return out


class ArgCopy(Rule):
    name = "arg-copy"
    doc = ("f(p->unk7C)  <->  f(Vec(p->unk7C)): a copy passed to a const Vec& parameter takes a stack "
           "slot (16 bytes) and a field copy (the original's frame is bigger, the copy shows as "
           "lfs/stfs into 0x8(r1) before the call)")

    def sites(self, c, f):
        out, seen = [], {}
        for i in range(f.body + 1, f.end):
            if c.tx(i) != "(" or c.toks[i - 1].kind != "id" or c.tx(i - 1) == "Vec" or c.partner[i] is None or c.partner[i] < 0:
                continue
            close = c.partner[i]
            if close <= i + 1:
                continue
            for x, y in _split_args(c, i + 1, close - 1):
                if y < x:
                    continue
                last = c.tx(y)
                # Vec(field)  ->  field
                if c.tx(x) == "Vec" and c.tx(x + 1) == "(" and c.partner[x + 1] == y:
                    inner = c.text(x + 2, y - 1)
                    if re.match(r"^[\w\->.\[\]]*(->|\.)unk[0-9A-F]+$", inner.replace(" ", "")):
                        st, en = c.span(x, y)
                        out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(x, y), seen),
                                        [[(st, en, inner)]]))
                    continue
                if re.match(r"^unk[0-9A-F]+$", last) and y > x and c.tx(y - 1) in ("->", "."):
                    txt = c.text(x, y)
                    if "(" in txt:
                        continue
                    st, en = c.span(x, y)
                    out.append(Site(self.name, f.name, _key(self.name, f.name, txt, seen),
                                    [[(st, en, "Vec(%s)" % txt)]]))
        return out


class CtorAssign(Rule):
    name = "ctor-assign"
    doc = "x = Vec(a, b, c);  <->  x.fn_80194800_inline4(a, b, c);  <->  x.unk0 = a; ...  (no temporary)"

    def sites(self, c, f):
        out, seen = [], {}
        for s in ccode.walk(f.root):
            if s.kind != "expr":
                continue
            a, b = s.a, s.b - 1
            eqs = c.top_level(a, b, ("=",))
            ind = c.indent_of(s.a)
            st, en = c.span(s.a, s.b)
            if len(eqs) == 1 and c.tx(eqs[0] + 1) in VEC_TYPES and c.tx(eqs[0] + 2) == "(" \
                    and c.partner[eqs[0] + 2] == b and not _decl_name(c, a, b):
                setter, n = VEC_TYPES[c.tx(eqs[0] + 1)]
                args = _split_args(c, eqs[0] + 3, b - 1)
                if len(args) != n:
                    continue
                lhs = c.text(a, eqs[0] - 1)
                vals = [c.text(x, y) for x, y in args]
                v1 = "%s.%s(%s);" % (lhs, setter, ", ".join(vals))
                v2 = ("\n" + ind).join("%s.%s = %s;" % (lhs, fld, v) for fld, v in zip(FIELDS, vals))
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                [[(st, en, v1)], [(st, en, v2)]]))
                continue
            # x.setter(a, b, c);  ->  x = Vec(a, b, c);
            for tname, (setter, n) in VEC_TYPES.items():
                if not tname.startswith(("Vec", "Quat")):
                    continue
                k = next((i for i in range(a, b) if c.tx(i) == setter and c.tx(i - 1) == "." and c.tx(i + 1) == "("), None)
                if k is None or c.partner[k + 1] != b:
                    continue
                args = _split_args(c, k + 2, b - 1)
                if len(args) != n:
                    continue
                lhs = c.text(a, k - 2)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                [[(st, en, "%s = %s(%s);" % (lhs, tname, ", ".join(c.text(x, y) for x, y in args)))]]))
        return out


class FieldCopy(Rule):
    name = "field-copy"
    doc = "x.unk0 = y.unk0; x.unk4 = y.unk4; x.unk8 = y.unk8;  <->  x = y;  (word vs float copies)"

    def _field_stmt(self, c, s):
        """(x, field, y) for `x.f = y.f;`."""
        if s.kind != "expr":
            return None
        eqs = c.top_level(s.a, s.b - 1, ("=",))
        if len(eqs) != 1:
            return None
        e = eqs[0]
        if c.tx(e - 2) not in (".", "->") or c.tx(s.b - 2) not in (".", "->"):
            return None
        fld = c.tx(e - 1)
        if fld not in FIELDS or c.tx(s.b - 1) != fld:
            return None
        return c.text(s.a, e - 3), c.tx(e - 2), fld, c.text(e + 1, s.b - 3), c.tx(s.b - 2)

    def _vec_names(self, c, f):
        names = {}
        pa, pb = f.params
        rng = list(range(pa, pb)) + list(range(f.body + 1, f.end))
        for i in rng:
            if c.tx(i) in VEC_TYPES and c.toks[i].kind == "id":
                j = i + 1
                while c.tx(j) in ("&", "const"):
                    j += 1
                if c.toks[j].kind == "id" and c.tx(j + 1) in (";", "=", ",", ")", "("):
                    names[c.tx(j)] = VEC_TYPES[c.tx(i)][1]
        return names

    def sites(self, c, f):
        out, seen = [], {}
        vecs = None
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            kids = blk.kids
            i = 0
            while i < len(kids):
                first = self._field_stmt(c, kids[i])
                run = [first] if first and first[2] == "unk0" else []
                j = i + 1
                while run and j < len(kids) and len(run) < 4:
                    nx = self._field_stmt(c, kids[j])
                    if not nx or nx[2] != FIELDS[len(run)] or nx[0] != first[0] or nx[3] != first[3]:
                        break
                    run.append(nx)
                    j += 1
                if len(run) >= 3:
                    lhs = first[0] if first[1] == "." else "*" + first[0]
                    rhs = first[3] if first[4] == "." else "*" + first[3]
                    st, en = c.span(kids[i].a, kids[j - 1].b)
                    out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(kids[i].a, kids[j - 1].b), seen),
                                    [[(st, en, "%s = %s;" % (lhs, rhs))]]))
                    i = j
                    continue
                s = kids[i]
                if s.kind == "expr":
                    eqs = c.top_level(s.a, s.b - 1, ("=",))
                    if len(eqs) == 1 and eqs[0] == s.a + 1 and c.toks[s.a].kind == "id" and s.b - eqs[0] == 2 \
                            and c.toks[eqs[0] + 1].kind == "id":
                        if vecs is None:
                            vecs = self._vec_names(c, f)
                        x, y = c.tx(s.a), c.tx(eqs[0] + 1)
                        n = vecs.get(x) or vecs.get(y)
                        if n:
                            ind = c.indent_of(s.a)
                            st, en = c.span(s.a, s.b)
                            rep = ("\n" + ind).join("%s.%s = %s.%s;" % (x, fl, y, fl) for fl in FIELDS[:n])
                            out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen),
                                            [[(st, en, rep)]]))
                i += 1
        return out



class CaseOrder(Rule):
    name = "case-order"
    doc = "swaps two adjacent case groups of a switch (block order follows the source order)"

    def sites(self, c, f):
        out, seen = [], {}
        for sw in ccode.walk(f.root):
            if sw.kind != "switch" or not sw.kids or sw.kids[0].kind != "block":
                continue
            kids = sw.kids[0].kids
            groups, cur = [], None
            for k in kids:
                if k.kind == "label":
                    if cur is None or cur[1]:
                        cur = [[k], []]
                        groups.append(cur)
                    else:
                        cur[0].append(k)
                elif cur is not None:
                    cur[1].append(k)
            def ends(g):
                if not g[1]:
                    return False
                last = g[1][-1]
                if last.kind == "block" and last.kids:
                    last = last.kids[-1]
                return last.kind in ("return", "jump")
            for g1, g2 in zip(groups, groups[1:]):
                if not ends(g1) or not ends(g2):
                    continue
                a1, b1 = g1[0][0].a, g1[1][-1].b
                a2, b2 = g2[0][0].a, g2[1][-1].b
                s1, e1 = c.span(a1, b1)
                s2, e2 = c.span(a2, b2)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(a1, b2), seen),
                                [[(s1, e1, c.src[s2:e2]), (s2, e2, c.src[s1:e1])]]))
        return out


def _case_groups(sw):
    """[(labels, body statements)] of a switch's block."""
    groups, cur = [], None
    for k in sw.kids[0].kids:
        if k.kind == "label":
            if cur is None or cur[1]:
                cur = [[k], []]
                groups.append(cur)
            else:
                cur[0].append(k)
        elif cur is not None:
            cur[1].append(k)
    return groups


class CaseSplit(Rule):
    name = "case-split"
    doc = ("case 0: case 1: body  ->  case 0: body case 1: body (separate labels with the same body "
           "are separate nodes of the decision tree; GCC cross-jumps the copies into one block)")

    def sites(self, c, f):
        out, seen = [], {}
        for sw in ccode.walk(f.root):
            if sw.kind != "switch" or not sw.kids or sw.kids[0].kind != "block":
                continue
            for labels, body in _case_groups(sw):
                if len(labels) < 2 or not body:
                    continue
                last = body[-1].kids[-1] if body[-1].kind == "block" and body[-1].kids else body[-1]
                if last.kind not in ("return", "jump"):
                    continue
                if any(c.text(l.a, l.b).startswith("default") for l in labels):
                    continue
                bs, be = c.span(body[0].a, body[-1].b)
                ls = c.src.rfind("\n", 0, bs) + 1
                body_txt = c.src[ls:be]  # with its indentation
                parts = []
                for l in labels:
                    s, e = c.span(l.a, l.b)
                    lls = c.src.rfind("\n", 0, s) + 1
                    parts.append(c.src[lls:e] + "\n" + body_txt)
                s0, _ = c.span(labels[0].a, labels[0].b)
                s0 = c.src.rfind("\n", 0, s0) + 1
                rep = "\n".join(parts)
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(labels[0].a, body[-1].b), seen),
                                [[(s0, be, rep)]]))
        return out



class ScopedLock(Rule):
    name = "scoped-lock"
    doc = ("int l = OSDisableInterrupts(); ... OSRestoreInterrupts(l);  ->  a lock object whose "
           "destructor restores (the level then lives on the stack); needs such a class in the file")
    LOCK = re.compile(r"(?:struct|class)\s+(\w+)\s*\{\s*\1\s*\(\s*\)\s*\{\s*\w+\s*=\s*OSDisableInterrupts")

    def sites(self, c, f):
        m = self.LOCK.search(c.src)
        if m:
            lock = m.group(1)
        elif '#include "elem/unk_lock.h"' in c.src:
            lock = "Struct_80151A6C_Lock"
        else:
            return []
        out, seen = [], {}
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            for i, s in enumerate(blk.kids):
                if s.kind != "expr" or c.tx(s.a) not in ("int", "BOOL") or c.tx(s.a + 2) != "=" \
                        or c.tx(s.a + 3) != "OSDisableInterrupts" or c.tx(s.a + 6) != ";":
                    continue
                name = c.tx(s.a + 1)
                restores, ok = [], True
                for st in ccode.walk(blk):
                    if st.kind == "expr" and c.tx(st.a) == "OSRestoreInterrupts" and c.tx(st.a + 2) == name:
                        restores.append(st)
                if not restores:
                    continue
                # each restore must end the lock's block or come right before a return
                for r in restores:
                    parent = next((b for b in ccode.walk(blk) if b.kind == "block" and r in b.kids), None)
                    if parent is None:
                        ok = False
                        break
                    k = parent.kids.index(r)
                    nxt = parent.kids[k + 1] if k + 1 < len(parent.kids) else None
                    if not ((parent is blk and nxt is None) or (nxt is not None and nxt.kind == "return")):
                        ok = False
                        break
                if not ok or any(c.tx(x) == name for x in range(s.b + 1, blk.b)
                                 if not any(r.a <= x <= r.b for r in restores)):
                    continue
                edits = [(c.toks[s.a].start, c.toks[s.b].end, "%s lock;" % lock)]
                for r in restores:
                    st0 = c.src.rfind("\n", 0, c.toks[r.a].start)
                    edits.append((st0, c.toks[r.b].end, ""))
                out.append(Site(self.name, f.name, _key(self.name, f.name, c.text(s.a, s.b), seen), [edits]))
        return out



class FixedString(Rule):
    name = "fixed-string"
    doc = ("char x[N]; if (s) strlcpy(x, s, M); else x[0] = 0;  ->  Class_8008D2AC<M> x(s);  (the "
           "fixed-size string class, declared where it is filled: its stack slot order)")
    STRLCPY = "fn_80191BC0"

    def _zero(self, c, st, name):
        """`name[0] = 0;` (or '\0')."""
        return (st.kind == "expr" and c.tx(st.a) == name and c.tx(st.a + 1) == "[" and c.tx(st.a + 2) == "0"
                and c.tx(st.a + 3) == "]" and c.tx(st.a + 4) == "=" and c.tx(st.a + 5) in ("0", "'\0'")
                and c.tx(st.a + 6) == ";")

    def _copy(self, c, st, name):
        """`strlcpy(name, src, M);` -> (src range, M) or None."""
        if st.kind == "block" and len(st.kids) == 1:
            st = st.kids[0]
        if st.kind != "expr" or c.tx(st.a) != self.STRLCPY or c.tx(st.a + 1) != "(" or c.tx(st.a + 2) != name:
            return None
        close = c.partner[st.a + 1]
        args = c.top_level(st.a + 2, close - 1, (","))
        if len(args) != 2:
            return None
        return (args[0] + 1, args[1] - 1), c.text(args[1] + 1, close - 1)

    def sites(self, c, f):
        if "Class_8008D2AC" not in c.src and "unk_8008D2AC.h" not in c.src and self.STRLCPY not in c.src:
            return []
        decls = {}
        for blk in ccode.walk(f.root):
            if blk.kind != "block":
                continue
            for st in blk.kids:
                if st.kind == "expr" and c.tx(st.a) == "char" and c.toks[st.a + 1].kind == "id" \
                        and c.tx(st.a + 2) == "[" and c.toks[st.a + 3].kind == "num" and c.tx(st.a + 4) == "]" \
                        and c.tx(st.a + 5) == ";":
                    decls[c.tx(st.a + 1)] = (st, blk, int(c.tx(st.a + 3), 0))
        conv = {}  # name -> (decl stmt, init stmt, M, src range or None)
        for name, (d, blk, k) in decls.items():
            i0 = blk.kids.index(d)
            for st in blk.kids[i0 + 1:]:
                if self._zero(c, st, name):
                    m = None
                    for x in ccode.walk(f.root):
                        cp = self._copy(c, x, name)
                        if cp:
                            m = cp[1]
                            break
                    conv[name] = (d, st, m or ("0x%X" % (k - 4) if k % 8 == 0 else str(k)), None)
                    break
                if st.kind == "if" and st.other and st.cond[0] <= st.cond[1]:
                    ca, cb = st.cond
                    neg = c.tx(ca) == "!" or (c.tx(cb) == "0" and c.tx(cb - 1) == "==")
                    pos_t, neg_t = (st.other, st.then) if neg else (st.then, st.other)
                    zero = neg_t.kids[0] if neg_t.kind == "block" and len(neg_t.kids) == 1 else neg_t
                    cp = self._copy(c, pos_t, name)
                    if cp and self._zero(c, zero, name):
                        conv[name] = (d, st, cp[1], cp[0])
                        break
                if any(c.tx(x) == name for x in range(st.a, st.b + 1)):
                    break  # used before it is filled: leave it
        if not conv:
            return []

        def subst(a, b):
            """Text of tokens a..b with the converted names' uses as .unk0."""
            out, pos = [], c.toks[a].start
            for i in range(a, b + 1):
                t = c.toks[i]
                if t.text in conv and c.tx(i - 1) not in (".", "->", "::"):
                    out.append(c.src[pos:t.end] + ".unk0")
                    pos = t.end
            out.append(c.src[pos:c.toks[b].end])
            return "".join(out)

        edits, covered = [], []
        for name, (d, init, m, srange) in conv.items():
            ds = c.src.rfind("\n", 0, c.toks[d.a].start)
            edits.append((ds, c.toks[d.b].end, ""))
            arg = "(%s)" % subst(*srange) if srange else ""
            edits.append((c.toks[init.a].start, c.toks[init.b].end, "Class_8008D2AC<%s> %s%s;" % (m, name, arg)))
            covered += [(d.a, d.b), (init.a, init.b)]
        for i in range(f.body + 1, f.end):
            t = c.toks[i]
            if t.text in conv and c.tx(i - 1) not in (".", "->", "::") and not any(a <= i <= b for a, b in covered):
                edits.append((t.end, t.end, ".unk0"))
        if "unk_8008D2AC.h" not in c.src:
            k = c.src.find("#include <new>")
            at = c.src.find("\n", k) + 1 if k >= 0 else c.src.find("#include")
            edits.append((at, at, '#include "elem/unk_8008D2AC.h"\n'))
        return [Site(self.name, f.name, _key(self.name, f.name, ",".join(sorted(conv)), {}), [edits])]


RULES = {r.name: r for r in [IfSwap(), CondNegate(), LoopDecl(), Ternary(), Compound(), InitList(),
                             SwapStmts(), StoreRotate(), ConstLocal(), EarlyReturn(), ReturnFlip(), LoopForm(), FloatSuffix(),
                             DropCast(), Signedness(), IndexForm(), ShiftMul(), AssignChain(),
                             DeclOrder(), Commute(), InlineTemp(), CtorAssign(), FieldCopy(),
                             CaseOrder(), CaseSplit(), ArgCopy(), BoolReturn(), LoopBound(), MemberRef(), IntBound(), TernarySwap(), ScopedLock(), FixedString()]}


def apply_edits(src: str, edits: List[Edit]) -> str:
    for st, en, rep in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
        src = src[:st] + rep + src[en:]
    return src
