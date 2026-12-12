// Educational cross-check for Surge's own lab_module_v2.dll.
// Read only the three named assembly ranges. No project edits or execution.
//@category Surge

import java.security.MessageDigest;
import java.util.HexFormat;
import java.util.List;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.symbol.Symbol;

public class SurgeLabRanges extends GhidraScript {
    private Address exported(String name) {
        List<Symbol> matches = currentProgram.getSymbolTable().getGlobalSymbols(name);
        if (matches.size() != 1 || !matches.get(0).isExternalEntryPoint()) {
            throw new IllegalStateException("Expected one exported label for " + name);
        }
        return matches.get(0).getAddress();
    }

    @Override
    public void run() throws Exception {
        if (!"lab_module_v2.dll".equals(currentProgram.getName())) {
            throw new IllegalArgumentException("Open the packaged Surge teaching fixture.");
        }
        Address base = currentProgram.getImageBase();
        String module = currentProgram.getExecutableSHA256();
        for (String name : List.of("LabCodeProbe", "LabCodeSecondary", "LabCodeTertiary")) {
            Address start = exported(name);
            long size = exported(name + "End").subtract(start);
            if (size < 1 || size > 64) {
                throw new IllegalStateException("Unexpected fixture range for " + name);
            }
            byte[] data = getBytes(start, (int) size);
            String hash = HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(data));
            println("SURGE_LAB " + module + " " + name + " " + start.subtract(base)
                + " " + size + " " + hash);
        }
    }
}
