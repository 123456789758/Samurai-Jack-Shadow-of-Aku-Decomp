"""Writes the units found by tools/tu_detect.py into config/GJCE8P/splits.txt.

Also fixes config/GJCE8P/symbols.txt so that every unit boundary has a symbol (oversized symbols are
split, labels are added in gaps). The new units still need entries in configure.py; then run
`python configure.py && ninja` and check for `main.dol: OK`.

Usage: python tools/tu_splits.py
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tu_detect as D  # noqa: E402

CFG = os.path.join(D.ROOT, 'config', 'GJCE8P')
SPLITS = os.path.join(CFG, 'splits.txt')
SYMBOLS = os.path.join(CFG, 'symbols.txt')


def build_tus():
    tus = []
    for text, ro in D.REGIONS:
        rt = D.detect_region(text, ro)
        for t in rt:
            t.region = text
            t.ranges['.text'] = (t.start, t.end)
        tus += rt
    # cut detected TUs around units that are already split (e.g. hand-made timer.cpp)
    pieces = []
    for t in tus:
        run = []
        for f in t.funcs:
            if D.owned('.text', f[0]):
                if run:
                    pieces.append((t, run))
                run = []
            else:
                run.append(f)
        if run:
            pieces.append((t, run))
    out = []
    for t, run in pieces:
        n = D.TU(run)
        n.region = t.region
        n.ranges['.text'] = (n.start, n.end)
        if run[0] == t.funcs[0] and '.rodata' in t.ranges:
            lo, hi = t.ranges['.rodata']
            # clip rodata around owned ranges
            for _, s, olo, ohi in D.split_units:
                if s == '.rodata' and olo < hi and ohi > lo:
                    if olo <= lo:
                        lo = ohi
                    else:
                        hi = olo
            if lo < hi:
                n.ranges['.rodata'] = (lo, hi)
        # a leftover piece without rodata joins the TU right before it
        if '.rodata' not in n.ranges and out and out[-1].end == n.start:
            prev = out[-1]
            prev.funcs += n.funcs
            prev.ranges['.text'] = (prev.start, prev.end)
            continue
        out.append(n)
    tus = out
    D.assign_data(tus)
    D.name_tus(tus)
    return tus


def main():
    tus = build_tus()

    # --- symbols: parse lines, keep order
    lines = open(SYMBOLS, newline='').read().splitlines()
    sym_re = re.compile(r'(\S+) = (\.\w+):0x([0-9A-F]+); //(.*)$')
    # records: [name, sec, addr, attrs, anchor line index, is_new]
    entries = []
    line_rec = {}
    for i, l in enumerate(lines):
        m = sym_re.match(l)
        if m:
            r = [m.group(1), m.group(2), int(m.group(3), 16), m.group(4), i, False]
            entries.append(r)
            line_rec[i] = r

    def size_of(attrs):
        m = re.search(r'size:0x([0-9A-F]+)', attrs)
        return int(m.group(1), 16) if m else 0

    by_sec = {}
    for e in entries:
        by_sec.setdefault(e[1], []).append(e)
    for s in by_sec:
        by_sec[s].sort(key=lambda e: e[2])
    new_recs = {}   # anchor line index -> [records]

    def add_rec(sec, x, attrs, anchor):
        r = ['lbl_%08X' % x, sec, x, attrs, anchor, True]
        new_recs.setdefault(anchor, []).append(r)
        by_sec.setdefault(sec, []).append(r)
        by_sec[sec].sort(key=lambda e: e[2])

    import struct
    elf = open(os.path.join(D.ROOT, 'build', 'GJCE8P', 'main.elf'), 'rb').read()
    shoff, = struct.unpack_from('>I', elf, 0x20)
    shnum, shstrndx = struct.unpack_from('>HH', elf, 0x30)
    shdrs = [struct.unpack_from('>10I', elf, shoff + i * 40) for i in range(shnum)]
    stro = shdrs[shstrndx][4]
    sec_end = {}
    for h in shdrs:
        nm = elf[stro + h[0]:elf.index(b'\0', stro + h[0])].decode()
        if h[3]:
            sec_end[nm] = h[3] + h[5]

    def ensure_symbol(sec, x):
        if sec_end.get(sec) == x:
            return
        lst = by_sec.get(sec, [])
        if any(e[2] == x for e in lst):
            return
        for e in lst:
            sz = size_of(e[3])
            if e[2] < x < e[2] + sz:
                old_end = e[2] + sz
                e[3] = re.sub(r'size:0x[0-9A-F]+', 'size:0x%X' % (x - e[2]), e[3])
                tail = ' type:object size:0x%X' % (old_end - x)
                m = re.search(r'data:\S+', e[3])
                if m and 'string' not in m.group(0):
                    tail += ' ' + m.group(0)
                add_rec(sec, x, tail, e[4])
                return
        nxt = min((e[2] for e in lst if e[2] > x), default=None)
        prv = max((e for e in lst if e[2] < x), key=lambda e: e[2], default=None)
        tail = ' type:object size:0x%X' % ((nxt - x) if nxt else 4)
        add_rec(sec, x, tail, prv[4] if prv else len(lines) - 1)

    # extend range ends to the next symbol start (keeps alignment/padding with the TU)
    for sec in D.SECTIONS:
        rs = sorted((t.ranges[sec][0], t) for t in tus if sec in t.ranges)
        starts = [r[0] for r in rs]
        for k, (st, t) in enumerate(rs):
            a, b = t.ranges[sec]
            nxt_sym = min((e[2] for e in by_sec.get(sec, []) if e[2] >= b), default=b)
            limit = starts[k + 1] if k + 1 < len(rs) else nxt_sym
            # do not run into units that are already split
            owned_next = min((lo for _, s, lo, hi in D.split_units if s == sec and lo >= b), default=nxt_sym)
            b2 = min(nxt_sym, limit, owned_next)
            if b2 % 4:
                b2 = (b2 + 3) & ~3
            t.ranges[sec] = (a, max(b, b2))

    problems = []
    for t in tus:
        for sec, (a, b) in t.ranges.items():
            if a % 4 or b % 4:
                problems.append('%s %s unaligned %X-%X' % (t.name, sec, a, b))
            ensure_symbol(sec, a)
            ensure_symbol(sec, b)
    if problems:
        print('\n'.join(problems))

    def fmt(r):
        return '%s = %s:0x%08X; //%s' % (r[0], r[1], r[2], r[3])

    out = []
    for i, l in enumerate(lines):
        out.append(fmt(line_rec[i]) if i in line_rec else l)
        for r in sorted(new_recs.get(i, []), key=lambda r: r[2]):
            out.append(fmt(r))
    open(SYMBOLS, 'w', newline='').write('\n'.join(out) + '\n')

    # --- splits: insert by .text address
    text = open(SPLITS, newline='').read()
    head, _, body = text.partition('\n\n')
    blocks = [b for b in body.strip('\n').split('\n\n') if b.strip()]

    def text_start(block):
        m = re.search(r'\.text\s+start:0x([0-9A-F]+)', block)
        return int(m.group(1), 16) if m else -1

    for t in tus:
        b = ['%s:' % t.name]
        for sec in D.SECTIONS:
            if sec in t.ranges:
                a, e = t.ranges[sec]
                b.append('\t%-11s start:0x%08X end:0x%08X' % (sec, a, e))
        blocks.append('\n'.join(b))
    blocks.sort(key=text_start)
    open(SPLITS, 'w', newline='').write(head + '\n\n' + '\n\n'.join(blocks) + '\n')
    print('wrote', len(tus), 'units')


if __name__ == '__main__':
    main()
