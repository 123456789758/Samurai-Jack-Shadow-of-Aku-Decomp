# Ghidra (Jython) script: parses a sanitized, preprocessed header (made by tools/ghidra/sync.py
# from tools/ghidra/types.c) into the program's data types and applies its prototypes to
# same-named functions. Signatures the user edited in Ghidra are left alone.
# Args: <header.h> <report.txt> [dry]
# @category SJ
from ghidra.app.util.cparser.C import CParser
from ghidra.app.cmd.function import ApplyFunctionSignatureCmd
from ghidra.program.model.symbol import SourceType
from ghidra.program.model.listing import Function
from java.lang import Throwable

args = getScriptArgs()
HEADER, REPORT = args[0], args[1]
dry = len(args) > 2 and args[2] == 'dry'
report = []

dtm = currentProgram.getDataTypeManager()
parser = CParser(dtm, not dry, None)
try:
    parser.parse(open(HEADER).read())
except (Exception, Throwable) as e:
    report.append("PARSE ERROR: %s" % e)
    open(REPORT, 'w').write("\n".join(report) + "\n")
    raise

defs = parser.getFunctions()
report.append("parsed %d prototypes, %d typedefs, %d composites, %d enums"
              % (len(defs), len(parser.getTypes()), len(parser.getComposites()),
                 len(parser.getEnums())))
fm = currentProgram.getFunctionManager()
applied = skipped = failed = 0
missing = []
for name in sorted(defs.keySet()):
    fd = defs.get(name)
    fs = getGlobalFunctions(name)
    if not fs:
        missing.append(name)
        continue
    for f in fs:
        if f.getSignatureSource() == SourceType.USER_DEFINED:
            skipped += 1
            continue
        if dry:
            applied += 1
            continue
        cmd = ApplyFunctionSignatureCmd(f.getEntryPoint(), fd, SourceType.IMPORTED)
        if cmd.applyTo(currentProgram, monitor):
            # CParser leaves the convention unknown; the decompiler then warns on every function
            f.setCallingConvention(Function.DEFAULT_CALLING_CONVENTION_STRING)
            applied += 1
        else:
            failed += 1
            report.append("apply failed %s: %s" % (name, cmd.getStatusMsg()))
report.append("applied %d, skipped (user) %d, failed %d, not in program %d"
              % (applied, skipped, failed, len(missing)))
open(REPORT, 'w').write("\n".join(report) + "\n")
