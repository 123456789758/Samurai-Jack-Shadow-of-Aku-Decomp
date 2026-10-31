"""Detects the game's translation units (source files) in the DOL.

Usage:
  python tools/tu_detect.py    # report the detected units that aren't split yet
  python tools/tu_splits.py    # write them into config/GJCE8P/splits.txt and symbols.txt

Needs a built tree (build/GJCE8P/asm, build/GJCE8P/main.elf from `ninja`). Only code in REGIONS
that no unit in splits.txt owns yet is considered, so it can be re-run after splitting by hand.

Model (verified by compiling with ProDG 3.9.3 -O3 -fno-exceptions + STLport 4.5):
  .text of a TU:   [non-inlinable funcs][__static_initialization_and_destruction_0]
                   [deferred inline funcs][_GLOBAL_.I][_GLOBAL_.D][.gnu.linkonce.t copies]
  .rodata of a TU: starts with "bad_alloc" (std::bad_alloc::what(), from <new>) when the TU
                   includes <new>, which nearly every game file does through STLport.
"""
import os
import re
import struct
import sys
from bisect import bisect_right
from collections import defaultdict, Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASM = os.path.join(ROOT, 'build', 'GJCE8P', 'asm')
SECTIONS = ('.text', '.ctorsdtors', '.rodata', '.data', '.bss', '.sdata', '.sbss', '.sdata2')
DATA_SECTIONS = ('.data', '.bss', '.sdata', '.sbss', '.sdata2')

# Game code: (.text range, .rodata range), in link order
REGIONS = [
    ((0x800034C0, 0x80175198), (0x80220CC0, 0x80242058)),
    ((0x8017CF2C, 0x8019789C), (0x80242F20, 0x80244840)),
    ((0x80198E48, 0x8019949C), (0x80244894, 0x80244CAC)),
]

# ---------------------------------------------------------------- inputs
syms = {}        # name -> (section, addr, size)
by_addr = {}     # (section, addr) -> name
funcs = []
objs = defaultdict(list)  # section -> [(addr, size, name)]
for line in open(os.path.join(ROOT, 'config', 'GJCE8P', 'symbols.txt')):
    m = re.match(r'(\S+) = (\.\w+):0x([0-9A-F]+); //(.*)', line)
    if not m:
        continue
    name, sec, a, rest = m.group(1), m.group(2), int(m.group(3), 16), m.group(4)
    sz = re.search(r'size:0x([0-9A-F]+)', rest)
    sz = int(sz.group(1), 16) if sz else 0
    syms[name] = (sec, a, sz)
    by_addr[(sec, a)] = name
    if 'type:function' in rest:
        funcs.append((a, sz, name))
    elif 'type:label' not in rest:
        objs[sec].append((a, sz, name))
funcs.sort()
for s in objs:
    objs[s].sort()

# existing splits (to know what is already owned)
split_units = []
cur = None
for line in open(os.path.join(ROOT, 'config', 'GJCE8P', 'splits.txt')):
    m = re.match(r'^(\S.*):\s*$', line)
    if m and not line.startswith('Sections'):
        cur = m.group(1)
        continue
    m = re.match(r'^\s+(\S+)\s+start:0x([0-9A-F]+) end:0x([0-9A-F]+)', line)
    if m and cur:
        split_units.append((cur, m.group(1), int(m.group(2), 16), int(m.group(3), 16)))


def owned(sec, a):
    return any(s == sec and lo <= a < hi for _, s, lo, hi in split_units)


# references from code (asm) and from data (.4byte in data objects)
code_refs = defaultdict(set)   # func name -> symbols
calls = defaultdict(list)
data_refs = defaultdict(set)   # data obj name -> symbols
for dirpath, _, files in os.walk(ASM):
    for fn in files:
        if not fn.endswith('.s'):
            continue
        cur = None
        kind = None
        for line in open(os.path.join(dirpath, fn)):
            if line.startswith('.fn '):
                cur, kind = line.split()[1].rstrip(','), 'f'
                continue
            if line.startswith('.obj '):
                cur, kind = line.split()[1].rstrip(','), 'o'
                continue
            if line.startswith('.endfn') or line.startswith('.endobj'):
                cur = None
                continue
            if cur is None:
                continue
            if kind == 'f' and line.startswith('/*'):
                ins = line.split('*/', 1)[1].strip()
                for r in re.finditer(r'([A-Za-z_$][\w.$]*)(?:[+-]0x[0-9A-Fa-f]+)?@(ha|h|l|sda21)', ins):
                    code_refs[cur].add(r.group(1))
                m = re.match(r'(bl?)\s+([A-Za-z_$][\w.$]*)$', ins)
                if m and not m.group(2).startswith('.L'):
                    calls[cur].append(m.group(2))
                    code_refs[cur].add(m.group(2))
            elif kind == 'o':
                m = re.match(r'\s*\.4byte\s+([A-Za-z_$][\w.$]*)', line)
                if m:
                    data_refs[cur].add(m.group(1))

dol = open(os.path.join(ROOT, 'orig', 'GJCE8P', 'sys', 'main.dol'), 'rb').read()
offs = struct.unpack_from('>18I', dol, 0)
addrs = struct.unpack_from('>18I', dol, 0x48)
sizes = struct.unpack_from('>18I', dol, 0x90)


def rd(a, n):
    for i in range(18):
        if sizes[i] and addrs[i] <= a < addrs[i] + sizes[i]:
            o = offs[i] + a - addrs[i]
            return dol[o:o + n]


def off2addr(o):
    for i in range(18):
        if sizes[i] and offs[i] <= o < offs[i] + sizes[i]:
            return addrs[i] + o - offs[i]


ct = struct.unpack('>200I', rd(0x802209A0, 0x320))
CTORS = set(ct[1:155])
DTORS = set(ct[161:198])
STATIC_INIT = set()
for a, s, n in funcs:
    if a in CTORS or a in DTORS:
        for c in calls.get(n, ()):
            if c in syms:
                STATIC_INIT.add(syms[c][1])

# duplicated bodies (linkonce copies / file-local copies of header statics)
LINE_RE = re.compile(r'^/\* ([0-9A-F]{8}) [0-9A-F]{8}  [0-9A-F ]{11} \*/\t(.*)$')
bodies = {}
for dirpath, _, files in os.walk(ASM):
    for fn in files:
        if not fn.endswith('.s'):
            continue
        cur = None
        start = None
        ins = []
        for line in open(os.path.join(dirpath, fn)):
            if line.startswith('.fn '):
                cur, ins, start = line.split()[1].rstrip(','), [], None
                continue
            if line.startswith('.endfn') and cur:
                if start is not None:
                    bodies[start] = tuple(ins)
                cur = None
                continue
            m = LINE_RE.match(line)
            if cur and m:
                a = int(m.group(1), 16)
                if start is None:
                    start = a
                ins.append(re.sub(r'\.L_([0-9A-F]{8})', lambda x: 'L%X' % (int(x.group(1), 16) - start), m.group(2)))
groups = defaultdict(list)
for a, ins in bodies.items():
    if len(ins) >= 4:
        groups[ins].append(a)
DUP = set(a for v in groups.values() if len(v) > 1 for a in v)

BAD_ALLOC = sorted(off2addr(m.start()) for m in re.finditer(rb'bad_alloc\0', dol))
PATHS = {}
for m in re.finditer(rb'c:/ad/jack/src/[\w/.\-]+', dol):
    PATHS[off2addr(m.start())] = m.group().decode()[len('c:/ad/jack/src/'):]


def rodata_refs(name):
    return [syms[r][1] for r in code_refs.get(name, ()) if r in syms and syms[r][0] == '.rodata']


# ---------------------------------------------------------------- text TUs
class TU:
    def __init__(self, funcs_):
        self.funcs = funcs_          # [(addr, size, name)]
        self.anchors = []            # rodata anchor indices
        self.ranges = {}             # section -> (start, end)
        self.name = None
        self.region = None

    @property
    def start(self):
        return self.funcs[0][0]

    @property
    def end(self):
        return self.funcs[-1][0] + self.funcs[-1][1]


def end_blocks(fl, lo, hi):
    """Candidate cut indices in (lo, hi]: right after a ctor/dtor stub (+dtor) + linkonce copies."""
    out = []
    j = lo
    while j < hi:
        if fl[j][0] in CTORS or fl[j][0] in DTORS:
            k = j + 1
            while k < hi and fl[k][0] in DTORS:
                k += 1
            while k < hi and fl[k][0] in DUP:
                k += 1
            out.append(k)
            j = k
        else:
            j += 1
    return out


def secondary_cuts(fl, lo, hi):
    """Weaker candidates: end of a dup block followed by a non-dup function."""
    return [j + 1 for j in range(lo, hi - 1) if fl[j][0] in DUP and fl[j + 1][0] not in DUP]


def caller_side(fl, idx_of, lo, hi, a_tu, b_tu, tu_of):
    """For a gap, pick the cut that best agrees with call edges to assigned functions."""
    best, best_score = hi, None
    names = {fl[k][2]: k for k in range(len(fl))}
    callers = defaultdict(set)
    for k in range(len(fl)):
        for c in calls.get(fl[k][2], ()):
            if c in names:
                callers[names[c]].add(k)
    for cut in range(lo + 1, hi + 1):
        score = 0
        for k in range(lo + 1, hi):
            side = a_tu if k < cut else b_tu
            for c in callers[k]:
                if tu_of[c] == side:
                    score += 1
                elif tu_of[c] >= 0:
                    score -= 1
        if best_score is None or score > best_score:
            best, best_score = cut, score
    return best


def detect_region(text, ro):
    lo, hi = text
    rlo, rhi = ro
    fl = [f for f in funcs if lo <= f[0] < hi]
    anchors = [a for a in BAD_ALLOC if rlo <= a < rhi]
    if not anchors or anchors[0] != rlo:
        anchors = [rlo] + anchors
    tu_of = []
    for a, s, n in fl:
        idx = [bisect_right(anchors, r) - 1 for r in rodata_refs(n) if rlo <= r < rhi]
        tu_of.append(Counter(idx).most_common(1)[0][0] if idx else -1)
    # keep the longest non-decreasing subsequence of assignments; the rest reference other TUs'
    # rodata (shared tables) and are left unassigned
    idxs = [i for i, t in enumerate(tu_of) if t >= 0]
    tails, tails_i, prev = [], [], {}
    for i in idxs:
        t = tu_of[i]
        p = bisect_right(tails, t)
        prev[i] = tails_i[p - 1] if p > 0 else None
        if p == len(tails):
            tails.append(t)
            tails_i.append(i)
        else:
            tails[p] = t
            tails_i[p] = i
    keep = set()
    i = tails_i[-1] if tails_i else None
    while i is not None:
        keep.add(i)
        i = prev[i]
    for i in idxs:
        if i not in keep:
            tu_of[i] = -1

    # cut index -> anchors given to the TU that starts there
    assigned = [(i, t) for i, t in enumerate(tu_of) if t >= 0]
    first_anchor = assigned[0][1] if assigned else 0
    cut_anchor = {0: list(range(0, first_anchor + 1))}
    for (i0, t0), (i1, t1) in zip(assigned, assigned[1:]):
        if t1 == t0:
            continue
        missing = list(range(t0 + 1, t1))
        cands = sorted(set(end_blocks(fl, i0, i1)))
        if not cands:
            cands = secondary_cuts(fl, i0, i1)
        if not cands:
            c = caller_side(fl, None, i0, i1, t0, t1, tu_of)
            cut_anchor[c] = missing + [t1]
            continue
        # one cut per missing TU (as far as candidates go), then the cut for t1
        need = len(missing) + 1
        chosen = cands[:need - 1] + [cands[-1]] if len(cands) >= need else cands
        chosen = sorted(set(chosen))
        if len(chosen) == 1:
            cut_anchor[chosen[0]] = missing + [t1]
        else:
            for k, c in enumerate(chosen):
                if k < len(chosen) - 1:
                    cut_anchor[c] = [missing[k]] if k < len(missing) else []
                else:
                    cut_anchor[c] = missing[len(chosen) - 1:] + [t1]
    # anchors after the last assigned function go to the last TU
    if assigned:
        tail = list(range(assigned[-1][1] + 1, len(anchors)))
    else:
        tail = []
    cut_list = sorted(cut_anchor)
    tus = []
    for k, c in enumerate(cut_list):
        e = cut_list[k + 1] if k + 1 < len(cut_list) else len(fl)
        if e <= c:
            continue
        t = TU(fl[c:e])
        t.anchors = cut_anchor[c]
        tus.append(t)
    if tus:
        tus[-1].anchors += tail
    # rodata ranges from anchors
    for t in tus:
        if t.anchors:
            a0 = min(t.anchors)
            a1 = max(t.anchors)
            t.ranges['.rodata'] = (anchors[a0], anchors[a1 + 1] if a1 + 1 < len(anchors) else rhi)
    return tus


# ---------------------------------------------------------------- data DP
def assign_data(tus):
    fn_tu = {}
    for k, t in enumerate(tus):
        for a, s, n in t.funcs:
            fn_tu[n] = k
    for sec in DATA_SECTIONS:
        ol = [o for o in objs.get(sec, ()) if not owned(sec, o[0])]
        if not ol:
            continue
        # references to each object, per TU
        ref_by = defaultdict(Counter)
        for fname, refs in code_refs.items():
            k = fn_tu.get(fname)
            if k is None:
                continue
            for r in refs:
                ref_by[r][k] += 1
        for oname, refs in data_refs.items():
            for r in refs:
                k = fn_tu.get(r)
                if k is not None:
                    ref_by[oname][k] += 2
        # split objects into contiguous runs (gaps in ownership break runs)
        runs = []
        run = []
        for o in ol:
            if run and run[-1][0] + run[-1][1] != o[0] and owned_between(sec, run[-1][0], o[0]):
                runs.append(run)
                run = []
            run.append(o)
        if run:
            runs.append(run)
        # Each run may only hold data of TUs whose code lies between the code of the units
        # bordering the run in this section (keeps one consistent link order).
        unit_text = {}
        for u, s, ulo, uhi in split_units:
            if s == '.text':
                unit_text[u] = ulo

        def window(run):
            a0, a1 = run[0][0], run[-1][0] + run[-1][1]
            before = [(uhi, u) for u, s, ulo, uhi in split_units if s == sec and uhi <= a0]
            after = [(ulo, u) for u, s, ulo, uhi in split_units if s == sec and ulo >= a1]
            lo_t = unit_text.get(max(before)[1]) if before else None
            hi_t = unit_text.get(min(after)[1]) if after else None
            return lo_t, hi_t

        # trim unreferenced objects at the edges of each run (they may belong to libraries)
        trimmed = []
        for run in runs:
            lo_t, hi_t = window(run)
            sc = []
            for a, s, n in run:
                c = Counter({k: v for k, v in ref_by.get(n, Counter()).items()
                             if (lo_t is None or tus[k].start > lo_t)
                             and (hi_t is None or tus[k].start < hi_t)})
                sc.append(c)
            idx = [i for i, c in enumerate(sc) if c]
            if idx:
                trimmed.append((run[idx[0]:idx[-1] + 1], sc[idx[0]:idx[-1] + 1], lo_t, hi_t))
        if not trimmed:
            continue
        # One monotone DP over all runs: TU index non-decreasing with address, and strictly
        # increasing across a gap owned by another unit (a TU's data is contiguous).
        n_t = len(tus)
        NEG = float('-inf')
        best = [0.0] * n_t
        back = []  # per object: argmax predecessor table
        for r, (run, sc, lo_t, hi_t) in enumerate(trimmed):
            allowed = [(lo_t is None or tus[i].start > lo_t) and (hi_t is None or tus[i].start < hi_t)
                       for i in range(n_t)]
            for j, c in enumerate(sc):
                strict = (j == 0 and r > 0)
                pm, pmi = [], []
                m, mi = NEG, 0
                for i in range(n_t):
                    if strict:
                        # predecessor must be < i
                        pm.append(m)
                        pmi.append(mi)
                        if best[i] > m:
                            m, mi = best[i], i
                    else:
                        if best[i] > m:
                            m, mi = best[i], i
                        pm.append(m)
                        pmi.append(mi)
                if r == 0 and j == 0:
                    pm = [0.0] * n_t
                    pmi = list(range(n_t))
                best = [pm[i] + c.get(i, 0) if pm[i] != NEG and allowed[i] else NEG
                        for i in range(n_t)]
                back.append(pmi)
        i = max(range(n_t), key=lambda x: best[x])
        flat = [o for run, sc, lo_t, hi_t in trimmed for o in run]
        choice = [0] * len(flat)
        for j in range(len(flat) - 1, -1, -1):
            choice[j] = i
            i = back[j][i]
        for (a, s, n), k in zip(flat, choice):
            t = tus[k]
            lo_, hi_ = t.ranges.get(sec, (a, a + s))
            t.ranges[sec] = (min(lo_, a), max(hi_, a + s))


def owned_between(sec, a, b):
    return any(s == sec and lo < b and hi > a for _, s, lo, hi in split_units)


# ---------------------------------------------------------------- names
def name_tus(tus):
    for t in tus:
        ps = Counter()
        for a, s, n in t.funcs:
            for r in rodata_refs(n):
                if r in PATHS and not PATHS[r].endswith('.h'):
                    ps[PATHS[r]] += 1
        if '.rodata' in t.ranges:
            lo, hi = t.ranges['.rodata']
            for pa, p in PATHS.items():
                if lo <= pa < hi and not p.endswith('.h'):
                    ps[p] += 1
        t.known = list(ps)
        t.name = ps.most_common(1)[0][0] if ps else None
    # directories for unknown ones: from the nearest known neighbours
    known = [i for i, t in enumerate(tus) if t.name]
    for i, t in enumerate(tus):
        if t.name:
            continue
        prev = max((k for k in known if k < i), default=None)
        nxt = min((k for k in known if k > i), default=None)
        dp = os.path.dirname(tus[prev].name) if prev is not None else None
        dn = os.path.dirname(tus[nxt].name) if nxt is not None else None
        d = dp if dp == dn or dn is None else (dn if dp is None else None)
        if d is None and dp and dn and dp.split('/')[0] == dn.split('/')[0] == 'elem':
            d = 'elem'
        # the code between Lua and dlmalloc is all bent (its rodata only names bent files)
        if t.region == REGIONS[1][0] and not (d or '').startswith('elem/bent'):
            d = 'elem/bent'
        t.name = '%s/unk_%08X.cpp' % (d or 'game', t.start)
    seen = Counter(t.name for t in tus)
    for t in tus:
        if seen[t.name] > 1:
            t.name = t.name[:-4] + '_%08X.cpp' % t.start


def main():
    tus = []
    for text, ro in REGIONS:
        rt = detect_region(text, ro)
        for t in rt:
            t.region = text
            t.ranges['.text'] = (t.start, t.end)
        tus += rt
    # drop the units that are already split (timer.cpp etc.)
    tus = [t for t in tus if not owned('.text', t.start)]
    assign_data(tus)
    name_tus(tus)
    conflicts = sum(1 for t in tus if len(t.known) > 1)
    print(len(tus), 'TUs;', sum(1 for t in tus if 'unk_' not in t.name), 'named;', conflicts, 'with >1 path')
    for t in tus:
        flags = []
        if len(t.known) > 1:
            flags.append('CONFLICT ' + ','.join(t.known))
        print('%-45s %08X-%08X %4d funcs %s %s' % (t.name, t.start, t.end, len(t.funcs),
              ' '.join('%s:%X-%X' % (s[1:], *t.ranges[s]) for s in SECTIONS if s in t.ranges and s != '.text'),
              ' '.join(flags)))


if __name__ == '__main__':
    main()
