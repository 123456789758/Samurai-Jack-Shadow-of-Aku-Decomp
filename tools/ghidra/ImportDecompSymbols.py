# Ghidra (Jython) script: imports config/GJCE8P/{symbols,splits}.txt into the program.
# Run through tools/ghidra/sync.py.
# Args: <symbols.txt> <splits.txt> <report.txt> <mode: pre|post>
#   pre:  rename blocks, set r13/r2, create functions with dtk's bounds, names, data types,
#         source-file plate comments and a "Source files" program tree.
#   post: after auto-analysis, remove functions analysis created at non-dtk entries and
#         restore dtk's bodies.
# Names that are still placeholders (fn_/lbl_) are left to Ghidra's defaults, and names the
# user typed in Ghidra (USER_DEFINED) are never touched.
# @category SJ
import re
from ghidra.program.model.symbol import SourceType
from ghidra.program.model.address import AddressSet
from ghidra.program.model.data import (FloatDataType, DoubleDataType, DWordDataType, WordDataType,
                                       ByteDataType, TerminatedStringDataType)
from ghidra.app.cmd.function import CreateFunctionCmd
from ghidra.app.cmd.disassemble import DisassembleCommand
from java.math import BigInteger
from java.lang import Throwable
from jarray import zeros

args = getScriptArgs()
SYMBOLS, SPLITS, REPORT, MODE = args[0], args[1], args[2], args[3]
report = []

prog = currentProgram
af = prog.getAddressFactory()
mem = prog.getMemory()
listing = prog.getListing()
fm = prog.getFunctionManager()
st = prog.getSymbolTable()

def A(x):
    return af.getDefaultAddressSpace().getAddress(x)

SYM_RE = re.compile(r'(\S+) = (\S+):0x([0-9A-Fa-f]+); //(.*)')
syms = []
for line in open(SYMBOLS):
    m = SYM_RE.match(line)
    if not m:
        continue
    name, sec, addr, rest = m.groups()
    attrs = dict(re.findall(r'(\w+):(\S+)', rest))
    syms.append((name, sec, int(addr, 16), attrs))

funcs = [(n, a, int(at.get('size', '0'), 16)) for n, s, a, at in syms if at.get('type') == 'function']
func_starts = set(a for n, a, sz in funcs)

def is_placeholder(name):
    return re.match(r'(fn|lbl)_[0-9A-Fa-f]{8}$', name) is not None

def fix_function(name, a, size):
    """Create the function at a with dtk's exact body; returns created/fixed/ok/failed."""
    entry = A(a)
    body = AddressSet(entry, A(a + size - 1))
    f = fm.getFunctionAt(entry)
    status = 'ok'
    if f is None:
        # dtk knows this is code; drop data analysis defined over it
        if listing.getDefinedData(body, True).hasNext():
            listing.clearCodeUnits(entry, body.getMaxAddress(), False)
        if listing.getInstructionAt(entry) is None:
            DisassembleCommand(entry, body, True).applyTo(prog, monitor)
        cmd = CreateFunctionCmd(None, entry, body, SourceType.IMPORTED)
        if not cmd.applyTo(prog, monitor):
            report.append("create failed %s %08X: %s" % (name, a, cmd.getStatusMsg()))
            return 'failed'
        f = fm.getFunctionAt(entry)
        status = 'created'
    # A function that starts with `b` into its own body (e.g. strcasecmp) gets made a thunk,
    # with the branch target split off as another function.
    if f.isThunk():
        f.setThunkedFunction(None)
        status = 'unthunked'
    for g in list(fm.getFunctions(body, True)):
        if g.getEntryPoint() != entry and g.getEntryPoint().getOffset() not in func_starts:
            fm.removeFunction(g.getEntryPoint())
    if not f.getBody().equals(body):
        try:
            f.setBody(body)
            if status == 'ok':
                status = 'fixed'
        except (Exception, Throwable) as e:
            report.append("setBody failed %s %08X: %s" % (name, a, e))
            return 'failed'
    # Keep a name analysis demangled from ours (ours stays as a secondary label).
    if not is_placeholder(name) and not any(s.getName() == name for s in st.getSymbols(entry)):
        try:
            f.setName(name, SourceType.IMPORTED)
        except (Exception, Throwable) as e:
            report.append("rename failed %s %08X: %s" % (name, a, e))
    return status

def remove_extra_functions():
    removed = []
    for f in list(fm.getFunctions(True)):
        e = f.getEntryPoint()
        if e.getAddressSpace() != af.getDefaultAddressSpace():
            continue
        if e.getOffset() in func_starts or f.getSymbol().getSource() == SourceType.USER_DEFINED:
            continue
        removed.append("%08X %s" % (e.getOffset(), f.getName()))
        fm.removeFunction(e)
    return removed

def apply_functions(tag):
    # Drop analysis' guesses first so dtk's bodies don't overlap them.
    removed = remove_extra_functions()
    counts = {}
    for name, a, size in sorted(funcs, key=lambda t: t[1]):
        if size == 0:
            continue
        r = fix_function(name, a, size)
        counts[r] = counts.get(r, 0) + 1
    report.append("%s: removed %d non-dtk functions, functions %s" % (tag, len(removed), counts))
    report.extend("  removed " + r for r in removed[:60])

BLOCKS = [(0x80003100, '.init'), (0x800034C0, '.text'), (0x802209A0, '.ctorsdtors'),
          (0x80220CC0, '.rodata'), (0x8024B740, '.data'), (0x802CABC0, '.bss'),
          (0x803BE2A0, '.sdata'), (0x803BF940, '.sbss'), (0x803C0940, '.sdata2')]

DT = {'float': FloatDataType.dataType, 'double': DoubleDataType.dataType,
      '4byte': DWordDataType.dataType, '2byte': WordDataType.dataType,
      'byte': ByteDataType.dataType, 'string': TerminatedStringDataType.dataType}

def read_units():
    units = []
    cur = None
    for line in open(SPLITS):
        if line.startswith('Sections:'):
            cur = None
            continue
        m = re.match(r'^(\S.*):\s*$', line)
        if m:
            cur = m.group(1)
            continue
        m = re.match(r'^\s+(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)', line)
        if m and cur:
            units.append((cur, m.group(1), int(m.group(2), 16), int(m.group(3), 16)))
    return units

def main_pre():
    # Memory block names
    for a, name in BLOCKS:
        b = mem.getBlock(A(a))
        if b is not None and b.getStart().getOffset() == a and b.getName() != name:
            report.append("block %s -> %s" % (b.getName(), name))
            b.setName(name)

    # Small-data base registers, as set by __start (r13 = _SDA_BASE_, r2 = _SDA2_BASE_)
    ctx = prog.getProgramContext()
    for reg, val in (('r13', 0x803C62A0), ('r2', 0x803D62A0)):
        ctx.setValue(ctx.getRegister(reg), A(0x80003100), A(0x8022099F), BigInteger.valueOf(val))
        report.append("set %s = %08X over .init/.text" % (reg, val))

    apply_functions('pre')

    # Labels / objects and their data types
    named = typed = typefail = 0
    for name, sec, a, at in syms:
        if at.get('type') == 'function':
            continue
        addr = A(a)
        if not is_placeholder(name):
            if not any(s.getName() == name for s in st.getSymbols(addr)):
                try:
                    st.createLabel(addr, name, SourceType.IMPORTED).setPrimary()
                    named += 1
                except (Exception, Throwable) as e:
                    report.append("label failed %s %08X: %s" % (name, a, e))
        hint = at.get('data')
        blk = mem.getBlock(addr)
        if hint not in DT or blk is None or not blk.isInitialized():
            continue
        if listing.getInstructionContaining(addr) is not None:
            continue
        dt = DT[hint]
        d = listing.getDefinedDataAt(addr)
        if d is not None and d.getDataType().getName() == dt.getName():
            continue
        size = int(at.get('size', '0'), 16)
        if hint == 'string':
            # Only type it if the string ends within the symbol (some string hints are wrong)
            buf = zeros(max(size, 1), 'b')
            mem.getBytes(addr, buf)
            if 0 not in buf:
                typefail += 1
                continue
            length = list(buf).index(0) + 1
        else:
            length = dt.getLength()
        try:
            end = addr.add(length - 1)
            listing.clearCodeUnits(addr, end, False)
            listing.createData(addr, dt)
            typed += 1
        except (Exception, Throwable) as e:
            typefail += 1
            if typefail <= 30:
                report.append("data %s %08X (%s): %s" % (name, a, hint, e))
    report.append("labels named: %d, data typed: %d, not typed: %d" % (named, typed, typefail))

    # Source files: function plate comments and a program tree
    units = read_units()
    plates = 0
    for unit, sec, s, e in units:
        if sec not in ('.text', '.init'):
            continue
        text = "Source: " + unit
        for f in fm.getFunctions(AddressSet(A(s), A(e - 1)), True):
            old = f.getComment()
            if old is None or text not in old:
                f.setComment(text if old is None else old + "\n" + text)
                plates += 1
    report.append("source comments: %d" % plates)

    tree = "Source files"
    if listing.getRootModule(tree) is not None:
        listing.removeTree(tree)
    root = listing.createRootModule(tree)
    modules = {}
    frags = 0
    for unit, sec, s, e in units:
        if e <= s:
            continue
        mod = root
        key = ''
        for p in unit.split('/')[:-1]:
            key = p if not key else key + '/' + p
            if key not in modules:
                modules[key] = mod.createModule(key)
            mod = modules[key]
        mod.createFragment(unit + " " + sec).move(A(s), A(e - 1))
        frags += 1
    report.append("program tree '%s': %d fragments" % (tree, frags))

if MODE == 'post':
    apply_functions('post')
else:
    main_pre()
report.append("functions now: %d" % fm.getFunctionCount())
open(REPORT, 'w').write("\n".join(report) + "\n")
