// Batch-decompile a list of functions (by entry address) and write each one's raw
// Ghidra C output to <outDir>/<addr>.c. Used by tools/decompile.py, which does all the
// higher-level work (address-range resolution, real-name lookup, checksum annotation,
// caching); this script only talks to the decompiler.
//
//   analyzeHeadless <proj_dir> <proj_name> -process <program> -noanalysis \
//       -scriptPath tools/ghidra_scripts -postScript DecompileFunctions.java \
//       <addr_list_file> <out_dir>
//
// <addr_list_file>: one address per line, plain hex (e.g. 00275c28), '#' comments allowed.
// Output: one <addr>.c per input address, containing either the decompiled function or
// a "/* DECOMPILE FAILED ... */" / "/* no function at ... */" stub so the caller can tell
// success from failure without parsing stderr.
//
//@category Thrillride

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.PrintWriter;
import java.util.ArrayList;
import java.util.List;

public class DecompileFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            println("usage: DecompileFunctions.java <addr_list_file> <out_dir>");
            return;
        }
        File listFile = new File(args[0]);
        File outDir = new File(args[1]);
        outDir.mkdirs();

        List<String> addrs = new ArrayList<>();
        try (BufferedReader r = new BufferedReader(new FileReader(listFile))) {
            String line;
            while ((line = r.readLine()) != null) {
                line = line.trim();
                if (line.isEmpty() || line.startsWith("#")) continue;
                addrs.add(line);
            }
        }

        DecompInterface decomp = new DecompInterface();
        DecompileOptions opts = new DecompileOptions();
        opts.grabFromProgram(currentProgram);
        decomp.setOptions(opts);
        decomp.toggleCCode(true);
        decomp.toggleSyntaxTree(true);
        decomp.setSimplificationStyle("decompile");
        if (!decomp.openProgram(currentProgram)) {
            println("ERROR: could not open program for decompiler: " + decomp.getLastMessage());
            return;
        }

        FunctionManager fm = currentProgram.getFunctionManager();
        int ok = 0, fail = 0;
        for (String a : addrs) {
            if (monitor.isCancelled()) break;
            Address addr;
            try {
                addr = currentProgram.getAddressFactory().getAddress(a);
            } catch (Exception e) {
                println("bad address: " + a);
                fail++;
                continue;
            }
            if (addr == null) {
                println("bad address: " + a);
                fail++;
                continue;
            }
            Function f = fm.getFunctionAt(addr);
            if (f == null) {
                f = fm.getFunctionContaining(addr);
            }
            if (f == null) {
                // Ghidra's own auto-analysis never made this address a function entry point
                // (common for THUG2's script-function tables: they are called only through a
                // pointer table in .rodata that Ghidra's flow analysis doesn't follow, so the
                // code is simply undiscovered). config/ps2/functions.csv is ground truth for
                // where real functions start (it comes from the retail linker's own layout via
                // splat), so force one into existence here and decompile that. This mutates the
                // in-memory program only; with -readOnly nothing is written back to the project.
                try {
                    int txId = currentProgram.startTransaction("decompile.py: ad-hoc function");
                    boolean committed = false;
                    try {
                        if (disassemble(addr)) {
                            f = createFunction(addr, null);
                        }
                        committed = true;
                    } finally {
                        currentProgram.endTransaction(txId, committed);
                    }
                } catch (Exception e) {
                    println("ad-hoc disassemble/createFunction failed at " + a + ": " + e);
                }
            }
            File outFile = new File(outDir, a.toLowerCase() + ".c");
            if (f == null) {
                try (PrintWriter w = new PrintWriter(new FileWriter(outFile))) {
                    w.println("/* no function at " + a + " (Ghidra never analyzed this address"
                            + " and ad-hoc disassembly also failed) */");
                }
                fail++;
                continue;
            }
            String c;
            DecompileResults res = decomp.decompileFunction(f, 60, monitor);
            if (res != null && res.decompileCompleted() && res.getDecompiledFunction() != null) {
                c = res.getDecompiledFunction().getC();
                ok++;
            } else {
                String msg = res != null ? res.getErrorMessage() : "unknown error";
                c = "/* DECOMPILE FAILED for " + f.getName() + " @ " + a + ": " + msg + " */\n";
                fail++;
            }
            try (PrintWriter w = new PrintWriter(new FileWriter(outFile))) {
                w.print(c);
            }
        }
        decomp.dispose();
        println("DecompileFunctions: " + ok + " ok, " + fail + " failed, out=" + outDir);
    }
}
