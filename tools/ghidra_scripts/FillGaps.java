// Define functions in code gaps that auto-analysis missed (code reached only through vtables,
// callback tables or the table-DLL API pointer table). Args: start end [start end ...] (hex).
// For each range: walk forward; at the first byte that is not padding (0xCC/0x90), not inside a
// function and not defined data, disassemble and create a function; continue after its body.
// Prints one line per created function: "NEW <addr> <size>".
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;

public class FillGaps extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        Listing L = currentProgram.getListing();
        Memory M = currentProgram.getMemory();
        AddressFactory F = currentProgram.getAddressFactory();
        int created = 0;
        for (int i = 0; i + 1 < a.length; i += 2) {
            Address cur = F.getAddress(a[i]);
            Address end = F.getAddress(a[i + 1]);
            int guard = 0;
            while (cur.compareTo(end) < 0 && guard++ < 100000) {
                Function f = getFunctionContaining(cur);
                if (f != null) { cur = f.getBody().getMaxAddress().add(1); continue; }
                Data d = L.getDefinedDataContaining(cur);
                if (d != null) { cur = d.getMaxAddress().add(1); continue; }
                int b = M.getByte(cur) & 0xff;
                if (b == 0xcc || b == 0x90) { cur = cur.add(1); continue; }
                // Find the next function start so we never run into it.
                Function nf = getFunctionAfter(cur);
                Address limit = (nf != null && nf.getEntryPoint().compareTo(end) < 0) ? nf.getEntryPoint() : end;
                DisassembleCommand dc = new DisassembleCommand(cur, new AddressSet(cur, limit.subtract(1)), true);
                dc.applyTo(currentProgram, monitor);
                Instruction ins = L.getInstructionAt(cur);
                Function nfn = (ins != null) ? createFunction(cur, null) : null;
                if (nfn == null) { cur = cur.add(1); continue; }
                long size = nfn.getBody().getNumAddresses();
                println("NEW " + cur + " " + size);
                created++;
                cur = nfn.getBody().getMaxAddress().add(1);
            }
        }
        println("CREATED " + created);
    }
}
