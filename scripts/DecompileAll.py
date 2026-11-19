# Decompile all functions of the current program to a single C file.
# Run via Ghidra headless (PyGhidra):
#   ghidra-analyzeHeadless <projdir> <proj> -import <exe> \
#       -scriptPath scripts -postScript DecompileAll.py <out.c>
# @category Headless

from ghidra.app.decompiler import DecompInterface
from java.io import PrintWriter, FileWriter

args = getScriptArgs()
out_path = args[0] if args else "decompiled.c"

di = DecompInterface()
di.openProgram(currentProgram)
out = PrintWriter(FileWriter(out_path))

it = currentProgram.getFunctionManager().getFunctions(True)
n = 0
while it.hasNext():
    f = it.next()
    if f.isThunk():
        continue
    n += 1
    out.println("// ==== %s @ %s ====" % (f.getName(), f.getEntryPoint()))
    res = di.decompileFunction(f, 120, monitor)
    if res.decompileCompleted() and res.getDecompiledFunction() is not None:
        out.println(res.getDecompiledFunction().getC())
    else:
        out.println("// decompile failed: %s" % res.getErrorMessage())
out.close()
println("decompiled %d functions -> %s" % (n, out_path))
