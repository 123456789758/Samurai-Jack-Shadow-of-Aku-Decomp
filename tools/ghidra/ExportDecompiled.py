# Writes Ghidra's decompilation of the functions in the given address ranges to a file.
# Read-only: run with analyzeHeadless -readOnly -noanalysis (see decompile.py).
# Arguments: <output file> <start>-<end> [<start>-<end> ...] (hex, end exclusive)
# @category SJDecomp

from ghidra.app.decompiler import DecompInterface, DecompileOptions
from ghidra.util.task import ConsoleTaskMonitor
from java.lang import Throwable

args = getScriptArgs()
out_path = args[0]
ranges = []
for a in args[1:]:
    s, e = a.split("-")
    ranges.append((int(s, 16), int(e, 16)))

space = currentProgram.getAddressFactory().getDefaultAddressSpace()
fm = currentProgram.getFunctionManager()
monitor = ConsoleTaskMonitor()

iface = DecompInterface()
opts = DecompileOptions()
iface.setOptions(opts)
iface.openProgram(currentProgram)

out = open(out_path, "w")
try:
    for start, end in ranges:
        for func in fm.getFunctions(space.getAddress(start), True):
            entry = func.getEntryPoint().getOffset()
            if entry >= end:
                break
            out.write("// %08X %s\n" % (entry, func.getName()))
            try:
                res = iface.decompileFunction(func, 120, monitor)
                if res is not None and res.decompileCompleted():
                    out.write(res.getDecompiledFunction().getC())
                else:
                    msg = res.getErrorMessage() if res is not None else "no result"
                    out.write("// decompilation failed: %s\n" % msg)
            except (Exception, Throwable) as ex:
                out.write("// decompilation failed: %s\n" % ex)
            out.write("\n")
finally:
    out.close()
    iface.dispose()
