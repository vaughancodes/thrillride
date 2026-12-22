// Export every function (address, size, name, string refs) to a CSV so it can be
// used by tools/progress.py as the list of functions to decompile.
//
//   analyzeHeadless <proj_dir> thug2 -process SLUS_209.65 -noanalysis \
//       -scriptPath tools/ghidra_scripts -postScript ExportFunctions.java <out.csv>
//
//@category Thrillride

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.StringDataInstance;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;

import java.io.FileWriter;
import java.io.PrintWriter;
import java.util.*;

public class ExportFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String out = args.length > 0 ? args[0] : "functions.csv";
        FunctionManager fm = currentProgram.getFunctionManager();
        ReferenceManager rm = currentProgram.getReferenceManager();
        Listing listing = currentProgram.getListing();

        try (PrintWriter w = new PrintWriter(new FileWriter(out))) {
            w.println("address,size,name,n_callers,n_callees,strings");
            int n = 0;
            for (Function f : fm.getFunctions(true)) {
                Address a = f.getEntryPoint();
                long size = f.getBody().getNumAddresses();
                int callers = f.getCallingFunctions(monitor).size();
                int callees = f.getCalledFunctions(monitor).size();

                // Collect string literals referenced from inside the body (assert
                // messages, script command names, file paths) - these help
                // name functions.
                LinkedHashSet<String> strs = new LinkedHashSet<>();
                for (Address ia : f.getBody().getAddresses(true)) {
                    for (Reference r : rm.getReferencesFrom(ia)) {
                        Data d = listing.getDataAt(r.getToAddress());
                        if (d == null) continue;
                        Object v = d.getValue();
                        if (v instanceof String) {
                            String s = ((String) v).replace("\"", "'").replace("\n", "\\n").replace("\r", "");
                            if (s.length() > 100) s = s.substring(0, 100);
                            strs.add(s);
                        }
                    }
                    if (strs.size() >= 6) break;
                }
                String joined = String.join(" | ", strs).replace(",", ";");
                w.printf("%s,%d,%s,%d,%d,\"%s\"%n", a, size, f.getName(), callers, callees, joined);
                n++;
            }
            println("ExportFunctions: wrote " + n + " functions to " + out);
        }
    }
}
