"""A small C++ reader for the game sources: tokens, function definitions and statements.

It is deliberately shallow: expressions stay balanced token runs (with a small precedence parser
for the few rules that need one), and anything it doesn't understand becomes a plain statement.
That is enough to find rewrite sites and to edit the text without disturbing anything else.
"""
import re
from dataclasses import dataclass, field
from typing import List, Optional

PUNCT = sorted("""
>>= <<= ->* ... :: -> ++ -- << >> <= >= == != && || += -= *= /= %= &= |= ^= .*
{ } [ ] ( ) ; : , . ? ~ ! + - * / % & | ^ = < > #
""".split(), key=len, reverse=True)

KEYWORDS = set("""
if else for while do switch case default return break continue goto sizeof new delete
const volatile unsigned signed int char short long float double void bool static inline
virtual class struct union enum namespace template typename public private protected
operator this true false extern asm typedef using friend explicit register
""".split())

TOKEN_RE = re.compile(r"""
  (?P<ws>\s+)
| (?P<comment>//[^\n]*|/\*.*?\*/)
| (?P<str>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
| (?P<num>(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)[uUlLfF]*)
| (?P<id>[A-Za-z_$][\w$]*)
""", re.S | re.X)


@dataclass
class Tok:
    kind: str   # id, num, str, punct, pp
    text: str
    start: int  # character offsets in the source
    end: int


def tokenize(src: str) -> List[Tok]:
    toks = []
    i, n = 0, len(src)
    line_start = True
    while i < n:
        c = src[i]
        if c == "#" and line_start:
            # a preprocessor line (with continuations)
            j = i
            while True:
                k = src.find("\n", j)
                if k < 0:
                    k = n
                    break
                if src[k - 1] == "\\" or (src[k - 1] == "\r" and src[k - 2] == "\\"):
                    j = k + 1
                    continue
                break
            toks.append(Tok("pp", src[i:k], i, k))
            i = k
            continue
        m = TOKEN_RE.match(src, i)
        if m:
            kind = m.lastgroup
            if kind == "ws":
                if "\n" in m.group():
                    line_start = True
                i = m.end()
                continue
            if kind != "comment":
                toks.append(Tok(kind, m.group(), i, m.end()))
                line_start = False
            i = m.end()
            continue
        for p in PUNCT:
            if src.startswith(p, i):
                toks.append(Tok("punct", p, i, i + len(p)))
                i += len(p)
                break
        else:
            toks.append(Tok("punct", c, i, i + 1))
            i += 1
        line_start = False
    return toks


OPEN = {"(": ")", "[": "]", "{": "}"}
CLOSE = {v: k for k, v in OPEN.items()}


def match_brackets(toks: List[Tok]) -> List[int]:
    """For each bracket token, the index of its partner (-1 for others or unbalanced)."""
    partner = [-1] * len(toks)
    stack = []
    for i, t in enumerate(toks):
        if t.kind != "punct":
            continue
        if t.text in OPEN:
            stack.append(i)
        elif t.text in CLOSE:
            while stack and toks[stack[-1]].text != CLOSE[t.text]:
                stack.pop()  # unbalanced: give up on the inner one
            if stack:
                j = stack.pop()
                partner[i] = j
                partner[j] = i
    return partner


# ---------------------------------------------------------------------------------------------
# Statements

@dataclass
class Stmt:
    kind: str     # block, if, for, while, do, switch, label, return, jump, pp, expr, empty
    a: int        # first token index
    b: int        # last token index (inclusive)
    kids: List["Stmt"] = field(default_factory=list)
    # if: cond (a, b) token range inside the parentheses, then/else statements
    cond: Optional[tuple] = None
    then: Optional["Stmt"] = None
    other: Optional["Stmt"] = None
    head: Optional[tuple] = None  # for/while/switch: the range inside the parentheses


class Parser:
    def __init__(self, toks, partner):
        self.t = toks
        self.p = partner

    def txt(self, i):
        return self.t[i].text if 0 <= i < len(self.t) else ""

    def block(self, i) -> Stmt:
        end = self.p[i]
        kids = []
        j = i + 1
        while 0 <= j < end:
            s = self.stmt(j, end)
            kids.append(s)
            j = s.b + 1
        return Stmt("block", i, end, kids)

    def stmt(self, i, limit) -> Stmt:
        t = self.txt(i)
        tok = self.t[i]
        if tok.kind == "pp":
            return Stmt("pp", i, i)
        if t == "{":
            return self.block(i)
        if t == ";":
            return Stmt("empty", i, i)
        if t == "if" and self.txt(i + 1) == "(":
            c = self.p[i + 1]
            then = self.stmt(c + 1, limit)
            s = Stmt("if", i, then.b, cond=(i + 2, c - 1), then=then)
            if self.txt(then.b + 1) == "else":
                other = self.stmt(then.b + 2, limit)
                s.other = other
                s.b = other.b
            return s
        if t in ("for", "while", "switch") and self.txt(i + 1) == "(":
            c = self.p[i + 1]
            body = self.stmt(c + 1, limit)
            return Stmt(t, i, body.b, kids=[body], head=(i + 2, c - 1))
        if t == "do":
            body = self.stmt(i + 1, limit)
            j = body.b + 1  # while
            c = self.p[j + 1] if self.txt(j + 1) == "(" else j
            end = c + 1 if self.txt(c + 1) == ";" else c
            return Stmt("do", i, end, kids=[body], head=(j + 2, c - 1))
        if t in ("case", "default"):
            j = i
            while j < limit and not (self.txt(j) == ":" ):
                j += 1
            return Stmt("label", i, j)
        if tok.kind == "id" and self.txt(i + 1) == ":" and t not in KEYWORDS:
            return Stmt("label", i, i + 1)
        if t in ("public", "private", "protected") and self.txt(i + 1) == ":":
            return Stmt("label", i, i + 1)
        kind = "return" if t == "return" else "jump" if t in ("break", "continue", "goto") else "expr"
        j = i
        while j < limit:
            x = self.txt(j)
            if x == ";":
                return Stmt(kind, i, j)
            if x in OPEN and self.p[j] > j:
                j = self.p[j] + 1
                # a brace group ends a statement only when followed by nothing (a class
                # body or initializer is followed by ';')
                continue
            j += 1
        return Stmt(kind, i, max(i, limit - 1))


def walk(s: Stmt):
    yield s
    for k in s.kids:
        yield from walk(k)
    if s.then:
        yield from walk(s.then)
    if s.other:
        yield from walk(s.other)


# ---------------------------------------------------------------------------------------------
# Function definitions

@dataclass
class Func:
    name: str        # qualified name (Class::fn, ~Class written Class::~Class)
    a: int           # first token of the definition (approximate: start of the declarator)
    body: int        # index of the body's '{'
    end: int         # index of the body's '}'
    params: tuple    # token range of the parameter list's parentheses
    init: Optional[tuple] = None  # ':' .. last token of a constructor's initializer list
    root: Optional[Stmt] = None


def _name_before(toks, k):
    """The qualified name ending at token k (the token before a parameter list's '(')."""
    parts = []
    j = k
    if toks[j].kind == "id" and j > 0 and toks[j - 1].text == "~":
        parts.append("~" + toks[j].text)
        j -= 2
    elif toks[j].kind == "id":
        parts.append(toks[j].text)
        j -= 1
    elif toks[j].kind == "punct" and j > 0 and toks[j - 1].text == "operator":
        parts.append("operator" + toks[j].text)
        j -= 2
    elif toks[j].kind == "punct" and j > 1 and toks[j - 2].text == "operator":
        parts.append("operator" + toks[j - 1].text + toks[j].text)
        j -= 3
    else:
        return None, k
    while j > 0 and toks[j].text == "::" and toks[j - 1].kind == "id":
        parts.append(toks[j - 1].text)
        j -= 2
    if parts and parts[0] in KEYWORDS:
        return None, k
    return "::".join(reversed(parts)), j + 1


def functions(toks, partner) -> List[Func]:
    out = []
    scopes = []  # (close index, class name or None)

    def scan(lo, hi, cls):
        i = lo
        while i < hi:
            t = toks[i]
            if t.text in ("class", "struct", "union") and i + 1 < hi and toks[i + 1].kind == "id":
                # find '{' or ';' that ends the head
                j = i + 2
                while j < hi and toks[j].text not in ("{", ";"):
                    if toks[j].text in OPEN and partner[j] > j:
                        j = partner[j]
                    j += 1
                if j < hi and toks[j].text == "{":
                    name = toks[i + 1].text
                    scan(j + 1, partner[j], (cls + "::" if cls else "") + name)
                    i = partner[j] + 1
                    continue
                i = j + 1
                continue
            if t.text == "namespace" or (t.text == "extern" and i + 1 < hi and toks[i + 1].kind == "str"):
                j = i + 1
                while j < hi and toks[j].text not in ("{", ";"):
                    j += 1
                if j < hi and toks[j].text == "{":
                    scan(j + 1, partner[j], cls)
                    i = partner[j] + 1
                    continue
                i = j + 1
                continue
            if t.text == "{" and partner[i] > i:
                f = _func_at(toks, partner, i, cls)
                if f:
                    out.append(f)
                i = partner[i] + 1
                continue
            if t.text in OPEN and partner[i] > i:
                i = partner[i] + 1
                continue
            i += 1

    scan(0, len(toks), None)
    for f in out:
        f.root = Parser(toks, partner).block(f.body)
    return out


def _func_at(toks, partner, i, cls):
    j = i - 1
    while j >= 0 and toks[j].text in ("const", "volatile"):
        j -= 1
    if j < 0:
        return None
    if toks[j].text != ")":
        return None
    init = None
    last = j
    # walk back over a constructor's initializer list: ) : a(x), b(y) {
    while True:
        k = partner[j]
        if k < 3:
            break
        if toks[k - 1].kind == "id" and toks[k - 2].text == ",":
            if toks[k - 3].text != ")":
                return None
            j = k - 3
            continue
        if toks[k - 1].kind == "id" and toks[k - 2].text == ":":
            init = (k - 2, last)
            j = k - 3
            while j >= 0 and toks[j].text in ("const", "volatile"):
                j -= 1
            if toks[j].text != ")":
                return None
        break
    po = partner[j]
    if po <= 0:
        return None
    name, start = _name_before(toks, po - 1)
    if not name:
        return None
    if start > 0 and toks[start - 1].text == "=":
        return None
    if cls and "::" not in name:
        name = cls + "::" + name
    return Func(name, start, i, partner[i], (po, j), init)


def parse(src: str):
    toks = tokenize(src)
    partner = match_brackets(toks)
    return toks, partner, functions(toks, partner)


def text_of(src, toks, a, b):
    """Source text of tokens a..b (inclusive)."""
    if b < a:
        return ""
    return src[toks[a].start:toks[b].end]


def norm_tokens(src):
    """Token texts, for whitespace-insensitive comparison."""
    return [t.text for t in tokenize(src)]
