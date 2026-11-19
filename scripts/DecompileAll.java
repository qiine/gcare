import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.address.Address;
import ghidra.program.model.symbol.SourceType;
import java.io.PrintWriter;
import java.io.FileWriter;
import java.util.HashSet;
import java.util.Set;

public class DecompileAll extends GhidraScript {

    /* Callback addresses referenced only by address-of (never became Functions).
     * Format: hex address. Add more as discovered. */
    static final String[] FORCE_FUNCTIONS = {
        "0x00403280",  // WndProc        (registered in FUN_00404210)
        "0x00402970",  // video settings dialog proc (DialogBoxParamA in FUN_00402f50)
        "0x0040b861",  // secondary WndProc (FUN_00408ac3 area)
    };

    @Override
    public void run() throws Exception {
        String outPath = getScriptArgs().length > 0 ? getScriptArgs()[0] : "decompiled.c";

        // Force-create functions at callback addresses so they get decompiled.
        Set<Address> done = new HashSet<>();
        for (String hex : FORCE_FUNCTIONS) {
            Address addr = currentProgram.getAddressFactory().getAddress(hex);
            if (addr == null) continue;
            Function f = getFunctionAt(addr);
            if (f == null) {
                f = createFunction(addr, "FUN_" + hex.substring(2));
                if (f == null) {
                    // disassemble first so createFunction can analyze
                    disassemble(addr);
                    f = createFunction(addr, "FUN_" + hex.substring(2));
                }
            }
            if (f != null) {
                f.setSourceType(SourceType.USER_DEFINED);
                done.add(addr);
                println("forced function at " + hex + " -> " + f.getName());
            }
        }

        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        PrintWriter out = new PrintWriter(new FileWriter(outPath));
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        int n = 0;
        while (it.hasNext()) {
            Function f = it.next();
            if (f.isThunk()) continue;
            n++;
            DecompileResults res = di.decompileFunction(f, 120, monitor);
            out.println("// ==== " + f.getName() + " @ " + f.getEntryPoint() + " ====");
            if (res.decompileCompleted() && res.getDecompiledFunction() != null) {
                out.println(res.getDecompiledFunction().getC());
            } else {
                out.println("// decompile failed: " + res.getErrorMessage());
            }
        }
        out.close();
        println("decompiled " + n + " functions -> " + outPath);
    }
}
