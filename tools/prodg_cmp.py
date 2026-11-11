"""Compiles a C/C++ file with ProDG and compares its functions with the DOL's.

Quicker than a full build while matching a file. Instructions are compared with symbol names,
relocations and local branch targets normalized, so a MATCH still needs a real build to confirm.
The DOL side is read from build/GJCE8P/asm, so the file's unit must still be NonMatching.

Usage:
  python tools/prodg_cmp.py <ProDG version> "<flags>" <src>                # list the functions
  python tools/prodg_cmp.py <ProDG version> "<flags>" <src> auto           # each fn_XXXXXXXX
  python tools/prodg_cmp.py <ProDG version> "<flags>" <src> <func>=<addr> ...
Set CMPV=-v for a side-by-side diff. Game code flags: see cflags_game in configure.py.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HERE = os.environ.get('PRODG_CMP_DIR') or os.path.join(ROOT, 'build', 'prodg_cmp')  # override for parallel runs
LINE_RE = re.compile(r'^/\* ([0-9A-F]{8}) [0-9A-F]{8}  ([0-9A-F ]{11}) \*/\t(.*)$')


def funcs_from_asm(path):
    out = {}
    cur = None
    start = None
    for line in open(path):
        if line.startswith('.fn '):
            cur = line.split()[1].rstrip(',')
            out[cur] = []
            start = None
            continue
        if line.startswith('.endfn'):
            cur = None
            continue
        m = LINE_RE.match(line)
        if cur and m:
            a = int(m.group(1), 16)
            if start is None:
                start = a
            out[cur].append((a - start, m.group(3)))
    return out


def norm(text):
    text = re.sub(r'\.L_([0-9A-F]{8})', 'L', text)
    text = re.sub(r'(b\w*\s+(?:cr\d,\s*)?)\.text\+0x[0-9A-F]+', r'\1L', text)
    text = re.sub(r'(b|bl)\s+\S+', r'\1 F', text)
    text = re.sub(r'[A-Za-z_.$][\w.$<>,:@]*(\+0x[0-9A-Fa-f]+)?@(ha|h|l|sda21)', 'SYM', text)
    text = re.sub(r'\b(lbl|fn)_[0-9A-F]{8}\b', 'SYM', text)
    return text


def dol_func(addr):
    asmdir = os.path.join(ROOT, 'build', 'GJCE8P', 'asm')
    for dp, _, files in os.walk(asmdir):
        for fn in files:
            if fn.endswith('.s'):
                p = os.path.join(dp, fn)
                txt = open(p).read()
                if '0x%08X' % addr in txt and ('.fn ' in txt):
                    fs = funcs_from_asm(p)
                    # the function whose header comment has this address (dtk adds a
                    # demangled-name comment line for C++ symbols)
                    m = re.search(r'# \.\w+:0x[0-9A-F]+ \| 0x%08X \| size: 0x[0-9A-F]+\n(?:# .*\n)?\.fn (\S+),' % addr, txt)
                    if m:
                        return fs[m.group(1)]
    return None


def main():
    ver, flags, src = sys.argv[1], sys.argv[2], sys.argv[3]
    pairs = [a.split('=') for a in sys.argv[4:]]
    cdir = os.path.join(ROOT, 'build', 'compilers', 'ProDG', ver)
    os.makedirs(HERE, exist_ok=True)
    obj = os.path.join(HERE, 'out.o')
    env = dict(os.environ, SN_NGC_PATH=cdir)
    cmd = [os.path.join(cdir, 'ngccc.exe')] + flags.split() + ['-c', src, '-o', obj]
    r = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True)
    if r.returncode:
        print(r.stdout, r.stderr)
        sys.exit(1)
    asm = os.path.join(HERE, 'out.s')
    subprocess.run([os.path.join(ROOT, 'build', 'tools', 'dtk.exe'), 'elf', 'disasm', obj, asm],
                   check=True, capture_output=True)
    ours = funcs_from_asm(asm)
    if pairs == [['auto']]:
        pairs = []
        for n in ours:
            m = re.search(r'fn_([0-9A-F]{8})', n)
            if m:
                pairs.append([n, m.group(1)])
        pairs.sort(key=lambda p: p[1])
    if not pairs:
        for n, ins in ours.items():
            print('%-60s %d' % (n, len(ins)))
        return
    for name, addr in pairs:
        cand = [n for n in ours if n == name] or [n for n in ours if name in n]
        if not cand:
            print('no function matching', name, 'in', list(ours)[:20])
            continue
        mine = ours[cand[0]]
        theirs = dol_func(int(addr, 16))
        a = [norm(t) for _, t in mine]
        b = [norm(t) for _, t in theirs]
        same = a == b
        diff = sum(1 for x, y in zip(a, b) if x != y) + abs(len(a) - len(b))
        print('%-50s vs %s: %s (%d vs %d ins, %d differ)' % (cand[0][:50], addr, 'MATCH' if same else 'diff', len(a), len(b), diff))
        if not same and '-v' in os.environ.get('CMPV', ''):
            for i in range(max(len(a), len(b))):
                x = a[i] if i < len(a) else ''
                y = b[i] if i < len(b) else ''
                print(('   ' if x == y else '>> ') + '%-45s %s' % (x, y))


if __name__ == '__main__':
    main()
