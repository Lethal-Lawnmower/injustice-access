// SPDX-License-Identifier: GPL-3.0-only
// Decompile every function in [start,end) to one file. Args: out start end [start end ...]
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;
public class DumpRange extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    try (PrintWriter w = new PrintWriter(new FileWriter(a[0]))) {
      for (int i = 1; i + 1 < a.length; i += 2) {
        AddressSet s = new AddressSet(toAddr(a[i]), toAddr(a[i + 1]));
        for (Function f : currentProgram.getFunctionManager().getFunctions(s, true)) {
          DecompileResults r = d.decompileFunction(f, 60, monitor);
          w.println("//// " + f.getEntryPoint() + " " + f.getName());
          w.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// FAILED " + r.getErrorMessage());
        }
      }
    }
  }
}
