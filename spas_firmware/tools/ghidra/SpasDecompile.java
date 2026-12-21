// 지정한 글로벌 주소의 함수를 디컴파일해 파일로 쓴다. 검증용.
// 인자: <출력 파일> <주소> [<주소> ...]   주소는 16진수 글로벌 주소(예: 7DBE47)
//@category SPAS
import java.io.File;
import java.io.PrintWriter;

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class SpasDecompile extends GhidraScript {

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		DecompInterface di = new DecompInterface();
		di.openProgram(currentProgram);
		try (PrintWriter out = new PrintWriter(new File(args[0]), "UTF-8")) {
			out.println("// functions: " + currentProgram.getFunctionManager().getFunctionCount());
			for (int i = 1; i < args.length; i++) {
				Address a = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(Long.parseLong(args[i], 16));
				Function f = getFunctionContaining(a);
				if (f == null) {
					out.println("// no function at " + a);
					continue;
				}
				DecompileResults r = di.decompileFunction(f, 60, monitor);
				out.println("// ==== " + f.getName() + " @ " + f.getEntryPoint() + "  convention=" + f.getCallingConventionName()
					+ "  signature=" + f.getSignature().getPrototypeString());
				out.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// FAILED: " + r.getErrorMessage());
			}
		}
		di.dispose();
	}
}
