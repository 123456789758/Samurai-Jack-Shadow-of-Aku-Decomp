"""Expressions: the spans of every subexpression in a function (for placeholders).

A precedence parser over token ranges; it only records where each subexpression starts and ends,
so that learned rules never put a placeholder around half an expression.
"""
from .ccode import OPEN, walk

BINARY = {
    ",": 1, "=": 2, "+=": 2, "-=": 2, "*=": 2, "/=": 2, "%=": 2, "&=": 2, "|=": 2, "^=": 2,
    "<<=": 2, ">>=": 2, "?": 3, "||": 4, "&&": 5, "|": 6, "^": 7, "&": 8, "==": 9, "!=": 9,
    "<": 10, ">": 10, "<=": 10, ">=": 10, "<<": 11, ">>": 11, "+": 12, "-": 12, "*": 13, "/": 13,
    "%": 13, ".*": 14, "->*": 14,
}
RIGHT = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "?"}
UNARY = {"!", "~", "-", "+", "*", "&", "++", "--"}
TYPE_WORDS = {"int", "unsigned", "signed", "char", "short", "long", "float", "double", "bool", "void",
              "const", "volatile", "struct", "class"}
CASTS = {"static_cast", "reinterpret_cast", "const_cast", "dynamic_cast"}


def _typeish(toks, a, b):
    if a > b:
        return False
    first = toks[a].text
    if first == "const" and a < b:
        first = toks[a + 1].text
    if not (first in TYPE_WORDS or first[:1].isupper() or first.startswith(("Class_", "Struct_", "std"))):
        return False
    return all(t.kind == "id" or t.text in ("*", "&", "::", "<", ">", ",") for t in toks[a:b + 1])


class ExprParser:
    def __init__(self, toks, partner, out: set, bins: list = None, casts: list = None):
        self.t, self.p, self.out = toks, partner, out
        self.bins = bins if bins is not None else []    # (operator index, left span, right span)
        self.casts = casts if casts is not None else []  # (open paren, close paren, operand end)

    def tx(self, i):
        return self.t[i].text if 0 <= i < len(self.t) else ""

    def parse(self, a, b, comma=True):
        try:
            i = a
            while i <= b:
                _, j = self.expr(i, b, 1 if comma else 2)
                if j <= i:
                    i += 1  # skip what we don't understand
                    continue
                i = j
                if self.tx(i) == "," and i <= b:
                    i += 1
                elif i <= b:
                    i += 1
        except (IndexError, RecursionError):
            pass

    def expr(self, i, b, minprec):
        (s, e), j = self.unary(i, b)
        if e < s:
            return (s, e), j
        while j <= b:
            op = self.tx(j)
            if self.t[j].kind != "punct" or op not in BINARY or BINARY[op] < minprec:
                break
            prec = BINARY[op]
            if op == "?":
                k, depth = j + 1, 0
                while k <= b:
                    x = self.tx(k)
                    if x in OPEN and self.p[k] > k:
                        k = self.p[k] + 1
                        continue
                    if x == "?":
                        depth += 1
                    elif x == ":":
                        if depth == 0:
                            break
                        depth -= 1
                    k += 1
                if k > b:
                    break
                self.parse(j + 1, k - 1, True)
                (_, re_), jj = self.expr(k + 1, b, prec)
            else:
                (_, re_), jj = self.expr(j + 1, b, prec if op in RIGHT else prec + 1)
            if jj <= j + 1 or re_ < j + 1:
                break
            if op not in ("?", ","):
                self.bins.append((j, (s, e), (j + 1, re_)))
            e = re_
            j = jj
            self.out.add((s, e))
        return (s, e), j

    def unary(self, i, b):
        if i > b:
            return (i, i - 1), i
        x = self.tx(i)
        tk = self.t[i]
        if tk.kind == "punct" and x in UNARY:
            (_, e), j = self.unary(i + 1, b)
            if e < i + 1:
                return (i, i - 1), i
            self.out.add((i, e))
            return (i, e), j
        if x == "sizeof":
            if self.tx(i + 1) == "(" and self.p[i + 1] > i:
                e = self.p[i + 1]
                self.out.add((i, e))
                return self.postfix(i, e + 1, b)
            (_, e), j = self.unary(i + 1, b)
            self.out.add((i, e))
            return (i, e), j
        if x == "new":
            j = i + 1
            if self.tx(j) == "(" and self.p[j] > j:
                j = self.p[j] + 1
            while j <= b and (self.t[j].kind == "id" or self.tx(j) in ("::", "*")):
                j += 1
            if self.tx(j) == "<":
                j = self._angle(j, b) + 1
            while self.tx(j) == "*":
                j += 1
            if j <= b and self.tx(j) in ("(", "[") and self.p[j] > j:
                self.parse(j + 1, self.p[j] - 1, False)
                j = self.p[j] + 1
            self.out.add((i, j - 1))
            return (i, j - 1), j
        if x == "delete":
            j = i + 1
            if self.tx(j) == "[":
                j = self.p[j] + 1
            (_, e), jj = self.unary(j, b)
            self.out.add((i, e))
            return (i, e), jj
        if x == "(" and self.p[i] > i and self.p[i] <= b:
            c = self.p[i]
            if _typeish(self.t, i + 1, c - 1) and c + 1 <= b and (
                    self.t[c + 1].kind in ("id", "num", "str") or self.tx(c + 1) in UNARY or self.tx(c + 1) == "("):
                (_, e), j = self.unary(c + 1, b)
                self.out.add((i, e))
                self.casts.append((i, c, e))
                return (i, e), j
            self.parse(i + 1, c - 1, True)
            self.out.add((i, c))
            return self.postfix(i, c + 1, b)
        if x in CASTS and self.tx(i + 1) == "<":
            k = self._angle(i + 1, b)
            if self.tx(k + 1) == "(" and self.p[k + 1] > k:
                c = self.p[k + 1]
                self.parse(k + 2, c - 1, True)
                self.out.add((i, c))
                return self.postfix(i, c + 1, b)
        if tk.kind in ("id", "num", "str"):
            j = i + 1
            if tk.kind == "str":
                while j <= b and self.t[j].kind == "str":
                    j += 1
            while self.tx(j) == "::" and j + 1 <= b and self.t[j + 1].kind == "id":
                j += 2
            if x == "operator":
                j = i + 2
            self.out.add((i, j - 1))
            return self.postfix(i, j, b)
        return (i, i - 1), i

    def _angle(self, i, b):
        depth, k = 0, i
        while k <= b:
            if self.tx(k) == "<":
                depth += 1
            elif self.tx(k) == ">":
                depth -= 1
                if depth == 0:
                    return k
            k += 1
        return k

    def postfix(self, s, j, b):
        e = j - 1
        while j <= b:
            x = self.tx(j)
            if x in ("(", "[") and self.p[j] > j and self.p[j] <= b:
                self.parse(j + 1, self.p[j] - 1, x == "[")
                e = self.p[j]
                j = e + 1
            elif x in (".", "->") and j + 1 <= b and self.t[j + 1].kind == "id":
                e = j + 1
                j += 2
            elif x in ("++", "--"):
                e = j
                j += 1
            else:
                break
            self.out.add((s, e))
        return (s, e), j


def decl_init(toks, partner, a, b):
    """For a declaration a..b (without ';'): the ranges to parse as expressions; None otherwise."""
    i, prev = a, None
    while i <= b:
        t = toks[i]
        x = t.text
        if t.kind == "punct" and x in ("=", "(", "["):
            break
        if x == "<" and prev is not None and prev.kind == "id":
            depth, k = 0, i
            while k <= b:
                if toks[k].text == "<":
                    depth += 1
                elif toks[k].text == ">":
                    depth -= 1
                    if depth == 0:
                        break
                k += 1
            prev = toks[min(k, b)]
            i = k + 1
            continue
        prev = t
        i += 1
    head = toks[a:i]
    if len(head) < 2 or head[-1].kind != "id":
        return None
    if not (head[-2].kind == "id" or head[-2].text in ("*", "&", ">")):
        return None
    if head[-2].kind == "id" and head[-2].text in ("return", "delete", "new", "else", "case", "goto"):
        return None
    rest = []
    if i <= b and toks[i].text == "=":
        rest.append((i + 1, b))
    elif i <= b and toks[i].text == "(" and partner[i] > i:
        rest.append((i + 1, partner[i] - 1))
    return rest


def _parts(toks, partner, a, b):
    semis, i = [], a
    while i <= b:
        if toks[i].text in OPEN and partner[i] > i:
            i = partner[i] + 1
            continue
        if toks[i].text == ";":
            semis.append(i)
        i += 1
    rng, s = [], a
    for k in semis + [b + 1]:
        rng.append((s, k - 1))
        s = k + 1
    return rng


def expr_spans(toks, partner, root, bins=None, casts=None) -> set:
    """Spans (first, last token) of every subexpression in a function's statements; also collects
    binary operators and casts into bins/casts when given."""
    out = set()
    ep = ExprParser(toks, partner, out, bins, casts)
    for s in walk(root):
        if s.kind == "if":
            ep.parse(*s.cond)
        elif s.kind in ("while", "switch", "do"):
            ep.parse(*s.head)
        elif s.kind == "for":
            for pa, pb in _parts(toks, partner, *s.head):
                d = decl_init(toks, partner, pa, pb)
                for r in (d if d is not None else [(pa, pb)]):
                    ep.parse(*r)
        elif s.kind == "return":
            ep.parse(s.a + 1, s.b - 1)
        elif s.kind == "expr":
            b = s.b - 1 if toks[s.b].text == ";" else s.b
            d = decl_init(toks, partner, s.a, b)
            for r in (d if d is not None else [(s.a, b)]):
                ep.parse(*r)
    return out
